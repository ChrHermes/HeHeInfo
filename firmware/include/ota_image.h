#pragma once
#include <stddef.h>
#include <stdint.h>

// Compatibility guard against accidentally selecting another board's .bin.
// ESP-IDF validates the complete image separately before boot selection.
constexpr char otaTarget[]="HeHeInfo:E32R40T:app-v1";
struct ImageCheck {
  size_t matched=0;
  bool found=false;

  static bool header(const uint8_t *p,size_t n) {
    // ESP32 chip ID and application descriptor after the first segment header.
    return n>=36 && p[0]==0xe9 && !p[12] && !p[13] &&
      p[32]==0x32 && p[33]==0x54 && p[34]==0xcd && p[35]==0xab;
  }
  void scan(const uint8_t *p,size_t n) {
    for (size_t i=0;i<n && !found;++i) {
      if (p[i]==otaTarget[matched]) ++matched;
      else matched=p[i]==otaTarget[0]?1:0;
      found=matched==sizeof(otaTarget)-1;
    }
  }
};
