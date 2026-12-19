#pragma once
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include "trust.h"
#include "version.h"

namespace releases {
// Wire format: NMC1, LE32 version, LE32 signed size, SHA256(raw), RSA signature.
struct Manifest {
  char magic[4];
  uint32_t version, size;
  uint8_t digest[32], signature[256];
};
static_assert(sizeof(Manifest)==300, "Invalid manifest layout");
static BearSSL::PublicKey key(signingKey);
static BearSSL::HashSHA256 hash;
class ImageVerifier : public BearSSL::SigningVerifier {
 public:
  ImageVerifier(): BearSSL::SigningVerifier(&key) {}
  const uint8_t* expected = nullptr;
  bool verify(UpdaterHashClass* h, const void* sig, uint32_t len) override {
    return (!expected || !memcmp(h->hash(),expected,32)) &&
           BearSSL::SigningVerifier::verify(h,sig,len);
  }
};
static ImageVerifier verifier;
static bool requested=false, checked=false;
static uint32_t lastCheck=0;
static const char* status="Bekliyor";

static bool authentic(const Manifest& m) {
  hash.begin();
  hash.add(&m,offsetof(Manifest,signature));
  hash.end();
  return verifier.verify(&hash,m.signature,sizeof(m.signature)) &&
         !memcmp(m.magic,"NMC1",4) && m.size>260 && m.size<=1048576;
}

static bool fetch(const String& path, Manifest& m, bool image) {
  BearSSL::X509List ca(roots);
  BearSSL::WiFiClientSecure client;
  client.setTrustAnchors(&ca);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(8000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setRedirectLimit(4);
  const String url = String(F("https://github.com/mehmetkvrt/nodemcu-ota/releases/")) + path;
  if (!http.begin(client,url) || http.GET()!=HTTP_CODE_OK) return false;
  const size_t size = image ? m.size : sizeof(m);
  if (http.getSize()!=int(size)) return false;
  WiFiClient& stream=http.getStream();
  stream.setTimeout(8000);
  if (!image) return stream.readBytes((char*)&m,size)==size;
  if (!Update.begin(size,U_FLASH)) return false;
  verifier.expected=m.digest;
  size_t remaining=size;
  const uint32_t start=millis();
  uint8_t chunk[128];
  while (remaining && millis()-start<120000) {
    size_t n=std::min(remaining,sizeof(chunk));
    if (stream.readBytes((char*)chunk,n)!=n || Update.write(chunk,n)!=n) break;
    remaining-=n;
    yield();
  }
  // end(false) rejects partial downloads and verifies the image read back from flash.
  bool installed=Update.end(false);
  verifier.expected=nullptr;
  return installed && !remaining;
}

static void check(bool manual) {
  if (!provisioned || ESP.getFlashChipRealSize()!=4194304 ||
      ESP.getFlashChipSize()!=4194304) {status="Kart ayarlarını kontrol edin";return;}
  if (time(nullptr)<1700000000) {status="Saat eşitlenmedi";return;}
  Manifest m{};
  if (!fetch(F("latest/download/manifest.bin"),m,false)) {status="Sürüm bilgisi alınamadı";return;}
  if (!authentic(m)) {status="Geçersiz sürüm imzası";return;}
  if (m.version<=VERSION) {status="Güncel";return;}
  if (m.size>ESP.getFreeSketchSpace()) {status="OTA alanı yetersiz";return;}
  if(!rescue::allowed(rescue::record.blocked,m.version,manual)) {
    status="Tekrar için manuel kontrol gerekli";return;
  }
  rescue::arm(m.version);
  if(!rescue::rtcOK) {status="RTC kayıt hatası";return;}
  if (!fetch(String(F("download/v"))+m.version+F("/firmware.bin"),m,true)) {
    status="İndirme veya doğrulama hatası";
    return;
  }
  ESP.restart();
}

static void begin() {
  Update.installSignature(&hash,&verifier);
  configTime(0,0,"pool.ntp.org","time.cloudflare.com");
  if (!provisioned) status="Otomatik OTA kapalı";
  else if(rescue::record.checking) status="Kontrol kesildi · elle dene";
}

static void poll(ESP8266WebServer& web) {
  if (!provisioned || Update.isRunning() || WiFi.status()!=WL_CONNECTED) return;
  if (rescue::record.checking && !requested) return;
  const uint32_t elapsed=millis()-lastCheck;
  if (elapsed < (checked ? 3600000UL : 120000UL) && !(requested && elapsed>=15000)) return;
  const bool manual=requested;
  requested=false;
  checked=true;
  lastCheck=millis();
  // An interrupted TLS check must not cause a boot loop.
  rescue::record.checking=1;
  rescue::save();
  if(!rescue::rtcOK) {status="RTC kayıt hatası";return;}
  // Leave memory for TLS instead of queueing panel requests during a download.
  web.stop();
  check(manual);
  web.begin();
  rescue::record.checking=0;
  rescue::save();
}
}
