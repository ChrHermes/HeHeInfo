#pragma once
#include <cassert>
#include <cstring>
#include <fstream>
#include <stdint.h>
#define PROGMEM
#include <Fonts/glcdfont.c>
#define TFT_BLACK 0
struct TFT_eSprite {
  uint16_t screen[320][480]{}, strip[48][480]{};
  int pushes=0;
  void fillSprite(int c) {fillRect(0,0,480,48,c);}
  void fillRect(int x,int y,int w,int h,int c) {
    assert(x>=0 && y>=0 && x+w<=480 && y+h<=48);
    for(int i=y;i<y+h;++i) for(int j=x;j<x+w;++j) strip[i][j]=c;
  }
  void drawFastHLine(int x,int y,int w,int c) {fillRect(x,y,w,1,c);}
  void drawRoundRect(int x,int y,int w,int h,int,int c) {
    fillRect(x+1,y,w-2,1,c);fillRect(x+1,y+h-1,w-2,1,c);
    fillRect(x,y+1,1,h-2,c);fillRect(x+w-1,y+1,1,h-2,c);
  }
  void pushSprite(int,int y,int,int,int w,int h) {
    assert(y>=0 && y+h<=320 && w==480 && h<=48);
    memcpy(screen[y],strip,h*sizeof strip[0]);
    ++pushes;
  }
  void save(const char *name) {
    std::ofstream out(name,std::ios::binary);
    out<<"P6\n480 320\n255\n";
    for(auto &row:screen) for(auto p:row) {
      out.put((p>>11)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);
    }
  }
};
