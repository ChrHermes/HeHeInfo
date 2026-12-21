#include "settings.h"
#if !HEHE_DEMO
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "net/trusted_roots.h"
#include "net/rapid.h"
#include "net/service.h"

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

bool fetchBoard(int station, Board &out) {
  const char *id=stations[station].id;
  String url=String("https://openservice.vrr.de/openservice/XML_DM_REQUEST?"
    "outputFormat=rapidJSON&version=11.0.6.72&type_dm=stop&name_dm=")+id+
    "&mode=direct&useRealtime=1&limit=20&includedMeans=checkbox&inclMOT_2=on";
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
    ok=rapid::parse(reader,id,time(nullptr),out);
  }
  socket.stop();
  http.end();
  Serial.printf("%s HTTP %d %s, heap %u, stack %u\n",id,code,
                ok?"OK":"Fehler",ESP.getFreeHeap(),uxTaskGetStackHighWaterMark(nullptr));
  if (ok) Serial.printf("%s: %d Abfahrten, erste Linie %s\n",id,out.count,
                        out.count ? out.rows[0].line : "-");
  return ok;
}
#endif
