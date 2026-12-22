#include "net/rapid.h"
#include "ui.h"
#include "demo.h"
#include "panel.h"
#include "options.h"
#include "ota_image.h"
#include <sstream>
namespace panel { TFT_eSprite strip; }

int main() {
  PollSchedule schedule;
  uint32_t base=0xfffffff0;
  assert(schedule.take(base,10000)==0);
  assert(schedule.take(base+2500,10000)==1);
  assert(schedule.take(base+9999,10000)==-1);
  assert(schedule.take(base+10000,10000)==0);
  assert(schedule.take(base+12500,30000)==-1);
  assert(schedule.take(base+12500,10000)==1);
  assert(schedule.take(base+30000,10000)==0);
  assert(schedule.take(base+45000,10000)==1); // long fetch cannot starve the other stop

  ImageCheck image;
  uint8_t header[36]={0xe9};
  assert(!ImageCheck::header(header,sizeof header));
  memcpy(header+32,"\x32\x54\xcd\xab",4);
  assert(ImageCheck::header(header,sizeof header));
  assert(!ImageCheck::header(header,35));
  header[12]=1;
  assert(!ImageCheck::header(header,sizeof header));
  auto marker=reinterpret_cast<const uint8_t *>(otaTarget);
  image.scan(marker,3);
  assert(!image.found);
  image.scan(marker+3,sizeof otaTarget-4);
  assert(image.found);

  WifiRetry retry;
  assert(!retry.due(14999,false,true,true));
  assert(retry.due(15000,false,true,true) && retry.secondary);
  assert(!retry.due(30000,true,true,true) && retry.secondary);
  assert(retry.due(31000,false,true,true) && !retry.secondary);
  assert(retry.due(46000,false,true,false) && !retry.secondary);
  assert(!retry.due(61000,false,false,false));
  assert(retry.due(61000,false,false,true) && retry.secondary);
  retry.started=UINT32_MAX-999;
  assert(!retry.due(13999,false,true,true));
  assert(retry.due(14000,false,true,true) && !retry.secondary);

  Options options;
  assert(options.valid());
  assert(options.level(options.start)==options.day);
  assert(options.level(options.end)==options.night);
  assert(options.wifi("Testnetz","12345678"));
  Options migrated;
  options.day=170;
  options.interval=55;
  assert(restoreOptions(migrated,&options,legacySize));
  assert(migrated.interval==10 && migrated.day==170 && !strcmp(migrated.ssid,"Testnetz"));
  assert(!strcmp(migrated.password,"12345678"));
  assert(restoreOptions(migrated,&options,sizeof options) && migrated.interval==55);
  assert(!restoreOptions(migrated,&options,legacySize-1));
  for (int seconds=0;seconds<=65;++seconds) {
    migrated.interval=seconds;
    assert(migrated.valid()==(seconds>=10 && seconds<=60 && seconds%5==0));
  }
  assert(!options.wifi("Testnetz","kurz"));
  assert(!options.wifi("","12345678"));
  assert(!options.wifi("123456789012345678901234567890123",""));
  assert(!strcmp(options.password,"12345678"));
  assert(options.wifi("offen","") && !options.password[1]);
  Options restored;
  memcpy(&restored,&options,sizeof options);
  assert(restored.valid() && !strcmp(restored.ssid,"offen"));
  restored.end=restored.start;
  assert(!restored.valid());
  restored=options;
  restored.day=0;
  assert(!restored.valid());
  setenv("TZ",berlin,1);
  tzset();
  time_t now=1797874920;
  assert(rapid::utc("2026-12-21T17:42Z")==now);
  assert(!rapid::utc("2026-02-29T17:42:00Z"));
  assert(rapid::utc("2028-03-01T00:00:00Z")-rapid::utc("2028-02-29T23:59:00Z")==60);
  Board b;
  std::ifstream file("firmware/test/demo.json");
  std::stringstream ref;
  ref<<"{\"locations\":[{\"id\":\"de:05111:18287\"}]," ;
  assert(file.get()=='{');
  ref<<file.rdbuf();
  assert(rapid::parse(ref,stations[0].id,now,b));
  assert(b.count==4 && b.rows[0].predicted && b.rows[0].minutes(now)==2);
  assert(b.rows[1].minutes(now)==5 && !b.rows[1].predicted);
  std::stringstream input(R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[
    {"transportation":{"product":{"class":2},"number":"U72","destination":{"name":"Mitte"}},
     "location":{"id":"de:05111:18287:1:1"},"departureTimePlanned":"2026-12-21T17:43:00Z","departureTimeEstimated":"2026-12-21T17:48:00Z"},
    {"transportation":{"number":"U71"},"departureTimePlanned":"2026-12-21T17:44:00Z","realtimeStatus":["CANCELLED"]},
    {"transportation":{"number":"U71"},"departureTimePlanned":"2026-12-21T17:41:00Z"},
    {"transportation":{"number":"U72E"},"departureTimePlanned":"2026-12-21T17:45:00Z"},
    {"transportation":{"number":"U79"},"location":{"id":"de:05111:18234:2"},"departureTimePlanned":"2026-12-21T17:45:00Z"}
  ]})");
  assert(rapid::parse(input,stations[0].id,now,b));
  assert(b.count==2 && b.rows[0].cancelled && b.rows[1].minutes(now)==6);
  assert(!strcmp(b.rows[1].destination,"Mitte"));
  assert(b.visible(0,now+89) && !b.visible(0,now+90));
  assert(b.visible(0,now+89)->minutes(now+89)==1);
  std::stringstream bad("{}");
  assert(!rapid::parse(bad,stations[0].id,now,b) && b.count==2);
  std::stringstream bulk;
  bulk<<R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[)";
  for (int i=0;i<40;++i) {
    if (i) bulk<<",";
    bulk<<R"({"realtimeStatus":["MONITORED"],"location":{"id":"de:05111:18287:1:1"},
      "departureTimeEstimated":"2026-12-21T17:56:00Z","departureTimePlanned":"2026-12-21T17:57:00Z",
      "transportation":{"number":"U72","disassembledName":"U72","product":{"class":2},
      "destination":{"name":"Ratingen )"<<i<<R"("},"description":")"<<std::string(4096,'x')<<R"("}})";
  }
  bulk<<R"(,{"transportation":{"number":"U73"}}]})";
  std::stringstream noTime(R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[{"transportation":{"number":"U73"}}]})");
  assert(!rapid::parse(noTime,stations[0].id,now,b) && b.count==2);
  assert(rapid::parse(bulk,stations[0].id,now,b) && b.count==12);
  Station hits[12]{};
  int hitCount=0;
  std::stringstream stops(R"({"locations":[
    {"id":"de:05111:18036","type":"stop","name":"Heinrich-Heine-Allee","productClasses":[2,5]},
    {"id":"de:05111:18036","type":"stop","name":"Duplicate","productClasses":[2]},
    {"id":"de:05111:18287","type":"stop","name":"Benrather Straße","assignedStops":[{"productClasses":[2]}]},
    {"id":"de:05111:18001","type":"stop","name":"Bus","productClasses":[5]},
    {"id":"de:05111:18002&limit=1","type":"stop","name":"Invalid","productClasses":[2]}
  ]})");
  assert(rapid::search(stops,hits,hitCount) && hitCount==2);
  assert(!strcmp(hits[0].id,"de:05111:18036") && !strcmp(hits[1].title,"Benrather Straße"));
  Choices choices;
  choices.add("U72","Ratingen 39");
  choices.add("U72","Ratingen 39");
  choices.add("U72","Gegenrichtung");
  choices.add("701","Tram");
  assert(choices.count==2);
  auto &favorite=choices.routes[1];
  assert(favorite.matches("U72","Ratingen 39"));
  std::stringstream later(bulk.str());
  Choices offered;
  assert(rapid::parse(later,stations[0].id,now,b,&favorite,&offered));
  assert(offered.count==40 && b.count==12 && b.visible(0,now,&favorite)==&b.pinned);
  assert(!strcmp(b.pinned.destination,"Ratingen 39") && b.visible(1,now,&favorite)==&b.rows[0]);
  assert(!b.visible(0,now+90,&favorite));
  Board sample;
  sample.received=now;
  Departure dep{};
  strcpy(dep.line,"U72");
  strcpy(dep.destination,"Gegenrichtung");
  dep.when=now+20;
  sample.insert(dep,&favorite);
  assert(!sample.visible(0,now,&favorite) && sample.visible(1,now,&favorite)==&sample.rows[0]);
  strcpy(dep.destination,"Ratingen 39");
  dep.when=now+60;
  sample.insert(dep,&favorite);
  dep.when=now+80;
  sample.insert(dep,&favorite);
  assert(sample.visible(0,now,&favorite)->when==now+60);
  assert(sample.visible(1,now,&favorite)->when==now+20);
  assert(sample.visible(2,now,&favorite)->when==now+80);
  assert(sample.visible(0,now+61,&favorite)->when==now+80);
  assert(!sample.visible(1,now+61,&favorite));
  Board boards[2];
  demo(boards,now);
  Navigation nav;
  auto &screen=panel::strip;
  char age[32];
  boards[0].received=now-32;
  boards[1].received=now-7;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"vor 7 s aktualisiert"));
  nav.page=Page::Detail;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"vor 32 s aktualisiert"));
  updateStatus(age,nav,boards,now,false);
  assert(!strcmp(age,"Offline | vor 32 s"));
  boards[0].failed=true;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"VRR-Fehler | vor 32 s"));
  demo(boards,now);
  nav.page=Page::Overview;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"gerade aktualisiert"));
  auto draw=[&](){render(nav,boards,now,"DEMO");};
  draw();draw();
  assert(screen.pushes==9);
  screen.save(".build/overview.ppm");
  static uint16_t overview[320][480];
  memcpy(overview,screen.screen,sizeof overview);
  memset(screen.screen,0,sizeof screen.screen);
  invalidateDisplay();
  draw();
  assert(!memcmp(overview,screen.screen,sizeof overview));
  nav.tap(1,289,0);
  assert(nav.page==Page::Overview);
  nav.tap(200,20,0);
  assert(nav.page==Page::Detail && nav.station==0);
  draw();
  screen.save(".build/detail.ppm");
  nav.tap(420,20,12);
  assert(nav.page==Page::Overview);
  draw();
  assert(!memcmp(overview,screen.screen,sizeof overview));
  uint32_t start=0xfffffff0;
  nav.tap(20,144,start);
  assert(nav.station==1);
  draw();
  screen.save(".build/stein.ppm");
  nav.tick(start+29999);
  assert(nav.page==Page::Detail);
  nav.tick(start+30000);
  assert(nav.page==Page::Overview);
  draw();
  assert(!memcmp(overview,screen.screen,sizeof overview));
  strcpy(stations[0].favorite.line,"U72");
  strcpy(stations[0].favorite.destination,"D-Benrath Btf");
  draw();
  assert(memcmp(overview,screen.screen,144*sizeof overview[0]));
  assert(!memcmp(overview[144],screen.screen[144],144*sizeof overview[0]));
  screen.save(".build/favorite.ppm");
  auto checkGlyph=[&](int x,int y,const uint8_t (&columns)[5]) {
    for (int dx=0;dx<10;++dx)
      for (int dy=0;dy<16;++dy)
        assert(bool(screen.screen[y+dy][x+dx])==bool(columns[dx/2] & (1<<(dy/2))));
  };
  checkGlyph(10+14*12,8,{0x7e,0x01,0x49,0x49,0x36}); // ß in Benrather Straße
  checkGlyph(9,42,{0x1c,0x3e,0x7c,0x3e,0x1c});
  nav.tap(20,20,0);
  draw();
  checkGlyph(9,61,{0x1c,0x3e,0x7c,0x3e,0x1c});
  strcpy(stations[0].favorite.destination,"D-Nicht im Fahrplan");
  draw();
  checkGlyph(9,61,{0x1c,0x3e,0x7c,0x3e,0x1c});
  nav.tap(420,20,12);
  stations[0]=defaults[0];
  draw();
  assert(!memcmp(overview,screen.screen,sizeof overview));
  render(nav,boards,now,"vor 32 s aktualisiert");
  screen.save(".build/age.ppm");
  puts("OK: VRR, Haltestellen, Favoriten, Zeit, Navigation, Rendering");
}
