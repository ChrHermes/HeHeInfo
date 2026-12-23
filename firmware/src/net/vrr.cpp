#include "settings.h"
#if !HEHE_DEMO
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include "net/gzip_reader.h"
#include "net/trusted_roots.h"
#include "net/rapid.h"
#include "net/service.h"
#include "net/lookup.h"

namespace {
// Read a TLS record in chunks instead of polling the socket for each JSON byte.
class ResponseReader {
  esp_http_client_handle_t stream;
  uint8_t bytes[1024];
  int offset=0, used=0;
public:
  explicit ResponseReader(esp_http_client_handle_t input):stream(input) {}
  int read() {
    if (offset>=used) {
      offset=0;
      used=esp_http_client_read(stream,reinterpret_cast<char *>(bytes),sizeof bytes);
      if (used<=0) return -1;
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

static bool request(const Station *stop,Board &out,Choices *choices=nullptr,int limit=40,VrrRetry *retry=nullptr) {
  // All requests run sequentially on the network worker. Reserve the largest
  // block before TLS and reuse it across both stations and station searches.
  static std::unique_ptr<uint8_t[]> window;
  if (!window) window.reset(new(std::nothrow) uint8_t[TINFL_LZ_DICT_SIZE]);
  bool compress=window && !(retry && retry->identity);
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
  bool gzip=false;
  arduino_esp_crt_bundle_set(DJ_TRUSTED_ROOTS);
  esp_http_client_config_t config{};
  config.url=url.c_str();
  config.timeout_ms=6000;
  config.crt_bundle_attach=arduino_esp_crt_bundle_attach;
  config.disable_auto_redirect=true;
  config.user_data=&gzip;
  config.event_handler=[](esp_http_client_event_t *event) -> esp_err_t {
    if (event->event_id==HTTP_EVENT_ON_HEADER && !strcasecmp(event->header_key,"Content-Encoding"))
      *static_cast<bool *>(event->user_data)=!strcasecmp(event->header_value,"gzip");
    return ESP_OK;
  };
  auto http=esp_http_client_init(&config);
  if (!http) {
    if (retry) retry->update(limit,true,false);
    Serial.println("VRR HTTP init fehlgeschlagen");
    return false;
  }
  // VRR can still send gzip for "identity". Omit the header on fallback
  // and always decode according to the response's Content-Encoding.
  if (compress) esp_http_client_set_header(http,"Accept-Encoding","gzip");
  int code=-1;
  if (esp_http_client_open(http,0)==ESP_OK && esp_http_client_fetch_headers(http)>=0)
    code=esp_http_client_get_status_code(http);
  bool ok=false;
  const char *parseError=nullptr;
  if (code==200 && gzip) {
    constexpr int capacity=20480;
    // Borrow the unused DEFLATE window for reception. Only after freeing
    // TLS buffers do we need a separate copy of the actual compressed bytes.
    static_assert(capacity<=TINFL_LZ_DICT_SIZE,"gzip input exceeds window");
    int size=window ? esp_http_client_read_response(http,reinterpret_cast<char *>(window.get()),capacity) : 0;
    bool complete=size>0 && esp_http_client_is_complete_data_received(http);
    esp_http_client_cleanup(http);
    http=nullptr;
    std::unique_ptr<uint8_t[]> body(complete ? new(std::nothrow) uint8_t[size] : nullptr);
    if (body) {
      memcpy(body.get(),window.get(),size);
      GzipReader reader(body.get(),size,window.get());
      Board candidate=out;
      ok=stop ? rapid::parse(reader,id,time(nullptr),candidate,&stop->favorite,choices,&parseError)
              : rapid::search(reader,lookup.stops,lookup.count);
      bool valid=reader.complete();
      if (!valid) Serial.printf("VRR gzip Fehler: %s\n",reader.error());
      ok=ok && valid;
      if (ok && stop) out=candidate;
    }
    Serial.printf("gzip %d Byte%s\n",size,body?"":window && !complete?" unvollstaendig":" Speicher fehlt");
  } else if (code==200) {
    ResponseReader reader(http);
    ok=stop ? rapid::parse(reader,id,time(nullptr),out,&stop->favorite,choices,&parseError)
            : rapid::search(reader,lookup.stops,lookup.count);
  }
  if (http) esp_http_client_cleanup(http);
  if (parseError) Serial.printf("VRR JSON Fehler: %s\n",parseError);
  // Only retry transport failures, timeouts, server errors and invalid payloads.
  if (retry) retry->update(limit,code<0 || code==408 || code>=500 || (code==200 && !ok),
                           code==200 && gzip && !ok);
  Serial.printf("VRR %s, RSSI %d dBm, maxBlock %u\n",gzip?"gzip":"identity",
                int(WiFi.RSSI()),ESP.getMaxAllocHeap());
  Serial.printf("%s HTTP %d %s, limit %d, heap %u, stack %u\n",id,code,
                ok?"OK":"Fehler",stop?limit:12,ESP.getFreeHeap(),uxTaskGetStackHighWaterMark(nullptr));
  if (ok && stop) Serial.printf("%s: %d Abfahrten, erste Linie %s\n",id,out.count,
                        out.count ? out.rows[0].line : "-");
  return ok;
}
bool fetchBoard(const Station &stop,Board &out,VrrRetry &retry) {
  bool ok=request(&stop,out,nullptr,retry.limit(*stop.favorite.line),&retry);
  if (!ok) return false;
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
