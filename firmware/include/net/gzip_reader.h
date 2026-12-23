#pragma once
#include <esp32/rom/miniz.h>
#include <memory>

// VRR sends a single gzip member with a fixed ten-byte header. Keep the
// compressed input and one sliding DEFLATE window, not the entire JSON.
class GzipReader {
  std::unique_ptr<tinfl_decompressor> decoder{new(std::nothrow) tinfl_decompressor};
  uint8_t *window;
  const uint8_t *input=nullptr;
  size_t remaining=0, offset=0, used=0, total=0;
  uint32_t checksum=0;
  bool done=false;
  const char *failure="Header";

  static uint32_t littleEndian(const uint8_t *p) {
    return p[0] | (uint32_t(p[1])<<8) | (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24);
  }
  bool refill() {
    if (!input || done) return false;
    size_t consumed=remaining, produced=TINFL_LZ_DICT_SIZE;
    auto status=tinfl_decompress(decoder.get(),input,&consumed,window,window,&produced,0);
    input+=consumed;
    remaining-=consumed;
    total+=produced;
    checksum=mz_crc32(checksum,window,produced);
    if (total>256*1024 || (status!=TINFL_STATUS_DONE &&
        (status!=TINFL_STATUS_HAS_MORE_OUTPUT || produced!=TINFL_LZ_DICT_SIZE))) {
      failure=total>256*1024 ? "Groessenlimit" : "DEFLATE";
      input=nullptr;
      return false;
    }
    if (status==TINFL_STATUS_DONE) {
      done=!remaining && checksum==littleEndian(input) && total==littleEndian(input+4);
      input=nullptr;
      if (!done) {
        failure="Restdaten, CRC oder Laenge";
        return false;
      }
    }
    offset=0;
    used=produced;
    return used!=0;
  }
public:
  GzipReader(const uint8_t *data,size_t size,uint8_t *scratch):window(scratch) {
    if (!decoder || !window) {
      failure="Speicher fehlt";
      return;
    }
    if (size<18 || memcmp(data,"\x1f\x8b\x08\x00",4)) return;
    memset(window,0,TINFL_LZ_DICT_SIZE);
    tinfl_init(decoder.get());
    input=data+10;
    remaining=size-18;
  }
  int read() {
    if (offset==used && !refill()) return -1;
    return window[offset++];
  }
  size_t readBytes(char *dst,size_t length) {
    size_t i=0;
    while (i<length) {
      int c=read();
      if (c<0) break;
      dst[i++]=char(c);
    }
    return i;
  }
  const char *error() const { return done ? nullptr : failure; }
  bool complete() {
    while (!done && refill()) {}
    return done;
  }
};
