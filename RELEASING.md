# İlk kurulum

1. Flash düzenini, yeterli OTA alanını, güç sürekliliğini, çalışan /update
   hesabını ve bağımsız kurtarma yolunu doğrulayın. Belirsizlik varsa yüklemeyin.
   Yeniden derlenen yedek tek başına kurtarma sağlamaz.
2. İlk kurulum için yerel firmware/secrets.h gerekir. Örnek dosya yalnızca
   test içindir. Mevcut parolaları koruyun. Git geçmişinde bulunabilecek eski
   parolaları kurtarma doğrulandıktan sonra değiştirmeyi planlayın.
3. Aşağıdaki komutla yerel kurucuyu derleyin. V3/V4 üzerindeki /update
   sayfasında yalnızca firmware alanını kullanın. Kurucuyu asla yayımlamayın.

       arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2:eesz=4M2M --output-dir .local/v5-install firmware

4. İlk açılışta boş EEPROM sektörüne yönetim ve portal bilgileri yazılır.
   EEPROM şifreli değildir. Kayıtlı V5 ayarı varsa korunur. Başka veri varsa
   üzerine yazılmaz, otomatik güncelleme kapalı kalır. Dosya sistemi ve EEPROM
   düzenini değiştirmeyin. Kurulum ağına portalPassword ile bağlanılır.
5. Panelde V5, DHT22, /update, ArduinoOTA keşfi ve GitHub kontrolünü doğrulayın.
   Yeniden güç verip tekrar kontrol edin. Bozuk sürümden otomatik dönüş yoktur.
   Elle dönüş için çalışan V5 OTA ve aynı anahtarla imzalanmış yedek gerekir.

# Kararlı sürüm

Windows PowerShell 7.4+, Git, Node.js 20+, .local/cli/arduino-cli.exe, yerel
Arduino IDE ayarları ve bağımlılıklar gerekir. Özel anahtar .local/signing.dpapi
dosyasında Windows kullanıcı profiline bağlıdır. Anahtarı ve profili koruyun.
Kaybolursa mevcut kart yeni imzaları kabul etmez. Özel anahtarı GitHub'a koymayın.

1. firmware/version.h içindeki VERSION tam sayısını artırın. Örneğin 6, v6 olur.
2. PowerShell ile ./tools/release.ps1 çalıştırın. Bu işlem yalnız yerelde
   parolasız paketi derler, imzalar ve değişiklik testlerini çalıştırır.
3. İncelenen kaynakları main dalına gönderin, Actions derlemesini kontrol edin.
4. Temiz main üzerinde ./tools/release.ps1 -Publish çalıştırın. Bu komut
   paketi yeniden üretir ve imzalı dosyaları sadece sürüm etiketinin işaret ettiği
   ayrı bir commit içinde gönderir. Ana dalın dosyalarını değiştirmez.
5. GitHub Actions her gönderimde derlemeyi kontrol eder. vN etiketiyle imzaları
   ve sürüm eşleşmesini de doğrular, iki dosyayı tek sürümde yayımlar.
   Normal push kartı güncellemez. Bir sürüm etiketini tekrar kullanmayın.

manifest.bin biçimi sırasıyla NMC1, küçük sonlu 32 bit sürüm ve imzalı dosya
boyutu, ham yazılımın 32 bayt SHA-256 özeti ve ilk 44 baytın 256 bayt RSA
PKCS#1 v1.5 SHA-256 imzasıdır. firmware.bin ham ESP8266 imajı, aynı algoritmayla
üretilmiş imza ve küçük sonlu 32 bit imza uzunluğundan oluşur.
