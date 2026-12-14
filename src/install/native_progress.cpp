// GPL-3.0-or-later. Native notification ABI corrections documented by
// Breezyslasher/playstation-shell-companion, vita/plugin/main.cpp:
// Begin reads0x570 bytes, callback0x4e8, cancel question0x4f0.
#include "native_progress.h"
#include "native_queue.h"
#include "liveareaplus/data_job.h"

#include <psp2/kernel/clib.h>

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/notificationutil.h>
#include <psp2/sysmodule.h>
#include <psp2/appmgr.h>
#include <psp2/io/stat.h>
#include <taihen.h>
#include <stddef.h>
struct NoticeText {
  uint16_t title[63];
  int16_t z0;
  uint16_t sub[63];
  int16_t z1;
};
struct NoticeBegin {
  NoticeText text;
  uint8_t reserved[0x3e8];
  uint32_t callback;
  uint32_t zero;
  uint16_t question[64];
};
static_assert(sizeof(NoticeText) == 0x100, "notification text ABI");
static_assert(offsetof(NoticeBegin, callback) == 0x4e8, "native callback ABI");
static_assert(sizeof(NoticeBegin) == 0x570, "native Begin read size");
static volatile int live;
static bool unavailable, finishing;
static int finishResult;
static uint32_t currentToken;
static volatile int cancelled;
static char title[128];
static char currentTitleId[12];
static uint64_t updated;
static float lastPercent = -1;
static int use_pt=1,download_notice;
void fm_native_progress_language(int pt){use_pt=pt;}
const char*fm_native_progress_text(const char*pt,const char*en){return use_pt?pt:en;}

// SceNotificationUtil runs for Shell, so its owner lookup normally names Shell
// and has no app icon. Answer only our one-shot lookup for this exact process.
static tai_hook_ref_t ownerRef;
static SceUID ownerHook=-1;
static bool ownerAttempted;
static volatile int ownerGate,ownerPending,ownerObserved,ownerApplied;
static int ownerPid;
static uint64_t ownerStarted;
static char ownerTitle[12];
int fm_native_progress_icon_hook(){return ownerHook;}
int fm_native_progress_icon_applied(){return ownerApplied;}
static int notificationOwner(int appId,uint8_t *status) {
  _tai_hook_user *entry=(_tai_hook_user *)ownerRef;
  _tai_hook_user *next=(_tai_hook_user *)entry->next;
  typedef int (*Original)(int,uint8_t *);
  const int original=((Original)(next?next->func:entry->old))(appId,status);
  if(!status || !ownerPending)return original;
  // Never redirect a real game's lookup, even during our notification window.
  if(original>=0 && status[0x70]==0 && status[0x0c] && sceClibStrncmp((char*)status+0x0c,"NPXS",4))return original;
  if(__sync_lock_test_and_set(&ownerGate,1))return original;
  const bool current=ownerPending && sceKernelGetProcessTimeWide()-ownerStarted<1000000ull;
  if(!current)ownerPending=0;
  __sync_lock_release(&ownerGate);
  if(!current)return original;
  int pid=sceAppMgrGetProcessIdByAppIdForShell(appId);
  ownerPid=pid;ownerObserved=1;
  if(pid<=0 || pid!=sceKernelGetProcessId())return original;
  if(__sync_lock_test_and_set(&ownerGate,1))return original;
  int result=original;
  if(ownerPending && sceKernelGetProcessTimeWide()-ownerStarted<1000000ull) {
    if(original<0)sceClibMemset(status,0,0x80);
    sceClibMemcpy(status+0x0c,ownerTitle,10);
    status[0x70]=0;ownerPending=0;ownerApplied=1;result=0;
  } else ownerPending=0;
  __sync_lock_release(&ownerGate);
  return result;
}
static void prepareOwner(const char *titleid,const char *fallback) {
  if(!ownerAttempted) {
    ownerAttempted=true;
    ownerHook=taiHookFunctionImport(&ownerRef,"SceShell",0xA6605D6Fu,0x47958DE5u,(const void*)notificationOwner);
    fm_install_trace("notice-owner-hook",ownerHook);
  }
  if(ownerHook<0)return;
  if(!lp_data_icon_title_valid(titleid)||!lp_data_icon_title_valid(fallback))return;
  char path[96],selected[12];SceIoStat st={};
  sceClibSnprintf(path,sizeof(path),"ux0:app/%s/sce_sys/icon0.png",titleid);
  if(sceIoGetstat(path,&st)>=0&&SCE_S_ISREG(st.st_mode))sceClibSnprintf(selected,sizeof(selected),"%s",titleid);
  else{sceClibSnprintf(path,sizeof(path),"ux0:app/%s/sce_sys/icon0.png",fallback);if(sceIoGetstat(path,&st)<0||!SCE_S_ISREG(st.st_mode))return;sceClibSnprintf(selected,sizeof(selected),"%s",fallback);}
  while(__sync_lock_test_and_set(&ownerGate,1))sceKernelDelayThread(100);
  sceClibMemcpy(ownerTitle,selected,sizeof(ownerTitle));
  ownerStarted=sceKernelGetProcessTimeWide();ownerObserved=ownerApplied=0;ownerPending=1;
  __sync_lock_release(&ownerGate);
}
static void reportOwner() {
  if(ownerObserved) {
    ownerObserved=0;fm_install_trace("notice-owner-pid",ownerPid);
    fm_install_trace("notice-owner-applied",ownerApplied);
  }
}
/* Bounded UTF-8 to UTF-16 conversion without PAF C++ headers. */
static size_t append_text(uint16_t*out,size_t cap,const char*in){
 size_t n=0;const unsigned char*p=(const unsigned char*)in;
 while(*p&&n+1<cap){
  uint32_t cp=*p++;unsigned extra=0;uint32_t min=0;
  if(cp<0x80){}
  else if(cp>=0xc2&&cp<=0xdf){cp&=31;extra=1;min=0x80;}
  else if(cp>=0xe0&&cp<=0xef){cp&=15;extra=2;min=0x800;}
  else if(cp>=0xf0&&cp<=0xf4){cp&=7;extra=3;min=0x10000;}
  else cp=0xfffd;
  bool valid=true;
  for(unsigned i=0;i<extra;i++){if((*p&0xc0)!=0x80){valid=false;break;}cp=(cp<<6)|(*p++&63);}
  if(!valid||cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))cp=0xfffd;
  if(cp>=0x10000){if(n+2>=cap)break;cp-=0x10000;out[n++]=(uint16_t)(0xd800+(cp>>10));out[n++]=(uint16_t)(0xdc00+(cp&1023));}
  else out[n++]=(uint16_t)cp;
 }
 if(cap)out[n]=0;return n;
}
static void text(uint16_t*out,size_t cap,const char*in){append_text(out,cap,in);}
static void event(int id) {
  if (id == 0)
    __sync_lock_test_and_set(&cancelled, 1);
}
int fm_native_progress_busy() { if(live&&finishing)fm_native_progress_finish(finishResult);return live ? 1 : 0; }
// A taiHEN callback can still be executing after hook release. Keep this small
// resident component for the boot instead of unloading callback code into Shell.
int fm_native_progress_can_unload() { return !live && ownerHook<0; }
int fm_native_progress_matches(uint32_t token) {
  return live && currentToken == token;
}
int fm_native_progress_cancelled() { return cancelled; }
static int begin_notice(uint32_t token,const char *name,const char *titleid,const char *fallback,int is_download) {
  if (live && finishing)
    fm_native_progress_finish(finishResult);
  if (live)
    return currentToken == token ? 0 : (int)0x80010010;
  cancelled=0;
  if (unavailable)
    return (int)0x80010016;
  if (sceSysmoduleIsLoaded(SCE_SYSMODULE_NOTIFICATION_UTIL) < 0) {
    int r = sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL);
    fm_install_trace("progress-load-module", r);
    if (r < 0) {
      unavailable = true;
      return r;
    }
  }
  NoticeBegin p = {};
  text(p.text.title, 63, name);
  download_notice=is_download;
  text(p.text.sub,63,is_download?fm_native_progress_text("Preparando download...","Preparing download..."):fm_native_progress_text("Preparando instalação...","Preparing installation..."));
  text(p.question,64,fm_native_progress_text("Cancelar processamento?","Cancel processing?"));
  p.callback = (uint32_t)(uintptr_t)&event;
  prepareOwner(titleid,fallback);
  int r = sceNotificationUtilProgressBegin(
      reinterpret_cast<SceNotificationUtilProgressInitParam *>(&p));
  ownerPending=0;
  fm_install_trace("progress-native-begin", r);
  if (r < 0) {
    ownerPending=0;
    unavailable = true;
    return r;
  }
  live = true;
  currentToken = token;
  cancelled = 0;
  lastPercent = -1;
  updated = 0;
  sceClibSnprintf(title, sizeof(title), "%s", name);
  sceClibSnprintf(currentTitleId, sizeof(currentTitleId), "%s", titleid);
  return 0;
}
int fm_native_progress_begin(uint32_t token,const char *name,const char *titleid){
  fm_native_progress_language(1);
  return begin_notice(token,name,titleid,"FILEMGR01",0);
}
int lp_native_download_begin(uint32_t token,const char *name,const char *target,const char *owner){
  return begin_notice(token,name,lp_data_icon_title_valid(target)?target:owner,owner,1);
}
int fm_native_status_notice(const char *titleid,const char *name,const char *message) {
  // ProgressFinish owns the terminal notice for this exact app. Other apps
  // (for example a concurrent native download) retain their own notification.
  if(live && !sceClibStrcmp(currentTitleId,titleid))return 0;
  if(sceSysmoduleIsLoaded(SCE_SYSMODULE_NOTIFICATION_UTIL)<0) {
    int r=sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL);
    if(r<0){fm_install_trace("notice-load-module",r);return r;}
  }
  // The public API requires a zero-filled0x410-byte UTF-16 input packet.
  // It creates the supported user-text event, without guessed LSDB message IDs.
  uint16_t packet[0x410/sizeof(uint16_t)]={};
  size_t n=append_text(packet,0x200,name);
  if(n+2<0x200){packet[n++]=10;append_text(packet+n,0x200-n,message);}
  prepareOwner(titleid,"FILEMGR01");
  int r=sceNotificationUtilSendNotification(packet);
  ownerPending=0;
  fm_install_trace("literal-notification",r);
  return r;
}
int fm_native_progress_update(float percent, const char *stage) {
  reportOwner();
  if (!live)
    return (int)0x80010016;
  uint64_t now = sceKernelGetProcessTimeWide();
  if (percent < 0)
    percent = 0;
  if (percent > 100)
    percent = 100;
  if (percent == lastPercent && now - updated < 1000000)
    return 0;
  SceNotificationUtilProgressUpdateParam p = {};
  text(p.notificationText, 63, title);
  text(p.notificationSubText, 63, stage);
  p.targetProgress = percent;
  int r = sceNotificationUtilProgressUpdate(&p);
  if (r < 0)
    fm_install_trace("progress-native-update", r);
  updated = now;
  lastPercent = percent;
  return r;
}
int fm_native_progress_finish(int result) {
  reportOwner();
  if (!live)
    return 0;
  finishing = true;
  finishResult = result;
  SceNotificationUtilProgressFinishParam p = {};
  text(p.notificationText, 63, title);
  text(p.notificationSubText, 63,
       result==LP_DATA_PAUSE_RESULT?fm_native_progress_text("Download pausado","Download paused"):result>=0?(download_notice?fm_native_progress_text("Download concluído","Download complete"):fm_native_progress_text("Instalação concluída","Installation complete")):fm_native_progress_text("Processamento interrompido","Processing interrupted"));
  int r = sceNotificationUtilProgressFinish(&p);
  fm_install_trace("progress-native-finish", r);
  if (r >= 0) {
    live = false;
    cancelled = 0;
    finishing = false;
  }
  return r;
}
