#include "liveareaplus/service.h"
#include "core/local_install.h"
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
static int saves,promotions,opened=1;
static int save(void*u,const FmInstallJob*j){(void)u;(void)j;saves++;return 0;}
static int pass(void*u,const FmInstallJob*j){(void)u;(void)j;return 0;}
static int foreground(void*u){(void)u;return opened;}
static int promote(void*u,const FmInstallJob*j){(void)u;(void)j;promotions++;return 0;}
int main(void){
 assert(lp_service_capabilities(LP_SERVICE_TAG)==(LP_CAP_INSTALL|LP_CAP_DATA|LP_CAP_MEDIA));
 assert(lp_service_capabilities(LP_SERVICE_TAG_R2)==LP_CAP_ALL);
 assert(!lp_service_capabilities("FMBackgroundInstaller9-Async5"));
 assert(!lp_service_capabilities("WSDownloadService6"));
 assert(!lp_service_capabilities("LiveAreaService1:install2,data1,pause,icon"));
 assert(!lp_service_capabilities("LiveAreaService2:install2,data1,media1-http2,pause,icon"));
 assert(!lp_service_capabilities("LiveAreaService2.1:install2,data1,media1-http2,pause,diag"));
 assert(!lp_service_capabilities(LP_SERVICE_TAG "unexpected"));
 assert(!lp_service_capabilities(NULL));
 assert(sizeof(FmInstallJob)==1200&&offsetof(FmInstallJob,source_path)==176);
 FmInstallJob j={0};j.task_id=FM_LOCAL_TASK_ID;j.state=FM_QUEUE_QUEUED;
 FmLocalInstallIo io={0,save,pass,pass,foreground,promote};
 assert(fm_local_install_step(&j,&io)==0&&j.state==FM_QUEUE_READY&&!promotions);
 opened=0;assert(fm_local_install_step(&j,&io)==0&&j.state==FM_QUEUE_DONE&&promotions==1);
 j.state=FM_QUEUE_PROMOTING;assert(fm_local_install_step(&j,&io)<0&&j.state==FM_QUEUE_ERROR&&promotions==1);
 puts("PASS: protocol capabilities, legacy rejection, FM ABI, READY wait, interrupted promotion");
 return 0;
}
