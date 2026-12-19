# V6 kurtarma denemesi

Kartta V5 çalışırken bu mod yoktur. İlk geçişte bağımsız kurtarma sağlamaz.
Güç kesintisi, geçersiz EEPROM, imza anahtarının kaybı, açılış koduna
ulaşamayan yazılım ve fiziksel arıza için seri kurtarma gerekebilir.
İmza doğrulaması yazılımın çalışacağını garanti etmez.

## V6 açılabiliyorsa

- Normal güç verilirken FLASH serbest kalmalı. Kart çalışırken FLASH'a
  üç saniye basıp bırakın. RESET ile aynı anda basmayın. GPIO0 açılışta
  düşükse seri yükleyici seçilebilir.
- Kayıtlı ağ 45 saniye içinde gelmezse Kurt-Rescue açılır. Normal bağlantı
  geri geldiğinde kurtarma ağına bağlı istemci kalmadıysa erişim noktası kapanır.
- Üç açılış art arda 90 saniyelik bağlantı ve çalışan ana döngü kontrolünü
  geçmeden yeniden başlarsa dördüncü açılış kurtarmada kalır. Bu kontrol
  sensör doğruluğunu veya dış interneti ölçmez. RTC kaydı güç kaybıyla
  sıfırlanabilir. Zorunlu modda sensör ve otomatik yükleme çalışmaz.
- Kurt-Rescue ağına yerel portalPassword ile bağlanın. Ağda internet yoksa
  bağlı kalın. Tarayıcıdan http://192.168.4.1/ açın.
- Wi-Fi ayarla düğmesi yönetici girişiyle üç dakikalık WiFiManager
  portalını başlatır. Yerel portalName ağına geçmeniz gerekebilir.
- Normal açılışı dene düğmesi zorunlu kurtarma sayacını temizler.
- Geri dönüş gerekiyorsa /update üzerinde web hesabıyla yalnız firmware
  alanına imzalı yerel manuel V5 kopyasını yükleyin. Dosya sistemi
  alanını kullanmayın. Güç ve bağlantıyı kesmeyin. Manuel V5 otomatik
  güncelleme yapmaz. Yedek cihaz bilgileri içerir ve paylaşılmamalıdır.
- Başarısız imaj indirmesi aynı sürüm için otomatik yeniden denenmez.
  Normal modda panelden tekrar istenebilir. RTC silinirse engel kalkar.

## Yayımdan önce fiziksel doğrulama

Bağımsız kurtarmanın çalıştığı bir kartta normal açılış, ağ kesintisi ve
geri dönüş, FLASH, tekrarlı erken yeniden başlama, imzasız dosya reddi,
imzalı manuel geri dönüş ve tekrar açılış denenmeli. Bu adımlar mevcut
kartta yapılmadı. Test dalı otomatik yükleme başlatmaz.
