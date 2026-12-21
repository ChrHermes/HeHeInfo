#pragma once
#include "settings.h"
#include <initializer_list>
#include <stdint.h>
#include <string.h>

struct Options {
  char ssid[33]{}, password[64]{};
  uint8_t day=HEHE_DAY_PWM, night=HEHE_NIGHT_PWM, start=HEHE_DAY_START, end=HEHE_NIGHT_START;
  bool valid() const {
    return !ssid[32] && !password[63] && (!*password || (*ssid && strlen(password)>=8))
      && day && night && start<end && end<24;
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
