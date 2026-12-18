#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <WiFiManager.h>
#include <ArduinoOTA.h>
#include <DHT.h>
#include "credentials.h"
#include "releases.h"
#include "dashboard.h"

DHT dht(D2, DHT22);
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

constexpr uint32_t intervalMs = 2500;
uint32_t lastAttempt = 0;
uint32_t restartAt = 0;
bool restarting = false;
bool attempted = false;
bool valid = false;
float temperature, humidity;

void readSensor() {
  const uint32_t now = millis();
  if (now - lastAttempt < intervalMs) return;
  lastAttempt = now;
  attempted = true;
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  valid = temperature >= -40 && temperature <= 80 &&
          humidity >= 0 && humidity <= 100;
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
  char body[640];
  const bool fresh = valid && millis() - lastAttempt < 2 * intervalMs;
  const int size = snprintf(body, sizeof(body),
    R"({"state":"%s","t":%s,"h":%s,"seconds":%lu,"ip":"%s","ssid":"%s","rssi":%d,"cpu":%u,"heap":%u,"flash":%u,"space":%u,"version":%u,"ota":"%s"})",
    fresh ? "ok" : attempted ? "error" : "waiting",
    fresh ? String(temperature, 1).c_str() : "null",
    fresh ? String(humidity, 1).c_str() : "null",
    (unsigned long)(micros64() / 1000000ULL),
    WiFi.localIP().toString().c_str(), jsonSSID().c_str(),
    (int)WiFi.RSSI(), (unsigned)ESP.getCpuFreqMHz(), (unsigned)ESP.getFreeHeap(),
    (unsigned)ESP.getFlashChipRealSize(), (unsigned)ESP.getFreeSketchSpace(),
    (unsigned)VERSION, releases::status);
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
  restarting = true;
  restartAt = millis();
}

void setup() {
  Serial.begin(115200);
  if (!loadCredentials()) {
    Serial.println("Missing device settings. Use local installer.");
    while (true) delay(1000);
  }
  dht.begin();
  WiFi.mode(WIFI_STA);
  WiFiManager manager;
  manager.setConfigPortalTimeout(180);
  while (!manager.autoConnect(creds.name, creds.portal)) {
    delay(1000);
  }
  WiFi.setAutoReconnect(true);
  ArduinoOTA.setHostname("ESP8266-Kontrol");
  ArduinoOTA.setPassword(creds.ota);
  ArduinoOTA.begin();
  releases::begin();

  server.collectHeaders("X-Restart");
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("X-Frame-Options", "DENY");
    server.send_P(200, PSTR("text/html; charset=utf-8"), dashboard);
  });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/restart", HTTP_POST, requestRestart);
  server.on("/check", HTTP_POST, []() {
    if (!server.authenticate(creds.user, creds.web)) {
      server.requestAuthentication();
      return;
    }
    if (server.header("X-Restart")!="1" || !provisioned || Update.isRunning()) {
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
  readSensor();
  if (!restarting) releases::poll();
  yield();
}
