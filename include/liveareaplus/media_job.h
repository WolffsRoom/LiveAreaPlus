/* SPDX-License-Identifier: GPL-3.0-or-later. Separate media protocol;
 * no changes to LPDataService1 layout or ZIP queue. */
#ifndef LP_MEDIA_JOB_H
#define LP_MEDIA_JOB_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define LP_MEDIA_ROOT "ux0:data/LiveAreaPlus/media-queue-v1"
#define LP_MEDIA_READY "ux0:data/LiveAreaPlus/media-service.ready"
#define LP_MEDIA_TAG "LPMediaService1-HTTP2"
#define LP_MEDIA_MAGIC 0x314d504cu
#define LP_MEDIA_MAX_TRACK (UINT64_C(512)*1024*1024)
enum {LP_MEDIA_MP3=1,LP_MEDIA_HD=2};
enum {LP_MEDIA_QUEUED,LP_MEDIA_TRANSFER,LP_MEDIA_READY_TO_FINISH,LP_MEDIA_ERROR,LP_MEDIA_CANCELLED,LP_MEDIA_FINISHED};
typedef struct {
 uint32_t magic,version,token,mode,state;
 int32_t result;
 uint32_t height,track;
 uint64_t downloaded,total,size1,size2;
 char owner[12],video_id[12],title[128],url1[2048],url2[2048],sha1[65],sha2[65];
} LpMediaJob;
int lp_media_url_valid(const char*);
int lp_media_valid(const LpMediaJob*);
void lp_media_path(char*,size_t,uint32_t,const char*);
int lp_media_read(uint32_t,const char*,LpMediaJob*);
int lp_media_save(const LpMediaJob*,const char*,int);
int lp_media_submit(LpMediaJob*);
int lp_media_cancel(uint32_t);
#ifdef __cplusplus
}
#endif
#endif
