#pragma once
#include <EEPROM.h>
#include <coredecls.h>
#if __has_include("secrets.h")
#include "secrets.h"
#define LOCAL_INSTALL
#endif

struct Credentials {
  uint32_t magic;
  char user[33], web[65], ota[65], name[33], portal[64];
  uint32_t checksum;
};
static Credentials creds{};
static bool provisioned = false;

static uint32_t checksumOf(const Credentials& value) {
  return crc32((const uint8_t*)&value, offsetof(Credentials, checksum));
}

static bool loadCredentials() {
  EEPROM.begin(SPI_FLASH_SEC_SIZE);
  Credentials saved{};
  EEPROM.get(0, saved);
  if (saved.magic == 0x3543544e && saved.checksum == checksumOf(saved)) {
    creds = saved;
    provisioned = true;
  }
#ifdef LOCAL_INSTALL
  // Only seed a blank sector. Keep manual OTA usable on an unexpected layout.
  if (!provisioned) {
    static_assert(sizeof(webUser)<=sizeof(creds.user) && sizeof(webPassword)<=sizeof(creds.web)
      && sizeof(otaPassword)<=sizeof(creds.ota) && sizeof(portalName)<=sizeof(creds.name)
      && sizeof(portalPassword)<=sizeof(creds.portal), "Credential too long");
    creds.magic = 0x3543544e;
    strcpy(creds.user, webUser);
    strcpy(creds.web, webPassword);
    strcpy(creds.ota, otaPassword);
    strcpy(creds.name, portalName);
    strcpy(creds.portal, portalPassword);
    creds.checksum = checksumOf(creds);
    bool blank = true;
    for (size_t i=0; i<SPI_FLASH_SEC_SIZE; ++i) blank &= EEPROM.read(i)==0xff;
    if (blank && ESP.getFlashChipRealSize()==ESP.getFlashChipSize()) {
      EEPROM.put(0, creds);
      if (EEPROM.commit()) {
        EEPROM.end();
        EEPROM.begin(SPI_FLASH_SEC_SIZE);
        EEPROM.get(0, saved);
        provisioned = !memcmp(&saved, &creds, sizeof(creds));
      }
    }
  }
#endif
  EEPROM.end();
#ifdef LOCAL_INSTALL
  return true;
#else
  return provisioned;
#endif
}
