#include "livearea_activity.h"
// GPL-3.0-or-later. Native notification ABI corrections documented by
// Breezyslasher/playstation-shell-companion, vita/plugin/main.cpp:
// Begin reads0x570 bytes, callback0x4e8, cancel question0x4f0.
#include "native_progress.h"
#include "service_power.h"
#include "native_notification.h"
#include "native_queue.h"
#include "liveareaplus/data_job.h"

#include <psp2/kernel/clib.h>

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/notificationutil.h>
#include <psp2/sysmodule.h>
#include <psp2/appmgr.h>
#include <psp2/io/stat.h>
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
static int finishResult, finishError;
static unsigned finishAttempts;
static uint64_t finishRetryAt;
static uint32_t currentToken;
static volatile int cancelled;
static char title[128];
static char currentTitleId[12];
static uint64_t updated;
static float lastPercent = -1;
static int use_pt=1,download_notice;
void fm_native_progress_language(int pt){use_pt=pt;}
const char*fm_native_progress_text(const char*pt,const char*en){return use_pt?pt:en;}

// Kept as diagnostic compatibility symbols. Metadata attribution now uses
// only SceLsdb's exact-row masked update; no owner-lookup hook is installed.
int fm_native_progress_icon_hook(){return -1;}
int fm_native_progress_icon_applied(){return 0;}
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
// Native notification callbacks are live only while this channel is active.
// The shared service still follows its existing boot-scoped loading policy.
int fm_native_progress_can_unload() { return !live; }
int fm_native_progress_matches(uint32_t token) {
  return live && currentToken == token;
}
int fm_native_progress_cancelled() { return cancelled; }
static int begin_notice(uint32_t token,const char *name,const char *titleid,const char *fallback,int is_download) {
  lp_power_checkpoint();
  if (live && finishing)
    fm_native_progress_finish(finishResult);
  if (live)
    return currentToken == token ? 0 : (int)0x80010010;
  cancelled=0;
  lp_power_task_active(1);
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
  text(p.text.sub,63,is_download==2?fm_native_progress_text("Preparando extração...","Preparing extraction..."):is_download?fm_native_progress_text("Preparando download...","Preparing download..."):fm_native_progress_text("Preparando instalação...","Preparing installation..."));
  text(p.question,64,fm_native_progress_text("Cancelar processamento?","Cancel processing?"));
  p.callback = (uint32_t)(uintptr_t)&event;
  if(!is_download){char scoped[160];sceClibSnprintf(scoped,sizeof(scoped),"%s (%s)",fm_native_progress_text("Preparando instalação...","Preparing installation..."),titleid);text(p.text.sub,63,scoped);}
  lp_notice_prepare(token,lp_data_icon_title_valid(titleid)?titleid:fallback);
  lp_notice_before();
  int r = sceNotificationUtilProgressBegin(
      reinterpret_cast<SceNotificationUtilProgressInitParam *>(&p));
  fm_install_trace("progress-native-begin", r);
  if (r < 0) {
      unavailable = true;
    return r;
  }
  lp_notice_after(p.text.title,p.text.sub);
  finishAttempts = 0; finishRetryAt = 0; finishError = 0;
  live = true;
  lp_power_task_active(1);
  currentToken = token;
  cancelled = 0;
  lastPercent = -1;
  updated = 0;
  sceClibSnprintf(title, sizeof(title), "%s", name);
  sceClibSnprintf(currentTitleId, sizeof(currentTitleId), "%s", titleid);
  lp_card_activity(name,fm_native_progress_text("Preparando...","Preparing..."),0,1,use_pt);
  return 0;
}
int fm_native_extract_begin(uint32_t token,const char*name){return begin_notice(token,name,"FILEMGR01","FILEMGR01",2);}
int fm_native_progress_begin(uint32_t token,const char *name,const char *titleid){
  fm_native_progress_language(1);
  return begin_notice(token,name,titleid,"FILEMGR01",0);
}
int lp_native_download_begin(uint32_t token,const char *name,const char *target,const char *owner){
  return begin_notice(token,name,lp_data_icon_title_valid(target)?target:owner,owner,1);
}
int fm_native_status_notice(const char *titleid,const char *name,const char *message) {
  lp_power_checkpoint();
  if (unavailable) return (int)0x80010016;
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
  int r=sceNotificationUtilSendNotification(packet);
  fm_install_trace("literal-notification",r);
  return r;
}
int fm_native_progress_update(float percent, const char *stage) {
  lp_power_checkpoint();
  if (!live)
    return (int)0x80010016;
  if(cancelled)return (int)0x80010004;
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
  lp_notice_before();
  int r = sceNotificationUtilProgressUpdate(&p);
  if(r>=0)lp_notice_after(p.notificationText,p.notificationSubText);
  if (r < 0)
    fm_install_trace("progress-native-update", r);
  lp_card_activity(title,stage,percent,1,use_pt);
  updated = now;
  lastPercent = percent;
  return r;
}
int fm_native_progress_finish(int result) {
  lp_power_checkpoint();
  if (!live) { lp_power_task_active(0); return 0; }
  // Event 0 is cancellation by our own native channel. Shell has retired that
  // progress item: do not finish it again, or poison subsequent jobs for a boot.
  // Unknown IPC failures retain the existing bounded, fail-closed behavior.
  if(cancelled&&result<0){
    fm_install_trace("progress-native-cancel-ack",result);
    lp_notice_abort();live=false;finishing=false;cancelled=0;currentToken=0;
    finishAttempts=0;finishRetryAt=0;lp_power_task_active(0);return 0;
  }
  if (finishing && sceKernelGetProcessTimeWide() < finishRetryAt) return finishError;
  finishing = true;
  finishResult = result;
  lp_card_activity(title,result>=0?fm_native_progress_text("Concluído","Complete"):fm_native_progress_text("Interrompido","Interrupted"),result>=0?100:0,result>=0?2:3,use_pt);
  SceNotificationUtilProgressFinishParam p = {};
  text(p.notificationText, 63, title);
  text(p.notificationSubText, 63,
       result==LP_DATA_PAUSE_RESULT?fm_native_progress_text("Download pausado","Download paused"):result>=0?(download_notice==2?fm_native_progress_text("Extração concluída","Extraction complete"):download_notice?fm_native_progress_text("Download concluído","Download complete"):fm_native_progress_text("Instalação concluída","Installation complete")):fm_native_progress_text("Processamento interrompido","Processing interrupted"));
  lp_notice_before();
  int r = sceNotificationUtilProgressFinish(&p);
  if(r>=0){lp_notice_after(p.notificationText,p.notificationSubText);lp_notice_end();}
  fm_install_trace("progress-native-finish", r);
  if (r < 0) {
    finishError = r; finishRetryAt = sceKernelGetProcessTimeWide() + 1000000ull;
    if (++finishAttempts >= 3) {
      // The Shell may have cancelled/retired this channel. Never keep issuing
      // native IPC indefinitely or prevent sleep after the durable job ended.
      lp_notice_abort(); unavailable = true; live = false; finishing = false;
      cancelled = 0; lp_power_task_active(0);
      fm_install_trace("progress-finish-abandoned", r);
    }
  }
  if (r >= 0) {
    live = false;
    lp_power_task_active(0);
    cancelled = 0;
    finishing = false;
  }
  return r;
}
