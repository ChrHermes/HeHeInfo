#pragma once
#include <stdint.h>
#include <time.h>

#include "stations.h"

enum class Arrow : uint8_t { None, Left, Right };

struct Departure {
  time_t when, planned;
  char line[8], destination[88];
  bool cancelled, predicted;
  Arrow arrow=Arrow::None;
  static constexpr int graceSeconds=30;
  int minutes(time_t now) const { return when <= now ? 0 : (when-now)/60; }
  bool visible(time_t now) const {
    return when && (when>=now || (!cancelled && now-when<=graceSeconds));
  }
  bool sameTrip(const Departure &other) const {
    if (strcmp(line,other.line)) return false;
    if (planned && other.planned) return planned==other.planned &&
      (!strcmp(destination,other.destination) || (other.cancelled && !strcmp(other.destination,"?")));
    // With no scheduled time, tolerate small changes to the prediction.
    return !strcmp(destination,other.destination) && when<=other.when+60 && other.when<=when+60;
  }
};

struct Board {
  static constexpr int capacity=12;
  Departure rows[capacity]{};
  Departure pinned{};
  uint32_t revision=0;
  int count = 0;
  time_t received = 0;
  bool failed = false;

  bool stale(time_t now) const {
    return received && (now < received || now-received >= 90);
  }
  void insert(const Departure &d,const Route *favorite=nullptr) {
    if (favorite && favorite->matches(d.line,d.destination) &&
        (!pinned.when || d.when<pinned.when)) pinned=d;
    int pos = 0;
    while (pos < count && rows[pos].when <= d.when) ++pos;
    if (pos >= capacity) return;
    if (count < capacity) ++count;
    for (int i=count-1; i>pos; --i) rows[i]=rows[i-1];
    rows[pos]=d;
  }
  const Departure *visible(int index, time_t now,const Route *favorite=nullptr) const {
    if (!received || stale(now)) return nullptr;
    const Departure *first=nullptr;
    if (favorite && *favorite->line) {
      if (pinned.visible(now) && favorite->matches(pinned.line,pinned.destination)) first=&pinned;
      else for (int i=0;i<count;++i)
        if (rows[i].visible(now) && favorite->matches(rows[i].line,rows[i].destination)) {
          first=&rows[i];
          break;
        }
      if (first && index--==0) return first;
    }
    bool skipped=false;
    for (int i=0;i<count;++i) {
      if (!rows[i].visible(now)) continue;
      if (!skipped && first && first->when==rows[i].when &&
          favorite->matches(rows[i].line,rows[i].destination)) { skipped=true; continue; }
      if (index--==0) return &rows[i];
    }
    return nullptr;
  }
};

enum class Page { Overview, Detail, Home };
struct Navigation {
  Page page = Page::Overview;
  int station = 0;
  uint32_t opened = 0;
  void tap(int x, int y, uint32_t ms) {
    if (page == Page::Home) {
      opened=ms;
      if (y>=288 && x>=364) page=Page::Overview;
    } else if (y>=288 && x>=270 && x<374) {
      opened=ms;
      page=Page::Home;
    } else if (page == Page::Overview && y < 288) {
      station = y / 144;
      opened = ms;
      page = Page::Detail;
    } else if (page == Page::Detail && x >= 374 && y < 48) {
      page = Page::Overview;
    }
  }
  void tick(uint32_t ms, uint8_t homeSeconds=60) {
    if (page==Page::Home && uint32_t(ms-opened)>=homeSeconds*1000u)
      page=Page::Overview;
    if (page == Page::Detail && uint32_t(ms-opened) >= 30000)
      page = Page::Overview;
  }
};
