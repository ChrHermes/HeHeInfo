#pragma once
#include <ArduinoJson.h>

namespace home {
struct Card { char label[32], value[32]; };

struct Snapshot {
  Card cards[6]{};
  unsigned count=0;
  bool stale=false;
  uint32_t received=0;

  bool update(const char *body,size_t length,uint32_t now) {
    if (!length || length>768) return false;
    JsonDocument doc;
    if (deserializeJson(doc,body,length,DeserializationOption::NestingLimit(2))) return false;
    JsonArray list=doc.as<JsonArray>();
    if (!list.size() || list.size()>6) return false;
    Snapshot next;
    for (JsonVariant item:list) {
      JsonArray pair=item.as<JsonArray>();
      if (pair.size()!=2) return false;
      Card &card=next.cards[next.count++];
      for (int i=0;i<2;++i) {
        JsonString field=pair[i].as<JsonString>();
        if (!field || !field.size() || field.size()>=sizeof card.label) return false;
        for (size_t j=0;j<field.size();++j)
          if ((unsigned char)field.c_str()[j]<32) return false;
        strcpy(i?card.value:card.label,field.c_str());
      }
      if (!strcmp(card.value,"unknown") || !strcmp(card.value,"unavailable"))
        strcpy(card.value,"--");
    }
    next.received=now;
    *this=next;
    return true;
  }
  bool expire(uint32_t now) {
    if (!count || now-received<120000) return false;
    stale=true;
    count=0;
    return true;
  }
};
enum class Action { None, Come, Leave };
struct Actions {
  Action last=Action::None;
  uint32_t pressed=0, polled=0;
  bool pending=false, listening=false, timedOut=false;

  void tick(uint32_t now) {
    if (now-polled>=10000) listening=false;
    if (pending && now-pressed>=8000) {
      pending=false;
      timedOut=true;
    }
    if (now-pressed>=13000) last=Action::None;
  }
  bool tap(int x,int y,uint32_t now,bool demo) {
    tick(now);
    if (y<228 || y>=280 || x<12 || x>=468 || (x>=236 && x<244)) return false;
    if (!demo && (!listening || pending)) return false;
    last=x<236?Action::Come:Action::Leave;
    pressed=now;
    pending=!demo;
    timedOut=false;
    return true;
  }
  Action poll(uint32_t now) {
    tick(now);
    listening=true;
    polled=now;
    if (!pending) return Action::None;
    pending=false;
    return last;
  }
};

extern bool demo;
extern Actions actions;
extern Snapshot data;
void setMode(bool useDemo);
void draw(uint32_t now,bool entering);
}
