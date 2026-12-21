#pragma once
#include "options.h"
namespace control {
extern Options current;
void begin();
bool tick();
bool menu();
bool tap(int x,int y);
void draw();
}
