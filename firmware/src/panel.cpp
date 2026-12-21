#include "panel.h"
#include "control.h"
#include <Preferences.h>

namespace panel {
TFT_eSPI lcd;
TFT_eSprite strip(&lcd);
static void calibration(bool force) {
  Preferences prefs;
  prefs.begin("heheinfo",false);
  uint16_t values[5]={300,3450,300,3450,7};
  if (force) {
    lcd.fillScreen(TFT_BLACK);
    lcd.setTextColor(TFT_ORANGE);
    lcd.drawCentreString("Ecken antippen",240,145,4);
    lcd.calibrateTouch(values,TFT_ORANGE,TFT_BLACK,16);
    prefs.putBytes("touch1",values,sizeof values);
    lcd.fillScreen(TFT_BLACK);
  } else if (prefs.isKey("touch1") && prefs.getBytesLength("touch1")==sizeof values) {
    prefs.getBytes("touch1",values,sizeof values);
  }
  prefs.end();
  lcd.setTouch(values);
}

void brightness(int hour) {
  static int last=-1;
  int level=control::current.level(hour);
  if (level!=last) ledcWrite(0,last=level);
}

void begin() {
  pinMode(TOUCH_CS,OUTPUT);
  digitalWrite(TOUCH_CS,HIGH);
  pinMode(36,INPUT);
  lcd.init();
  lcd.setRotation(1);
  lcd.fillScreen(TFT_BLACK);
  ledcSetup(0,5000,8);
  ledcAttachPin(HEHE_BACKLIGHT,0);
  brightness(12);
  strip.setColorDepth(8);
  if (!strip.createSprite(480,48)) {
    lcd.drawString("Kein Zeilenpuffer",8,8,4);
    for (;;) delay(1000);
  }
  pinMode(0,INPUT_PULLUP);
  calibration(!digitalRead(0));
}
bool tap(uint16_t &x,uint16_t &y) {
  static bool held=false;
  static uint32_t last=0;
  if (digitalRead(36)) {
    if (millis()-last>100) held=false;
    return false;
  }
  if (held) { last=millis(); return false; }
  if (!lcd.getTouch(&x,&y)) return false;
  held=true;
  last=millis();

  return true;
}
}
