/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LP_MEDIA_HTTP_H
#define LP_MEDIA_HTTP_H
#include "liveareaplus/http.h"
#include "liveareaplus/media_job.h"
#ifdef __cplusplus
extern "C" {
#endif
#define LP_MEDIA_CHUNK (256u*1024u)
uint64_t lp_media_expected_size(const char*url);
int lp_media_ios_source(const char*url);
/* Return 0 on validated range or complete initial 200; -HTTP on rejection,
 * -22 on malformed or inconsistent content. Never accept partial 200. */
int lp_media_check_response(const LpHttpHeaders*,uint64_t start,uint64_t end,
                            uint64_t expected,uint64_t*total,uint64_t*bytes);
#ifdef __cplusplus
}
#endif
#endif
