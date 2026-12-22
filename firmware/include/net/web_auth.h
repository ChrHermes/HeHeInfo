#pragma once
#include <Preferences.h>
#include <WebServer.h>

namespace webAuth {
void begin(Preferences &store);
bool authorized(WebServer &server,const String &displayCode);
}
