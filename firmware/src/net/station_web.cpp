#include "settings.h"
#if !HEHE_DEMO
#include "net/station_web.h"
#include "net/lookup.h"
#include "net/service.h"
#include "ui.h"

namespace stationWeb {
namespace {
const char *keys[]={"top","bottom"};
const char *labels[]={"Oben","Unten"};
int slot=0;
String job;
String escape(String s) {
  s.replace("&","&amp;");
  s.replace("<","&lt;");
  s.replace(">","&gt;");
  s.replace("\"","&quot;");
  return s;
}
String routeName(const Route &r) {
  return *r.line ? escape(r.line)+" → "+escape(r.destination) : String("Kein Favorit");
}
void redirect(WebServer &web,const String &url) {
  web.sendHeader("Location",url);
  web.send(303);
}
void start(WebServer &web,bool routes) {
  job="";
  if (!connected() || time(nullptr)<1700000000) {
    web.send(503,"text/plain","WLAN und Uhrzeit abwarten. Bitte erneut versuchen.");
    return;
  }
  job=String(esp_random(),HEX);
  lookup.routes=routes;
  lookup.state.store(Lookup::Requested);
  redirect(web,"/stations?job="+job);
}
void result(WebServer &web,const String &token) {
  if (!job.length() || web.arg("job")!=job) return redirect(web,"/");
  auto state=lookup.state.load();
  String html;
  html.reserve(5600);
  html+=R"HTML(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HeHeInfo · Haltestellen</title><style>
body{background:#101112;color:#fff4db;font:17px/1.5 system-ui;margin:32px auto;padding:0 18px;max-width:480px}
a,h2{color:#ffb13e}label{display:flex;gap:12px;padding:12px 0;border-bottom:1px solid #554327}input{accent-color:#ffb13e}
button{margin:22px 0;padding:12px;font:inherit;font-weight:bold;width:100%;border:0;border-radius:7px;background:#ffb13e}
</style><a href="/">‹ Einstellungen</a><h2>)HTML";
  html+=labels[slot];
  html+=lookup.routes?" · Lieblingsverbindung</h2>":" · Haltestelle</h2>";
  if (state==Lookup::Requested) {
    web.sendHeader("Refresh","2");
    html+="<p>VRR wird abgefragt …</p>";
  } else if (state!=Lookup::Ready) {
    html+="<p>VRR nicht erreichbar oder Antwort ungültig. Bitte erneut versuchen.</p>";
  } else {
    html+="<form method=post action=/stations><input type=hidden name=job value='"+job+
      "'><input type=hidden name=token value='"+token+"'>";
    auto option=[&](int i,const String &name,bool selected) {
      html+="<label><input required type=radio name=pick value='"+String(i)+"'";
      if (selected) html+=" checked";
      html+=">"+name+"</label>";
    };
    if (!lookup.routes) {
      for (int i=0;i<lookup.count;++i) option(i,escape(lookup.stops[i].title),i==0);
      if (lookup.count) html+="<button>Linien und Richtungen laden</button>";
      else html+="<p>Keine U-Bahn-Haltestelle gefunden. Versuch es mit Stadt und Haltestellenname.</p>";
    } else {
      html+="<p>"+escape(lookup.selected.title)+"</p>";
      const Route &fav=lookup.selected.favorite;
      option(-1,"Kein Favorit",!*fav.line);
      if (!lookup.choices.count) html+="<p>Aktuell keine passenden U-Bahn-Fahrten gemeldet.</p>";
      bool found=false;
      for (int i=0;i<lookup.choices.count;++i) {
        const Route &r=lookup.choices.routes[i];
        bool selected=fav.matches(r.line,r.destination);
        found|=selected;
        option(i,routeName(r),selected);
      }
      if (*fav.line && !found) option(-2,routeName(fav)+" (bisheriger Favorit)",true);
      html+="<button>Für "+String(labels[slot])+" speichern</button>";
    }
    html+="</form>";
  }
  web.send(200,"text/html; charset=utf-8",html+"</html>");
}
void submit(WebServer &web,Preferences &store,const String &token) {
  if (web.arg("token")!=token) return web.send(403,"text/plain","Seite neu laden");
  if (lookup.state.load()==Lookup::Requested) return web.send(409,"text/plain","Suche aktiv. Bitte kurz warten.");
  if (web.hasArg("slot")) {
    String index=web.arg("slot");
    if (index!="0" && index!="1") return web.send(400);
    String q=web.arg("q");
    q.trim();
    if (q.length() && (q.length()<2 || q.length()>=sizeof lookup.query || strlen(q.c_str())!=q.length()))
      return web.send(400,"text/plain","Suchbegriff muss 2 bis 95 Byte lang sein.");
    slot=index.toInt();
    lookup.selected=stations[slot];
    strcpy(lookup.query,q.c_str());
    return start(web,!q.length());
  }
  if (!job.length() || web.arg("job")!=job || lookup.state.load()!=Lookup::Ready)
    return web.send(409,"text/plain","Auswahl abgelaufen. Einstellungen neu laden.");
  String value=web.arg("pick");
  int i=value.toInt();
  if (String(i)!=value) return web.send(400);
  if (!lookup.routes) {
    if (i<0 || i>=lookup.count) return web.send(400);
    lookup.selected=lookup.stops[i];
    if (!strcmp(lookup.selected.id,stations[slot].id)) lookup.selected.favorite=stations[slot].favorite;
    return start(web,true);
  }
  Station next=lookup.selected;
  if (i==-1) next.favorite=Route{};
  else if (i>=0 && i<lookup.choices.count) next.favorite=lookup.choices.routes[i];
  else if (i!=-2 || !*next.favorite.line) return web.send(400);
  if (!next.valid() || store.putBytes(keys[slot],&next,sizeof next)!=sizeof next)
    return web.send(500,"text/plain","Speichern fehlgeschlagen");
  stations[slot]=next;
  changeStation(slot,next);
  invalidateDisplay();
  job="";
  lookup.state.store(Lookup::Idle);
  redirect(web,"/?saved=1");
}
}
void begin(WebServer &web,Preferences &store,const String &token,bool (*auth)()) {
  for (int i=0;i<2;++i) {
    Station saved{};
    if (store.isKey(keys[i]) && store.getBytes(keys[i],&saved,sizeof saved)==sizeof saved && saved.valid())
      stations[i]=saved;
  }
  web.on("/stations",HTTP_GET,[&,auth](){ if (auth()) result(web,token); });
  web.on("/stations",HTTP_POST,[&,auth](){ if (auth()) submit(web,store,token); });
}
void cards(String &html,const String &hidden) {
  html+="<section><h2>Haltestellen</h2><p><small>Pro Hälfte eine U-Bahn-Haltestelle. Der Favorit steht mit * in der ersten Zeile.</small></p>";
  for (int i=0;i<2;++i) {
    html+="<form method=post action=/stations>"+hidden+"<input type=hidden name=slot value="+String(i)+">";
    html+="<h3>"+String(labels[i])+" · "+escape(stations[i].title)+"</h3><p>"+routeName(stations[i].favorite)+"</p>";
    html+="<button>Favorit wählen</button></form><form method=post action=/stations>"+hidden+
      "<input type=hidden name=slot value="+String(i)+">";
    html+="<label>Andere Haltestelle<input required minlength=2 maxlength=95 name=q placeholder='z. B. Düsseldorf Heinrich'></label><button>Haltestelle suchen</button></form>";
  }
  html+="</section>";
}
}
#endif
