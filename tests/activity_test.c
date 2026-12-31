#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "card_mock.h"
static uint64_t now=100;
static int enabled=1,dashboard3,calls,writes,polls,answer=1,submit_result;
static char lastXml[4096];
uint64_t sceKernelGetProcessTimeWide(void){return now;}
int sceIoGetstat(const char*p,SceIoStat*s){memset(s,0,sizeof(*s));return strstr(p,"dashboard-v3")?(dashboard3?0:-1):strstr(p,"/enabled")?(enabled?0:-1):0;}
int sceAppMgrGetDevInfo(const char*p,uint64_t*t,uint64_t*f){assert(!strcmp(p,"ux0:"));*t=128ull<<30;*f=64ull<<30;return 0;}
int sceSysmoduleIsLoaded(int m){(void)m;return 0;}
int sceSysmoduleLoadModule(int m){(void)m;return 0;}
int sceIoOpen(const char*p,int flags,int mode){(void)p;(void)flags;(void)mode;return 1;}
int sceIoWrite(int f,const void*p,size_t n){(void)f;(void)p;writes++;return n;}
int sceIoClose(int f){(void)f;return 0;}
int sceIoRemove(const char*p){(void)p;return 0;}
int sceIoRename(const char*a,const char*b){(void)a;(void)b;return 0;}
int sceLiveAreaGetStatus(void){polls++;return answer;}
int sceLiveAreaUpdateFrameForTitleAsync(const char*v,const char*x,int n,const char*p,int type,const char*id){
 assert(!strcmp(v,"01.00")&&strstr(x,"frame3")&&n==(int)strlen(x)&&n<4096&&!strcmp(id,"FILEMGR01")&&type==0&&strstr(p,"FILEMGR01/sce_sys/livearea/contents"));snprintf(lastXml,sizeof(lastXml),"%s",x);calls++;return submit_result;
}
#include "../src/install/livearea_activity.c"
static void reset(void){memset(&state,0,sizeof(state));gate=pending=urgent=submitted=disabled=0;next=pendingAt=0;now=100;calls=writes=polls=0;answer=1;submit_result=0;enabled=1;dashboard3=0;lastXml[0]=0;}
int main(void){
 reset();enabled=0;lp_card_activity("Game","Downloading",4,1,1);lp_card_tick();assert(!calls&&!writes); // explicit opt-in
 reset();lp_card_activity("Game","Downloading",4,1,1);lp_card_tick();assert(calls==1&&writes==1&&submitted);
 lp_card_activity("Game","Downloading",8,1,1);now+=1000000;lp_card_tick();assert(calls==1&&polls==1);
 answer=0;lp_card_tick();assert(calls==1&&!submitted);now+=9000000;lp_card_tick();assert(calls==2); // 10s rate limit
 answer=0;lp_card_tick();lp_card_activity("Game","Complete",100,2,1);now+=10;lp_card_tick();assert(calls==3); // terminal is immediate
 reset();submit_result=(int)0x80104001u;lp_card_activity("Game","Downloading",4,1,1);lp_card_tick();assert(calls==1&&pending&&!disabled);now+=10000000;submit_result=0;lp_card_tick();assert(calls==2);
 reset();lp_card_activity("Game","Downloading",4,1,1);lp_card_tick();now+=16000000;lp_card_tick();assert(disabled&&calls==1);for(int i=0;i<20;i++)lp_card_tick();assert(polls==1); // no stuck IPC poll loop
 reset();submit_result=-5;lp_card_activity("Game","Downloading",4,1,1);lp_card_tick();assert(disabled);lp_card_activity("Next","Downloading",0,1,0);lp_card_tick();assert(calls==1); // native failure cannot retry forever
 reset();enabled=0;dashboard3=1;lp_card_activity("Favorite Game","Downloading",37,1,1);lp_card_tick();assert(calls==1&&strstr(lastXml,"Atividade em andamento")&&strstr(lastXml,"37%")&&strstr(lastXml,"-fm-activity"));
 answer=0;lp_card_tick();lp_card_activity("Favorite Game","Complete",100,2,1);now+=10;lp_card_tick();assert(calls==2&&strstr(lastXml,"-fm-storage")&&!strstr(lastXml,"-fm-activity"));
 reset();enabled=0;dashboard3=1;lp_card_activity("Game","Interrupted",0,3,1);lp_card_tick();assert(calls==1&&strstr(lastXml,"-fm-storage"));
 puts("PASS actual activity publisher: opt-in, FILEMGR01 scope, 10s throttle, terminal update, pending/retry, timeout and bounded native failure");
}
