# NodeMCU DHT22 · V4

DHT22 veri hattı D2, besleme 3V3 ve ortak GND. Okuma aralığı 2,5 saniye.
Panel /api/status verisini üç saniyede bir alır. Hatalı ölçümde t ve h null döner.
Panel ve durum verileri yerel ağda herkese açıktır. HTTP şifreli değildir.
Yalnızca güvenilir ağda kullanın. İnternete port açmayın.

## Derleme

ESP8266 core 3.1.2, WiFiManager 2.0.17, DHT sensor library 1.4.7 ve
Adafruit Unified Sensor 1.2.0 ile derlendi. Önceki IDE profili NodeMCU 1.0,
4 MB flash ve 2 MB dosya sistemi. Kartın fiziksel kapasitesini ayrıca doğrulayın.

Mevcut firmware/secrets.h dosyasını koruyun. Yeni bir kopyada secrets.h.example
dosyasından secrets.h oluşturup deneme değerlerini değiştirin. updatePath /update
kalmalı. portalPassword Wi-Fi kurulum ağına aittir. Ev ağı parolası değildir.
Kayıtlı ağa bağlanamazsa kurulum portalı 180 saniye açılır ve bağlantı yeniden denenir.

    arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2:eesz=4M2M --output-dir .local/out firmware

ArduinoOTA adı ESP8266-Kontrol. Web güncelleme yolu /update.
Yeniden başlatma panelden, web güncelleme hesabıyla POST üzerinden yapılır.
Cihaz GitHub üzerinden otomatik güncelleme yapmaz. [Yükleme kontrolü](RELEASING.md)
