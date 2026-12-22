#include <Arduino.h>
#include "control.h"
#include "net/service.h"
#include "panel.h"
#include "render_clock.h"
#include "ui.h"
#include "demo.h"
#include "home.h"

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
  home::setMode(true);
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
    if (nav.page!=Page::Home && control::tap(x,y)) dirty=true;
    else {
      if (nav.page==Page::Home)
        dirty |= home::actions.tap(x,y,millis(),home::demo);
      nav.tap(x,y,millis());
    }
  }
  uint32_t ms=millis();
#if !HEHE_DEMO
  home::actions.tick(ms);
  if (!home::demo) dirty |= home::data.expire(ms);
#endif
  nav.tick(ms,control::current.homeSeconds);
  if (old==Page::Home && nav.page!=old) invalidateDisplay();
  dirty |= nav.page!=old;
#if !HEHE_DEMO
  if (running) for (int i=0;i<2;++i) dirty |= receiveBoard(i,boards[i]);
#endif
  time_t now=HEHE_DEMO ? 1797874920+ms/1000 : time(nullptr);
  if (refresh.due(now,dirty)) {
#if HEHE_DEMO
    demo(boards,now);
    const char *status="DEMO";
#else
    char age[32];
    updateStatus(age,nav,boards,now,connected());
    const char *status=!running?"Startfehler":!*control::current.ssid?"WLAN-Setup":
      connected() && now<1700000000?"WLAN | NTP ...":age;
#endif
    tm local{};
    if (now>=1700000000 && localtime_r(&now,&local)) panel::brightness(local.tm_hour);
    else panel::brightness(12);
    if (control::menu()) control::draw();
    else if (nav.page==Page::Home) home::draw(ms,old!=Page::Home);
    else render(nav,boards,now,status);
    static bool firstFrame=true;
    if (firstFrame) {
      Serial.println(HEHE_DEMO ? "HeHeInfo DEMO ready" : "HeHeInfo LIVE ready");
      firstFrame=false;
    }
    dirty=false;
    refresh.committed(now);
  }
  delay(10);
}
