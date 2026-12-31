/* GPL-3.0-or-later. Optional File Manager frame, paced on the existing heartbeat.
 * No hooks, new threads, UI objects, scans or package/notification ownership. */
#include "livearea_activity.h"
#include "livearea_cards.h"
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/sysmodule.h>
#include <psp2/appmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <string.h>
extern int sceLiveAreaUpdateFrameForTitleAsync(const char*,const char*,int,const char*,int,const char*);
extern int sceLiveAreaGetStatus(void);
static FmCardActivity state;
static volatile int gate,pending,urgent;
static uint64_t next;
static int submitted,disabled;
static uint64_t pendingAt;
static char xml[4096];
void lp_card_activity(const char*name,const char*stage,float pc,int phase,int pt){
 if(__sync_lock_test_and_set(&gate,1))return;
 state.magic=FM_CARD_MAGIC;state.phase=phase;state.pt=pt!=0;state.percent=pc>=100?100:pc>0?(unsigned)pc:0;
 sceClibSnprintf(state.title,sizeof(state.title),"%s",name?name:"");sceClibSnprintf(state.stage,sizeof(state.stage),"%s",stage?stage:"");
 __atomic_store_n(&pending,1,__ATOMIC_RELEASE);if(phase!=1)__atomic_store_n(&urgent,1,__ATOMIC_RELEASE);__sync_lock_release(&gate);
}
void lp_card_tick(void){
 if(disabled)return;
 if(submitted){int r=sceLiveAreaGetStatus();if(r==1){if(sceKernelGetProcessTimeWide()-pendingAt>15000000)disabled=1;return;}submitted=0;if(r<0){disabled=1;return;}}
 uint64_t now=sceKernelGetProcessTimeWide();if(!__atomic_load_n(&pending,__ATOMIC_ACQUIRE)||(now<next&&!__atomic_load_n(&urgent,__ATOMIC_ACQUIRE)))return;next=now+10000000;
 SceIoStat st={};int dashboard=sceIoGetstat(FM_CARD_DASHBOARD_ENABLED,&st)>=0;
 if((!dashboard&&sceIoGetstat(FM_CARD_ENABLED,&st)<0)||sceIoGetstat("ux0:app/FILEMGR01/sce_sys/livearea/contents/la_panel.png",&st)<0)return;
 FmCardActivity copy;if(__sync_lock_test_and_set(&gate,1))return;copy=state;__atomic_store_n(&urgent,0,__ATOMIC_RELEASE);__atomic_store_n(&pending,0,__ATOMIC_RELEASE);__sync_lock_release(&gate);
 if(!fm_card_activity_valid(&copy))return;
 int r=sceSysmoduleIsLoaded(SCE_SYSMODULE_LIVEAREA);if(r<0)r=sceSysmoduleLoadModule(SCE_SYSMODULE_LIVEAREA);if(r<0){disabled=1;return;}
 SceUID f=sceIoOpen(FM_CARD_ACTIVITY ".new",SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0600);if(f>=0){int n=sceIoWrite(f,&copy,sizeof(copy));sceIoClose(f);if(n==sizeof(copy)){
 sceIoRemove(FM_CARD_ACTIVITY ".previous");sceIoRename(FM_CARD_ACTIVITY,FM_CARD_ACTIVITY ".previous");
 if(sceIoRename(FM_CARD_ACTIVITY ".new",FM_CARD_ACTIVITY)<0)sceIoRename(FM_CARD_ACTIVITY ".previous",FM_CARD_ACTIVITY);
 }}
 uint64_t total=0,available=0;
 if(dashboard&&copy.phase!=1&&sceAppMgrGetDevInfo("ux0:",&total,&available)<0)total=available=0;
 int n=dashboard?fm_dashboard_activity_frame(&copy,total,available,copy.pt,xml,sizeof(xml)):fm_card_frame(3,"",0,&copy,copy.pt,xml,sizeof(xml));if(n<0)return;
 r=sceLiveAreaUpdateFrameForTitleAsync("01.00",xml,n,"ux0:app/FILEMGR01/sce_sys/livearea/contents",0,"FILEMGR01");
 if(r>=0){submitted=1;pendingAt=now;}else if((unsigned)r==0x80104001u)__atomic_store_n(&pending,1,__ATOMIC_RELEASE);else disabled=1;
}
