#ifndef LP_SERVICE_H
#define LP_SERVICE_H
#define LP_SERVICE_DIR "ux0:data/LiveAreaPlusService"
#define LP_SERVICE_READY LP_SERVICE_DIR "/ready"
#define LP_SERVICE_TAG "LiveAreaService2.2:install2,data1,media1-http2,pause,standalone"
#define LP_SERVICE_TAG_R2 LP_SERVICE_TAG ",r2-test"
#define LP_CAP_INSTALL 1u
#define LP_CAP_DATA 2u
#define LP_CAP_R2_TEST 4u
#define LP_CAP_MEDIA 8u
#define LP_CAP_ALL (LP_CAP_INSTALL|LP_CAP_DATA|LP_CAP_R2_TEST|LP_CAP_MEDIA)
#define LP_SERVICE_BUSY (-10003)
#define LP_SERVICE_MODULE "module/livearea-service.suprx"
#define LP_SERVICE_RESTART (-10002)
#include <stddef.h>
#include <stdint.h>
static inline unsigned lp_service_capabilities(const char *tag){
 const char *a=LP_SERVICE_TAG,*b=LP_SERVICE_TAG_R2;size_t i=0;
 if(!tag)return 0;
 while(a[i]&&tag[i]==a[i])i++;
 if(!a[i]&&!tag[i])return LP_CAP_INSTALL|LP_CAP_DATA|LP_CAP_MEDIA;
 i=0;while(b[i]&&tag[i]==b[i])i++;
 return !b[i]&&!tag[i]?LP_CAP_ALL:0;
}
#ifdef __cplusplus
extern "C" {
#endif
/* Load the identical bundled service from an explicit physical app path.
 * Returns 0 only after a compatible fresh heartbeat. No hot unload. */
int lp_service_ensure(const char *physical_module,unsigned required);
#ifdef __cplusplus
}
#endif
#endif
