#pragma once
#include <WebServer.h>
#include <Preferences.h>

namespace stationWeb {
void begin(WebServer &server,Preferences &store,const String &token,bool (*auth)());
void cards(String &html,const String &hidden);
}
