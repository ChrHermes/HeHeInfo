#pragma once
#include "model.h"
bool startService();
bool receiveBoard(int station, Board &out);
bool connected();
bool fetchBoard(const Station &station, Board &out, bool &reduced);
void changeStation(int index,const Station &station);
