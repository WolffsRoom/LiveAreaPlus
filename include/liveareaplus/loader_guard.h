#ifndef WS_LOADER_GUARD_H
#define WS_LOADER_GUARD_H
#include <stdint.h>
#define WS_LOAD_RESTART (-10002)
#define WS_LOAD_UNCERTAIN (-10003)
#define WS_LOAD_CLAIM_MAGIC UINT32_C(0x574c4331)
typedef struct {uint32_t magic; int32_t shell; uint64_t boot_tick;} WsLoadClaim;
/* RTC minus monotonic system time identifies a boot approximately.
 * Tolerance covers timer sampling and clock rounding. A false positive
 * intentionally requires a reboot rather than risking duplicate loading. */
static inline int ws_same_load_boot(WsLoadClaim a,WsLoadClaim b){
 uint64_t diff=a.boot_tick>b.boot_tick?a.boot_tick-b.boot_tick:b.boot_tick-a.boot_tick;
 return a.magic==WS_LOAD_CLAIM_MAGIC&&b.magic==WS_LOAD_CLAIM_MAGIC&&a.shell==b.shell&&diff<=UINT64_C(5000000);
}
#endif
