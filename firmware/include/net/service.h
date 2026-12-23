#pragma once
#include "model.h"
bool startService();
bool receiveBoard(int station, Board &out);
bool connected();
// One fallback per failed request, in the next scheduled slot for this stop.
struct VrrRetry {
  bool reduced=false, identity=false;
  int limit(bool favorite) const { return favorite && !reduced && !identity ? 40 : 20; }
  void update(int requested,bool retryable,bool gzipFailed) {
    reduced=requested==40 && retryable;
    identity=gzipFailed && !identity;
  }
};
bool fetchBoard(const Station &station, Board &out, VrrRetry &retry);
void changeStation(int index,const Station &station);
