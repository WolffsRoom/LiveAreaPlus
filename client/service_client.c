/* GPL-3.0-or-later. A shared, boot-scoped, opt-in client for Vita homebrew.
 * No automatic unload, tai config changes, or additional Shell injection
 * after a failed load claim. The resident also guards duplicate module IDs. */
#include "liveareaplus/service.h"
#include "liveareaplus/data_job.h"
#include "liveareaplus/media_job.h"
#include <psp2/appmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/rtc.h>
#include <taihen.h>
#include <string.h>
#define NOT_FOUND ((int)0x80010002)
#define EXIST ((int)0x80010011)
#define FM_READY "ux0:data/FileManager/bginstall-v9.ready"
#define FM_OLD_READY "ux0:data/FileManager/bginstall-v8.ready"
#define FM_V7_READY "ux0:data/FileManager/bginstall-v7.ready"
#define LP_OLD_READY "ux0:data/LiveAreaPlus/data-service.ready"
static volatile int loading;
static int valid_module(const char*path){
 const char *prefix="ux0:app/";size_t n=8;char id[10]={0};
 if(!path||strncmp(path,prefix,n)||strlen(path)!=n+9+1+strlen(LP_SERVICE_MODULE))return 0;
 memcpy(id,path+n,9);
 return lp_data_icon_title_valid(id)&&path[n+9]=='/'&&!strcmp(path+n+10,LP_SERVICE_MODULE);
}
static int read_caps(void){
 char tag[80]={0};SceUID fd=sceIoOpen(LP_SERVICE_READY,SCE_O_RDONLY,0);
 if(fd<0)return fd==NOT_FOUND?0:fd;
 int n=sceIoRead(fd,tag,sizeof(tag)-1);sceIoClose(fd);
 if(n<0)return n;
 if(!n||n>=(int)sizeof(tag)-1)return 0;
 return (int)lp_service_capabilities(tag);
}
static int present(const char*path){
 SceIoStat st={0};int r=sceIoGetstat(path,&st);
 return r>=0?1:r==NOT_FOUND?0:r;
}
static int clear_ready(const char*path){
 int r=sceIoRemove(path);return r>=0||r==NOT_FOUND?0:r;
}
static int wait_ready(unsigned required,unsigned rounds){
 for(unsigned i=0;i<rounds;i++){
  int cap=read_caps();
  if(cap>0)return (((unsigned)cap&required)==required)?0:LP_SERVICE_RESTART;
  if(cap<0)return cap;
  sceKernelDelayThread(100000);
 }
 return LP_SERVICE_BUSY;
}
static void claim_path(char*out,size_t size,SceUID shell,uint64_t boot){
 sceClibSnprintf(out,size,LP_SERVICE_DIR "/claim-%08x-%08x%08x",(unsigned)shell,(unsigned)(boot>>32),(unsigned)boot);
}
static int ensure_impl(const char*path,unsigned required){
 if(!valid_module(path)||!required||(required&~LP_CAP_ALL))return (int)0x80010016;
 SceIoStat st={0};int r=sceIoGetstat(path,&st);
 if(r<0||!SCE_S_ISREG(st.st_mode)||st.st_size<=0)return r<0?r:(int)0x80010016;
 sceIoMkdir("ux0:data",0777);r=sceIoMkdir(LP_SERVICE_DIR,0777);if(r<0&&r!=EXIST)return r;
 // Disk markers alone may survive a reboot: demand a fresh response.
 static const char *markers[]={LP_SERVICE_READY,FM_READY,FM_OLD_READY,FM_V7_READY,LP_DATA_READY,LP_DATA_R2_READY,LP_OLD_READY,LP_MEDIA_READY};
 for(unsigned i=0;i<sizeof(markers)/sizeof(markers[0]);i++){r=clear_ready(markers[i]);if(r<0)return r;}
 r=wait_ready(required,20);if(r!=LP_SERVICE_BUSY)return r;
 // Do not attempt to replace a known live legacy service.
 for(unsigned i=0;i<sizeof(markers)/sizeof(markers[0]);i++){r=present(markers[i]);if(r)return r<0?r:LP_SERVICE_RESTART;}
 SceUID shell=-1;r=sceAppMgrGetIdByName(&shell,"NPXS19999");if(r<0||shell<=0)return r<0?r:(int)0x80010016;
 SceRtcTick rtc={0};uint64_t uptime=sceKernelGetSystemTimeWide();
 if(sceRtcGetCurrentTick(&rtc)<0||rtc.tick<uptime)return LP_SERVICE_RESTART;
 uint64_t boot=(rtc.tick-uptime)/1000000ull;
 char claim[128];
 // Tolerate sampling at a second boundary. A second guard inside module_start
 // checks actual module IDs, including the previous FM and Store residents.
 for(int d=-2;d<=2;d++){
  claim_path(claim,sizeof(claim),shell,boot+d);
  r=present(claim);if(r<0)return r;
  if(r>0){r=wait_ready(required,50);return r==LP_SERVICE_BUSY?LP_SERVICE_RESTART:r;}
 }
 claim_path(claim,sizeof(claim),shell,boot);
 r=sceIoMkdir(claim,0777);
 if(r==EXIST){r=wait_ready(required,50);return r==LP_SERVICE_BUSY?LP_SERVICE_RESTART:r;}
 if(r<0)return r;
 r=sceIoSync("ux0:",0);if(r<0)return r;
 int loaded=taiLoadStartModuleForPid(shell,path,0,NULL,0);
 r=wait_ready(required,50);
 if(r==0)return 0;
 return loaded<0?loaded:r==LP_SERVICE_BUSY?LP_SERVICE_RESTART:r;
}
int lp_service_ensure(const char *physical_module,unsigned required){
 if(__sync_lock_test_and_set(&loading,1))return LP_SERVICE_BUSY;
 int r=ensure_impl(physical_module,required);
 __sync_lock_release(&loading);return r;
}
