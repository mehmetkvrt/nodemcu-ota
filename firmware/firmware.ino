#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <WiFiManager.h>
#include <ArduinoOTA.h>
#include <DHT.h>

// DHT22 AYARLARI
#define DHTPIN D2
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

float temperature = NAN;
float humidity = NAN;

unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 2000;

// WEB SUNUCUSU
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

// OTA AYARLARI
const char* otaHostname = "ESP8266-Kontrol";
const char* otaPassword = "12345678";

// ÇALIŞMA SÜRESİ
String formatUptime() {
  unsigned long s = millis() / 1000;
  unsigned long d = s / 86400;
  unsigned long h = (s % 86400) / 3600;
  unsigned long m = (s % 3600) / 60;

  return String(d) + " gün " +
         String(h) + " saat " +
         String(m) + " dakika";
}

// SENSÖR OKUMA
void readSensor() {
  if (millis() - lastSensorRead >= sensorInterval) {
    lastSensorRead = millis();

    float newHumidity = dht.readHumidity();
    float newTemperature = dht.readTemperature();

    if (!isnan(newHumidity) && !isnan(newTemperature)) {
      humidity = newHumidity;
      temperature = newTemperature;
    }
  }
}

// WEB SAYFASI
String makePage() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="5">

<title>ESP8266 Kontrol Merkezi</title>

<style>
body {
  margin: 0;
  padding: 20px;
  background: #101827;
  color: white;
  font-family: Arial;
}

h1 { color: #60a5fa; }

.card {
  background: #1e293b;
  padding: 18px;
  border-radius: 14px;
  margin: 12px 0;
}

.value {
  font-size: 24px;
  color: #38bdf8;
  margin-top: 8px;
}

button {
  border: 0;
  padding: 15px;
  width: 100%;
  border-radius: 10px;
  color: white;
  font-size: 16px;
  margin-top: 10px;
}

.restart { background: #ef4444; }
.update { background: #2563eb; }

a { text-decoration: none; }
</style>
</head>

<body>

<h1>ESP8266 Kontrol Merkezi</h1>

<div class="card">
<h3>🌡️ Ortam Bilgileri</h3>

<div>Sıcaklık</div>
<div class="value">)rawliteral";

  if (isnan(temperature)) {
    html += "Sensör okunamadı";
  } else {
    html += String(temperature, 1) + " °C";
  }

  html += R"rawliteral(</div>

<div style="margin-top:15px">Nem</div>
<div class="value">)rawliteral";

  if (isnan(humidity)) {
    html += "Sensör okunamadı";
  } else {
    html += String(humidity, 1) + " %";
  }

  html += R"rawliteral(</div>
</div>

<div class="card">
<h3>Sistem Durumu</h3>
<div>Çalışma Süresi</div>
<div class="value">)rawliteral";

  html += formatUptime();

  html += R"rawliteral(</div>
</div>

<div class="card">
<h3>Wi-Fi Bilgileri</h3>

<div>IP Adresi</div>
<div class="value">)rawliteral";

  html += WiFi.localIP().toString();

  html += R"rawliteral(</div>

<div>Wi-Fi Ağı</div>
<div class="value">)rawliteral";

  html += WiFi.SSID();

  html += R"rawliteral(</div>

<div>Sinyal Gücü</div>
<div class="value">)rawliteral";

  html += String(WiFi.RSSI()) + " dBm";

  html += R"rawliteral(</div>
</div>

<div class="card">
<h3>Donanım Bilgileri</h3>

<div>İşlemci Frekansı</div>
<div class="value">)rawliteral";

  html += String(ESP.getCpuFreqMHz()) + " MHz";

  html += R"rawliteral(</div>

<div>Boş RAM</div>
<div class="value">)rawliteral";

  html += String(ESP.getFreeHeap()) + " byte";

  html += R"rawliteral(</div>

<div>Flash Bellek</div>
<div class="value">)rawliteral";

  html += String(ESP.getFlashChipRealSize() / 1024) + " KB";

  html += R"rawliteral(</div>
</div>

<div class="card">
<h3>Yazılım Yönetimi</h3>

<a href="/update">
<button class="update">Firmware Güncelle</button>
</a>

<button class="restart"
onclick="if(confirm('Cihaz yeniden başlatılsın mı?')) location.href='/restart'">
Yeniden Başlat
</button>

</div>

<p style="text-align:center;color:#64748b">
ESP8266 Kontrol Merkezi V3
</p>

</body>
</html>
)rawliteral";

  return html;
}

// KURULUM
void setup() {
  Serial.begin(115200);

  dht.begin();

  WiFi.mode(WIFI_STA);

  WiFiManager wifiManager;
  wifiManager.autoConnect("NodeMCU-Setup");

  // OTA
  ArduinoOTA.setHostname(otaHostname);
  ArduinoOTA.setPassword(otaPassword);
  ArduinoOTA.begin();

  // ANA SAYFA
  server.on("/", []() {
    readSensor();
    server.send(200, "text/html; charset=utf-8", makePage());
  });

  // YENİDEN BAŞLATMA
  server.on("/restart", []() {
    server.send(200, "text/plain", "Yeniden baslatiliyor...");
    delay(500);
    ESP.restart();
  });

  // KABLOSUZ FIRMWARE GÜNCELLEME
  httpUpdater.setup(&server, "/update", "admin", "87654321");

  server.begin();

  readSensor();
}

// ANA DÖNGÜ
void loop() {
  ArduinoOTA.handle();
  server.handleClient();
  readSensor();
}