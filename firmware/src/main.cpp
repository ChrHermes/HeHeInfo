#include <Arduino.h>
#include "control.h"
#include "net/service.h"
#include "panel.h"
#include "render_clock.h"
#include "ui.h"
#include "demo.h"

namespace {
Board boards[2];
Navigation nav;
heheinfo::RenderClock refresh;
bool running=false,dirty=true;
}
void setup() {
  Serial.begin(115200);
  setenv("TZ",berlin,1);
  tzset();
  panel::begin();
  control::begin();
#if !HEHE_DEMO
  running=startService();
#endif
}

void loop() {
  uint16_t x,y;
  Page old=nav.page;
  dirty |= control::tick();
  if (panel::tap(x,y)) {
    if (control::tap(x,y)) dirty=true;
    else nav.tap(x,y,millis());
  }
  uint32_t ms=millis();
  nav.tick(ms);
  dirty |= nav.page!=old;
#if !HEHE_DEMO
  if (running) for (int i=0;i<2;++i) dirty |= receiveBoard(i,boards[i]);
#endif
  if (refresh.due(ms,dirty,true)) {
#if HEHE_DEMO
    time_t now=1797874920+ms/1000;
    demo(boards,now);
    const char *status="DEMO  |  ~ Plan";
#else
    time_t now=time(nullptr);
    const char *status=!running?"Startfehler":!*control::current.ssid?"WLAN konfigurieren":
      !connected()?"WLAN offline":now<1700000000?"WLAN | NTP ...":
      boards[0].stale(now)||boards[1].stale(now)?"WLAN | Daten alt":
      boards[0].failed||boards[1].failed?"WLAN | VRR-Fehler":
      !boards[0].received||!boards[1].received?"WLAN | VRR ...":"WLAN OK | ~ Plan";
#endif
    tm local{};
    if (now>=1700000000 && localtime_r(&now,&local)) panel::brightness(local.tm_hour);
    else panel::brightness(12);
    if (control::menu()) control::draw();
    else render(nav,boards,now,status);
    static bool firstFrame=true;
    if (firstFrame) {
      Serial.println(HEHE_DEMO ? "HeHeInfo DEMO ready" : "HeHeInfo LIVE ready");
      firstFrame=false;
    }
    dirty=false;
    refresh.committed(ms);
  }
  delay(10);
}
