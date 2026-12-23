#include "settings.h"
#if !HEHE_DEMO
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "net/service.h"
#include "control.h"
#include "net/web_ota.h"
#include "net/lookup.h"

namespace {
struct Config { Station station; uint32_t revision; };
QueueHandle_t mailbox[2], updates[2];
uint32_t revision[2]{};
bool resetBoard[2]{};
void worker(void *) {
  bool clockReady=false;
  bool online=false;
  PollSchedule schedule;
  VrrRetry retry[2]{};
  static Board boards[2];
  Config active[2]{};
  for (;;) {
    if (!connected()) {
      if (lookup.state.load()==Lookup::Requested) lookup.state.store(Lookup::Error);
      if (online && *HEHE_OTA_PASSWORD) ArduinoOTA.end();
      online=false;
    } else {
      if (!online) {
        online=true;
        configTzTime(berlin,"pool.ntp.org","0.pool.ntp.org","1.pool.ntp.org");
        if (*HEHE_OTA_PASSWORD) {
          ArduinoOTA.setHostname("heheinfo");
          ArduinoOTA.setPassword(HEHE_OTA_PASSWORD);
          ArduinoOTA.begin();
        }
      }
      if (*HEHE_OTA_PASSWORD && webOta::tryLock()) {
        ArduinoOTA.handle();
        webOta::unlock();
      }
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
        processLookup();
        for (int j=0;j<2;++j) {
          if (xQueueReceive(updates[j],&active[j],0)==pdTRUE) {
            boards[j]=Board{};
            retry[j]={};
          }
        }
        int i=schedule.take(millis(),control::intervalMs());
        if (i>=0) {
          bool ok=fetchBoard(active[i].station,boards[i],retry[i]);
          schedule.complete(i,millis());
          // While a smaller retry is pending, keep the previous state and
          // timestamp. Stale data still expires even during a retry.
          if (ok || !retry[i].reduced || !boards[i].received) boards[i].failed=!ok;
          Serial.printf("VRR %d abgeschlossen bei %lu ms\n",i+1,(unsigned long)millis());
          boards[i].revision=active[i].revision;
          xQueueOverwrite(mailbox[i],&boards[i]);
        }
      }
    }
    delay(20);
  }
}
}
bool connected() { return WiFi.status()==WL_CONNECTED; }
bool startService() {
  for (int i=0;i<2;++i) {
    mailbox[i]=xQueueCreate(1,sizeof(Board));
    updates[i]=xQueueCreate(1,sizeof(Config));
    if (!mailbox[i] || !updates[i]) return false;
    changeStation(i,stations[i]);
  }
  return xTaskCreatePinnedToCore(worker,"network",20480,nullptr,tskIDLE_PRIORITY,nullptr,0)==pdPASS;
}
bool receiveBoard(int station, Board &out) {
  bool clear=resetBoard[station];
  resetBoard[station]=false;
  bool received=xQueueReceive(mailbox[station],&out,0)==pdTRUE;
  if (out.revision!=revision[station]) {
    out=Board{};
    out.revision=revision[station];
  }
  return received || clear;
}
void changeStation(int index,const Station &station) {
  if (!updates[index]) return;
  Config update{station,++revision[index]};
  resetBoard[index]=true;
  xQueueOverwrite(updates[index],&update);
}
#endif
