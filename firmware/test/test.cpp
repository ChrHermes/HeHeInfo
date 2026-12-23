#include "net/rapid.h"
#include "net/service.h"
#include "ui.h"
#include "home.h"
#include "render_clock.h"
#include "demo.h"
#include "panel.h"
#include "options.h"
#include "ota_image.h"
#include <sstream>
namespace panel { TFT_eSprite strip; }

int main() {
  VrrRetry first,second;
  assert(first.limit(true)==40 && first.limit(false)==20);
  first.update(40,true,true);
  assert(first.identity && first.reduced && first.limit(true)==20);
  assert(!second.identity && second.limit(true)==40);
  first.update(20,false,false);
  assert(!first.identity && !first.reduced && first.limit(true)==40);
  first.update(20,true,true);
  assert(first.identity && !first.reduced);
  first.update(20,true,true); // Server ignored the identity request.
  assert(!first.identity);
  first.update(40,true,false);
  assert(!first.identity && first.limit(true)==20);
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

  PollSchedule delayed;
  assert(delayed.take(base,10000)==0);
  delayed.complete(0,base+4200);
  assert(delayed.take(base+4200,10000)==1);
  delayed.complete(1,base+7800);
  assert(delayed.take(base+14199,10000)==-1);
  assert(delayed.take(base+14200,10000)==0);
  assert(delayed.take(base+17799,10000)==-1);
  assert(delayed.take(base+17800,10000)==1);
  heheinfo::RenderClock clock;
  clock.committed(42);
  assert(!clock.due(42,false) && clock.due(42,true) && clock.due(43,false));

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

  Navigation homeNav;
  homeNav.tap(320,304,base);
  assert(homeNav.page==Page::Home);
  homeNav.tap(120,100,base+59000);
  homeNav.tick(base+118999);
  assert(homeNav.page==Page::Home);
  homeNav.tick(base+119000);
  assert(homeNav.page==Page::Overview);
  homeNav.tap(12,40,0);
  homeNav.tap(270,288,10);
  homeNav.tick(10009,10);
  assert(homeNav.page==Page::Home);
  homeNav.tick(10010,10);
  assert(homeNav.page==Page::Overview);
  homeNav.tap(373,318,10011);
  homeNav.tap(412,264,10012);
  homeNav.tap(412,287,10013);
  homeNav.tap(363,304,10014);
  assert(homeNav.page==Page::Home);
  homeNav.tap(364,288,10015);
  assert(homeNav.page==Page::Overview);

  home::Actions buttons;
  using home::Action;
  assert(!buttons.tap(100,250,base,false)); // no live consumer
  assert(buttons.tap(100,250,base,true) && buttons.last==Action::Come);
  assert(buttons.tap(400,270,base,true) && buttons.last==Action::Leave);
  assert(buttons.poll(base)==Action::None); // demo never queues a command
  assert(!buttons.tap(240,250,base,false));
  assert(!buttons.tap(400,280,base,false));
  assert(!buttons.tap(100,227,base,false));
  assert(buttons.tap(12,228,base,false));
  assert(!buttons.tap(400,270,base+1,false)); // no overwrite
  assert(buttons.poll(base+3000)==Action::Come);
  assert(buttons.poll(base+3001)==Action::None);
  assert(buttons.tap(467,279,base+3100,false));
  assert(buttons.poll(base+11100)==Action::None && buttons.timedOut);
  assert(!buttons.tap(400,270,base+21100,false));
  assert(buttons.poll(base+21200)==Action::None);
  assert(buttons.tap(244,228,base+21300,false));
  assert(buttons.poll(base+21500)==Action::Leave);

  home::Snapshot snapshot;
  auto send=[&](const char *json) {return snapshot.update(json,strlen(json),base);};
  assert(send(R"([["Wohnzimmer","21 °C|47 %"],["Tor","unavailable"]])"));
  assert(snapshot.count==2 && !strcmp(snapshot.cards[1].value,"--"));
  for (auto bad:{"[]","{}","[[1,2]]","[[\"A\",\"B\"],[]]",R"([["A",""]])",
                 R"([["A","12345678901234567890123456789012"]])"})
    assert(!send(bad));
  assert(snapshot.count==2 && !strcmp(snapshot.cards[0].value,"21 °C|47 %"));
  assert(!snapshot.expire(base+119999));
  assert(snapshot.expire(base+120000) && !snapshot.count);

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
  assert(restoreOptions(migrated,&options,102) && migrated.homeSeconds==60 && migrated.interval==55);
  for (int seconds=0;seconds<=255;++seconds) {
    migrated.homeSeconds=seconds;
    assert(migrated.valid()==(seconds>=10 && seconds<=240 && seconds%10==0));
  }
  migrated.homeSeconds=60;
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
  // DIVA direction takes precedence even if the departure changes platforms.
  assert(rapid::direction(defaults[0].id,"rbg:70072: :R:j26","2")==Arrow::Left);
  assert(rapid::direction(defaults[1].id,"dvg:20079: :H:j26","1")==Arrow::Right);
  assert(rapid::direction(defaults[1].id,"","3")==Arrow::Left);
  assert(rapid::direction(defaults[1].id,"rbg:70076: :X:j26","4")==Arrow::Right);
  assert(rapid::direction(defaults[0].id,"","1")==Arrow::Left);
  assert(rapid::direction(defaults[0].id,"","2")==Arrow::Right);
  assert(rapid::direction(defaults[0].id,"bad:R:id","3")==Arrow::None);
  assert(rapid::direction(defaults[1].id,"rbg:70076: :RH:j26","")==Arrow::None);
  const char *otherStop="de:05111:99999";
  assert(rapid::direction(otherStop,"rbg:70072: :R:j26","2")==Arrow::Left);
  assert(rapid::direction(otherStop,"dvg:20079: :H:j26","")==Arrow::Right);
  assert(rapid::direction(otherStop,"","1")==Arrow::None);
  assert(rapid::direction(otherStop,"rbg:70072: :X:j26","2")==Arrow::None);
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
    {"transportation":{"id":"rbg:70072: :H:j26","product":{"class":2},"number":"U72","destination":{"name":"Mitte"}},
     "location":{"id":"de:05111:18287:1:1"},"departureTimePlanned":"2026-12-21T17:43:00Z","departureTimeEstimated":"2026-12-21T17:48:00Z"},
    {"location":{"properties":{"platformName":"1"}},"transportation":{"number":"U71"},"departureTimePlanned":"2026-12-21T17:44:00Z","realtimeStatus":["CANCELLED"]},
    {"transportation":{"number":"U71"},"departureTimePlanned":"2026-12-21T17:41:00Z"},
    {"transportation":{"number":"U72E"},"departureTimePlanned":"2026-12-21T17:45:00Z"},
    {"transportation":{"number":"U79"},"location":{"id":"de:05111:18234:2"},"departureTimePlanned":"2026-12-21T17:45:00Z"}
  ]})");
  assert(rapid::parse(input,stations[0].id,now,b));
  assert(b.count==2 && b.rows[0].cancelled && b.rows[1].minutes(now)==6);
  assert(!strcmp(b.rows[1].destination,"Mitte"));
  assert(b.rows[0].arrow==Arrow::Left && b.rows[1].arrow==Arrow::Right);
  assert(b.visible(0,now+89) && !b.visible(0,now+90));
  assert(b.visible(0,now+89)->minutes(now+89)==0);
  std::stringstream bad("{}");
  const char *reason=nullptr;
  assert(!rapid::parse(bad,stations[0].id,now,b,nullptr,nullptr,&reason) && b.count==2);
  assert(reason && !strcmp(reason,"Stations-ID"));
  std::stringstream truncated("{");
  assert(!rapid::parse(truncated,stations[0].id,now,b,nullptr,nullptr,&reason) && b.count==2);
  assert(reason && !strcmp(reason,"IncompleteInput"));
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
  assert(rapid::parse(bulk,stations[0].id,now,b,nullptr,nullptr,&reason) && b.count==12 && !reason);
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
  assert(sample.visible(0,now,&favorite)==&sample.rows[0] && !sample.visible(1,now,&favorite));
  strcpy(dep.destination,"Ratingen 39");
  dep.when=now+60;
  sample.insert(dep,&favorite);
  dep.when=now+80;
  sample.insert(dep,&favorite);
  assert(sample.visible(0,now,&favorite)->when==now+60);
  assert(sample.visible(1,now,&favorite)->when==now+20);
  assert(sample.visible(2,now,&favorite)->when==now+80);
  assert(sample.visible(0,now+61,&favorite)->when==now+60);
  assert(sample.visible(1,now+61,&favorite)->when==now+80);
  assert(!sample.visible(2,now+61,&favorite));

  // The feed can drop the imminent favorite, leaving only the next cycle.
  Board live;
  Route route{"U72","Mitte"};
  auto refresh=[&](Board &out,int seconds,const char *extra) {
    std::stringstream response;
    response<<R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[)"
            <<extra<<R"({"transportation":{"number":"U72","destination":{"name":"Mitte"}},
                        "departureTimePlanned":"2026-12-21T18:03:00Z"}]})";
    assert(rapid::parse(response,stations[0].id,now+seconds,out,&route));
  };
  refresh(live,0,R"({"transportation":{"number":"U72","destination":{"name":"Mitte"}},
                     "departureTimePlanned":"2026-12-21T17:43:00Z"},)");
  assert(live.pinned.minutes(now)==1 && live.pinned.minutes(now+1)==0);
  assert(live.rows[1].minutes(now+1)==20);
  // Service gap: other direction only, no departures at all, then service resumes.
  Board gap;
  refresh(gap,80,"");
  assert(gap.pinned.when==now+1260);
  std::stringstream opposite(R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[
    {"transportation":{"number":"U72","destination":{"name":"Benrath"}},"departureTimePlanned":"2026-12-21T17:55:00Z"},
    {"transportation":{"number":"U71","destination":{"name":"Rath"}},"departureTimePlanned":"2026-12-21T17:50:00Z"}
  ]})");
  assert(rapid::parse(opposite,stations[0].id,now+91,gap,&route));
  assert(!gap.failed && !gap.pinned.when && gap.count==2);
  assert(!strcmp(gap.visible(0,now+91,&route)->line,"U71"));
  assert(!strcmp(gap.visible(1,now+91,&route)->destination,"Benrath"));
  std::stringstream emptyFeed(R"({"locations":[{"id":"de:05111:18287"}],"stopEvents":[]})");
  assert(rapid::parse(emptyFeed,stations[0].id,now+101,gap,&route));
  assert(gap.received==now+101 && !gap.failed && !gap.visible(0,now+101,&route));
  refresh(gap,111,"");
  assert(gap.visible(0,now+111,&route)==&gap.pinned && gap.pinned.when==now+1260);

  Board repeated=live;
  refresh(repeated,75,R"({"transportation":{"number":"U72","destination":{"name":"Mitte"}},
                          "departureTimePlanned":"2026-12-21T17:43:00Z"},)");
  assert(repeated.count==2 && repeated.pinned.when==now+60);
  assert(repeated.visible(0,now+90)->when==now+60);
  assert(repeated.visible(0,now+91)->when==now+1260);
  assert(!repeated.visible(0,now+165));
  Board changed=live;
  refresh(changed,10,R"({"transportation":{"number":"U72","destination":{"name":"Mitte"}},
                         "departureTimePlanned":"2026-12-21T17:43:00Z",
                         "departureTimeEstimated":"2026-12-21T17:46:00Z"},)");
  assert(changed.count==2 && changed.pinned.when==now+240);
  changed=live;
  refresh(changed,20,R"({"transportation":{"number":"U72","destination":{"name":"Mitte"}},
                         "departureTimePlanned":"2026-12-21T17:43:00Z","isCancelled":true},)");
  assert(changed.count==2 && changed.pinned.cancelled);
  assert(changed.visible(0,now+61,&route)->when==now+1260);
  for (int seconds:{12,24,36,48,60,72,84,90}) {
    refresh(live,seconds,"");
    assert(live.count==2 && live.visible(0,now+seconds,&route)->when==now+60);
    assert(live.visible(1,now+seconds,&route)->when==now+1260);
    assert(!live.visible(2,now+seconds,&route));
  }
  assert(live.visible(0,now+91,&route)->when==now+1260);
  refresh(live,96,"");
  assert(live.count==1 && live.pinned.when==now+1260);
  Board boards[2];
  demo(boards,now);
  Navigation nav;
  auto &screen=panel::strip;
  char age[32];
  boards[0].received=now-32;
  boards[1].received=now;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"Stand 18:42"));
  nav.page=Page::Detail;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"Stand 18:41"));
  updateStatus(age,nav,boards,now,false);
  assert(!strcmp(age,"Offline 18:41"));
  boards[0].failed=true;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"VRR-Fehler 18:41"));
  demo(boards,now);
  nav.page=Page::Overview;
  updateStatus(age,nav,boards,now,true);
  assert(!strcmp(age,"Stand 18:42"));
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
  static uint16_t detail[320][480];
  memcpy(detail,screen.screen,sizeof detail);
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
  assert(screen.screen[44][67]==0xFC66 && !screen.screen[44][66]); // right arrow
  assert(screen.screen[82][66]==0xFC66 && !screen.screen[82][68]); // left arrow
  auto checkGlyph=[&](int x,int y,const uint8_t (&columns)[5],bool bold=false) {
    for (int dx=0;dx<10;++dx)
      for (int dy=0;dy<16;++dy)
        assert(bool(screen.screen[y+dy][x+dx])==
          bool((columns[dx/2] | (bold && dx ? columns[(dx-1)/2] : 0)) & (1<<(dy/2))));
  };
  checkGlyph(10+14*12,8,{0x7e,0x01,0x49,0x49,0x36},true); // ß in Benrather Straße
  checkGlyph(9,42,{0x1c,0x3e,0x7c,0x3e,0x1c});
  nav.tap(20,20,0);
  draw();
  checkGlyph(9,61,{0x1c,0x3e,0x7c,0x3e,0x1c});
  strcpy(stations[0].favorite.destination,"D-Nicht im Fahrplan");
  draw();
  assert(!memcmp(detail,screen.screen,sizeof detail));
  nav.tap(420,20,12);
  draw();
  assert(!memcmp(overview,screen.screen,sizeof overview));
  stations[0]=defaults[0];
  demo(boards,now);
  strcpy(stations[0].favorite.line,"U72");
  strcpy(stations[0].favorite.destination,"Ratingen Mitte");
  boards[0].rows[0].when=now+60;
  boards[0].received=boards[1].received=now-16;
  updateStatus(age,nav,boards,now+17,true);
  render(nav,boards,now+17,age);
  assert(!strcmp(age,"Stand 18:41"));
  int pushes=screen.pushes;
  render(nav,boards,now+18,age);
  assert(screen.pushes==pushes+1); // only the clock band changed
  checkGlyph(400,42,{0x48,0x54,0x54,0x54,0x24}); // sofort
  checkGlyph(94,297,{0x36,0x49,0x49,0x49,0x36}); // 18:42:18
  assert(screen.screen[299][132]==0x92A2); // muted Stand, bright clock
  assert(screen.screen[299][94]==0xFC66);
  assert(screen.screen[291][300]==0xFC66 && screen.screen[291][412]==0xFC66);
  screen.save(".build/age.ppm");
  puts("OK: VRR, Haltestellen, Favoriten, Zeit, Navigation, Rendering");
}
