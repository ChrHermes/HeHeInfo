#pragma once
#include <WebServer.h>

namespace webOta {
void attach(WebServer &server,const String &password,const String &token,uint32_t &restartAt);
void cleanup();
bool tryLock();
void unlock();
}
