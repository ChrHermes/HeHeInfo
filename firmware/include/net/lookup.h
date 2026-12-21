#pragma once
#include "stations.h"
#include <atomic>

// UI publishes a job, worker owns the buffers until it publishes the result.
struct Lookup {
  enum State { Idle, Requested, Ready, Error };
  std::atomic<State> state{Idle};
  bool routes=false;
  char query[96]{};
  Station stops[12]{};
  int count=0;
  Station selected{};
  Choices choices;
};
extern Lookup lookup;
void processLookup();
