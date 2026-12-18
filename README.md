# NodeMCU DHT22 · V5

ESP8266 NodeMCU 1.0, 4 MB flash, 2 MB dosya sistemi. DHT22 veri hattı D2,
besleme 3V3 ve ortak GND. Ölçüm aralığı 2,5 saniye. Panel /api/status üzerinden
sürümü, güncelleme durumunu, sıcaklık ve nemi gösterir.

**GitHub Releases içindeki firmware.bin yalnızca ilk kurulumu tamamlanmış
V5 ve sonraki cihazlar içindir. Boş karta veya V3/V4 üzerine yüklemeyin.**
Kayıtlı ayarlar yoksa herkese açık sürüm ağ servislerini başlatmaz.

## Otomatik güncelleme

Kart açılıştan iki dakika sonra ve ardından saatte bir GitHub Releases üzerindeki
en son kararlı sürümü sorgular. Paneldeki düğme aynı kontrolü erkenden başlatır.
İnternet, DNS, NTP ve HTTPS gerekir. Ağ kesintisinde mevcut sürüm çalışır.
HTTPS bağlantısı ve indirme sırasında tek iş parçacıklı panel kısa süre yanıt vermeyebilir.
Yalnız daha yüksek sürüm, doğru kart profili, yeterli alan, geçerli RSA imzaları
ve eşleşen SHA-256 özetiyle güncelleme yapılır. Başarılı yükleme kartı yeniden başlatır.
Açılmayan bir sürüm için otomatik geri dönüş yoktur.

ArduinoOTA adı ESP8266-Kontrol ve web yolu /update korunur. V5 kurulduktan sonra
bu iki yol da imzalı yazılım ister. Panel ve durum verileri yerel ağda açıktır.
Web yönetimi HTTP kullanır. Güvenilir ağda kullanın ve port yönlendirmeyin.

## Derleme ve yayın

ESP8266 core 3.1.2, WiFiManager 2.0.17, DHT sensor library 1.4.7,
Adafruit Unified Sensor 1.2.0 ve Arduino CLI 1.3.1 kullanıldı.
[İlk kurulum ve sürüm yayımlama](RELEASING.md)
