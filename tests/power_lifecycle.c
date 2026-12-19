#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../src/install/service_power.c"
static uint64_t now;
static int required, registration, deleted, unregistered, ticks, traces;
static int wake_after;
static unsigned last_trace;
int sceKernelCreateCallback(const char*n,int a,int(*cb)(int,int,int,void*),void*p){(void)n;(void)a;(void)cb;(void)p;return 7;}
int scePowerRegisterCallback(int id){assert(id==7);return registration;}
int scePowerUnregisterCallback(int id){assert(id==7);++unregistered;return 0;}
int sceKernelDeleteCallback(int id){assert(id==7);++deleted;return 0;}
int scePowerIsSuspendRequired(void){return required;}
uint64_t sceKernelGetSystemTimeWide(void){return now;}
int sceKernelCheckCallback(void){return 0;}
int sceKernelPowerTick(int kind){assert(kind==SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);++ticks;return 0;}
int sceKernelDelayThreadCB(unsigned us){
 now+=us;
 if(wake_after&&!--wake_after){required=0;power_event(0,1,SCE_POWER_CB_SYSTEM_RESUME,0);}
 return 0;
}
void fm_install_trace(const char*s,int v){(void)s;++traces;last_trace=(unsigned)v;}
static void reset(void){state=ready_at=events=task_active=0;required=registration=deleted=unregistered=ticks=traces=wake_after=0;now=0;callback=-1;}
int main(void){
 reset();assert(lp_power_init()==0&&callback==7);
 power_event(0,1,SCE_POWER_CB_APP_SUSPEND,0);assert(lp_power_available());
 power_event(0,1,SCE_POWER_CB_AFTER_SYSTEM_RESUME,0);assert(lp_power_available());
 lp_power_checkpoint();assert(!ticks);lp_power_task_active(1);lp_power_checkpoint();assert(ticks==1);
 /* APP lifecycle and display events do not suspend downloads/installs. */
 power_event(0,1,SCE_POWER_CB_APP_RESUMING|SCE_POWER_CB_APP_RESUME|SCE_POWER_CB_UNK_0x100000,0);
 assert(lp_power_available());
 power_event(0,1,SCE_POWER_CB_SYSTEM_SUSPEND,0);assert(!lp_power_available());
 lp_power_trace_pending();assert(!traces);
 power_event(0,1,SCE_POWER_CB_SYSTEM_RESUMING,0);assert(!lp_power_available());
 now=10000000;power_event(0,1,SCE_POWER_CB_SYSTEM_RESUME,0);assert(!lp_power_available());
 now+=1999999;assert(!lp_power_available());now++;assert(lp_power_available());
 lp_power_trace_pending();assert(traces==1&&(last_trace&SCE_POWER_CB_SYSTEM_RESUME));lp_power_trace_pending();assert(traces==1);
 lp_power_task_active(0);lp_power_checkpoint();assert(ticks==1);
 /* A second suspend during settling wins over an expired deadline. */
 power_event(0,1,SCE_POWER_CB_SYSTEM_RESUME,0);power_event(0,1,SCE_POWER_CB_SYSTEM_SUSPEND,0);now+=3000000;assert(!lp_power_available());
 wake_after=2;lp_power_checkpoint();assert(lp_power_available());
 /* Low 32-bit microsecond wrap is handled with a signed delta. */
 now=UINT32_MAX-1000000u;power_event(0,1,SCE_POWER_CB_SYSTEM_RESUME,0);assert(!lp_power_available());now+=2000000;assert(lp_power_available());
 required=1;assert(!lp_power_available());required=0;
 lp_power_term();assert(deleted==1&&unregistered==1);
 reset();registration=-123;assert(lp_power_init()==-123&&callback==-1&&deleted==1);lp_power_term();assert(deleted==1&&!unregistered);
 puts("PASS service power: lock/app switching continue; actual suspend gates work; resume delay, re-suspend, timer wrap, keep-awake only during tasks, callback failure cleanup");
}
