#pragma once
#include <TFT_eSPI.h>
namespace panel {
#ifdef ARDUINO
extern TFT_eSPI lcd;
#endif
extern TFT_eSprite strip;
void begin();
bool tap(uint16_t &x,uint16_t &y);
void brightness(int hour);
}
