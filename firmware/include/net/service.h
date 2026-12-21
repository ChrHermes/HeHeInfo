#pragma once
#include "model.h"
bool startService();
bool receiveBoard(int station, Board &out);
bool connected();
bool fetchBoard(int station, Board &out);
