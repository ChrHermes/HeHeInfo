#pragma once
#include <stdint.h>
#include <string.h>

struct Route {
  char line[8]{}, destination[88]{};
  bool matches(const char *number,const char *target) const {
    return !strcmp(line,number) && !strcmp(destination,target);
  }
  static bool subway(const char *s) {
    return s && s[0]=='U' && s[1] && strlen(s)<8 && strspn(s+1,"0123456789")==strlen(s+1);
  }
};

struct Station {
  char id[48], title[96];
  Route favorite;
  bool valid() const {
    return !id[47] && !title[95] && *title && !strncmp(id,"de:",3) && id[3] &&
      strspn(id+3,"0123456789:")==strlen(id+3) && !favorite.line[7] &&
      !favorite.destination[87] && (*favorite.line ?
        Route::subway(favorite.line) && *favorite.destination : !*favorite.destination);
  }
};
constexpr Station defaults[2]={
  {"de:05111:18287", "Benrather Straße U",{}},
  {"de:05111:18234", "Steinstraße / Königsallee U",{}}
};
// Only the UI task changes these. The network task receives copies via queues.
extern Station stations[2];

struct Choices {
  Route routes[40]{};
  int count=0;
  void add(const char *line,const char *dest) {
    if (!Route::subway(line) || !dest || !*dest || strlen(dest)>=88 || count>=40) return;
    int pos=0;
    for (;pos<count;++pos) {
      if (routes[pos].matches(line,dest)) return;
      int order=strcmp(line,routes[pos].line);
      if (order<0 || (!order && strcmp(dest,routes[pos].destination)<0)) break;
    }
    for (int i=count++;i>pos;--i) routes[i]=routes[i-1];
    strcpy(routes[pos].line,line);
    strcpy(routes[pos].destination,dest);
  }
};
