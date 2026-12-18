# Yerel OTA kontrolü

1. USB soketi kırık. Kartın flash ayarlarını, yeterli OTA alanını, mevcut /update
   erişimini ve OTA çalışmazsa kullanılabilecek bağımsız kurtarma yöntemini doğrulayın.
   Bunlar belirsizse yüklemeyin. Eski kaynaktan derlenen dosya tek başına kurtarma sağlamaz.
2. Mevcut parolaları ve kaynak yedeğini yerelde saklayın. Git geçmişinde eski
   parolalar bulunabilir. Kurtarma doğrulandıktan sonra parolaları değiştirin.
   Derlenmiş dosyalar da parola içerir. GitHub iş akışı yalnızca deneme derlemesi yapar.
3. Kontroller tamamlanınca güvenilir yerel ağda cihazın /update sayfasına
   mevcut web hesabıyla girin. Firmware alanında .local/out/firmware.ino.bin
   seçin. Dosya sistemi alanını kullanmayın. Gücü kesmeyin.
4. Yeniden açılışta panelde V4, DHT22 verisi, /api/status, /update hesabı ve
   ArduinoOTA keşfini doğrulayın. GET /restart cihazı yeniden başlatmamalıdır.
