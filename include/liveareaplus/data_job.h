#ifndef LP_DATA_JOB_H
#define LP_DATA_JOB_H
#include <stdint.h>
#include <stddef.h>
#include "vpk_download.h"
#ifdef __cplusplus
extern "C" {
#endif
#define LP_DATA_ROOT "ux0:data/WolffsStoreService/queue-v1"
#define LP_DATA_READY "ux0:data/WolffsStoreService/service.ready"
#define LP_DATA_READY_TAG "WSDownloadService6"
#define LP_DATA_MAGIC 0x3144504cu
#define LP_DATA_R2_READY "ux0:data/WolffsStoreService/r2.ready"
#define LP_DATA_R2_TAG "LPDataR2File6"
#define LP_DATA_TRANSPORT_READY "ux0:data/LiveAreaPlusService/data-transport.ready"
#define LP_DATA_TRANSPORT_TAG "LiveAreaDataTransport1"
#define LP_DATA_R2_RE4 1u
#define LP_DATA_PAUSED 1u
#define LP_DATA_PAUSE_RESULT (-10001)
#define LP_DATA_PAUSE_PENDING 2u
#define LP_DATA_PAUSE_STAGE (-10005)
#define LP_DATA_PAUSE_PENDING_ERROR (-10006)
#define LP_DATA_R2_URL "https://downloads.wolffsroom.store/v1/download/re4gc.zip"
#define LP_DATA_R2_FILE "re4gc-r2-test.zip"
#define LP_DATA_R2_HASH "34c9aba3ee2bdb42580a659cdaa53c07d3dc08381e3d7787497203f6cab820ff"
#define LP_DATA_R2_SIZE UINT64_C(2511645092)
#define LP_DIAG_ROOT "WolffsStoreLiveAreaCheck136"
#define LP_DIAG_SLUG "livearea-check136"
#define LP_DIAG_URL "https://wolffs-store-beta.gabrielfwchaves.workers.dev/v1/livearea-check136.zip"
#define LP_DIAG_FILE "livearea-check136.zip"
#define LP_DIAG_HASH "4b7140b8ad4cc24bb56897a7a56254488c514371248122a08746b237b007d81a"
#define LP_DIAG_SIZE UINT64_C(8388790)
enum { LP_DATA_QUEUED,LP_DATA_DOWNLOAD,LP_DATA_VERIFY,LP_DATA_EXTRACT,LP_DATA_WAIT,
       LP_DATA_COMMIT,LP_DATA_DONE,LP_DATA_ERROR,LP_DATA_CANCELLED };
typedef struct {
 uint32_t magic,version,token,state;
 int32_t result;
 uint32_t reserved;
 int32_t download_index;
 uint32_t reserved2;
 uint64_t downloaded,total,unpacked,written;
 char owner[12],slug[48],release[24],title[128],url[2048],root[96],sha256[65],filename[128];
} LpDataJob;
int lp_data_is_diagnostic(const LpDataJob *job);
static inline int lp_data_can_pause(const LpDataJob *j){return j&&j->sha256[0]&&j->total&&j->state<=LP_DATA_DOWNLOAD;}
int lp_data_job_valid(const LpDataJob *job);
int lp_data_root_valid(const char *root);
/* Pure path mapping; rejects paths outside one declared/derived game root. */
int lp_data_member(const char *name,char root[96],char *relative,size_t capacity);
void lp_data_path(char *out,size_t size,uint32_t token,const char *leaf);
int lp_data_read(uint32_t token,const char *leaf,LpDataJob *out);
int lp_data_save(const LpDataJob *job,const char *leaf,int durable);
static inline int lp_data_icon_title_valid(const char *id){
 if(!id)return 0;
 for(unsigned i=0;i<9;i++)if(!((id[i]>='A'&&id[i]<='Z')||(id[i]>='0'&&id[i]<='9')))return 0;
 if(id[9])return 0;
 /* Never attribute a Store job to an NPXS system app. */
 return !(id[0]=='N'&&id[1]=='P'&&id[2]=='X'&&id[3]=='S');
}
int lp_data_submit(LpDataJob *job);
int lp_data_submit_icon(LpDataJob *job,const char *titleid);
int lp_data_cancel(uint32_t token);
#ifdef __cplusplus
}
#endif
#endif
