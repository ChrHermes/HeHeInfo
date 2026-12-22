#pragma once
#include "settings.h"
#include <initializer_list>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

struct Options {
  char ssid[33]{}, password[64]{};
  uint8_t day=HEHE_DAY_PWM, night=HEHE_NIGHT_PWM, start=HEHE_DAY_START, end=HEHE_NIGHT_START;
  // Keep the original NVS layout as a prefix for upgrades.
  uint8_t interval=10, homeSeconds=60;
  bool valid() const {
    return !ssid[32] && !password[63] && (!*password || (*ssid && strlen(password)>=8))
      && day && night && start<end && end<24 && interval>=10 && interval<=60 && interval%5==0
      && homeSeconds>=10 && homeSeconds<=240 && homeSeconds%10==0;
  }
  int level(int hour) const { return hour>=start && hour<end ? day : night; }
  bool wifi(const char *name,const char *key) {
    if (!*name || strlen(name)>32 || strlen(key)>63 || (*key && strlen(key)<8)) return false;
    for (auto s : {name,key}) for (;*s;s++) if ((unsigned char)*s<32 || *s==127) return false;
    memset(ssid,0,sizeof ssid);
    memset(password,0,sizeof password);
    strcpy(ssid,name);
    strcpy(password,key);
    return true;
  }
};

constexpr size_t legacySize=offsetof(Options,interval);
static_assert(legacySize==101,"Preserve the options1 layout");

inline bool restoreOptions(Options &target,const void *bytes,size_t size) {
  if (size!=legacySize && size!=offsetof(Options,homeSeconds) && size!=sizeof(Options)) return false;
  Options saved;
  memcpy(&saved,bytes,size);
  if (!saved.valid()) return false;
  target=saved;
  return true;
}

struct PollSchedule {
  uint32_t last[2]{}, finished[2]{};
  void complete(int station,uint32_t now) { finished[station]=now; }
  bool pending[2]={true,true};
  int next=0;
  int take(uint32_t now,uint32_t intervalMs) {
    for (int n=0;n<2;++n) {
      int i=(next+n)%2;
      // Respect the configured start interval and leave ten seconds after
      // the previous response, even if the request itself was slow.
      if (!pending[i] && (now-last[i]<intervalMs || now-finished[i]<10000)) continue;
      pending[i]=false;
      last[i]=finished[i]=now;
      next=1-i;
      return i;
    }
    return -1;
  }
};

struct WifiRetry {
  bool secondary=false;
  uint32_t started=0;

  bool due(uint32_t now,bool online,bool hasPrimary,bool hasSecondary) {
    if (online || (!hasPrimary && !hasSecondary) || now-started<15000) return false;
    secondary=hasSecondary && (!hasPrimary || !secondary);
    started=now;
    return true;
  }
};
