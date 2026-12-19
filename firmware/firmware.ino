#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <WiFiManager.h>
#include <ArduinoOTA.h>
#include <DHT.h>
#include "credentials.h"
#include "recovery.h"
#include "releases.h"
#include "dashboard.h"
#include "app_icon.h"

DHT dht(D2, DHT22);
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

constexpr uint32_t intervalMs = 2500;
uint32_t lastAttempt = 0;
uint32_t restartAt = 0;
bool restarting = false, configureWifi=false;
bool attempted = false;
bool valid = false;
float temperature, humidity;

// Five-minute snapshots in RAM. No writes to the credential sector.
struct Point { int16_t t; uint8_t h; int8_t signal; uint16_t heap; };
constexpr unsigned slots=288;
Point points[slots];
unsigned head=0, count=0, drops=0, faults=0;
uint32_t lastPoint=0, lastRetry=0;
bool connected=true;
uint32_t uptimeSeconds() { return micros64()/1000000ULL; }

void monitorRoom() {
  const bool online=WiFi.status()==WL_CONNECTED;
  if (connected && !online) { ++drops; lastRetry=millis(); }
  connected=online;
  if (!online && millis()-lastRetry>=60000 && !Update.isRunning()) {
    lastRetry=millis();
    WiFi.reconnect();
  }
  bool alarm=!online || (attempted && !valid);
  digitalWrite(LED_BUILTIN,alarm && (millis()%(online?1500:500)<100) ? LOW : HIGH);
  const uint32_t now=uptimeSeconds();
  if (!attempted || (count && now/300==lastPoint/300)) return;
  lastPoint=now;
  points[head]={int16_t(valid?lroundf(temperature*10):-999),uint8_t(valid?lroundf(humidity):0),
                int8_t(online?WiFi.RSSI():-127),uint16_t(ESP.getFreeHeap())};
  head=(head+1)%slots;
  if (count<slots) ++count;
}

void sendHistory() {
  server.sendHeader("Cache-Control","no-store");
  if (!server.chunkedResponseModeStart(200,"application/json")) return;
  server.sendContent("[");
  String block;
  block.reserve(540);
  const uint32_t now=uptimeSeconds();
  for(unsigned i=0;i<count;++i) {
    const Point& p=points[(head+slots-count+i)%slots];
    char line[88];
    snprintf(line,sizeof(line),"%s[%u,%d,%u,%d,%u]",i?",":"",
      unsigned(now-lastPoint+(count-1-i)*300),p.t,p.h,p.signal,p.heap);
    block+=line;
    if(block.length()>450){server.sendContent(block);block="";yield();}
  }
  block+="]";
  server.sendContent(block);
  server.chunkedResponseFinalize();
}

void readSensor() {
  const uint32_t now = millis();
  if (now - lastAttempt < intervalMs) return;
  lastAttempt = now;
  attempted = true;
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  bool previous=valid;
  valid = temperature >= -40 && temperature <= 80 &&
          humidity >= 0 && humidity <= 100;
  if (!valid && (previous || !faults)) ++faults;
}

String jsonSSID() {
  String result;
  result.reserve(64);
  for (char c : WiFi.SSID()) {
    if (c == '"' || c == '\\') result += '\\';
    result += uint8_t(c) < 32 ? '?' : c;
  }
  return result;
}

void sendStatus() {
  char body[768];
  const bool fresh = valid && millis() - lastAttempt < 2 * intervalMs;
  const int size = snprintf(body, sizeof(body),
    R"({"state":"%s","t":%s,"h":%s,"seconds":%lu,"ip":"%s","ssid":"%s","rssi":%d,"cpu":%u,"heap":%u,"flash":%u,"space":%u,"version":%u,"ota":"%s","drops":%u,"faults":%u,"reset":"%s","epoch":%lu})",
    fresh ? "ok" : attempted ? "error" : "waiting",
    fresh ? String(temperature, 1).c_str() : "null",
    fresh ? String(humidity, 1).c_str() : "null",
    (unsigned long)(micros64() / 1000000ULL),
    WiFi.localIP().toString().c_str(), jsonSSID().c_str(),
    (int)WiFi.RSSI(), (unsigned)ESP.getCpuFreqMHz(), (unsigned)ESP.getFreeHeap(),
    (unsigned)ESP.getFlashChipRealSize(), (unsigned)ESP.getFreeSketchSpace(),
    (unsigned)VERSION, releases::status,drops,faults,ESP.getResetReason().c_str(),(unsigned long)time(nullptr));
  if (size < 0 || size >= (int)sizeof(body)) {
    server.send(500, "text/plain", "JSON error");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

void requestRestart() {
  if (!server.authenticate(creds.user, creds.web)) {
    server.requestAuthentication();
    return;
  }
  if (server.header("X-Restart") != "1" || Update.isRunning()) {
    server.send(403, "text/plain", "Restart blocked");
    return;
  }
  server.send(202, "text/plain", "OK");
  if (rescue::forced) rescue::resume();
  restarting = true;
  restartAt = millis();
}

void setup() {
  Serial.begin(115200);
  if (!loadCredentials()) {
    Serial.println("Missing device settings. Use local installer.");
    while (true) delay(1000);
  }
  pinMode(LED_BUILTIN,OUTPUT);
  digitalWrite(LED_BUILTIN,HIGH);
  rescue::boot();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin();
  uint32_t start=millis();
  while(!rescue::forced && WiFi.status()!=WL_CONNECTED &&
        !rescue::timed(millis(),start,45000)) {
    rescue::button();
    delay(20);
  }
  if(rescue::forced || WiFi.status()!=WL_CONNECTED) rescue::openAP();
  if(!rescue::forced) dht.begin();
  WiFi.setAutoReconnect(true);
  ArduinoOTA.setHostname("ESP8266-Kontrol");
  ArduinoOTA.setPassword(creds.ota);
  ArduinoOTA.begin();
  releases::begin();
  if(rescue::forced) releases::status="Kurtarma modu";

  server.collectHeaders("X-Restart");
  server.on("/", HTTP_GET, []() {
    if(rescue::active || rescue::forced) {
      server.sendHeader("Cache-Control","no-store");
      server.sendHeader("X-Frame-Options","DENY");
      server.send_P(200,PSTR("text/html; charset=utf-8"),PSTR(
        "<meta name=viewport content='width=device-width,initial-scale=1'>"
        "<h2>NodeMCU Kurtarma</h2><p>Yalnız imzalı firmware seçin.</p>"
        "<p><a href='/update'>Yazılım yükle</a></p>"
        "<button onclick='go(this,1)'>Wi-Fi ayarla</button> "
        "<button onclick='go(this,0)'>Normal açılışı dene</button>"
        "<script>async function go(b,w){let r=await fetch(w?\"/wifi\":\"/restart\","
        "{method:\"POST\",headers:{\"X-Restart\":\"1\"}});"
        "b.textContent=r.ok?\"İstek alındı\":\"İstek reddedildi\"}</script>"));
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("X-Frame-Options", "DENY");
    server.send_P(200, PSTR("text/html; charset=utf-8"), dashboard);
  });
  server.on("/apple-touch-icon.png", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.send_P(200, PSTR("image/png"), reinterpret_cast<const char*>(appIcon), sizeof(appIcon));
  });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/history",HTTP_GET,sendHistory);
  server.on("/restart", HTTP_POST, requestRestart);
  server.on("/wifi",HTTP_POST,[](){
    if(!server.authenticate(creds.user,creds.web)){server.requestAuthentication();return;}
    if(!rescue::active || Update.isRunning() || server.header("X-Restart")!="1"){
      server.send(403,"text/plain","Blocked");return;
    }
    server.send(202,"text/plain","OK");
    configureWifi=true;
  });
  server.on("/check", HTTP_POST, []() {
    if (!server.authenticate(creds.user, creds.web)) {
      server.requestAuthentication();
      return;
    }
    if (server.header("X-Restart")!="1" || !provisioned || rescue::active || rescue::forced || Update.isRunning()) {
      server.send(403,"text/plain","Blocked");
      return;
    }
    releases::requested=true;
    releases::status="Kontrol bekleniyor";
    server.send(202,"text/plain","OK");
  });
  httpUpdater.setup(&server, "/update", creds.user, creds.web);
  server.begin();
}

void loop() {
  if (restarting) {
    if (millis() - restartAt >= 500) ESP.restart();
    delay(1);
    return;
  }
  ArduinoOTA.handle();
  server.handleClient();
  if(restarting || Update.isRunning()) {delay(1);return;}
  if(configureWifi) {
    delay(300);
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFiManager manager;
    manager.setConfigPortalTimeout(180);
    if(manager.startConfigPortal(creds.name,creds.portal)) rescue::resume();
    ESP.restart();
    return;
  }
  rescue::tick();
  if(!rescue::forced && !rescue::active) {
    readSensor();
    monitorRoom();
    if(rescue::healthy && rescue::rtcOK) releases::poll(server);
  } else {
    valid=false;
    digitalWrite(LED_BUILTIN,millis()%1000<200 ? LOW : HIGH);
  }
  yield();
}
