#include "net/web_auth.h"
#include "wifi_seed.h"
#include <mbedtls/base64.h>
extern "C" {
#include <mbedtls/constant_time.h>
}
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>

namespace webAuth {
namespace {
constexpr char key[]="webAuth1";
constexpr size_t saltSize=16, digestSize=32;
uint8_t verifier[saltSize+digestSize]{};
bool enabled=false;

bool verify(const uint8_t *password,size_t length) {
  uint8_t digest[digestSize]{};
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  const auto *md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  bool ok=md && mbedtls_md_setup(&ctx,md,1)==0 &&
          mbedtls_pkcs5_pbkdf2_hmac(&ctx,password,length,verifier,saltSize,10000,
                                    digestSize,digest)==0 &&
          mbedtls_ct_memcmp(digest,verifier+saltSize,digestSize)==0;
  mbedtls_md_free(&ctx);
  mbedtls_platform_zeroize(digest,sizeof digest);
  return ok;
}
}

void begin(Preferences &store) {
  bool stored=store.isKey(key) && store.getBytes(key,verifier,sizeof verifier)==sizeof verifier;
#if defined(HEHE_OTA_IMAGE)
  enabled=stored;
#elif defined(SUPERADMIN_VERIFIER)
  static const uint8_t configured[]=SUPERADMIN_VERIFIER;
  static_assert(sizeof configured==sizeof verifier,"Invalid superadmin verifier");
  if (!stored || memcmp(configured,verifier,sizeof verifier)) {
    memcpy(verifier,configured,sizeof verifier);
    if (store.putBytes(key,verifier,sizeof verifier)!=sizeof verifier)
      Serial.println("Web-Login: NVS-Schreibfehler");
  }
  enabled=true;
#else
  enabled=false;
  if (stored && !store.remove(key)) Serial.println("Web-Login: NVS-Loeschfehler");
#endif
}

bool authorized(WebServer &server,const String &displayCode) {
  if (displayCode.length() && server.authenticate("admin",displayCode.c_str())) return true;
  if (!enabled) return false;
  String header=server.header("Authorization");
  if (!header.startsWith("Basic ") || header.length()>150) return false;
  constexpr char prefix[]="superadmin:";
  constexpr size_t offset=sizeof prefix-1;
  uint8_t decoded[offset+96]{};
  size_t size=0;
  bool ok=mbedtls_base64_decode(decoded,sizeof decoded,&size,
             reinterpret_cast<const uint8_t *>(header.c_str()+6),header.length()-6)==0 &&
          size>offset && !memcmp(decoded,prefix,offset) && verify(decoded+offset,size-offset);
  mbedtls_platform_zeroize(decoded,sizeof decoded);
  return ok;
}
}
