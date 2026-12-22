#pragma once
#include "model.h"
#include <stdio.h>
inline void demo(Board *boards,time_t now) {
  struct Sample { const char *line,*dest; int minutes; Arrow arrow; };
  static const Sample rows[2][6]={
    {{"U72","Ratingen Mitte",2,Arrow::Left},{"U73","D-Gerresheim S",5,Arrow::Left},{"U71","D-Rath S",8,Arrow::Left},
     {"U83","Gerresh. Krhs.",14,Arrow::Left},{"U72","D-Benrath Btf",16,Arrow::Right},{"U73","D-Uni Ost/Botanischer Garten",18,Arrow::Right}},
    {{"U75","Neuss Hauptbahnhof",1,Arrow::Left},{"U79","Duisburg Duissern U-Bf",3,Arrow::Left},{"U78","Düsseldorf Hbf",6,Arrow::Right},
     {"U75","D-Vennhauser Allee",9,Arrow::Right},{"U76","Krefeld Rheinstraße",12,Arrow::Left},{"U78","D-MERKUR SPIEL-ARENA/Messe Nord",15,Arrow::Left}}
  };
  for(int s=0;s<2;++s) {
    boards[s]=Board{};
    boards[s].received=now;
    for(auto &r:rows[s]) {
      Departure d{};
      snprintf(d.line,sizeof d.line,"%s",r.line);
      snprintf(d.destination,sizeof d.destination,"%s",r.dest);
      d.arrow=r.arrow;
      d.when=now+60*r.minutes;
      d.cancelled=r.minutes==12;
      d.predicted=r.minutes!=5;
      boards[s].insert(d);
    }
  }
}
