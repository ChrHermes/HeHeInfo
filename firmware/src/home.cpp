#include <Arduino.h>
#include "settings.h"
#include "home.h"
#include "panel.h"

namespace home {
Snapshot data;
bool demo=true;
Actions actions;
void setMode(bool useDemo) {
  demo=useDemo;
  actions=Actions{};
  data=Snapshot{};
  if (demo) {
    static const char sample[]=R"([["Wohnzimmer","21,4 °C|47 %"],["Wetter draussen","8,2 °C|Wolkig"],["Fenster","Alle zu"],["Licht","2 an"]])";
    data.update(sample,sizeof sample-1,0);
  }
}
namespace {
using panel::lcd;
constexpr uint16_t bg=0x0884, surface=0x1127, mint=0x5F19, muted=0xB638, white=0xF7DF;
constexpr uint16_t accents[]={mint,0x65DF,0xFE6B,0xC55F,0xFBCE,0x8EF7};

// The built-in proportional fonts only cover printable ASCII.
String fit(const char *input,int font) {
  String s(input);
  s.replace("ä","ae"); s.replace("ö","oe"); s.replace("ü","ue");
  s.replace("Ä","Ae"); s.replace("Ö","Oe"); s.replace("Ü","Ue");
  s.replace("ß","ss"); s.replace("°"," deg "); s.replace("−","-");
  String out;
  for (unsigned char c:s) {
    if (c<127) out+=char(c);
    else if (c>=192) out+='?';
  }
  if (lcd.textWidth(out,font)>188) {
    while (out.length() && lcd.textWidth(out+"...",font)>188) out.remove(out.length()-1);
    out+="...";
  }
  return out;
}
void card(int i,const Card &item) {
  bool compact=data.count>4;
  int h=compact?52:80;
  int x=12+(i%2)*232, y=52+(i/2)*(h+6);
  lcd.fillRoundRect(x,y,224,h,10,surface);
  lcd.fillRoundRect(x+10,y+10,4,h-20,2,accents[i]);
  lcd.setTextColor(muted,surface);
  lcd.drawString(fit(item.label,2),x+24,y+(compact?3:12),2);
  lcd.setTextColor(white,surface);
  int baseline=y+(compact?21:36);
  const char *separator=strchr(item.value,'|');
  String value(item.value);
  if (separator) value=value.substring(0,separator-item.value);
  if (value.endsWith("°C") || value.endsWith("°F")) {
    String number=value.substring(0,value.length()-3);
    number.trim();
    String unit=value.substring(value.length()-1);
    String text=fit(number.c_str(),4);
    int end=x+24+lcd.textWidth(text,4);
    if (end<=x+174) {
      lcd.drawString(text,x+24,baseline,4);
      lcd.drawCircle(end+8,baseline+6,3,white);
      lcd.drawString(unit,end+14,baseline,4);
      if (separator) {
        String extra=fit(separator+1,4);
        int room=x+212-end-14-lcd.textWidth(unit,4)-8;
        int font=lcd.textWidth(extra,4)<=room?4:2;
        if (lcd.textWidth(extra,font)<=room) {
          lcd.setTextColor(accents[i],surface);
          lcd.drawRightString(extra,x+212,baseline+(font==4?0:6),font);
        }
      }
      return;
    }
  }
  lcd.drawString(fit(item.value,4),x+24,baseline,4);
}

void button(int x,const char *label,uint16_t color,bool active,bool enabled) {
  uint16_t fill=active?color:surface;
  lcd.fillRoundRect(x,228,224,52,10,fill);
  lcd.setTextColor(active?bg:enabled?color:muted,fill);
  lcd.drawCentreString(label,x+112,242,4);
}
}

void draw(uint32_t now,bool entering) {
  static Snapshot shown;
  static bool wasDemo;
  bool layout=entering || shown.count!=data.count || wasDemo!=demo;
  wasDemo=demo;
  if (layout) {
    lcd.fillScreen(bg);
    lcd.drawLine(16,25,30,12,mint);
    lcd.drawLine(30,12,44,25,mint);
    lcd.drawRect(20,25,21,14,mint);
    lcd.fillRect(28,30,5,9,mint);
    lcd.setTextColor(white,bg);
    lcd.drawString("Zuhause",56,14,4);
    lcd.fillRect(8,288,464,1,surface);
    lcd.setTextColor(mint,bg);
    lcd.drawRightString("< Abfahrten",466,297,2);
    if (!data.count) {
      lcd.setTextColor(white,bg);
      lcd.drawCentreString(data.stale?"Keine aktuellen Daten":"Warte auf Home Assistant",240,103,4);
      lcd.setTextColor(muted,bg);
      lcd.drawCentreString("Einrichtung im Webmenue unter Zuhause",240,144,2);
    }
  }
  for (unsigned i=0;i<data.count;++i)
    if (layout || memcmp(&shown.cards[i],&data.cards[i],sizeof(Card))) card(i,data.cards[i]);
  shown=data;
  actions.tick(now);
  bool enabled=demo || actions.listening;
  Action selected=actions.last;
  if (!actions.pending && !actions.timedOut && now-actions.pressed>=4000) selected=Action::None;
  static Action previous;
  static bool ready;
  if (layout || ready!=enabled || previous!=selected) {
    button(12,"Kommen",mint,selected==Action::Come,enabled);
    button(244,"Gehen",0xFE6B,selected==Action::Leave,enabled);
    previous=selected;
    ready=enabled;
  }
  const char *message=selected!=Action::None?
    (demo?"Demo: Aktion simuliert":actions.timedOut?"Aktion abgelaufen":actions.pending?"Warte auf Abholung":"An HA uebergeben"):
    demo?"Home Assistant  /  Demo":enabled?"Home Assistant":"HA-Aktionen offline";
  static String lastMessage;
  if (layout || lastMessage!=message) {
    lcd.fillRect(8,290,350,30,bg);
    lcd.setTextColor(muted,bg);
    lcd.drawString(message,14,297,2);
    lastMessage=message;
  }
  static uint32_t lastAge=0;
  uint32_t age=(now-data.received)/1000;
  if (layout || (!demo && data.count && age!=lastAge)) {
    lastAge=age;
    lcd.fillRect(290,12,180,30,bg);
    lcd.setTextColor(data.count?mint:muted,bg);
    String status=demo?String("DEMO"):data.count?"Empfang vor "+String(age)+" s":String("Offline");
    lcd.drawRightString(status,464,19,2);
  }
}
}
