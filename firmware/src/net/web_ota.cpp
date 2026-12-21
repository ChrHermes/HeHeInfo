#include "net/web_ota.h"
#include "net/web_auth.h"
#include "ota_image.h"
#include <atomic>
#include <esp_ota_ops.h>

namespace webOta {
namespace {
std::atomic_flag lock=ATOMIC_FLAG_INIT;
struct Transfer {
  const esp_partition_t *slot=nullptr;
  esp_ota_handle_t handle=0;
  bool seen=false, owned=false, writing=false, complete=false, failed=false;
  ImageCheck check;

  void receive(HTTPUpload &file,bool authorized) {
    if (!authorized || failed) { failed=true; return; }
    switch (file.status) {
      case UPLOAD_FILE_START:
        if (seen || file.name!="firmware" || !file.filename.endsWith(".bin")) {
          failed=true;
          return;
        }
        seen=true;
        break;
      case UPLOAD_FILE_WRITE:
        if (!seen || complete) { failed=true; return; }
        if (!writing) {
          if (!ImageCheck::header(file.buf,file.currentSize) || !tryLock()) {
            failed=true;
            return;
          }
          owned=true;
          slot=esp_ota_get_next_update_partition(nullptr);
          if (!slot || esp_ota_begin(slot,OTA_WITH_SEQUENTIAL_WRITES,&handle)!=ESP_OK) {
            failed=true;
            return;
          }
          writing=true;
        }
        check.scan(file.buf,file.currentSize);
        if (esp_ota_write(handle,file.buf,file.currentSize)!=ESP_OK) failed=true;
        break;
      case UPLOAD_FILE_END:
        complete=true;
        break;
      case UPLOAD_FILE_ABORTED:
        failed=true;
        break;
    }
  }

  bool activate() {
    if (failed || !writing || !complete || !check.found) return false;
    writing=false; // esp_ota_end consumes the handle, even on validation failure.
    return esp_ota_end(handle)==ESP_OK && esp_ota_set_boot_partition(slot)==ESP_OK;
  }
} transfer;
}
bool tryLock() { return !lock.test_and_set(); }
void unlock() { lock.clear(); }

// WebServer processes the entire multipart request in one handleClient() call.
// Also release abandoned uploads when parsing fails before the final handler.
void cleanup() {
  if (transfer.writing) esp_ota_abort(transfer.handle);
  if (transfer.owned) unlock();
  transfer=Transfer{};
}
void attach(WebServer &server,const String &password,const String &token,uint32_t &restartAt) {
  auto authorized=[&]() {
    return password.length() && token.length() && server.arg("token")==token &&
           webAuth::authorized(server,password);
  };
  server.on("/firmware",HTTP_POST,[&,authorized]() {
    server.sendHeader("Cache-Control","no-store");
    if (!authorized()) return server.send(403,"text/plain","Zugriff verweigert");
    if (!transfer.activate())
      return server.send(400,"text/plain","Update fehlgeschlagen. HeHeInfo firmware.bin pruefen. Bisherige Firmware bleibt aktiv.");
    restartAt=millis()+1500;
    server.send(200,"text/plain; charset=utf-8","Update geprüft. HeHeInfo startet neu. Neues Web-Passwort unter Menü > WLAN / Web.");
  },[&,authorized]() {
    HTTPUpload &file=server.upload();
    if (file.status==UPLOAD_FILE_START) transfer.receive(file,authorized());
    else transfer.receive(file,transfer.seen);
  });
}
}
