#include "net/rapid.h"
#include "ui.h"
#include "demo.h"
#include "panel.h"
#include "options.h"
#include <sstream>
namespace panel { TFT_eSprite strip; }

int main() {
  Options options;
  assert(options.valid());
  assert(options.level(options.start)==options.day);
  assert(options.level(options.end)==options.night);
  assert(options.wifi("Testnetz","12345678"));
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
  for (int i=0;i<20;++i) {
    if (i) bulk<<",";
    bulk<<R"({"realtimeStatus":["MONITORED"],"location":{"id":"de:05111:18287:1:1"},
      "departureTimeEstimated":"2026-12-21T17:56:00Z","departureTimePlanned":"2026-12-21T17:57:00Z",
      "transportation":{"number":"U72","disassembledName":"U72","product":{"class":2},
      "destination":{"name":"Ratingen )"<<i<<R"("},"description":")"<<std::string(4096,'x')<<R"("}})";
  }
  bulk<<"]}";
  assert(rapid::parse(bulk,stations[0].id,now,b) && b.count==12);
  Board boards[2];
  demo(boards,now);
  Navigation nav;
  auto &screen=panel::strip;
  auto draw=[&](){render(nav,boards,now,"DEMO  |  ~ Plan");};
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
  puts("OK: VRR, Zeit, Navigation, Rendering");
}
