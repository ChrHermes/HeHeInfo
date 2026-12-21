#pragma once
#include "options.h"
namespace control {
extern Options current;
uint32_t intervalMs();
void begin();
bool tick();
bool menu();
bool tap(int x,int y);
void draw();
}
