/* GPL-3.0-or-later. Dedicated Wolff Store data jobs.
 * No PromoterUtil or browser hooks; only fresh game-data destinations. */
#include "data_worker.h"
#include "tls_platform.h"
#include "liveareaplus/data_job.h"
#include "liveareaplus/media_job.h"
#include "liveareaplus/http.h"
#include "liveareaplus/http_body.h"
#include "liveareaplus/transfer_url.h"
#include "liveareaplus/beta_transfer.h"
#include "service_power.h"
#include "data_publish.h"
#include "core/background_zip.h"
#include "native_progress.h"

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
#define KEEP_PARTIAL (-10007)
static volatile int *active;
static LpDataJob *current;
static uint64_t lastReport,rateTime,rateBytes;
static double rate;
static int exists(const char *p){SceIoStat s={};return sceIoGetstat(p,&s)>=0;}
static void trace(const char*stage,int result){
 char line[192];int n=sceClibSnprintf(line,sizeof(line),"%llu %08x %s %08x\n",
 (unsigned long long)sceKernelGetProcessTimeWide(),current?(unsigned)current->token:0,stage,(unsigned)result);
 SceIoStat st={};const char*log="ux0:data/WolffsStoreService/service.log";
 if(sceIoGetstat(log,&st)>=0&&st.st_size>256*1024){sceIoRemove("ux0:data/WolffsStoreService/service.prev.log");sceIoRename(log,"ux0:data/WolffsStoreService/service.prev.log");}
 SceUID fd=sceIoOpen(log,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_APPEND,0666);
 if(fd>=0){if(n>0&&n<(int)sizeof(line))sceIoWrite(fd,line,n);sceIoClose(fd);}
}
static int pause_requested(){
 char p[192];lp_data_path(p,sizeof(p),current->token,"pause");
 return lp_data_can_pause(current)&&exists(p);
}
static int cancel_requested(){char p[192];lp_data_path(p,sizeof(p),current->token,"cancel");return !*active||fm_native_progress_cancelled()||exists(p);}
static int stopped(){return cancel_requested()||pause_requested();}
static int write_all(SceUID fd,const void*p,size_t n){for(size_t at=0;at<n;){int r=sceIoWrite(fd,(const char*)p+at,n-at);if(r<=0)return r<0?r:BAD;at+=r;}return 0;}
static int report(unsigned state,const char *text,float percent,int force){
 current->state=state;uint64_t now=sceKernelGetProcessTimeWide();
 if(!force&&now-lastReport<1000000)return 0;lastReport=now;
 sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
 int r=lp_data_save(current,"status",force&&state!=LP_DATA_DOWNLOAD);
 if(state==LP_DATA_DOWNLOAD){
  if(rateTime&&now>rateTime&&current->downloaded>=rateBytes){double instant=(double)(current->downloaded-rateBytes)*1000000/(now-rateTime);rate=instant>0?(rate>0?rate*.65+instant*.35:instant):0;}else rate=0;
  rateTime=now;rateBytes=current->downloaded;
  char sub[128];unsigned pc=current->total?(unsigned)((double)current->downloaded*100/current->total):0;
  if(pc>100)pc=100;
  unsigned mb=(unsigned)(current->downloaded/1000000),total=(unsigned)(current->total/1000000);
  if(current->total&&rate>1024){unsigned sec=(unsigned)((current->total-current->downloaded)/rate);
   sceClibSnprintf(sub,sizeof(sub),"%s %u%% | %u/%u MB | %.1f MB/s | %um%02us",fm_native_progress_text("Baixando...","Downloading..."),pc,mb,total,rate/1000000,sec/60,sec%60);
  }else if(current->total)sceClibSnprintf(sub,sizeof(sub),"%s %u%% | %u/%u MB",fm_native_progress_text("Baixando...","Downloading..."),pc,mb,total);
  else sceClibSnprintf(sub,sizeof(sub),"%s %u MB",fm_native_progress_text("Baixando...","Downloading..."),mb);
  fm_native_progress_update(percent,sub);
 }else fm_native_progress_update(percent,text);
 return r;
}
static void ready_marker(const char *path,const char *tag,size_t len){
 char buf[32]={};SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);
 if(fd>=0){int n=sceIoRead(fd,buf,sizeof(buf));sceIoClose(fd);if(n==(int)len&&!memcmp(buf,tag,len))return;}
 fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
 if(fd>=0){write_all(fd,tag,len);sceIoClose(fd);}
}
void lp_data_ready_tick(){
 ready_marker(LP_ZIP_READY,LP_ZIP_TAG,sizeof(LP_ZIP_TAG)-1);
 ready_marker(LP_BETA_READY,LP_BETA_TAG,sizeof(LP_BETA_TAG)-1);
 ready_marker(LP_VPK_READY,LP_VPK_TAG,sizeof(LP_VPK_TAG)-1);
 ready_marker(LP_DATA_TRANSPORT_READY,LP_DATA_TRANSPORT_TAG,sizeof(LP_DATA_TRANSPORT_TAG)-1);
 sceIoMkdir("ux0:data/LiveAreaPlus",0777);
 ready_marker(LP_MEDIA_READY,LP_MEDIA_TAG,sizeof(LP_MEDIA_TAG)-1);
 sceIoMkdir("ux0:data/WolffsStoreService",0777);
 ready_marker(LP_DATA_READY,LP_DATA_READY_TAG,sizeof(LP_DATA_READY_TAG)-1);
#ifdef LP_ENABLE_RE4_TEST
 ready_marker(LP_DATA_R2_READY,LP_DATA_R2_TAG,sizeof(LP_DATA_R2_TAG)-1);
#endif
}
static int remove_tree(char *p,size_t len,unsigned depth){
 if(depth>64)return BAD;SceIoStat st={};int r=sceIoGetstat(p,&st);if(r<0)return (uint32_t)r==0x80010002u?0:r;
 if(!SCE_S_ISDIR(st.st_mode))return sceIoRemove(p);
 SceUID d=sceIoDopen(p);if(d<0)return d;SceIoDirent ent={};
 while((r=sceIoDread(d,&ent))>0){if(!strcmp(ent.d_name,".")||!strcmp(ent.d_name,".."))continue;size_t n=strlen(ent.d_name);if(len+n+2>=1024){r=BAD;break;}
 p[len]='/';sceClibMemcpy(p+len+1,ent.d_name,n+1);r=remove_tree(p,len+n+1,depth+1);p[len]=0;if(r<0)break;}
 sceIoDclose(d);return r<0?r:sceIoRmdir(p);
}
int lp_network_ready(){
 static void *pool;
 if(sceSysmoduleIsLoaded(SCE_SYSMODULE_NET)<0&&sceSysmoduleLoadModule(SCE_SYSMODULE_NET)<0)return BAD;
 int fd=sceNetSocket("LPData::Probe",SCE_NET_AF_INET,SCE_NET_SOCK_STREAM,0);
 if(fd>=0){sceNetSocketClose(fd);return 0;}
 if(pool)return BAD;pool=sce_paf_malloc(512*1024);if(!pool)return (int)0x8001000c;
 SceNetInitParam init={pool,512*1024,0};int r=sceNetInit(&init);
 if(r<0){sce_paf_free(pool);pool=nullptr;}return r;
}
struct Connection { LpVitaTlsContext context;LpTlsPlatform platform;LpTlsStream *tls;char buffer[16385];size_t prefix,used;LpHttpHeaders headers; };
static void close_connection(Connection*c){if(c->tls){lp_tls_close(c->tls);c->tls=nullptr;}}
static int body_source(void*u,void*p,size_t n){
 Connection*c=(Connection*)u;if(stopped())return STOP;lp_power_checkpoint();
 if(c->prefix<c->used){size_t take=c->used-c->prefix;if(take>n)take=n;memcpy(p,c->buffer+c->prefix,take);c->prefix+=take;return (int)take;}
 c->context.deadline=sceKernelGetProcessTimeWide()+UINT64_C(15000000);return lp_tls_read(c->tls,p,n);
}
static int connect_url(Connection*c,uint64_t resume){
 char url[LP_HTTP_URL_CAP],next[LP_HTTP_URL_CAP],request[8192];
 if(lp_transfer_url(current->url,url,sizeof(url))<0)return BAD;c->tls=nullptr;
 for(unsigned hop=0;hop<=10;hop++){
  if(stopped())return STOP;lp_power_checkpoint();
  LpHttpsEndpoint ep;int r=lp_https_endpoint(url,strlen(url),&ep);if(r<0||ep.port!=443)return BAD;
  lp_vita_tls_platform(&c->context,&c->platform);r=lp_tls_open(&c->platform,url,strlen(url),&c->tls);if(r<0){trace("tls-open",r);return r;}
  int n=0;
  // Use the owner's existing token only for this exact configured endpoint.
  // Redirected requests are rebuilt, so credentials never follow another URL.
  if(lp_beta_job(current)&&!strcmp(url,current->url)){
   r=lp_tls_handshake(c->tls);if(r<0||!lp_tls_verified(c->tls))return r<0?r:BAD;
   char credential[65]={},device[65]={},path[160];
   const char*root=!strcmp(current->owner,"WFFS00042")?"ux0:data/WolffsStore":"ux0:data/WolffsStoreBgTest";
   const char*leaves[2]={"beta-credential","beta-device"};char*values[2]={credential,device};int valid=1;
   for(unsigned i=0;i<2;i++){sceClibSnprintf(path,sizeof(path),"%s/%s",root,leaves[i]);SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0){valid=0;break;}int got=sceIoRead(fd,values[i],65);sceIoClose(fd);if(got!=64){valid=0;break;}}
   n=valid?lp_beta_request(current,url,device,credential,(unsigned long long)resume,request,sizeof(request)):-1;
   sceClibMemset(credential,0,sizeof(credential));sceClibMemset(device,0,sizeof(device));
   if(n<0){sceClibMemset(request,0,sizeof(request));return -403;}
  }else if(!strcmp(url,LP_DATA_R2_URL)&&(!strcmp(current->owner,"WFFS90042")||!strcmp(current->owner,"WFFS00042"))){
   r=lp_tls_handshake(c->tls);if(r<0||!lp_tls_verified(c->tls))return r<0?r:BAD;
   char key[67]={};const char*path=!strcmp(current->owner,"WFFS90042")?"ux0:data/WolffsStoreBgTest/r2-token.txt":"ux0:data/WolffsStore/r2-token.txt";
   SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return -403;int got=sceIoRead(fd,key,sizeof(key));sceIoClose(fd);
   while(got>0&&(key[got-1]=='\r'||key[got-1]=='\n'))key[--got]=0;int valid=got==64;
   for(int i=0;valid&&i<64;i++)if(!((key[i]>='0'&&key[i]<='9')||(key[i]>='a'&&key[i]<='f')))valid=0;
   if(valid)n=sceClibSnprintf(request,sizeof(request),"GET %s HTTP/1.1\r\nHost: %s\r\nRange: bytes=%llu-\r\nAuthorization: Bearer %.64s\r\nAccept: application/octet-stream\r\nAccept-Encoding: identity\r\nUser-Agent: LiveAreaPlus-Transfer/1\r\nConnection: close\r\n\r\n",ep.target,ep.host,(unsigned long long)resume,key);
   sceClibMemset(key,0,sizeof(key));if(!valid)return -403;
  }else n=sceClibSnprintf(request,sizeof(request),"GET %s HTTP/1.1\r\nHost: %s\r\nRange: bytes=%llu-\r\nAccept: application/octet-stream\r\nAccept-Encoding: identity\r\nUser-Agent: LiveAreaPlus-Transfer/1\r\nConnection: close\r\n\r\n",ep.target,ep.host,(unsigned long long)resume);
  if(n<=0||n>=(int)sizeof(request)){sceClibMemset(request,0,sizeof(request));return BAD;}
  int sent=lp_tls_write(c->tls,request,n);sceClibMemset(request,0,sizeof(request));if(sent<0)return -5;
  c->used=c->prefix=0;
  for(;;){if(c->used>=16384||stopped())return stopped()?STOP:BAD;int got=lp_tls_read(c->tls,c->buffer+c->used,16384-c->used);if(got<=0)return -5;c->used+=got;c->buffer[c->used]=0;char*end=strstr(c->buffer,"\r\n\r\n");if(end){c->prefix=end-c->buffer+4;break;}}
  r=lp_http_headers(c->buffer,c->prefix,&c->headers);if(r<0||!lp_tls_verified(c->tls))return BAD;
  unsigned status=c->headers.status;
  if(status==301||status==302||status==303||status==307||status==308){if(hop==10||lp_https_redirect(url,c->headers.location,next,sizeof(next))<0)return BAD;close_connection(c);strcpy(url,next);continue;}
  if(status==200&&lp_transfer_html_type(c->headers.content_type)){
   char*html=(char*)sce_paf_malloc(65537);if(!html)return (int)0x8001000c;LpHttpBody body;lp_http_body_init(&body,&c->headers,c,body_source);size_t at=0;int got=0;
   while(at<65536&&(got=lp_http_body_read(&body,html+at,65536-at))>0)at+=got;html[at]=0;
   r=got<0?got:at==65536?BAD:lp_transfer_drive_form(url,html,at,next,sizeof(next));
   if(r<0&&(strstr(html,"Quota exceeded")||strstr(html,"Too many users")))r=-429;
   sce_paf_free(html);if(r<0||hop==10)return r<0?r:BAD;close_connection(c);strcpy(url,next);continue;
  }
  return 0;
 }return BAD;
}
static int download_archive(const char*path){
 trace("network-init-begin",0);int r=lp_network_ready();trace("network-init-end",r);if(r<0)return -5;
 SceIoStat st={};int sr=sceIoGetstat(path,&st);if(sr<0&&(uint32_t)sr!=0x80010002u)return sr;
 uint64_t resume=sr>=0?(uint64_t)st.st_size:0,expected=current->total;
 if(!current->sha256[0]||!expected)resume=0;if(resume>expected&&expected)return BAD;
 Connection*c=(Connection*)sce_paf_malloc(sizeof(Connection));unsigned char*buffer=(unsigned char*)sce_paf_malloc(65536);
 if(!c||!buffer){if(c)sce_paf_free(c);if(buffer)sce_paf_free(buffer);return (int)0x8001000c;}memset(c,0,sizeof(*c));
 mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);r=mbedtls_sha256_starts(&hash,0);SceUID fd=-1;
 if(r>=0&&resume){
  fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0){r=fd;goto done;}current->downloaded=0;
  while(current->downloaded<resume){if(stopped()){r=STOP;goto done;}unsigned want=resume-current->downloaded>65536?65536:(unsigned)(resume-current->downloaded);int got=sceIoRead(fd,buffer,want);if(got<=0){r=BAD;goto done;}r=mbedtls_sha256_update(&hash,buffer,got);if(r<0)goto done;current->downloaded+=got;report(LP_DATA_DOWNLOAD,fm_native_progress_text("Revalidando...","Rechecking..."),0,0);}
  sceIoClose(fd);fd=-1;
 }
 if(r<0)goto done;
 if(!expected||resume!=expected){
  r=connect_url(c,resume);if(r<0)goto done;
  if(c->headers.status==200&&resume){r=KEEP_PARTIAL;goto done;}
  if((resume&&c->headers.status!=206)||(!resume&&c->headers.status!=200&&c->headers.status!=206)){r=-(int)c->headers.status;goto done;}
  uint64_t announced=c->headers.status==206?c->headers.range_total:c->headers.has_length?c->headers.length:0;
  if(announced>UINT64_C(17179869184)||(expected&&announced&&expected!=announced)||(c->headers.status==206&&(!c->headers.has_range||c->headers.range_start!=resume||c->headers.range_end+1!=announced))){r=BAD;goto done;}
  current->total=announced?announced:expected;current->downloaded=resume;
  uint64_t capacity=0,free=0;r=sceAppMgrGetDevInfo("ux0:",&capacity,&free);if(r<0)goto done;if(free<(current->total?current->total-resume:0)+8*1024*1024){r=NOSPACE;goto done;}
  fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|(resume?0:SCE_O_TRUNC),0666);if(fd<0){r=fd;goto done;}if(resume&&sceIoLseek(fd,resume,SCE_SEEK_SET)!=(int64_t)resume){r=BAD;goto done;}
  LpHttpBody body;lp_http_body_init(&body,&c->headers,c,body_source);uint64_t checked=resume;
  for(;;){if(stopped()){r=STOP;goto done;}int got=lp_http_body_read(&body,buffer,65536);if(got<0){r=got;goto done;}if(!got)break;
   if((uint64_t)got>UINT64_C(17179869184)-current->downloaded||(current->total&&(uint64_t)got>current->total-current->downloaded)){r=BAD;goto done;}
   if(current->downloaded-checked>=8*1024*1024){checked=current->downloaded;r=sceAppMgrGetDevInfo("ux0:",&capacity,&free);if(r<0)goto done;if(free<(uint64_t)got+8*1024*1024){r=NOSPACE;goto done;}}
   r=write_all(fd,buffer,got);if(r<0)goto done;r=mbedtls_sha256_update(&hash,buffer,got);if(r<0)goto done;current->downloaded+=got;
   r=report(LP_DATA_DOWNLOAD,fm_native_progress_text("Baixando...","Downloading..."),current->total?(float)((double)current->downloaded*80/current->total):0,0);if(r<0)goto done;sceKernelDelayThread(1000);
  }
  if(current->total&&current->downloaded!=current->total){r=BAD;goto done;}current->total=current->downloaded;
 }
 {unsigned char digest[32];char hex[65];r=mbedtls_sha256_finish(&hash,digest);if(r<0)goto done;for(unsigned i=0;i<32;i++)sceClibSnprintf(hex+i*2,3,"%02x",digest[i]);if(current->sha256[0]&&strcmp(hex,current->sha256)){r=(int)0x8001004a;trace("sha256-mismatch",r);goto done;}memcpy(current->sha256,hex,65);r=0;}
done:if(fd>=0){int closed=sceIoClose(fd);if(r>=0&&closed<0)r=closed;}close_connection(c);sce_paf_free(c);sce_paf_free(buffer);mbedtls_sha256_free(&hash);return r;
}

struct Extraction {SceUID input,output;bool scan;uint64_t limit,files;char stage[192],path[1024];};
static int read_zip(void*u,uint64_t at,void*p,size_t n){Extraction*x=(Extraction*)u;if(stopped())return STOP;if(sceIoLseek(x->input,at,SCE_SEEK_SET)!=(int64_t)at)return BAD;for(size_t done=0;done<n;){int got=sceIoRead(x->input,(char*)p+done,n-done);if(got<=0)return BAD;done+=got;}return 0;}
static int begin_file(void*u,const char*name,uint64_t size){
 Extraction*x=(Extraction*)u;char relative[768];if(stopped())return STOP;
 int r=lp_data_member(name,current->root,relative,sizeof(relative));if(r<0)return BAD;if(!r)return 0;
 if(!strcmp(relative,".liveareaplus-install"))return BAD;
 if(lp_data_is_diagnostic(current)&&(strcmp(relative,"diagnostic.bin")||size!=UINT64_C(8388608)))return BAD;
 if(x->scan){if(++x->files>100000||size>UINT64_C(17179869184)-current->unpacked)return BAD;current->unpacked+=size;return 0;}
 if(sceClibSnprintf(x->path,sizeof(x->path),"%s/%s",x->stage,relative)>=(int)sizeof(x->path))return BAD;
 unsigned depth=0;for(char*p=x->path+strlen(x->stage)+1;*p;p++)if(*p=='/'){if(++depth>64)return BAD;*p=0;r=sceIoMkdir(x->path,0777);*p='/';if(r<0&&(uint32_t)r!=0x80010011u)return r;}
 x->output=sceIoOpen(x->path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);return x->output<0?x->output:1;
}
static int write_file(void*u,const void*p,size_t n){if(stopped())return STOP;Extraction*x=(Extraction*)u;int r=write_all(x->output,p,n);if(r>=0){current->written+=n;r=report(LP_DATA_EXTRACT,fm_native_progress_text("Extraindo dados...","Extracting data..."),82+(current->unpacked?(float)((double)current->written*16/current->unpacked):0),0);}return r;}
static int end_file(void*u,int ok){Extraction*x=(Extraction*)u;int r=sceIoClose(x->output);x->output=-1;if(!ok)sceIoRemove(x->path);return r;}
static int diagnostic_folder_safe(const char*path){
 SceIoStat st={};if(sceIoGetstat(path,&st)<0||!SCE_S_ISDIR(st.st_mode))return 0;
 SceUID fd=sceIoDopen(path);if(fd<0)return 0;
 SceIoDirent e={};int r;int safe=1;
 while((r=sceIoDread(fd,&e))>0){
  if(!strcmp(e.d_name,".")||!strcmp(e.d_name,".."))continue;
  if((strcmp(e.d_name,"diagnostic.bin")&&strcmp(e.d_name,".liveareaplus-install"))||!SCE_S_ISREG(e.d_stat.st_mode)){safe=0;break;}
 }
 sceIoDclose(fd);return safe&&r>=0;
}
static int target_available(const char*target){
 SceIoStat st={};int r=sceIoGetstat(target,&st);return r>=0?SCE_S_ISDIR(st.st_mode):(uint32_t)r==0x80010002u;
}
static int extract_archive(const char*archive,const char*stage){
 Extraction x={};x.input=sceIoOpen(archive,SCE_O_RDONLY,0);x.output=-1;x.scan=true;sceClibSnprintf(x.stage,sizeof(x.stage),"%s",stage);
 if(x.input<0)return x.input;current->unpacked=0;current->written=0;
 FmZipIo io={&x,current->total,read_zip,begin_file,write_file,end_file,sce_paf_malloc,sce_paf_free};
 int r=fm_zip_extract_data(&io);if(r<0)goto done;
 if(!x.files||!current->root[0]){r=BAD;goto done;}
 {char target[192];sceClibSnprintf(target,sizeof(target),"ux0:data/%s",current->root);if(!target_available(target)){r=EXISTS;goto done;}
  uint64_t capacity=0,free=0;r=sceAppMgrGetDevInfo("ux0:",&capacity,&free);if(r<0||free<current->unpacked+8*1024*1024){r=NOSPACE;goto done;}}
 r=sceIoMkdir(stage,0777);if(r<0)goto done;x.scan=false;
 r=report(LP_DATA_EXTRACT,fm_native_progress_text("Extraindo dados...","Extracting data..."),82,1);if(r>=0)r=fm_zip_extract_data(&io);
done:if(x.output>=0)end_file(&x,0);sceIoClose(x.input);return r;
}
static int marker_valid(const char*target){
 char p[256];sceClibSnprintf(p,sizeof(p),"%s/.liveareaplus-install",target);
 SceUID fd=sceIoOpen(p,SCE_O_RDONLY,0);if(fd<0)return 0;
 LpDataJob *proof=(LpDataJob*)sce_paf_malloc(sizeof(LpDataJob));if(!proof){sceIoClose(fd);return 0;}
 unsigned at=0;while(at<sizeof(*proof)){int n=sceIoRead(fd,(char*)proof+at,sizeof(*proof)-at);if(n<=0)break;at+=n;}sceIoClose(fd);
 int valid=at==sizeof(*proof)&&lp_data_job_valid(proof)&&proof->token==current->token&&!strcmp(proof->owner,current->owner)&&!strcmp(proof->root,current->root)&&!strcmp(proof->sha256,current->sha256);
 sce_paf_free(proof);return valid;
}
#include "data_merge.inc"
static int publish_present(void*,const char*path){SceIoStat s={};int r=sceIoGetstat(path,&s);return r>=0?(SCE_S_ISDIR(s.st_mode)?1:BAD):(uint32_t)r==0x80010002u?0:r;}
static int publish_owned(void*,const char*path){return marker_valid(path);}
static int publish_rename(void*,const char*a,const char*b){return sceIoRename(a,b);}
static int publish_sync(void*){return sceIoSync("ux0:",0);}
static int publish_data(const char*stage,const char*target){
 char backup[192];lp_data_path(backup,sizeof(backup),current->token,"publish.previous");
 LpDataPublishIo io={nullptr,publish_present,publish_owned,publish_rename,publish_sync};return lp_data_publish(stage,target,backup,&io);
}

static int verify_download_target(const char *path){
 SceIoStat st={};if(sceIoGetstat(path,&st)<0||!SCE_S_ISREG(st.st_mode)||(uint64_t)st.st_size!=current->total)return BAD;
 SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return fd;
 unsigned char *buf=(unsigned char*)sce_paf_malloc(65536);if(!buf){sceIoClose(fd);return BAD;}
 mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);int r=mbedtls_sha256_starts(&hash,0);
 uint64_t at=0;while(r>=0&&at<current->total){if(stopped()){r=STOP;break;}unsigned n=current->total-at>65536?65536:(unsigned)(current->total-at);int got=sceIoRead(fd,buf,n);if(got<=0){r=BAD;break;}r=mbedtls_sha256_update(&hash,buf,got);at+=got;}
 unsigned char digest[32];char hex[65];if(r>=0)r=mbedtls_sha256_finish(&hash,digest);
 if(r>=0){for(unsigned i=0;i<32;i++)sceClibSnprintf(hex+i*2,3,"%02x",digest[i]);if(strcmp(hex,current->sha256))r=BAD;}
 mbedtls_sha256_free(&hash);sce_paf_free(buf);sceIoClose(fd);return r;
}
#include "vpk_file_delivery.inc"
static int process_job(){
 char archive[192],stage[1024],target[192],marker[256];lp_data_path(archive,sizeof(archive),current->token,"archive.part");lp_data_path(stage,sizeof(stage),current->token,"stage");
 bool opaque=current->reserved==LP_DATA_VPK_FILE||current->reserved==LP_DATA_BETA_ZIP;
 bool fileonly=current->reserved==LP_DATA_R2_RE4||opaque;
#ifndef LP_ENABLE_RE4_TEST
 if(current->reserved==LP_DATA_R2_RE4)return BAD;
#endif
 if(opaque){
  sceIoMkdir("ux0:Downloads",0777);sceClibSnprintf(target,sizeof(target),"ux0:Downloads/%s",current->filename);
  if(current->state==LP_DATA_COMMIT)return recover_vpk_download(archive,target);
 }else if(fileonly){
  sceClibSnprintf(target,sizeof(target),"ux0:Downloads/%s",LP_DATA_R2_FILE);
  if(current->state==LP_DATA_COMMIT&&exists(target))return verify_download_target(target);
  if(exists(target))return EXISTS;
  sceIoMkdir("ux0:Downloads",0777);
  }else if(current->state==LP_DATA_COMMIT){
  sceClibSnprintf(target,sizeof(target),"ux0:data/%s",current->root);
  return publish_data(stage,target);
 }
 int r=remove_tree(stage,strlen(stage),0);if(r<0)return r;
 if(current->root[0]){sceClibSnprintf(target,sizeof(target),"ux0:data/%s",current->root);if(!target_available(target))return EXISTS;}
 for(unsigned retry=0;;retry++){
  if(stopped())return STOP;
  r=report(LP_DATA_DOWNLOAD,retry?"Reconectando...":(fileonly?"Baixando...":"Baixando..."),current->total?(float)((double)current->downloaded*(fileonly?98:80)/current->total):0,1);if(r<0)return r;
  r=download_archive(archive);if(r!=-5)break;
  trace("retry",r);if(retry>=11)return r;
  r=report(LP_DATA_DOWNLOAD,"Aguardando rede...",current->total?(float)((double)current->downloaded*(fileonly?98:80)/current->total):0,1);if(r<0)return r;
  for(unsigned i=0;i<(retry<5?20u*(retry+1):120u);i++){if(stopped())return STOP;sceKernelDelayThread(250000);}
 }
 if(r<0)return r;if(stopped())return STOP;r=report(LP_DATA_VERIFY,fm_native_progress_text("Verificando...","Verifying..."),fileonly?99:81,1);if(r<0)return r;
 if(opaque)return commit_vpk_download(archive,target);
 if(fileonly){
  if(stopped())return STOP;
  if(exists(target))return EXISTS;
  current->state=LP_DATA_COMMIT;r=lp_data_save(current,"status",1);if(r<0)return r;
  r=sceIoSync("ux0:",0);if(r<0)return r;
  if(exists(target))return EXISTS;
  r=sceIoRename(archive,target);if(r<0)return r;return sceIoSync("ux0:",0);
 }
 r=extract_archive(archive,stage);if(r<0)return r;
 sceClibSnprintf(target,sizeof(target),"ux0:data/%s",current->root);
 r=merge_target(target,stage);if(r<0)return r;
 r=report(LP_DATA_WAIT,fm_native_progress_text("Finalizando arquivos...","Finalizing files..."),98,1);if(r<0)return r;
 if(stopped())return STOP;
 if(!target_available(target))return EXISTS;
 sceClibSnprintf(marker,sizeof(marker),"%s/.liveareaplus-install",stage);SceUID fd=sceIoOpen(marker,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);if(fd<0)return fd;
 r=write_all(fd,current,sizeof(*current));int closed=sceIoClose(fd);if(r>=0)r=closed;if(r<0)return r;
 r=sceIoSync("ux0:",0);if(r<0)return r;
 current->state=LP_DATA_COMMIT;r=lp_data_save(current,"status",1);if(r<0)return r;
 return publish_data(stage,target);
}
void lp_data_poll(volatile int *running){
 if(fm_native_progress_busy())return;
 SceUID dir=sceIoDopen(LP_DATA_ROOT);if(dir<0)return;
 LpDataJob *job=(LpDataJob*)sce_paf_malloc(sizeof(LpDataJob));if(!job){sceIoDclose(dir);return;}
 SceIoDirent ent={};int found=0;
 while(sceIoDread(dir,&ent)>0){
  uint32_t token=0;unsigned i;for(i=0;i<8;i++){unsigned c=(unsigned char)ent.d_name[i];if(c>='0'&&c<='9')c-='0';else if(c>='a'&&c<='f')c=c-'a'+10;else break;token=token*16+c;}if(i!=8||ent.d_name[8])continue;
  if(lp_data_read(token,"status",job)<0&&lp_data_read(token,"request",job)<0)continue;
  if(job->state>=LP_DATA_DONE)continue;
  if(job->reserved2==LP_DATA_PAUSED){
   char p[192],cancel[192];lp_data_path(p,sizeof(p),job->token,"pause");lp_data_path(cancel,sizeof(cancel),job->token,"cancel");
   if(exists(p)&&!exists(cancel))continue;
  }
  if(job->state==LP_DATA_COMMIT&&((!job->root[0]&&job->reserved==0)||!job->sha256[0]))continue;
  found=1;break;
 }
 sceIoDclose(dir);if(!found){sce_paf_free(job);return;}
 active=running;current=job;lastReport=0;rateTime=rateBytes=0;rate=0;
 const char*settings=!strcmp(job->owner,"WFFS90042")?"ux0:data/WolffsStoreBgTest/settings.txt":"ux0:data/WolffsStore/settings.txt";
 char locale[128]={};SceUID loc=sceIoOpen(settings,SCE_O_RDONLY,0);
 if(loc>=0){int n=sceIoRead(loc,locale,sizeof(locale)-1);sceIoClose(loc);if(n<0)locale[0]=0;}
 fm_native_progress_language(!strncmp(locale,"lang=pt",7));

 char cancel[192];lp_data_path(cancel,sizeof(cancel),job->token,"cancel");
 if(exists(cancel)&&job->state==LP_DATA_QUEUED){job->state=LP_DATA_CANCELLED;job->result=STOP;lp_data_save(job,"status",1);sce_paf_free(job);current=nullptr;return;}
 job->reserved2=0;
 char titleid[10]={};char iconmeta[192];
 lp_data_path(iconmeta,sizeof(iconmeta),job->token,"notification.titleid");
 SceUID meta=sceIoOpen(iconmeta,SCE_O_RDONLY,0);
 if(meta>=0){int n=sceIoRead(meta,titleid,sizeof(titleid));sceIoClose(meta);if(n!=9)titleid[0]=0;}
 if(!lp_data_icon_title_valid(titleid))titleid[0]=0;
 if(job->reserved==LP_DATA_VPK_FILE||job->reserved==LP_DATA_BETA_ZIP)sceClibSnprintf(titleid,sizeof(titleid),"%s",job->owner);
 if(!titleid[0]&&job->reserved==LP_DATA_R2_RE4)sceClibSnprintf(titleid,sizeof(titleid),"RE4GC0001");
 int notice=lp_native_download_begin(job->token,job->title,titleid,job->owner);trace("notice-icon-hook",fm_native_progress_icon_hook());trace("notice-icon-applied",fm_native_progress_icon_applied());if(notice<0){trace("notice-begin",notice);if(fm_native_progress_busy()){sce_paf_free(job);current=nullptr;return;}}
 trace("start",0);int result=process_job();
 if((result==-5||result==KEEP_PARTIAL)&&!cancel_requested()&&!pause_requested()&&lp_data_can_pause(job)){
  char pause[192],part[192];SceIoStat stat={};
  lp_data_path(part,sizeof(part),job->token,"archive.part");
  if(sceIoGetstat(part,&stat)>=0&&SCE_S_ISREG(stat.st_mode)&&stat.st_size>0&&(uint64_t)stat.st_size<=job->total){
   lp_data_path(pause,sizeof(pause),job->token,"pause");
   SceUID fd=sceIoOpen(pause,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);
   if(fd>=0){int n=sceIoWrite(fd,"1",1);int c=sceIoClose(fd);if(n!=1||c<0)sceIoRemove(pause);}
   if(exists(pause)){trace("network-retry-preserved",-5);result=STOP;}
  }
 }
 if(result==-5&&pause_requested()&&!cancel_requested())result=STOP;
 if(result==STOP&&pause_requested()&&!cancel_requested()){
  job->state=LP_DATA_DOWNLOAD;job->reserved2=LP_DATA_PAUSED;job->result=0;
  char part[192];lp_data_path(part,sizeof(part),job->token,"archive.part");SceIoStat stat={};
  if(sceIoGetstat(part,&stat)>=0&&stat.st_size>=0&&(uint64_t)stat.st_size<=job->total)job->downloaded=(uint64_t)stat.st_size;
  int saved=lp_data_save(job,"status",1);trace("paused",saved);
  fm_native_progress_finish(saved<0?saved:LP_DATA_PAUSE_RESULT);
  sce_paf_free(job);current=nullptr;return;
 }
 if(lp_data_is_diagnostic(job)&&result<0){
  char backup[192],target[192];lp_data_path(backup,sizeof(backup),job->token,"diagnostic.previous");
  sceClibSnprintf(target,sizeof(target),"ux0:data/%s",LP_DIAG_ROOT);
  if(!exists(target)&&diagnostic_folder_safe(backup)){int restored=sceIoRename(backup,target);if(restored<0)trace("diagnostic-restore",restored);else sceIoSync("ux0:",0);}
 }
 trace("finish",result);
 job->result=result;job->state=result>=0?LP_DATA_DONE:result==STOP?LP_DATA_CANCELLED:LP_DATA_ERROR;
 int saved=lp_data_save(job,"status",1);if(saved<0)result=saved;
 fm_native_progress_update(result>=0?100:0,result>=0?(job->reserved==LP_DATA_VPK_FILE?fm_native_progress_text("VPK pronto para instalar na loja","VPK ready to install in Store"):(job->reserved==LP_DATA_R2_RE4||job->reserved==LP_DATA_BETA_ZIP)?fm_native_progress_text("ZIP salvo em Downloads","ZIP saved in Downloads"):fm_native_progress_text("Dados prontos","Data ready")):fm_native_progress_text("Download interrompido","Download interrupted"));fm_native_progress_finish(result);
 if(saved>=0&&result>=0&&lp_data_is_diagnostic(job)){
  char backup[1024];lp_data_path(backup,sizeof(backup),job->token,"diagnostic.previous");
  if(diagnostic_folder_safe(backup)){int removed=remove_tree(backup,strlen(backup),0);if(removed<0)trace("diagnostic-cleanup",removed);}
 }
 if(saved>=0&&result>=0&&job->reserved==0){char target[192],backup[1024];sceClibSnprintf(target,sizeof(target),"ux0:data/%s",job->root);lp_data_path(backup,sizeof(backup),job->token,"publish.previous");if(marker_valid(target)){int removed=remove_tree(backup,strlen(backup),0);if(removed<0)trace("publish-backup-retained",removed);}}
 if(saved>=0){char path[1024];lp_data_path(path,sizeof(path),job->token,"pause");sceIoRemove(path);lp_data_path(path,sizeof(path),job->token,"archive.part");if(result>=0||result==STOP)sceIoRemove(path);else trace("terminal-partial-retained",result);lp_data_path(path,sizeof(path),job->token,"stage");remove_tree(path,strlen(path),0);}
 sce_paf_free(job);current=nullptr;
}
