#include <Arduino.h>
#include <atomic>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include "control.h"
#include "wifi_seed.h"
#include "ui.h"
#include "home.h"
#include "panel.h"
#include "net/web_ota.h"
#include "net/web_auth.h"
#include "net/station_web.h"
#include "ota_image.h"

namespace control {
Options current;
namespace {
std::atomic<uint32_t> pollMs{10000};
WebServer server(80);
Preferences store;
bool writable=false, ap=false, serving=false, online=false, changed=false;
uint32_t apStart, restartAt;
WifiRetry retry;
struct WifiCredentials {
  char ssid[33], password[64];
};
WifiCredentials secondary{};

void loadSecondary() {
  constexpr char key[]="wifi2";
  WifiCredentials saved{};
  bool present=writable && store.isKey(key);
  bool loaded=present && store.getBytes(key,&saved,sizeof saved)==sizeof saved;
#if defined(HEHE_OTA_IMAGE)
  Options check;
  if (loaded && !saved.ssid[32] && !saved.password[63] && check.wifi(saved.ssid,saved.password))
    secondary=saved;
#else
  secondary=WifiCredentials{SECONDARY_SSID,SECONDARY_PASSWORD};
  if (!*secondary.ssid) {
    if (present && !store.remove(key)) Serial.println("WLAN 2: NVS-Loeschfehler");
  } else if (!loaded || memcmp(&saved,&secondary,sizeof saved)) {
    if (!writable || store.putBytes(key,&secondary,sizeof secondary)!=sizeof secondary)
      Serial.println("WLAN 2: NVS-Schreibfehler");
  }
#endif
}

void connectWifi() {
  if (retry.secondary) WiFi.begin(secondary.ssid,secondary.password);
  else WiFi.begin(current.ssid,current.password);
  retry.started=millis();
}
String code, token, homeKey;
const char *apName="HeHeInfo-Setup";

String randomCode() {
  char buf[17];
  snprintf(buf,sizeof buf,"%08x%08x",esp_random(),esp_random());
  return String(buf);
}
bool save(const Options &v) {
  if (!writable || !v.valid() || store.putBytes("options1",&v,sizeof v)!=sizeof v) return false;
  current=v;
  pollMs.store(v.interval*1000u);
  changed=true;
  return true;
}
String escaped(const char *s) {
  String text(s);
  text.replace("&","&amp;");
  text.replace("<","&lt;");
  text.replace(">","&gt;");
  text.replace("\"","&quot;");
  return text;
}
bool auth() {
  server.sendHeader("Cache-Control","no-store");
  server.sendHeader("X-Frame-Options","DENY");
  server.sendHeader("Content-Security-Policy","default-src 'none'; style-src 'unsafe-inline'; form-action 'self'");
  if (webAuth::authorized(server,code)) return true;
  server.requestAuthentication();
  return false;
}
void page() {
  if (!auth()) return;
  String html;
  html.reserve(6800);
  html+=R"HTML(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HeHeInfo · Einstellungen</title>
<style>
body{background:#101112;color:#fff4db;font:17px/1.45 system-ui;margin:32px auto;padding:0 18px;max-width:480px}
h1,h2{color:#ffb13e;margin:0}h2{font-size:21px}section{border-top:1px solid #65502c;margin-top:24px;padding-top:18px}
label{display:block;margin:14px 0}input,button{box-sizing:border-box;font:inherit;width:100%;padding:10px;border:1px solid #776344;border-radius:7px;background:#1f2021;color:inherit}
button{background:#ffb13e;color:#17130a;font-weight:700}small{color:#ddcfb6}p{overflow-wrap:anywhere}
</style><h1>HeHeInfo</h1>)HTML";
  html+=HEHE_DEMO?"Demo":"Live";
  html+=online?(retry.secondary?" · Zweit-WLAN verbunden":" · WLAN verbunden"):" · WLAN offline";
  if (server.hasArg("ok")) html+="<p>Anzeige gespeichert.</p>";
  String hidden="<input type=hidden name=token value='"+token+"'>";
#if !HEHE_DEMO
  if (server.hasArg("saved")) html+="<p>Haltestelle und Favorit gespeichert.</p>";
  stationWeb::cards(html,hidden);
#endif
  html+="<section><h2>Anzeige</h2><form method=post action=/display>"+hidden;
  auto number=[&](const char *label,const char *name,int val,int low,int high,int step=1) {
    html+=String("<label>")+label+"<input required type=number name="+name+" min="+low+" max="+high+" step="+step+" value="+val+"></label>";
  };
  number("Helligkeit am Tag (1–255)","day",current.day,1,255);
  number("Helligkeit bei Nacht (1–255)","night",current.night,1,255);
  number("Tag ab (Stunde)","start",current.start,0,22);
  number("Nacht ab (Stunde)","end",current.end,1,23);
  number("Zuhause – zurück nach (Sekunden, 10–240)","home",current.homeSeconds,10,240,10);
  number("VRR-Aktualisierung (Sekunden, 10–60)","interval",current.interval,10,60,5);
  html+="<button>Anzeige speichern</button></form></section>";
#if !HEHE_DEMO
  html+="<section><h2>Zuhause · Home Assistant</h2><form method=post action=/home-mode>"+hidden;
  html+=home::demo?"<p>Demo aktiv. Aktionen werden simuliert.</p><button name=mode value=live>Live-Daten und Aktionen aktivieren</button>":
    "<p>Live-Modus aktiv.</p><button name=mode value=demo>Zur Demo wechseln</button>";
  html+="</form><p>POST /api/home · Bearer-Schlüssel für die Automation</p><p>";
  html+=homeKey.length()?homeKey:String("Speicherfehler");
  html+="</p><small>Nur im vertrauten Netz verwenden. Anleitung in der README.</small></section>";
#endif
  html+="<section><h2>WLAN</h2><p>Gespeichert: ";
  html+=*current.ssid?escaped(current.ssid):String("Kein Netzwerk");
  html+="</p><form method=post action=/wifi>"+hidden;
  html+=R"HTML(<label>Neues WLAN (2,4 GHz)<input required name=ssid maxlength=32 autocomplete=off></label>
<label>WLAN-Passwort<input type=password name=password minlength=8 maxlength=63 autocomplete=new-password></label>
<p><small>Nur bei einem offenen Netz leer lassen. Das Gerät startet nach dem Speichern neu. Die neue Adresse steht im Displaymenü.</small></p>
<button>WLAN speichern und neu starten</button></form></section>)HTML";
  html+="<section><h2>Firmware-Update</h2><p><small>";
  html+=otaTarget;
  html+=" · Build " __DATE__ " " __TIME__ "</small></p>";
  html+="<form method=post enctype=multipart/form-data action='/firmware?token="+token+"'>";
  html+=R"HTML(<label>HeHeInfo firmware.bin<input required type=file name=firmware accept=".bin"></label>
<p><small>Nur eigene Firmware im vertrauten Netzwerk installieren. Während des Updates die Stromversorgung nicht trennen. Das Gerät startet danach neu.</small></p>
<button>Update installieren</button></form></section></html>)HTML";
  server.send(200,"text/html; charset=utf-8",html);
}
void update(bool wifi) {
  if (!auth()) return;
  if (server.arg("token")!=token) return server.send(403,"text/plain","Seite neu laden");
  Options next=current;
  if (wifi) {
    String name=server.arg("ssid"), pass=server.arg("password");
    if (!server.hasArg("password") || name.length()!=strlen(name.c_str()) ||
        pass.length()!=strlen(pass.c_str()) || !next.wifi(name.c_str(),pass.c_str()))
      return server.send(400,"text/plain","SSID 1-32 Byte, Passwort 8-63 Byte oder leer.");
  } else {
    auto field=[](const char *key,uint8_t &out) {
      String s=server.arg(key);
      if (!s.length() || s.length()>3) return false;
      for (char c:s) if (c<'0'||c>'9') return false;
      if (s.toInt()>255) return false;
      out=s.toInt();
      return true;
    };
    if (!field("day",next.day)||!field("night",next.night)||!field("start",next.start)||
        !field("end",next.end)||!field("interval",next.interval)||
        !field("home",next.homeSeconds)||!next.valid())
      return server.send(400,"text/plain","Helligkeit 1-255. Tag muss vor Nacht beginnen (0-23 Uhr). VRR 10-60 in 5er-Schritten. Zuhause 10-240 in 10er-Schritten.");
  }
  if (!save(next)) return server.send(500,"text/plain","Speichern fehlgeschlagen");
  if (wifi) {
    server.send(200,"text/plain","WLAN gespeichert. Neustart. Neue IP und neues Web-Passwort im Displaymenue.");
    restartAt=millis()+1200;
  } else {
    server.sendHeader("Location","/?ok=1");
    server.send(303);
  }
}
void stopAP() {
  WiFi.enableAP(false);
  ap=false;
  changed=true;
}
} // namespace

uint32_t intervalMs() { return pollMs.load(); }

void begin() {
  writable=store.begin("heheinfo",false);
  webAuth::begin(store);
  uint8_t bytes[sizeof(Options)];
  if (writable && store.isKey("options1")) {
    size_t size=store.getBytes("options1",bytes,sizeof bytes);
    if (!restoreOptions(current,bytes,size)) Serial.println("NVS: Ungueltige Einstellungen");
  }
  pollMs.store(current.interval*1000u);
  if (*current.ssid) Serial.println("WLAN: NVS geladen");
  if (!*current.ssid && current.wifi(*INITIAL_SSID?INITIAL_SSID:HEHE_SSID,
                                   *INITIAL_SSID?INITIAL_PASSWORD:HEHE_WIFI_PASSWORD)) {
    Serial.println(save(current)?"WLAN: NVS gespeichert":"WLAN: NVS-Schreibfehler");
  }
  loadSecondary();
  WiFi.persistent(false);
  if (*current.ssid || *secondary.ssid) {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname("heheinfo");
    WiFi.setAutoReconnect(!*secondary.ssid);
    retry.secondary=!*current.ssid;
    connectWifi();
  }
#if !HEHE_DEMO
  if (writable) {
    homeKey=store.getString("homeKey","");
    if (homeKey.length()!=32) {
      homeKey=randomCode()+randomCode();
      if (store.putString("homeKey",homeKey)!=32) homeKey="";
    }
  }
  if (writable && homeKey.length() && store.getBool("homeLive",false)) home::setMode(false);
  server.on("/home-mode",HTTP_POST,[]{
    if (!auth()) return;
    if (server.arg("token")!=token) return server.send(403,"text/plain","Seite neu laden");
    String mode=server.arg("mode");
    if (mode!="demo" && mode!="live") return server.send(400);
    if (!homeKey.length() || !store.putBool("homeLive",mode=="live")) return server.send(500);
    home::setMode(mode=="demo");
    changed=true;
    server.sendHeader("Location","/");
    server.send(303);
  });
  server.on("/api/home/action",HTTP_POST,[]{
    if (!homeKey.length() || server.header("Authorization")!="Bearer "+homeKey)
      return server.send(401);
    auto action=home::demo?home::Action::None:home::actions.poll(millis());
    server.send(200,"application/json",action==home::Action::Come?R"({"action":"kommen"})":
      action==home::Action::Leave?R"({"action":"gehen"})":R"({"action":""})");
    changed=true;
  });
  server.on("/api/home",HTTP_POST,[]{
    if (!homeKey.length() || server.header("Authorization")!="Bearer "+homeKey)
      return server.send(401,"text/plain","Unauthorized");
    if (home::demo) return server.send(409,"text/plain","Demo aktiv");
    String body=server.arg("plain");
    if (!home::data.update(body.c_str(),body.length(),millis()))
      return server.send(400,"text/plain","Expected 1-6 [label,value] pairs");
    changed=true;
    server.send(204);
  });
  stationWeb::begin(server,store,token,auth);
#endif
  webOta::attach(server,code,token,restartAt);
  server.on("/",HTTP_GET,page);
  server.on("/display",HTTP_POST,[]{update(false);});
  server.on("/wifi",HTTP_POST,[]{update(true);});
}
bool tick() {
  uint32_t ms=millis();
  if (restartAt && int32_t(ms-restartAt)>=0) ESP.restart();
  if (ap && ms-apStart>=600000) stopAP();
  bool up=WiFi.status()==WL_CONNECTED;
  if (up!=online) {
    online=up;
    changed=true;
    if (online) {
      Serial.printf("HeHeInfo http://%s/\n",WiFi.localIP().toString().c_str());
      if ((HEHE_DEMO || !*HEHE_OTA_PASSWORD) && MDNS.begin("heheinfo")) MDNS.addService("http","tcp",80);
    } else if (HEHE_DEMO || !*HEHE_OTA_PASSWORD) MDNS.end();
  }
  if (retry.due(ms,online,*current.ssid,*secondary.ssid)) {
    if (*secondary.ssid) {
      WiFi.disconnect();
      connectWifi();
    } else WiFi.reconnect();
  }
  if (!serving && (online || ap)) {
    if (!code.length()) code=randomCode();
    token=randomCode();
    server.begin();
    serving=true;
  } else if (serving && !online && !ap) {
    server.stop();
    serving=false;
  }
  if (serving && !restartAt) {
    server.handleClient();
    webOta::cleanup();
  }
  bool result=changed;
  changed=false;
  return result;
}

namespace {
enum class View { Closed, Display, Network };
View view=View::Closed;
Options draft;
bool redraw=false;
String message;
uint32_t touched;
constexpr uint16_t amber=0xFC66;
void closeMenu() {
  view=View::Closed;
  invalidateDisplay();
}
void button(int x,int y,int width,const char *label) {
  auto &lcd=panel::lcd;
  lcd.drawRoundRect(x,y,width,40,6,amber);
  lcd.drawCentreString(label,x+width/2,y+8,4);
}
}
bool menu() { return view!=View::Closed; }
bool tap(int x,int y) {
  if (restartAt) return true;
  if (!menu() && (y<288 || x<374)) return false;
  touched=millis();
  redraw=true;
  message="";
  if (!menu()) {
    draft=current;
    view=View::Display;
  } else if (y<48 && x>=350) {
    if (view==View::Network) view=View::Display;
    else closeMenu();
  } else if (view==View::Network) {
    if (y>=266) {
      if (ap) stopAP();
      else {
        WiFi.mode((*current.ssid || *secondary.ssid)?WIFI_AP_STA:WIFI_AP);
        if (!code.length()) code=randomCode();
        ap=WiFi.softAP(apName,code.c_str());
        apStart=millis();
        if (!ap) { stopAP(); message="Start fehlgeschlagen"; }
      }
    }
  } else if (y>=266) {
    if (x<232) view=View::Network;
    else if (x>=248) {
      Options next=current;
      next.interval=draft.interval;
      next.homeSeconds=draft.homeSeconds;
      if (save(next)) closeMenu();
      else message="Speicherfehler";
    }
  } else if (x>=272 && (x<336 || x>=408)) {
    int direction=x<336?-1:1;
    if (y>=72 && y<112) draft.interval=constrain(draft.interval+direction*5,10,60);
    if (y>=144 && y<184) draft.homeSeconds=constrain(draft.homeSeconds+direction*10,10,240);
  }
  return true;
}
void draw() {
  if (millis()-touched>=120000) { closeMenu(); changed=true; return; }
  static String lastIP;
  String ip=online?WiFi.localIP().toString():String("offline");

  static bool lastAP;
  if (!redraw && ip==lastIP && ap==lastAP) return;
  lastIP=ip;
  lastAP=ap;
  redraw=false;
  auto &lcd=panel::lcd;
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextColor(amber,TFT_BLACK);
  bool net=view==View::Network;
  lcd.drawString(message.length()?message:String(net?"WLAN / Web":"Einstellungen"),12,12,4);
  button(352,4,120,net?"Zurueck":"Abbruch");
  if (net) {
    lcd.drawString("LAN: "+ip,12,58,4);
    lcd.drawString(online?"http://heheinfo.local/":"Setup-Netz bei Bedarf einschalten",12,94,2);
    lcd.drawString("Web-Login: admin",12,124,4);
    lcd.drawString(code.length()?code:String("Noch kein Netzwerk"),12,156,4);
    lcd.drawString(ap?"HeHeInfo-Setup  /  192.168.4.1":"Setup-Netz fuer 10 Minuten",12,201,4);
    lcd.drawString("Setup-Netz nutzt dasselbe Passwort wie der Web-Login.",12,235,2);
    button(8,270,464,ap?"Setup-Netz ausschalten":"Setup-Netz einschalten");
  } else {
    const char *labels[]={"VRR-Intervall (s)","Zuhause-Timeout (s)"};
    int values[]={draft.interval,draft.homeSeconds};
    lcd.drawString("Helligkeit und Tag/Nacht-Zeiten unter WLAN / Web",12,219,2);
    for (int i=0;i<2;i++) {
      int y=72+i*72;
      lcd.drawString(labels[i],12,y+8,4);
      button(274,y,60,"-");
      lcd.drawCentreString(String(values[i]),371,y+8,4);
      button(410,y,60,"+");
    }
    button(8,270,224,"WLAN / Web");
    button(248,270,224,"Speichern");
  }
}
}
