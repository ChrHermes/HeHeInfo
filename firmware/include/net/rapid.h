#pragma once
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include "model.h"

namespace rapid {
// VRR rapidJSON reports UTC, even on the night the clocks change.
inline time_t utc(const char *s) {
  if (s && strlen(s)==17 && s[16]=='Z') {
    char full[21];
    snprintf(full,sizeof full,"%.16s:00Z",s);
    return utc(full);
  }
  int y,m,d,h,min,sec;
  if (!s || strlen(s)!=20 || s[19]!='Z' ||
      sscanf(s,"%4d-%2d-%2dT%2d:%2d:%2d",&y,&m,&d,&h,&min,&sec)!=6 ||
      y<2020 || y>2037 || m<1 || m>12 || d<1 || d>31 ||
      h<0 || h>23 || min<0 || min>59 || sec<0 || sec>59) return 0;
  const int offsets[]={0,31,59,90,120,151,181,212,243,273,304,334};
  int days=(y-1970)*365+(y-1969)/4+offsets[m-1]+d-1+(m>2 && y%4==0);
  time_t result=days*86400+h*3600+min*60+sec;
  tm check{};
  return gmtime_r(&result,&check) && check.tm_mday==d ? result : 0;
}

inline bool cancelled(JsonObjectConst event) {
  if (event["isCancelled"] == true || event["properties"]["isCancelled"] == true)
    return true;
  for (JsonVariantConst status : event["realtimeStatus"].as<JsonArrayConst>())
    if (status=="CANCELLED" || status=="CANCELED" || status=="NO_STOP" ||
        status=="STOP_CANCELLED" || status=="TRIP_CANCELLED") return true;
  return false;
}

// The fourth DIVA field is motDivaParams.direction in the VRR XML response.
inline Arrow direction(const char *stop,const char *lineId,const char *platform) {
  const char *field=lineId;
  for (int i=0;i<3 && field;++i) {
    field=strchr(field,':');
    if (field) ++field;
  }
  if (field && *field && (!field[1] || field[1]==':')) {
    if (*field=='R') return Arrow::Left;
    if (*field=='H') return Arrow::Right;
  }
  // Platform numbering is local to these two stations.
  bool stein=!strcmp(stop,"de:05111:18234");
  if (!stein && strcmp(stop,"de:05111:18287")) return Arrow::None;
  if (!strcmp(platform,"1") || (stein && !strcmp(platform,"3"))) return Arrow::Left;
  if (!strcmp(platform,"2") || (stein && !strcmp(platform,"4"))) return Arrow::Right;
  return Arrow::None;
}

// Bound retained JSON even if a server ignores the requested limit.
struct Budget : ArduinoJson::Allocator {
  struct alignas(max_align_t) Block { size_t size; };
  size_t remaining = 32768;
  void *allocate(size_t n) override { return reallocate(nullptr,n); }
  void deallocate(void *p) override {
    if (!p) return;
    auto block=static_cast<Block *>(p)-1;
    remaining+=block->size;
    free(block);
  }
  void *reallocate(void *p,size_t n) override {
    auto old=p ? static_cast<Block *>(p)-1 : nullptr;
    size_t available=remaining+(old ? old->size : 0);
    if (n>available || n+sizeof(Block)>available) return nullptr;
    auto block=static_cast<Block *>(realloc(old,n+sizeof(Block)));
    if (!block) return nullptr;
    block->size=n+sizeof(Block);
    remaining=available-block->size;
    return block+1;
  }
};

template<class Input>
bool parse(Input &input, const char *id, time_t now, Board &out,const Route *favorite=nullptr,
           Choices *choices=nullptr,const char **error=nullptr) {
  auto fail=[error](const char *why) {
    if (error) *error=why;
    return false;
  };
  if (error) *error=nullptr;
  JsonDocument filter;
  filter["locations"][0]["id"]=true;
  auto event=filter["stopEvents"][0].to<JsonObject>();
  event["location"]["id"]=true;
  event["location"]["properties"]["platformName"]=true;
  event["departureTimePlanned"]=true;
  event["departureTimeEstimated"]=true;
  event["realtimeStatus"]=true;
  event["isCancelled"]=true;
  event["properties"]["isCancelled"]=true;
  auto t=event["transportation"].to<JsonObject>();
  t["id"]=true;
  t["number"]=true;
  t["disassembledName"]=true;
  t["product"]["class"]=true;
  t["destination"]["name"]=true;
  Budget budget;
  JsonDocument doc(&budget);
  if (filter.overflowed()) return fail("Filter-Speicher");
  auto result=deserializeJson(doc,input,DeserializationOption::Filter(filter),
                              DeserializationOption::NestingLimit(24));
  if (result) return fail(result.c_str());
  if (doc.overflowed()) return fail("JSON-Speicher");
  if (doc["locations"][0]["id"]!=id) return fail("Stations-ID");
  if (!doc["stopEvents"].is<JsonArray>()) return fail("stopEvents");
  Board next;
  // A trip may disappear from the feed shortly before its departure minute.
  // Keep the original deadline, never extend it on subsequent refreshes.
  bool keep[Board::capacity]{};
  if (!choices && out.received && !out.stale(now)) {
    for (int i=0;i<out.count;++i) {
      const auto &old=out.rows[i];
      keep[i]=!old.cancelled && old.visible(now) && old.minutes(now)==0;
    }
  }
  bool missingTime=false, validTime=false;
  for (JsonObjectConst e : doc["stopEvents"].as<JsonArrayConst>()) {
    const char *location=e["location"]["id"] | "";
    size_t n=strlen(id);
    if (*location && (strncmp(location,id,n) || (location[n] && location[n]!=':'))) continue;
    auto tr=e["transportation"];
    if (!tr["product"]["class"].isNull() && tr["product"]["class"]!=2) continue;
    const char *line=tr["disassembledName"] | (tr["number"] | "");
    if (!Route::subway(line)) continue;
    Departure d{};
    d.arrow=direction(id,tr["id"] | "",e["location"]["properties"]["platformName"] | "");
    d.cancelled=cancelled(e);
    time_t estimate=utc(e["departureTimeEstimated"]);
    time_t plan=utc(e["departureTimePlanned"]);
    d.planned=plan;
    d.predicted=estimate && !d.cancelled;
    d.when=d.predicted ? estimate : (plan ? plan : estimate);
    if (!d.when) {
      missingTime=true;
      continue;
    }
    validTime=true;
    if (choices) choices->add(line,tr["destination"]["name"] | "");
    strcpy(d.line,line);
    snprintf(d.destination,sizeof d.destination,"%s",tr["destination"]["name"] | "?");
    for (int i=0;i<out.count;++i)
      if (keep[i] && out.rows[i].sameTrip(d)) keep[i]=false;
    if (d.visible(now)) next.insert(d,favorite);
  }
  if (missingTime && !validTime) return fail("Abfahrtszeit");
  for (int i=0;i<out.count;++i)
    if (keep[i]) next.insert(out.rows[i],favorite);
  next.received=now;
  out=next;
  return true;
}

template<class Input>
bool search(Input &input,Station *results,int &count) {
  JsonDocument filter;
  auto loc=filter["locations"][0].to<JsonObject>();
  for (auto key:{"id","name","type","productClasses"}) loc[key]=true;
  loc["assignedStops"][0]["productClasses"]=true;
  Budget budget;
  JsonDocument doc(&budget);
  if (filter.overflowed() || deserializeJson(doc,input,DeserializationOption::Filter(filter)) ||
      !doc["locations"].is<JsonArray>()) return false;
  count=0;
  for (JsonObjectConst item : doc["locations"].as<JsonArrayConst>()) {
    if (item["type"]!="stop") continue;
    bool subway=false;
    for (int mode:item["productClasses"].as<JsonArrayConst>()) subway|=mode==2;
    if (!subway && !item["productClasses"].is<JsonArray>())
      for (int mode:item["assignedStops"][0]["productClasses"].as<JsonArrayConst>()) subway|=mode==2;
    const char *id=item["id"] | "", *title=item["name"] | "";
    Station candidate{};
    if (!subway || strlen(id)>=sizeof candidate.id || strlen(title)>=sizeof candidate.title) continue;
    strcpy(candidate.id,id);
    strcpy(candidate.title,title);
    if (!candidate.valid()) continue;
    bool duplicate=false;
    for (int i=0;i<count;++i) duplicate|=!strcmp(results[i].id,id);
    if (!duplicate) results[count++]=candidate;
    if (count==12) break;
  }
  return true;
}
}
