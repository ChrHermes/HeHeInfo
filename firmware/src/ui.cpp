#include "ui.h"
#include "panel.h"
using panel::strip;
Station stations[2]={defaults[0],defaults[1]};

namespace {
constexpr uint16_t amber=0xFC66, dim=0x92A2;
struct Band {
  char left[96],middle[96],right[32];
  int y,height;
  Arrow arrow;
  enum Style { Title, Back, Train, Footer } style;
};
Band previous[9];

// Convert UTF-8 to the GLCD font's original CP437 glyph indices.
uint8_t glyph(const char *&s) {
  uint8_t c=*s++;
  if (c<128) return c;
  if (c==0xc3 && *s) {
    switch (uint8_t(*s++)) {
      case 0xa4:return 132; case 0xb6:return 148; case 0xbc:return 129;
      case 0x84:return 142; case 0x96:return 153; case 0x9c:return 154;
      case 0x9f:return 225;
    }
  }
  while ((uint8_t(*s)&0xc0)==0x80) ++s;
  return '?';
}

constexpr char heart[]="\x03"; // Filled CP437 heart
// The built-in beta has a middle bar that closes both counters.
constexpr uint8_t sharpS[]={0x7e,0x01,0x49,0x49,0x36};

void dots(const char *s,int x,int cy,int width,uint16_t color,bool right=false,bool bold=false) {
  uint8_t codes[48];
  int count=0;
  while (*s && count<48) codes[count++]=glyph(s);
  constexpr int scale=2, pitch=6*scale;
  if (count*pitch>width) {
    count=width/pitch;
    if (count>=2) codes[count-1]=codes[count-2]='.';
  }
  if (right) x+=width-count*pitch;
  for (int i=0;i<count;++i,x+=pitch)
    for (int col=0;col<5;++col) {
      uint8_t bits=codes[i]==225?sharpS[col]:font[5*codes[i]+col];
      for (int row=0;row<8;++row)
        if (bits & (1<<row))
          strip.fillRect(x+col*scale,cy+(row-4)*scale,scale+int(bold),scale,color);
    }
}

const char *shortDestination(const char *dest) {
  return !strncmp(dest,"D-",2)?dest+2:dest;
}

void paint(int index,const Band &b) {
  if (!memcmp(&b,&previous[index],sizeof b)) return;
  previous[index]=b;
  strip.fillSprite(TFT_BLACK);
  int cy=b.height/2+1;
  if (b.style==Band::Train) {
    dots(b.left,9,cy,b.arrow==Arrow::None?62:48,amber);
    if (b.arrow!=Arrow::None) {
      strip.fillRect(61,cy-1,13,2,amber);
      for (int j=0;j<6;++j) {
        int x=b.arrow==Arrow::Right?72-j:61+j;
        strip.fillRect(x,cy-1-j,2,2,amber);
        strip.fillRect(x,cy-1+j,2,2,amber);
      }
    }
    dots(b.middle,82,cy,300,amber);
    dots(b.right,386,cy,86,amber,true);
  } else {
    bool footer=b.style==Band::Footer, back=b.style==Band::Back;
    strip.drawFastHLine(8,footer?0:b.height-1,464,dim);
    dots(b.left,10,cy,back?356:360,amber,false,!footer);
    if (back) strip.drawRoundRect(375,4,99,39,5,amber);
    if (footer) {
      char status[32];
      strcpy(status,b.right);
      // Keep the full warning in the compact footer, dropping its timestamp.
      if (strlen(status)>13) {
        char *space=strrchr(status,' ');
        if (space && strchr(space,':')) *space=0;
      }
      dots(status,108,cy,156,!strncmp(status,"Stand ",6)?dim:amber,true);
      strip.drawRoundRect(272,3,100,28,5,amber);
      dots("Zuhause",281,cy,84,amber);
      strip.drawRoundRect(386,3,88,28,5,amber);
      dots("Menü",406,cy,62,amber);
    } else dots(b.right,back?379:100,cy,back?86:370,amber,true);
  }
  strip.pushSprite(0,b.y,0,0,480,b.height);
}
}

void updateStatus(char (&text)[32],const Navigation &nav,const Board *boards,time_t now,bool online) {
  const Board &a=boards[nav.page==Page::Detail?nav.station:0];
  const Board &b=nav.page==Page::Detail?a:boards[1];
  time_t last=a.received>b.received?a.received:b.received;
  const char *warning=!online?"Offline":a.stale(now)||b.stale(now)?"Daten alt":
                      a.failed||b.failed?"VRR-Fehler":nullptr;
  if (!last || now<last) {
    strcpy(text,!online?"WLAN offline":warning?warning:"VRR ...");
    return;
  }
  tm local{};
  localtime_r(&last,&local);
  char stamp[6];
  strftime(stamp,sizeof stamp,"%H:%M",&local);
  snprintf(text,sizeof text,"%s %s",warning?warning:"Stand",stamp);
}

void invalidateDisplay() {
  for (auto &row:previous) row.height=0;
}

void render(const Navigation &nav,const Board *boards,time_t now,const char *status) {
  bool detail=nav.page==Page::Detail;
  // Detail spans seven bands. Its last row also covers overview band 7.
  static Page lastPage=Page::Overview;
  if (nav.page!=lastPage) {
    for (int i=0;i<8;++i) previous[i].height=0;
    lastPage=nav.page;
  }
  int slot=0;
  for (int k=0;k<(detail?1:2);++k) {
    int s=detail?nav.station:k;
    const Board &board=boards[s];
    Band header{};
    header.y=k*144;
    header.height=detail?48:30;
    header.style=detail?Band::Back:Band::Title;
    const char *title=stations[s].title;
    if (!strncmp(title,"Düsseldorf, ",strlen("Düsseldorf, "))) title+=strlen("Düsseldorf, ");
    snprintf(header.left,sizeof header.left,"%s",title);
    strcpy(header.right,detail?"<Zurück":board.stale(now)?"ALT":board.failed?"Fehler":"Min >");
    paint(slot++,header);
    for (int i=0;i<(detail?6:3);++i) {
      Band row{};
      row.style=Band::Train;
      row.height=detail?40:38;
      row.y=header.y+header.height+i*row.height;
      const Route &fav=stations[s].favorite;
      if (auto d=board.visible(i,now,&fav)) {
        row.arrow=d->arrow;
        bool pinned=!i && *fav.line && fav.matches(d->line,d->destination);
        snprintf(row.left,sizeof row.left,"%s%s",pinned?heart:"",d->line);
        snprintf(row.middle,sizeof row.middle,"%s",shortDestination(d->destination));
        if (d->cancelled) strcpy(row.right,"Ausfall");
        else if (d->minutes(now)==0) strcpy(row.right,"sofort");
        else snprintf(row.right,sizeof row.right,"%s%d",d->predicted?"":"~",d->minutes(now));
      } else if (!i) {
        strcpy(row.middle,board.stale(now)?"Daten veraltet":board.received?"Keine Abfahrten":
               board.failed?"VRR-Fehler":"Warte auf Daten");
      }
      paint(slot++,row);
    }
  }
  Band footer{};
  footer.style=Band::Footer;
  footer.y=288;
  footer.height=32;
  tm local{};
  if (now>=1700000000 && localtime_r(&now,&local))
    strftime(footer.left,sizeof footer.left,"%H:%M:%S",&local);
  else strcpy(footer.left,"--:--:--");
  snprintf(footer.right,sizeof footer.right,"%s",status);
  paint(8,footer);
}
