#pragma once
#include "version.h"

// RTC words 0..31 are reserved by eboot. Do not touch EEPROM here.
namespace rescue {
struct Record {
  uint32_t magic, version, starts, blocked, checking, checksum;
};
static Record record{};
static bool forced=false, active=false, healthy=false;
static uint32_t onlineSince=0, offlineSince=0, pressedAt=0;
static bool rtcOK=true;
constexpr uint32_t marker=0x52455336;
constexpr bool timed(uint32_t now,uint32_t start,uint32_t duration) {
  return uint32_t(now-start)>=duration;
}
constexpr bool lockout(uint32_t starts) {return starts>=3;}
constexpr bool allowed(uint32_t blocked,uint32_t next,bool manual) {
  return manual || blocked!=next;
}
constexpr bool needsAP(bool latched,bool connected,uint32_t elapsed) {
  return latched || (!connected && elapsed>=45000);
}
static_assert(!lockout(2) && lockout(3),"three incomplete starts");
static_assert(!needsAP(false,false,44999) && needsAP(false,false,45000),"network timeout");
static_assert(!needsAP(false,true,60000) && needsAP(true,true,1),"reconnect or forced");
static_assert(!allowed(7,7,false) && allowed(7,8,false) && allowed(7,7,true),"failed version");
static_assert(timed(2000,0xfffffc18U,3000) && !timed(1999,0xfffffc18U,3000),"button rollover");

static void save() {
  record.checksum=crc32(&record,offsetof(Record,checksum));
  rtcOK=ESP.rtcUserMemoryWrite(64,reinterpret_cast<uint32_t*>(&record),sizeof(record));
}
static void boot() {
  pinMode(0,INPUT_PULLUP);
  if(!ESP.rtcUserMemoryRead(64,reinterpret_cast<uint32_t*>(&record),sizeof(record)) ||
     record.magic!=marker || record.version!=VERSION ||
     record.checksum!=crc32(&record,offsetof(Record,checksum))) {
    record={marker,VERSION,0,0,0,0};
  }
  forced=lockout(record.starts);
  if(!forced) ++record.starts;
  save();
}
static void button() {
  if(digitalRead(0)==HIGH) pressedAt=0;
  else if(!pressedAt) pressedAt=millis();
  else if(timed(millis(),pressedAt,3000)) forced=true;
}
static void arm(uint32_t version) {
  record.blocked=version;
  save();
}
static void resume() {
  record.starts=0;
  save();
}
static bool openAP() {
  if(active) return true;
  WiFi.mode(WIFI_AP_STA);
  IPAddress ip(192,168,4,1);
  active=WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0)) &&
         WiFi.softAP("Kurt-Rescue",creds.portal);
  return active;
}
static void tick() {
  const uint32_t now=millis();
  button();
  bool connected=WiFi.status()==WL_CONNECTED;
  if(connected) offlineSince=0;
  else if(!offlineSince) offlineSince=now;
  if(needsAP(forced,connected,now-offlineSince)) {
    if(!active) {
      static uint32_t retry=0;
      if(!retry || timed(now,retry,10000)) {retry=now;openAP();}
    }
  } else if(active && connected && WiFi.softAPgetStationNum()==0) {
    WiFi.softAPdisconnect(true);
    active=false;
  }
  if(!connected || active || forced) onlineSince=0;
  else if(!onlineSince) onlineSince=now;
  else if(!healthy && timed(now,onlineSince,90000)) {
    resume();
    healthy=true;
  }
}
}
