#pragma once
#include "model.h"
void render(const Navigation &nav, const Board *boards, time_t now, const char *status);
void invalidateDisplay();
