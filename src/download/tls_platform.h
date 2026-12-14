#ifndef LP_VITA_TLS_PLATFORM_H
#define LP_VITA_TLS_PLATFORM_H
#include "liveareaplus/tls.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  int stage, error;
  uint64_t deadline;
} LpVitaTlsContext;
void lp_vita_tls_platform(LpVitaTlsContext *, LpTlsPlatform *);
void lp_native_network_poll(void);
#ifdef __cplusplus
}
#endif
#endif
