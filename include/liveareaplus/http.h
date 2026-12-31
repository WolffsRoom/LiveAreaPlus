#ifndef LP_HTTP_H
#define LP_HTTP_H
#include "profile.h"
#ifdef __cplusplus
extern "C" {
#endif
#define LP_HTTP_URL_CAP 4096
#define LP_HTTP_HEADERS_MAX 16384
typedef struct {
  char host[256], target[LP_HTTP_URL_CAP];
  unsigned port;
} LpHttpsEndpoint;
typedef struct {
  unsigned status;
  uint64_t length, range_start, range_end, range_total;
  int has_length, has_range, chunked;
  char location[LP_HTTP_URL_CAP];
  char content_type[128];
} LpHttpHeaders;
LpResult lp_https_endpoint(const char *, size_t, LpHttpsEndpoint *);
LpResult lp_https_redirect(const char *, const char *, char *, size_t);
LpResult lp_http_headers(const char *, size_t, LpHttpHeaders *);
#ifdef __cplusplus
}
#endif
#endif
