#pragma once
#include <stdint.h>
#include <time.h>

#include "stations.h"

struct Departure {
  time_t when;
  char line[8], destination[88];
  bool cancelled, predicted;
  int minutes(time_t now) const { return when <= now ? 0 : (when-now+59)/60; }
};

struct Board {
  Departure rows[12]{};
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
    if (pos >= 12) return;
    if (count < 12) ++count;
    for (int i=count-1; i>pos; --i) rows[i]=rows[i-1];
    rows[pos]=d;
  }
  const Departure *visible(int index, time_t now,const Route *favorite=nullptr) const {
    if (!received || stale(now)) return nullptr;
    const Departure *first=nullptr;
    if (favorite && *favorite->line) {
      if (pinned.when && pinned.when>=now) first=&pinned;
      else for (int i=0;i<count;++i)
        if (rows[i].when>=now && favorite->matches(rows[i].line,rows[i].destination)) {
          first=&rows[i];
          break;
        }
      if (index--==0) return first;
    }
    bool skipped=false;
    for (int i=0;i<count;++i) {
      if (rows[i].when<now) continue;
      if (!skipped && first && first->when==rows[i].when &&
          favorite->matches(rows[i].line,rows[i].destination)) { skipped=true; continue; }
      if (index--==0) return &rows[i];
    }
    return nullptr;
  }
};

enum class Page { Overview, Detail };
struct Navigation {
  Page page = Page::Overview;
  int station = 0;
  uint32_t opened = 0;
  void tap(int x, int y, uint32_t ms) {
    if (page == Page::Overview && y < 288) {
      station = y / 144;
      opened = ms;
      page = Page::Detail;
    } else if (page == Page::Detail && x >= 374 && y < 48) {
      page = Page::Overview;
    }
  }
  void tick(uint32_t ms) {
    if (page == Page::Detail && uint32_t(ms-opened) >= 30000)
      page = Page::Overview;
  }
};
