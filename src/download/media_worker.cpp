/* GPL-3.0-or-later. HTTP2 media worker from YouTube on Vita.
 * Uses the common resident network pool and notification broker. */
#include "data_worker.h"
#include "media_worker.h"
#include "tls_platform.h"
#include "liveareaplus/data_job.h"
#include "liveareaplus/media_job.h"
#include "liveareaplus/media_http.h"
#include "liveareaplus/http.h"
#include "core/background_zip.h"
#include "native_progress.h"
#include "native_queue.h"
#include <mbedtls/sha256.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/appmgr.h>
#include <psp2/net/net.h>
#include <psp2/sysmodule.h>
#include <string.h>
extern "C" void *sce_paf_malloc(size_t);
extern "C" void sce_paf_free(void *);
#define BAD ((int)0x80010016)
#define STOP ((int)0x80010004)
#define EXISTS ((int)0x80010011)
#define NOSPACE ((int)0x8001001c)
static volatile int *active;
struct MediaTransfer {char url[2048],sha256[65];uint64_t total,downloaded;};
static MediaTransfer *current;
static LpMediaJob *media_current;
static uint64_t lastReport;
static int exists(const char *p){SceIoStat s={};return sceIoGetstat(p,&s)>=0;}
static int stopped(){char p[192];lp_media_path(p,sizeof(p),media_current->token,"cancel");return !*active||fm_native_progress_cancelled()||exists(p);}
static int write_all(SceUID fd,const void*p,size_t n){for(size_t at=0;at<n;){int r=sceIoWrite(fd,(const char*)p+at,n-at);if(r<=0)return r<0?r:BAD;at+=r;}return 0;}
static int report(unsigned state,const char *text,float percent,int force){
 (void)state;(void)text;uint64_t now=sceKernelGetProcessTimeWide();
 if(!force&&now-lastReport<1000000)return 0;lastReport=now;
 sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
 media_current->state=LP_MEDIA_TRANSFER;
 media_current->downloaded=current->downloaded;media_current->total=current->total;
 int r=lp_media_save(media_current,"status",force);
 float p=media_current->mode==LP_MEDIA_HD?((media_current->track==2?50:0)+percent*.6f):percent;
 if(p>98)p=98;
 char sub[112];
 unsigned pc=current->total?(unsigned)(100.0*current->downloaded/current->total):0;
 sceClibSnprintf(sub,sizeof(sub),"Media %u/%u | %u%% | %u/%u MB",media_current->track,media_current->mode==LP_MEDIA_HD?2:1,pc,(unsigned)(current->downloaded/1000000),(unsigned)(current->total/1000000));
 fm_native_progress_update(p,sub);return r;
}
static void media_http_log(const char*stage,int result,uint64_t start,uint64_t end,const LpHttpHeaders*h){
 char line[256];int n=sceClibSnprintf(line,sizeof(line),"token=%08x track=%u %s rc=%d start=%llu end=%llu http=%u length=%llu range_total=%llu\n",media_current->token,media_current->track,stage,result,(unsigned long long)start,(unsigned long long)end,h?h->status:0,(unsigned long long)(h?h->length:0),(unsigned long long)(h?h->range_total:0));
 SceIoStat st={};const char*log="ux0:data/LiveAreaPlus/media-network.log";
 if(sceIoGetstat(log,&st)>=0&&st.st_size>256*1024){sceIoRemove("ux0:data/LiveAreaPlus/media-network.prev.log");sceIoRename(log,"ux0:data/LiveAreaPlus/media-network.prev.log");}
 SceUID fd=sceIoOpen(log,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_APPEND,0666);
 if(fd>=0){if(n>0&&n<(int)sizeof(line))write_all(fd,line,n);sceIoClose(fd);}
}
struct Connection { LpVitaTlsContext context;LpTlsPlatform platform;LpTlsStream *tls;char buffer[16385];size_t prefix,used;LpHttpHeaders headers; };
static void close_connection(Connection *c){if(c->tls){lp_tls_close(c->tls);c->tls=nullptr;}}
static int connect_url(Connection*c,uint64_t resume,uint64_t range_end=0){
 char url[LP_HTTP_URL_CAP],next[LP_HTTP_URL_CAP],request[8192];
 sceClibSnprintf(url,sizeof(url),"%s",current->url);c->tls=nullptr;
 for(unsigned hop=0;hop<=8;++hop){
  if(stopped())return STOP;
  if(!lp_media_url_valid(url))return BAD;
  LpHttpsEndpoint ep;int r=lp_https_endpoint(url,strlen(url),&ep);if(r<0)return BAD;
  lp_vita_tls_platform(&c->context,&c->platform);
  r=lp_tls_open(&c->platform,url,strlen(url),&c->tls);if(r<0){media_http_log("tls-open",r,resume,range_end,nullptr);return r;}
  int n=0;
  {
   const char*ua=lp_media_ios_source(current->url)?
    "com.google.ios.youtube/20.22.1 (iPhone16,2; U; CPU iPhone OS 18_4 like Mac OS X)":
    "com.google.android.youtube/21.26.364 (Linux; Android 11)";
   n=sceClibSnprintf(request,sizeof(request),"GET %s HTTP/1.1\r\nHost: %s\r\nRange: bytes=%llu-%llu\r\nAccept-Encoding: identity\r\nUser-Agent: %s\r\nConnection: close\r\n\r\n",ep.target,ep.host,(unsigned long long)resume,(unsigned long long)range_end,ua);
  }
  if(ep.port!=443||n<=0||n>=(int)sizeof(request))return BAD;
  if(lp_tls_write(c->tls,request,n)<0){media_http_log("tls-write",-5,resume,range_end,nullptr);return -5;}
  c->used=c->prefix=0;
  for(;;){
   if(c->used>=16384||stopped())return stopped()?STOP:BAD;
   int got=lp_tls_read(c->tls,c->buffer+c->used,16384-c->used);if(got<=0){media_http_log("header-read",got,resume,range_end,nullptr);return -5;}c->used+=got;c->buffer[c->used]=0;
   char *end=strstr(c->buffer,"\r\n\r\n");if(end){c->prefix=(size_t)(end-c->buffer)+4;break;}
  }
  r=lp_http_headers(c->buffer,c->prefix,&c->headers);if(r<0||!lp_tls_verified(c->tls))return BAD;
  unsigned status=c->headers.status;
  if(status==301||status==302||status==303||status==307||status==308){
   if(hop==8||lp_https_redirect(url,c->headers.location,next,sizeof(next))<0)return BAD;
   close_connection(c);sceClibMemcpy(url,next,strlen(next)+1);continue;
  }
  return 0;
 }
 return BAD;
}
static int download_media(const char*path){
 int r=lp_network_ready();if(r<0){media_http_log("network",r,0,0,nullptr);return r;}
 uint64_t expected=lp_media_expected_size(current->url);
 if(expected>LP_MEDIA_MAX_TRACK)return BAD;
 Connection*c=(Connection*)sce_paf_malloc(sizeof(Connection));
 unsigned char*buf=(unsigned char*)sce_paf_malloc(65536);
 if(!c||!buf){if(c)sce_paf_free(c);if(buf)sce_paf_free(buf);return (int)0x8001000c;}
 sceClibMemset(c,0,sizeof(*c));
 mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);
 r=mbedtls_sha256_starts(&hash,0);
 SceUID fd=-1;
 current->total=expected;current->downloaded=0;
 while(r>=0&&(!current->total||current->downloaded<current->total)){
  if(stopped()){r=STOP;break;}
  uint64_t start=current->downloaded,end=start+LP_MEDIA_CHUNK-1;
  if(current->total&&end>=current->total)end=current->total-1;
  // No signed URL modifications. Reuse the exact source URL supplied by app.
  r=connect_url(c,start,end);
  if(r<0){media_http_log("connect",r,start,end,nullptr);break;}
  uint64_t total=0,bytes=0;
  r=lp_media_check_response(&c->headers,start,end,current->total,&total,&bytes);
  // Record first and last ranges and every rejection, without exposing URLs.
  if(!start||r<0||start+bytes==total)media_http_log("response",r,start,end,&c->headers);
  if(r<0)break;
  current->total=total;
  if(fd<0){
   uint64_t cap=0,free=0;r=sceAppMgrGetDevInfo("ux0:",&cap,&free);
   if(r<0||free<total+8*1024*1024){r=NOSPACE;break;}
   fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
   if(fd<0){r=fd;break;}
  }
  uint64_t left=bytes;
  while(left){
   if(stopped()){r=STOP;break;}
   unsigned want=left>65536?65536:(unsigned)left,got=0;
   if(c->prefix<c->used){
    got=(unsigned)(c->used-c->prefix);if(got>want)got=want;
    sceClibMemcpy(buf,c->buffer+c->prefix,got);c->prefix+=got;
   }else{
    c->context.deadline=sceKernelGetProcessTimeWide()+UINT64_C(15000000);
    int n=lp_tls_read(c->tls,buf,want);
    if(n<=0){r=-5;media_http_log("body",n,start,end,&c->headers);break;}
    got=(unsigned)n;
   }
   r=write_all(fd,buf,got);if(r<0)break;
   r=mbedtls_sha256_update(&hash,buf,got);if(r<0)break;
   left-=got;current->downloaded+=got;
   r=report(LP_DATA_DOWNLOAD,"Downloading media...",(float)((double)current->downloaded*80/current->total),0);
   if(r<0)break;
   sceKernelDelayThread(1000);
  }
  if(r>=0&&c->prefix<c->used)r=BAD;
  close_connection(c);
  if(r<0)break;
 }
 if(r>=0&&(current->downloaded!=current->total||!current->total))r=BAD;
 if(r>=0){
  unsigned char digest[32];r=mbedtls_sha256_finish(&hash,digest);
  if(r>=0)for(unsigned i=0;i<32;i++)sceClibSnprintf(current->sha256+i*2,3,"%02x",digest[i]);
 }
 if(fd>=0){int closed=sceIoClose(fd);if(r>=0&&closed<0)r=closed;}
 close_connection(c);sce_paf_free(c);sce_paf_free(buf);mbedtls_sha256_free(&hash);
 media_http_log("finish",r,0,current->downloaded,nullptr);return r;
}
static int media_track(LpMediaJob*j,unsigned track){
 char part[192],ready[192];
 lp_media_path(part,sizeof(part),j->token,track==1?"track1.part":"track2.part");
 lp_media_path(ready,sizeof(ready),j->token,track==1?"track1.ready":"track2.ready");
 sceIoRemove(part);sceIoRemove(ready);
 sceClibMemset(current,0,sizeof(*current));
 sceClibSnprintf(current->url,sizeof(current->url),"%s",track==1?j->url1:j->url2);
 j->track=track;j->downloaded=j->total=0;lastReport=0;
 int r=report(LP_DATA_DOWNLOAD,"Downloading media...",0,1);if(r<0)return r;
 r=download_media(part);if(r<0)return r;
 if(stopped())return STOP;
 if(!current->total||!current->sha256[0])return BAD;
 r=sceIoSync("ux0:",0);if(r<0)return r;
 r=sceIoRename(part,ready);if(r<0)return r;
 if(track==1){j->size1=current->total;sceClibMemcpy(j->sha1,current->sha256,65);}
 else{j->size2=current->total;sceClibMemcpy(j->sha2,current->sha256,65);}
 return 0;
}
void lp_media_poll(volatile int*running){
 if(fm_native_progress_busy())return;
 SceUID dir=sceIoDopen(LP_MEDIA_ROOT);if(dir<0)return;
 LpMediaJob*j=(LpMediaJob*)sce_paf_malloc(sizeof(LpMediaJob));if(!j){sceIoDclose(dir);return;}
 SceIoDirent e={};int found=0;
 while(sceIoDread(dir,&e)>0){
  uint32_t token=0;unsigned i;for(i=0;i<8;i++){unsigned c=(unsigned char)e.d_name[i];if(c>='0'&&c<='9')c-='0';else if(c>='a'&&c<='f')c=c-'a'+10;else break;token=token*16+c;}
  if(i!=8||e.d_name[8])continue;
  if(lp_media_read(token,"status",j)<0&&lp_media_read(token,"request",j)<0)continue;
  if(j->state==LP_MEDIA_QUEUED||j->state==LP_MEDIA_TRANSFER){found=1;break;}
 }
 sceIoDclose(dir);if(!found){sce_paf_free(j);return;}
 MediaTransfer *scratch=(MediaTransfer*)sce_paf_malloc(sizeof(MediaTransfer));if(!scratch){sce_paf_free(j);return;}
 fm_native_progress_language(0);
 int n=lp_native_download_begin(j->token,j->title,j->owner,j->owner);
 if(n<0&&fm_native_progress_busy()){sce_paf_free(scratch);sce_paf_free(j);return;}
 active=running;current=scratch;media_current=j;lastReport=0;
 j->size1=j->size2=0;j->sha1[0]=j->sha2[0]=0;j->track=0;j->downloaded=j->total=0;
 sceClibMemset(scratch,0,sizeof(*scratch));
 int r=stopped()?STOP:media_track(j,1);
 if(r>=0&&j->mode==LP_MEDIA_HD)r=media_track(j,2);
 if(r>=0&&stopped())r=STOP;
 j->result=r;j->state=r>=0?LP_MEDIA_READY_TO_FINISH:r==STOP?LP_MEDIA_CANCELLED:LP_MEDIA_ERROR;
 int saved=lp_media_save(j,"status",1);
 if(saved>=0&&r<0){char path[192];const char*names[]={"track1.part","track2.part","track1.ready","track2.ready"};for(unsigned i=0;i<4;i++){lp_media_path(path,sizeof(path),j->token,names[i]);sceIoRemove(path);}}
 fm_native_progress_update(r>=0&&saved>=0?100:0,r>=0&&saved>=0?"Media ready: reopen YouTube":r==-403||r==-401?"Media download denied":r==STOP?"Media download cancelled":r==NOSPACE?"Not enough storage":"Media transfer failed");
 fm_native_progress_finish(saved<0?saved:r);
 media_current=nullptr;current=nullptr;sce_paf_free(scratch);sce_paf_free(j);
}
