#include "settings.h"
#if !HEHE_DEMO
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "net/trusted_roots.h"
#include "net/rapid.h"
#include "net/service.h"
#include "net/lookup.h"

namespace {
// Read a TLS record in chunks instead of polling the socket for each JSON byte.
class ResponseReader {
  WiFiClient &stream;
  uint8_t bytes[1024];
  int offset=0, used=0;
public:
  explicit ResponseReader(WiFiClient &input):stream(input) {}
  int read() {
    if (offset>=used) {
      offset=0;
      uint32_t start=millis();
      while ((used=stream.read(bytes,sizeof bytes))<=0) {
        if (!stream.connected() || millis()-start>=6000) return -1;
        delay(1);
      }
    }
    return bytes[offset++];
  }
  size_t readBytes(char *dst,size_t length) {
    size_t i=0;
    while (i<length) {
      int c=read();
      if (c<0) break;
      dst[i++]=char(c);
    }
    return i;
  }
};
}

Lookup lookup;

static String encode(const char *text) {
  String result;
  char encoded[4];
  while (*text) {
    snprintf(encoded,sizeof encoded,"%%%02X",uint8_t(*text++));
    result+=encoded;
  }
  return result;
}

static bool request(const Station *stop,Board &out,Choices *choices=nullptr,int limit=40,bool *retry=nullptr) {
  const char *id=stop?stop->id:"Suche";
  String url="https://openservice.vrr.de/openservice/";
  if (stop) {
    url+="XML_DM_REQUEST?outputFormat=rapidJSON&version=11.0.6.72&type_dm=stop&name_dm=";
    url+=id;
    url+="&mode=direct&useRealtime=1&includedMeans=checkbox&inclMOT_2=on&limit=";
    url+=String(limit);
  } else {
    url+="XML_STOPFINDER_REQUEST?outputFormat=rapidJSON&locationServerActive=1&anyObjFilter_sf=2&anyMaxSizeHitList=12&type_sf=any&name_sf=";
    url+=encode(lookup.query);
  }
  WiFiClientSecure socket;
  socket.setCACertBundle(DJ_TRUSTED_ROOTS);
  socket.setHandshakeTimeout(8);
  HTTPClient http;
  http.useHTTP10(true); // No chunk framing in the stream passed to ArduinoJson.
  http.setConnectTimeout(5000);
  http.setTimeout(6000);
  if (!http.begin(socket,url)) return false;
  int code=http.GET();
  bool ok=false;
  if (code==200) {
    ResponseReader reader(http.getStream());
    ok=stop ? rapid::parse(reader,id,time(nullptr),out,&stop->favorite,choices)
            : rapid::search(reader,lookup.stops,lookup.count);
  }
  // Only retry transport failures, timeouts, server errors and invalid payloads.
  if (retry) *retry=code<0 || code==408 || code>=500 || (code==200 && !ok);
  socket.stop();
  http.end();
  Serial.printf("%s HTTP %d %s, limit %d, heap %u, stack %u\n",id,code,
                ok?"OK":"Fehler",stop?limit:12,ESP.getFreeHeap(),uxTaskGetStackHighWaterMark(nullptr));
  if (ok && stop) Serial.printf("%s: %d Abfahrten, erste Linie %s\n",id,out.count,
                        out.count ? out.rows[0].line : "-");
  return ok;
}
bool fetchBoard(const Station &stop,Board &out) {
  bool retry=false;
  bool favorite=*stop.favorite.line;
  if (!request(&stop,out,nullptr,favorite?40:20,&retry)) {
    if (!favorite || !retry || WiFi.status()!=WL_CONNECTED) return false;
    Serial.printf("%s: erneuter Abruf mit 20 Ereignissen\n",stop.id);
    delay(250);
    if (!request(&stop,out,nullptr,20)) return false;
  }
  out.received=time(nullptr); // Timestamp the completed, validated response.
  return true;
}
void processLookup() {
  if (lookup.state.load()!=Lookup::Requested) return;
  Board scratch;
  lookup.count=0;
  lookup.choices.count=0;
  bool ok=lookup.routes ? request(&lookup.selected,scratch,&lookup.choices)
                        : request(nullptr,scratch);
  lookup.state.store(ok?Lookup::Ready:Lookup::Error);
}
#endif
