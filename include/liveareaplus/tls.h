#ifndef LP_TLS_H
#define LP_TLS_H
#include "http.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct LpTlsStream LpTlsStream;
typedef struct {
  void *context;
  int (*connect)(void *, const char *, unsigned, uintptr_t *);
  int (*receive)(void *, uintptr_t, void *, size_t);
  int (*send)(void *, uintptr_t, const void *, size_t);
  void (*close)(void *, uintptr_t);
  int (*entropy)(void *, unsigned char[64]);
  /* Gregorian days since 0000-01-01 and seconds within the UTC day. */
  int (*utc)(void *, uint32_t *, uint32_t *);
  void *(*allocate)(void *, size_t);
  void (*release)(void *, void *);
} LpTlsPlatform;
LpResult lp_tls_open(const LpTlsPlatform *, const char *, size_t, LpTlsStream **);
LpResult lp_tls_handshake(LpTlsStream *);
LpResult lp_tls_write(LpTlsStream *, const void *, size_t);
int lp_tls_read(LpTlsStream *, void *, size_t);
int lp_tls_verified(const LpTlsStream *);
int lp_tls_error(const LpTlsStream *);
void lp_tls_close(LpTlsStream *);
#ifdef __cplusplus
}
#endif
#endif
