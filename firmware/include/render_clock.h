#pragma once
#include <time.h>
namespace heheinfo {
// A data refresh between ticks must not delay the next displayed second.
struct RenderClock {
  time_t last = 0;
  bool due(time_t now, bool invalidated) const { return invalidated || now!=last; }
  void committed(time_t now) { last = now; }
};
}
