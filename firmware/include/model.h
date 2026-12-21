#pragma once
#include <stdint.h>
#include <time.h>

struct Station { const char *id, *title; };
constexpr Station stations[] = {
  {"de:05111:18287", "Benrather Straße U"},
  {"de:05111:18234", "Steinstraße / Königsallee U"}
};

struct Departure {
  time_t when;
  char line[8], destination[88];
  bool cancelled, predicted;
  int minutes(time_t now) const { return when <= now ? 0 : (when-now+59)/60; }
};

struct Board {
  Departure rows[12]{};
  int count = 0;
  time_t received = 0;
  bool failed = false;

  bool stale(time_t now) const {
    return received && (now < received || now-received >= 90);
  }
  void insert(const Departure &d) {
    int pos = 0;
    while (pos < count && rows[pos].when <= d.when) ++pos;
    if (pos >= 12) return;
    if (count < 12) ++count;
    for (int i=count-1; i>pos; --i) rows[i]=rows[i-1];
    rows[pos]=d;
  }
  const Departure *visible(int index, time_t now) const {
    if (!received || stale(now)) return nullptr;
    for (int i=0;i<count;++i)
      if (rows[i].when >= now && index-- == 0) return &rows[i];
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
