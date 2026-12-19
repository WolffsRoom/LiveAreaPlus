#include <cassert>
#include <cstring>
#include <cstdio>
#define sceClibStrcmp strcmp
#include "../src/install/native_progress.cpp"
static uint64_t clock_us=1;
static int beginCalls,finishCalls,finishRc,aborted,held,ended;
extern "C" void lp_power_checkpoint(){}
extern "C" void lp_power_task_active(int v){held=v;}
extern "C" void fm_install_trace(const char*,int){}
extern "C" void lp_notice_prepare(uint32_t,const char*){}
extern "C" void lp_notice_before(){}
extern "C" void lp_notice_after(const uint16_t*,const uint16_t*){}
extern "C" void lp_notice_end(){++ended;}
extern "C" void lp_notice_abort(){++aborted;}
uint64_t sceKernelGetProcessTimeWide(){return clock_us;}
int sceSysmoduleIsLoaded(int){return 0;}
int sceSysmoduleLoadModule(int){return 0;}
int sceNotificationUtilProgressBegin(SceNotificationUtilProgressInitParam*){++beginCalls;return 0;}
int sceNotificationUtilProgressUpdate(SceNotificationUtilProgressUpdateParam*){return 0;}
int sceNotificationUtilProgressFinish(SceNotificationUtilProgressFinishParam*){++finishCalls;return finishRc;}
int sceNotificationUtilSendNotification(const uint16_t*){return 0;}
int main(){
 assert(!fm_native_progress_begin(1,"Test","FILEMGR01")&&held&&beginCalls==1);
 assert(!fm_native_progress_finish(0)&&!held&&!fm_native_progress_busy()&&ended==1);
 assert(!fm_native_progress_begin(2,"Cancelled extraction","FILEMGR01")&&held);
 finishRc=(int)0x801063ff;
 assert(fm_native_progress_finish(-4)==finishRc&&held&&finishCalls==2);
 for(int i=0;i<100;++i)assert(fm_native_progress_busy());assert(finishCalls==2);
 clock_us+=1000000;assert(fm_native_progress_busy()&&finishCalls==3);
 clock_us+=1000000;assert(!fm_native_progress_busy()&&finishCalls==4&&!held&&aborted==1);
 for(int i=0;i<100;++i)assert(!fm_native_progress_busy());assert(finishCalls==4);
 // No new native channel is claimed after an unknown terminal IPC failure.
 assert(fm_native_progress_begin(3,"Next job","FILEMGR01")<0&&beginCalls==2);
 assert(!fm_native_progress_finish(0)&&!held&&finishCalls==4);
 puts("PASS real progress adapter: successful finish, bounded/backed-off failed finish, releases keep-awake, no native retry loop or channel takeover");
}
