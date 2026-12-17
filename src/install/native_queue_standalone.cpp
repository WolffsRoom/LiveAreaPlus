// Standalone local promotion support, derived from BetterHomebrewBrowser / bgvpk.
// GPL-3.0-or-later. No native download interception or loopback server.
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/appmgr.h>
#include <psp2/sysmodule.h>
#include <string.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/modulemgr.h>
#include <taihen.h>
#include "core/install_queue.h"
#include "native_queue.h"
#include "native_extract.h"

extern "C" int sceAppMgrGetStatusByName(const char *, void *);
extern "C" int sceAppMgrQuitApp(SceUID);
extern "C" void *sce_paf_malloc(size_t);
extern "C" void sce_paf_free(void *);
static SceUID gate=-1,dispatchGate=-1;

void fm_native_release_app(const char *titleid)
{
    uint32_t status[32] = {};
    int result = sceAppMgrGetStatusByName(titleid, status);
    fm_install_trace("target-app-status", result);
    if (result >= 0) {
        // A process can have exited while AppMgr still retains its app record.
        // Match BHBB's promoter: release that record before PromotePkgWithRif.
        result = sceAppMgrQuitApp((SceUID)status[0x30 / 4]);
        fm_install_trace("quit-target-app", result);
    }
}
void fm_native_budget_sample(const char *stage){
    SceAppMgrBudgetInfo info={};info.size=sizeof(info);
    int result=sceAppMgrGetBudgetInfo(&info);fm_install_trace(stage,result);
    if(result>=0){fm_install_trace("shell-free-main",info.free_user_rw);fm_install_trace("shell-free-phycont",info.free_phycont_mem);}
}

int fm_native_install_lock() { return sceKernelLockMutex(gate, 1, nullptr); }
void fm_native_install_unlock() { sceKernelUnlockMutex(gate, 1); }
// Only the executable being replaced must leave memory during self-update.
// Other games/apps are left to the platform's own installation policy.
int fm_native_self_update_wait(const char *titleid){
    if(!titleid||strcmp(titleid,FM_BG_APP_TITLEID))return 0;
    SceUID pid=-1;int result=sceAppMgrGetIdByName(&pid,FM_BG_APP_TITLEID);
    if(result<0)return (uint32_t)result==0x80802012u?0:result;
    return pid>0?1:(int)0x80010016;
}
int fm_native_process_present(int pid) {
    if (pid <= 0) return (int)0x80010016;
    // The game-app list can omit native/system utilities. Absence from that
    // list is not evidence that the producer exited: cleaning its PREPARING
    // tree then races the producer's metadata validation and publication.
    SceUID current=-1;
    int result=sceAppMgrGetIdByName(&current,FM_BG_APP_TITLEID);
    if(result>=0 && current==pid)return 1;
    if(result<0 && (uint32_t)result!=0x80802012u)return result;
    char name[32]={};
    result=sceAppMgrGetNameById(pid,name);
    if(result<0)return (uint32_t)result==0x80802012u?0:result;
    if(!name[0] || sceClibStrnlen(name,sizeof(name))==sizeof(name))return (int)0x80010016;
    current=-1;result=sceAppMgrGetIdByName(&current,name);
    if(result<0)return (uint32_t)result==0x80802012u?0:result;
    return current==pid?1:0;
}

int fm_native_queue_init_local()
{
    // Reciprocal ownership guard: LP may have started before this helper was
    // requested. Until a delegation adapter exists, never add competing hooks.
    tai_module_info_t unified = {};
    unified.size = sizeof(unified);
    if (taiGetModuleInfo("LiveAreaPlus", &unified) >= 0){fm_install_trace("conflict-legacy-LiveAreaPlus",unified.modid);return (int)0x80010010;}
    unified.size=sizeof(unified);
    if(taiGetModuleInfo("FMBackgroundInstaller7",&unified)>=0 || taiGetModuleInfo("FMBackgroundInstaller8",&unified)>=0)
        return (int)0x80010010; // Reboot rather than run two promoters.
    // A missing/delayed heartbeat is not proof that a consumer disappeared.
    // The module manager has registered this image before its entry point.
    SceUID modules[512];SceSize count=512;bool sawSelf=false;
    SceUID self=sceKernelGetModuleIdByAddr((void*)(uintptr_t)&fm_native_queue_init_local);
    if(self<0||sceKernelGetModuleList(0xff,modules,&count)<0||count>=512)return (int)0x80010010;
    for(SceSize i=0;i<count;i++){
        if(modules[i]==self){sawSelf=true;continue;}
        SceKernelModuleInfo loaded={};loaded.size=sizeof(loaded);
        if(sceKernelGetModuleInfo(modules[i],&loaded)<0)return (int)0x80010010;
        if(!sceClibStrncmp(loaded.module_name,"FMBackgroundInstaller9",sizeof(loaded.module_name))||
           !sceClibStrncmp(loaded.module_name,"WolffsDownloadService",sizeof(loaded.module_name))||
           !sceClibStrncmp(loaded.module_name,"LiveAreaPlus",sizeof(loaded.module_name))){fm_install_trace("conflict-resident",modules[i]);return (int)0x80010010;}
    }
    if(!sawSelf)return (int)0x80010010;
    tai_module_info_t info = {};
    info.size = sizeof(info);
    int result = taiGetModuleInfo("SceShell", &info);
    fm_install_trace("init-shell-info", result);
    if (result < 0) return result;
    // Retail 3.65 only. Never patch offsets on the basis of spoofed settings.
    if (info.module_nid != 0x5549bf1f) return (int)0x80010013;
    gate = sceKernelCreateMutex("FM::NativeInstallGate", 0, 0, nullptr);
    fm_install_trace("init-install-mutex", gate);
    if (gate < 0) return gate;
    dispatchGate = sceKernelCreateMutex("FM::NativeQueueDispatch", 0, 0, nullptr);
    fm_install_trace("init-dispatch-mutex", dispatchGate);
    if (dispatchGate < 0) { result = dispatchGate; fm_native_queue_stop(); return result; }
    fm_install_trace("standalone-local-no-hooks",0);
    return 0;
}

int fm_native_queue_stop(){
 if(gate>=0){sceKernelDeleteMutex(gate);gate=-1;}
 if(dispatchGate>=0){sceKernelDeleteMutex(dispatchGate);dispatchGate=-1;}
 return 0;
}
