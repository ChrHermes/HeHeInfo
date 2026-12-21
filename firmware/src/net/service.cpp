#include "settings.h"
#if !HEHE_DEMO
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "net/service.h"

namespace {
QueueHandle_t mailbox[2];
void worker(void *) {
  bool clockReady=false;
  bool online=false;
  uint32_t last[2]{};
  bool pending[]={true,true};
  Board boards[2];
  for (;;) {
    uint32_t ms=millis();
    if (!connected()) {
      if (online && *HEHE_OTA_PASSWORD) ArduinoOTA.end();
      online=false;
    } else {
      if (!online) {
        online=true;
        configTzTime(berlin,"pool.ntp.org","0.pool.ntp.org","1.pool.ntp.org");
        pending[0]=pending[1]=true;
        if (*HEHE_OTA_PASSWORD) {
          ArduinoOTA.setHostname("heheinfo");
          ArduinoOTA.setPassword(HEHE_OTA_PASSWORD);
          ArduinoOTA.begin();
        }
      }
      if (*HEHE_OTA_PASSWORD) ArduinoOTA.handle();
      time_t now=time(nullptr);
      if (now>=1700000000) {
        if (!clockReady) {
          tm local{};
          localtime_r(&now,&local);
          char stamp[40];
          strftime(stamp,sizeof stamp,"%F %T %Z",&local);
          Serial.printf("Ortszeit: %s\n",stamp);
          clockReady=true;
        }
        for (int i=0;i<2;++i) {
          if (!pending[i] && ms-last[i]<30000) continue;
          last[i]=ms;
          pending[i]=false;
          boards[i].failed=!fetchBoard(i,boards[i]);
          xQueueOverwrite(mailbox[i],&boards[i]);
          break; // Service OTA between TLS sessions.
        }
      }
    }
    delay(20);
  }
}
}
bool connected() { return WiFi.status()==WL_CONNECTED; }
bool startService() {
  for (auto &q:mailbox) if (!(q=xQueueCreate(1,sizeof(Board)))) return false;
  return xTaskCreatePinnedToCore(worker,"network",20480,nullptr,tskIDLE_PRIORITY,nullptr,0)==pdPASS;
}
bool receiveBoard(int station, Board &out) {
  return xQueueReceive(mailbox[station],&out,0)==pdTRUE;
}
#endif
