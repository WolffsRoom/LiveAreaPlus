#ifndef LP_HTTP_BODY_H
#define LP_HTTP_BODY_H
#include "http.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*LpBodyRead)(void*,void*,size_t);
typedef struct {void*user;LpBodyRead read;uint64_t remaining,chunk,decoded;unsigned mode,need_crlf,done,trailer_bytes;} LpHttpBody;
void lp_http_body_init(LpHttpBody*,const LpHttpHeaders*,void*,LpBodyRead);
int lp_http_body_read(LpHttpBody*,void*,size_t);
#ifdef __cplusplus
}
#endif
#endif
