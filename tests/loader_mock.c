/* Host simulation of the actual client loader, not a Shell emulator. */
#include "liveareaplus/service.h"
#include "liveareaplus/data_job.h"
#include "liveareaplus/media_job.h"
#include "vita_mock.h"
#include <assert.h>
#include <string.h>
#define MISSING ((int)0x80010002)
#define EXISTS ((int)0x80010011)
#define LOAD_FAIL ((int)0x80024302)
#define FM_READY "ux0:data/FileManager/bginstall-v9.ready"
static const char*store="ux0:app/WFFS90042/" LP_SERVICE_MODULE;
static const char*fm="ux0:app/FILEMGR01/" LP_SERVICE_MODULE;
static const char*yt="ux0:app/YTVCB0001/" LP_SERVICE_MODULE;
static const char*markers[]={LP_SERVICE_READY,FM_READY,"ux0:data/FileManager/bginstall-v8.ready","ux0:data/FileManager/bginstall-v7.ready",LP_DATA_READY,LP_DATA_R2_READY,"ux0:data/LiveAreaPlus/data-service.ready",LP_MEDIA_READY};
static int files[8],mode,loads,fail;
static char claims[32][128];static unsigned nclaims;
static uint64_t boot=1000000,uptime=20000000;
enum {NONE,SHARED_BASIC,SHARED_R2,LEGACY,UNKNOWN,OLD_MEDIA};
static int idx(const char*p){for(int i=0;i<8;i++)if(!strcmp(p,markers[i]))return i;return -1;}
static void heartbeat(void){
 if(mode==SHARED_BASIC||mode==SHARED_R2){files[0]=files[1]=files[4]=1;files[5]=mode==SHARED_R2;files[7]=1;}
 if(mode==LEGACY)files[1]=1;
 if(mode==UNKNOWN)files[0]=1;
 if(mode==OLD_MEDIA)files[7]=1;
}
int sceIoOpen(const char*p,int a,int b){(void)a;(void)b;int i=idx(p);return i>=0&&files[i]?i+1:MISSING;}
int sceIoRead(int f,void*p,size_t cap){const char*s=f==1?(mode==UNKNOWN?"LiveAreaService99":mode==SHARED_R2?LP_SERVICE_TAG_R2:LP_SERVICE_TAG):"legacy";size_t n=strlen(s);if(n>cap)n=cap;memcpy(p,s,n);return (int)n;}
int sceIoClose(int f){(void)f;return 0;}
int sceIoRemove(const char*p){int i=idx(p);if(i<0||!files[i])return MISSING;files[i]=0;return 0;}
int sceIoGetstat(const char*p,SceIoStat*s){
 if(!strcmp(p,store)||!strcmp(p,fm)||!strcmp(p,yt)){s->st_mode=1;s->st_size=329472;return 0;}
 int i=idx(p);if(i>=0&&files[i])return 0;
 for(unsigned j=0;j<nclaims;j++)if(!strcmp(p,claims[j]))return 0;
 return MISSING;
}
int sceIoMkdir(const char*p,int m){(void)m;if(!strcmp(p,LP_SERVICE_DIR)||!strcmp(p,"ux0:data"))return EXISTS;for(unsigned i=0;i<nclaims;i++)if(!strcmp(p,claims[i]))return EXISTS;assert(nclaims<32);snprintf(claims[nclaims++],128,"%s",p);return 0;}
int sceIoSync(const char*p,int f){(void)p;(void)f;return 0;}
int sceAppMgrGetIdByName(SceUID*p,const char*n){assert(!strcmp(n,"NPXS19999"));*p=23;return 0;}
int sceRtcGetCurrentTick(SceRtcTick*p){p->tick=boot*1000000+uptime;return 0;}
uint64_t sceKernelGetSystemTimeWide(void){return uptime;}
int sceKernelDelayThread(unsigned n){uptime+=n;heartbeat();return 0;}
int taiLoadStartModuleForPid(SceUID pid,const char*p,int a,void*b,int c){(void)a;(void)b;(void)c;assert(pid==23);assert(!strcmp(p,store)||!strcmp(p,fm)||!strcmp(p,yt));loads++;if(fail)return LOAD_FAIL;mode=SHARED_R2;heartbeat();return 42;}
static void reset(int m){mode=m;loads=fail=0;nclaims=0;memset(files,0,sizeof(files));heartbeat();}
int main(void){
 reset(NONE);files[0]=files[1]=1; /* old disk-only markers */
 assert(lp_service_ensure(store,LP_CAP_DATA|LP_CAP_R2_TEST)==0&&loads==1);
 assert(lp_service_ensure(fm,LP_CAP_INSTALL)==0&&loads==1);
 reset(NONE);assert(lp_service_ensure(fm,LP_CAP_INSTALL)==0&&loads==1);
 assert(lp_service_ensure(store,LP_CAP_DATA|LP_CAP_R2_TEST)==0&&loads==1);
 reset(NONE);assert(lp_service_ensure(yt,LP_CAP_MEDIA)==0&&loads==1);
 assert(lp_service_ensure(store,LP_CAP_DATA|LP_CAP_R2_TEST)==0&&loads==1);
 assert(lp_service_ensure(fm,LP_CAP_INSTALL)==0&&loads==1);
 reset(OLD_MEDIA);assert(lp_service_ensure(yt,LP_CAP_MEDIA)==LP_SERVICE_RESTART&&!loads);
 const char*clients[]={store,fm,yt};unsigned caps[]={LP_CAP_DATA|LP_CAP_R2_TEST,LP_CAP_INSTALL,LP_CAP_MEDIA};
 for(unsigned a=0;a<3;a++)for(unsigned b=0;b<3;b++)if(a!=b){
  unsigned c=3-a-b;reset(NONE);
  assert(lp_service_ensure(clients[a],caps[a])==0&&loads==1);
  assert(lp_service_ensure(clients[b],caps[b])==0&&loads==1);
  assert(lp_service_ensure(clients[c],caps[c])==0&&loads==1);
 }
 reset(LEGACY);assert(lp_service_ensure(store,LP_CAP_DATA)==LP_SERVICE_RESTART&&!loads);
 reset(UNKNOWN);assert(lp_service_ensure(fm,LP_CAP_INSTALL)==LP_SERVICE_RESTART&&!loads);
 reset(SHARED_BASIC);assert(lp_service_ensure(store,LP_CAP_R2_TEST)==LP_SERVICE_RESTART&&!loads);
 reset(NONE);fail=1;assert(lp_service_ensure(store,LP_CAP_DATA)==LOAD_FAIL&&loads==1);
 fail=0;assert(lp_service_ensure(fm,LP_CAP_INSTALL)==LP_SERVICE_RESTART&&loads==1);
 boot+=120;assert(lp_service_ensure(fm,LP_CAP_INSTALL)==0&&loads==2);
 assert(lp_service_ensure("ux0:data/evil.suprx",LP_CAP_DATA)<0&&loads==2);
 puts("PASS: real loader with mocked Vita IO: all six client orders, stale/legacy/media-only/future tags, capabilities, failed-load claim and new boot");
 return 0;
}
