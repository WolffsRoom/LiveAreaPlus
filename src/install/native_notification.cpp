// GPL-3.0-or-later. Masked metadata update for this broker's native channel.
// SceLsdb ABI: https://docs.vitasdk.org/lsdb_8h_source.html (FW 3.60/3.65).
// No hook, notification insertion/deletion, AppDB open/close or raw SQL writes.
#include "native_notification.h"
#include "service_power.h"
#include "notification_identity.h"
#include "native_queue.h"
#include "liveareaplus/data_job.h"
#include "core/install_queue.h"
#include "core/background_zip.h"
#include <psp2/types.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <stddef.h>
#include <string.h>
extern "C" void *sce_paf_malloc(size_t);
extern "C" void sce_paf_free(void*);
namespace {
// Standalone output strings own nonempty PAF buffers. The public input ref is
// a non-owning view of our stack record; no returned shared objects are used.
struct Str {char*data;uint32_t length,reserved;};
struct Db {void*flag;};
struct Event {
 Str owner,item;int64_t row,message;uint32_t action;uint8_t fresh,popup,pad[2];
 Str icon;void*icon_data;uint32_t icon_size;Str args[9],title,description;
 uint32_t mode;Str target,argument,time;int32_t sound;float volume;uint32_t hash,action_high;
};
struct Ref {Event*object;void*control;};
#if UINTPTR_MAX == UINT32_MAX
static_assert(sizeof(Str)==12,"SceLsdb string ABI");
static_assert(sizeof(Event)==0x100,"SceLsdb NewEvent ABI");
static_assert(offsetof(Event,icon)==0x30&&offsetof(Event,target)==0xcc,"metadata field ABI");
#endif
extern "C" int sceLsdbNewEventDatabaseOpen(Db*);
extern "C" int sceLsdbNewEventDatabaseClose(Db*);
extern "C" int sceLsdbGetNewEvent(Db*,Event*);
extern "C" int sceLsdbUpdateNewEvents(const Ref*,uint32_t,uint32_t);
struct Binding {uint32_t token;char target[12],icon[192],title[256],stage[256],observed_stage[256];uint16_t native_title[64],native_stage[64];int64_t row,before;uint32_t before_hash;bool enabled,was_bound,pending,ending;uint64_t pending_since;};
Binding binding={};
const uint32_t mask_icon=1u|2u,mask_execution=0x40u,mask_popup=0x400u;
void clear(Str&s){if(s.length&&s.data)sce_paf_free(s.data);s={};}
int set(Str&s,const char*p){size_t n=p?strlen(p):0;if(n>1024)return -1;if(!n){clear(s);return 0;}char*b=(char*)sce_paf_malloc(n+1);if(!b)return -1;memcpy(b,p,n);b[n]=0;clear(s);s.data=b;s.length=n;return 0;}
void clear(Event&e){clear(e.owner);clear(e.item);clear(e.icon);for(auto&a:e.args)clear(a);clear(e.title);clear(e.description);clear(e.target);clear(e.argument);clear(e.time);}
LpNoticeCandidate candidate(const Event&e){return {e.row,e.hash,e.owner.data,e.item.data,e.title.data,e.description.data};}
class Read {
 Db db={};bool opened=false;
public:
 Event event={};int result=-1;
 Read(int64_t row=0){
  lp_power_checkpoint();
  result=sceLsdbNewEventDatabaseOpen(&db);if(result<0)return;opened=true;
  event.row=row;if(!row&&(set(event.owner,"NPXS19999")<0||set(event.item,"g00")<0))return;
  result=sceLsdbGetNewEvent(&db,&event);
 }
 ~Read(){clear(event);if(opened)sceLsdbNewEventDatabaseClose(&db);}
};
void utf8(char*out,size_t cap,const uint16_t*in){size_t n=0;for(size_t i=0;in&&in[i]&&i<63;++i){uint32_t c=in[i];if(c>=0xd800&&c<=0xdbff&&i+1<63&&in[i+1]>=0xdc00&&in[i+1]<=0xdfff)c=0x10000+((c-0xd800)<<10)+(in[++i]-0xdc00);else if(c>=0xd800&&c<=0xdfff)c=0xfffd;unsigned z=c<128?1:c<2048?2:c<65536?3:4;if(n+z>=cap)break;if(z==1)out[n++]=c;else{out[n++]=(z==2?0xc0:z==3?0xe0:0xf0)|(c>>(6*(z-1)));for(unsigned k=z-1;k;--k)out[n++]=0x80|((c>>(6*(k-1)))&63);}}out[n]=0;}
int regular(const char*p){SceIoStat s={};return sceIoGetstat(p,&s)>=0&&SCE_S_ISREG(s.st_mode)&&s.st_size>=33&&s.st_size<=512*1024;}
int read_all(const char*p,unsigned char**out,size_t*n){SceIoStat s={};if(sceIoGetstat(p,&s)<0||!SCE_S_ISREG(s.st_mode)||s.st_size<33||s.st_size>512*1024)return -1;SceUID fd=sceIoOpen(p,SCE_O_RDONLY,0);if(fd<0)return fd;auto*b=(unsigned char*)sce_paf_malloc(s.st_size);if(!b){sceIoClose(fd);return -1;}size_t at=0;int r=0;while(at<(size_t)s.st_size){int got=sceIoRead(fd,b+at,s.st_size-at);if(got<=0){r=-1;break;}at+=got;}char extra;if(!r&&sceIoRead(fd,&extra,1)!=0)r=-1;sceIoClose(fd);if(r<0){sce_paf_free(b);return r;}*out=b;*n=at;return 0;}
uint32_t be32(const unsigned char*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
int png(const unsigned char*b,size_t n){
 const unsigned char sig[]={137,80,78,71,13,10,26,10};if(n<33||memcmp(b,sig,8)||be32(b+8)!=13||memcmp(b+12,"IHDR",4)||be32(b+16)!=128||be32(b+20)!=128||b[24]!=8)return 0;
 if(b[25]!=0&&b[25]!=2&&b[25]!=3&&b[25]!=4&&b[25]!=6)return 0;bool data=false;
 for(size_t pos=8;pos+12<=n;){uint32_t z=be32(b+pos);if(z>n-pos-12)return 0;if(fm_zip_crc32(0,b+pos+4,z+4)!=be32(b+pos+8+z))return 0;
  if(!memcmp(b+pos+4,"IDAT",4))data=true;if(!memcmp(b+pos+4,"IEND",4))return z==0&&data&&pos+12==n;pos+=z+12;}
 return 0;
}
void cache_icon(){
 char installed[96],source[256],temp[224];sceClibSnprintf(installed,sizeof(installed),"ux0:app/%s/sce_sys/icon0.png",binding.target);
 char folder[192];fm_queue_path(folder,sizeof(folder),binding.token,"package");sceClibSnprintf(source,sizeof(source),"%s/sce_sys/icon0.png",folder);
 bool custom=false;
 if(!regular(source)){sceClibSnprintf(source,sizeof(source),LP_DATA_ROOT "/%08x/notification.png",binding.token);custom=regular(source);}
 if(!custom&&!regular(source))sceClibSnprintf(source,sizeof(source),"%s",installed);
 unsigned char*b=NULL;size_t n=0;
 if(read_all(source,&b,&n)<0||!png(b,n)){
  if(b)sce_paf_free(b);b=NULL;n=0;custom=false;sceClibSnprintf(source,sizeof(source),"%s",installed);
  if(read_all(source,&b,&n)<0||!png(b,n)){if(b)sce_paf_free(b);return;}
 }
 const char*root="ux0:data/LiveAreaPlusService/icons";sceIoMkdir(root,0777);
 // One persistent icon per app. A bounded cache never removes another title's
 // history icon; when full, an installed title's own stable path is used.
 if(custom)sceClibSnprintf(binding.icon,sizeof(binding.icon),"%s/download-%08x.png",root,binding.token);else sceClibSnprintf(binding.icon,sizeof(binding.icon),"%s/%s.png",root,binding.target);
 if(!regular(binding.icon)){unsigned count=0;SceUID dir=sceIoDopen(root);if(dir>=0){SceIoDirent e={};while(sceIoDread(dir,&e)>0)if(SCE_S_ISREG(e.d_stat.st_mode))++count;sceIoDclose(dir);}if(count>=64){const char*fallback=regular(installed)?installed:source;if(strlen(fallback)<sizeof(binding.icon))sceClibSnprintf(binding.icon,sizeof(binding.icon),"%s",fallback);else binding.icon[0]=0;sce_paf_free(b);return;}}
 sceClibSnprintf(temp,sizeof(temp),"%s.%08x.tmp",binding.icon,binding.token);
 SceUID fd=sceIoOpen(temp,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0600);if(fd<0){binding.icon[0]=0;sce_paf_free(b);return;}
 size_t at=0;while(at<n){int w=sceIoWrite(fd,b+at,n-at);if(w<=0)break;at+=w;}int closed=sceIoClose(fd);sce_paf_free(b);
 if(at!=n||closed<0){sceIoRemove(temp);binding.icon[0]=0;return;}
 int r=sceIoRename(temp,binding.icon);if(r<0&&regular(binding.icon)){sceIoRemove(binding.icon);r=sceIoRename(temp,binding.icon);}if(r<0){sceIoRemove(temp);binding.icon[0]=0;}
}
void apply(Event&e){
 lp_power_checkpoint();
 // A metadata refresh must not enqueue the popup for this same row again.
 // Clear only popup sequencing; leave unread state, message and action intact.
 e.popup=0;
 uint32_t mask=mask_execution|mask_popup;e.mode=0; // ordinary app / LiveArea, not Shell's BG utility
 if(set(e.target,binding.target)<0||set(e.argument,"")<0)return;
 if(binding.icon[0]&&set(e.icon,binding.icon)>=0){e.icon_data=NULL;e.icon_size=0;mask|=mask_icon;}
 Ref ref={&e,NULL};int r=sceLsdbUpdateNewEvents(&ref,1,mask);fm_install_trace("notice-metadata-update",r);
 if(r>=0||(uint32_t)r==0x80101005u){binding.row=e.row;if(e.description.data)sceClibSnprintf(binding.observed_stage,sizeof(binding.observed_stage),"%s",e.description.data);fm_install_trace("notice-bound-row",(int)e.row);}
}
}
void lp_notice_prepare(uint32_t token,const char*target){binding={};binding.token=token;fm_install_trace("notice-extension",LP_NOTICE_REVISION);if(!target||strlen(target)!=9)return;for(unsigned i=0;i<9;++i)if(!((target[i]>='A'&&target[i]<='Z')||(target[i]>='0'&&target[i]<='9')))return;sceClibSnprintf(binding.target,sizeof(binding.target),"%s",target);binding.enabled=true;cache_icon();}
void lp_notice_before(){
 if(!binding.enabled)return;Read r;binding.before=r.result>=0?r.event.row:0;binding.before_hash=r.result>=0?r.event.hash:0;
 if(binding.row){auto c=candidate(r.event);binding.was_bound=r.result>=0&&(lp_notice_bound(&c,binding.row,binding.title,binding.stage)||lp_notice_bound(&c,binding.row,binding.title,binding.observed_stage)||(binding.pending&&c.row==binding.row&&c.owner&&c.item&&c.title&&!strcmp(c.owner,"NPXS19999")&&!strcmp(c.item,"g00")&&!strcmp(c.title,binding.title)));if(!binding.was_bound){binding.enabled=false;fm_install_trace("notice-owner-changed",-1);}}
 binding.pending=false;binding.pending_since=0;
}
void lp_notice_after(const uint16_t*title,const uint16_t*stage){
 if(!binding.enabled)return;
 unsigned ti=0;while(title&&ti<63&&title[ti]){binding.native_title[ti]=title[ti];++ti;}while(ti<64)binding.native_title[ti++]=0;
 unsigned si=0;while(stage&&si<63&&stage[si]){binding.native_stage[si]=stage[si];++si;}while(si<64)binding.native_stage[si++]=0;
 utf8(binding.title,sizeof(binding.title),title);utf8(binding.stage,sizeof(binding.stage),stage);
 // NotificationUtil may return before Shell has persisted its IPC request.
 // Retry briefly on this worker, never on the UI thread or while holding a
 // native call's lock. A missing API/DB still degrades without blocking install.
 for(unsigned attempt=0;attempt<12;++attempt){
  {
   Read r;
   if(r.result<0){if((uint32_t)r.result!=0x80101005u){fm_install_trace("notice-metadata-read",r.result);return;}}
   else{
    auto c=candidate(r.event);
    // ProgressUpdate can change the live task without persisting its new subtitle.
    // Retain only the exact previously bound row and its last observed text.
    bool same=lp_notice_bound(&c,binding.row,binding.title,binding.stage)||lp_notice_bound(&c,binding.row,binding.title,binding.observed_stage);
    bool created=lp_notice_created(&c,binding.before,binding.before_hash,binding.title,binding.stage);
    if(same||created){
     if(!binding.icon[0]||!regular(binding.icon))cache_icon();
     bool correct=r.event.target.data&&!strcmp(r.event.target.data,binding.target)&&r.event.mode==0&&(!binding.icon[0]||(r.event.icon.data&&!strcmp(r.event.icon.data,binding.icon)&&!r.event.icon_size));
     if(created||!correct)apply(r.event);
     if(r.event.description.data)sceClibSnprintf(binding.observed_stage,sizeof(binding.observed_stage),"%s",r.event.description.data);
     // An old history subtitle can coexist with a newer live progress label.
     // Keep waiting for delayed native persistence, without losing ownership.
     if(created||lp_notice_bound(&c,binding.row,binding.title,binding.stage)){
      binding.pending=false;binding.pending_since=0;return;
     }
    }
    if(r.event.row!=binding.before&&r.event.title.data&&strcmp(r.event.title.data,binding.title)){
     binding.enabled=false;fm_install_trace("notice-owner-changed",-3);return;
    }
   }
  }
  if(attempt+1<12)sceKernelDelayThread(25000);
 }
 fm_install_trace("notice-correlation-skipped",-1);
 binding.pending=true;if(!binding.pending_since)binding.pending_since=sceKernelGetProcessTimeWide();
}
void lp_notice_validate(){if(binding.enabled&&binding.row){Read r(binding.row);auto c=candidate(r.event);if(r.result<0||!(lp_notice_bound(&c,binding.row,binding.title,binding.stage)||lp_notice_bound(&c,binding.row,binding.title,binding.observed_stage))){binding.enabled=false;fm_install_trace("notice-owner-changed",-2);}}}
void lp_notice_abort(){binding={};}
void lp_notice_end(){if(binding.enabled&&binding.pending)binding.ending=true;else binding={};}
void lp_notice_poll(){
 if(!binding.enabled||!binding.pending)return;
 if(sceKernelGetProcessTimeWide()-binding.pending_since>5000000ull){binding={};return;}
 bool ending=binding.ending;
 lp_notice_after(binding.native_title,binding.native_stage);
 if(ending&&!binding.pending)binding={};
}
void lp_notice_ready_tick(){
 const char*path="ux0:data/LiveAreaPlusService/notification.ready";SceIoStat st={};if(sceIoGetstat(path,&st)>=0)return;
 SceUID fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0600);if(fd>=0){const char*tag="LiveAreaNotice1";sceIoWrite(fd,tag,strlen(tag));sceIoClose(fd);}
}
