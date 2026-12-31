#include "liveareaplus/vdb_guard.h"
#include "compat/tai_file_io.h"
#include <psp2/rtc.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/stat.h>
#include <stdio.h>
static int session(LpVdbSession*s){SceRtcTick now={0};s->uptime=sceKernelGetSystemTimeWide();int r=sceRtcGetCurrentTick(&now);if(r<0||now.tick<s->uptime)return r<0?r:FM_TAI_INVALID;s->boot_seconds=(now.tick-s->uptime)/1000000ull;return 0;}
int lp_vdb_check_vita(LpVdbReport*out){LpVdbSession s={0};int r=session(&s);return r<0?r:lp_vdb_check(fm_tai_vita_io(),&s,out);}
int lp_vdb_disable_vita(LpVdbReport*out){LpVdbSession s={0};int r=session(&s);if(r<0)return r;sceIoMkdir("ux0:data",0777);sceIoMkdir("ux0:data/LiveAreaPlus",0777);char nonce[40];snprintf(nonce,sizeof(nonce),"%016llx",(unsigned long long)s.uptime);return lp_vdb_disable(fm_tai_vita_io(),&s,nonce,out);}
