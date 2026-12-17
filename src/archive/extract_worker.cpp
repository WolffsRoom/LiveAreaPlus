/* GPL-3.0-or-later. Optional local ZIP jobs; no promoter, browser or owner hooks. */
#include "liveareaplus/extract_job.h"
#include "liveareaplus/metrics.h"
#include "core/background_zip.h"
#include "native_progress.h"
#include "native_queue.h"
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <string.h>
extern "C" void*sce_paf_malloc(size_t);
extern "C" void sce_paf_free(void*);
#define BAD ((int)0x80010016)
#define STOP ((int)0x80010004)
#define MISSING ((int)0x80010002)
struct Context{LpExtractJob*job;volatile int*active;SceUID input,output;char stage[1024],path[1024];uint64_t reported;LpReadCursor cursor;LpDirCache dirs;};
static int cancelled(Context*c){char p[192];lp_extract_path(p,sizeof(p),c->job->token,"cancel");SceIoStat st={};return !*c->active||fm_native_progress_cancelled()||sceIoGetstat(p,&st)>=0;}
static int64_t seek(void*u,uint64_t p){return sceIoLseek(((Context*)u)->input,p,SCE_SEEK_SET);}
static int read(void*u,void*p,size_t n){return sceIoRead(((Context*)u)->input,p,n);}
static int read_at(void*u,uint64_t p,void*b,size_t n){auto*c=(Context*)u;if(cancelled(c))return STOP;LpReadOps io={c,seek,read};return lp_read_at(&c->cursor,&io,p,b,n)==LP_OK?0:BAD;}
static int mkdir(void*,const char*p){int r=sceIoMkdir(p,0777);if((uint32_t)r==0x80010011u){SceIoStat st={};return sceIoGetstat(p,&st)>=0&&SCE_S_ISDIR(st.st_mode)?0:BAD;}return r;}
static int begin(void*u,const char*name,uint64_t){
 auto*c=(Context*)u;if(cancelled(c))return STOP;unsigned depth=0;for(const char*p=name;*p;++p)if(*p=='/'&&++depth>48)return BAD;
 if(!strcmp(name,".lp-extract-owner"))return BAD;
 int n=sceClibSnprintf(c->path,sizeof(c->path),"%s/%s",c->stage,name);if(n<0||n>=(int)sizeof(c->path))return BAD;
 for(char*p=c->path+strlen(c->stage)+1;*p;++p)if(*p=='/'){*p=0;int r=lp_ensure_directory(&c->dirs,c->path,mkdir,nullptr);*p='/';if(r<0)return r;}
 c->output=sceIoOpen(c->path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);return c->output<0?c->output:1;
}
static int directory(void*u,const char*name){
 auto*c=(Context*)u;if(cancelled(c))return STOP;size_t len=strlen(name);while(len&&name[len-1]=='/')--len;
 if(!len||len>900)return BAD;char path[1024];int n=sceClibSnprintf(path,sizeof(path),"%s/%.*s",c->stage,(int)len,name);if(n<0||n>=(int)sizeof(path))return BAD;
 unsigned depth=0;for(char*p=path+strlen(c->stage)+1;;++p)if(*p=='/'||!*p){if(++depth>48)return BAD;char saved=*p;*p=0;int r=lp_ensure_directory(&c->dirs,path,mkdir,nullptr);*p=saved;if(r<0)return r;if(!saved)return 0;}
}
static int write(void*u,const void*p,size_t n){
 auto*c=(Context*)u;if(cancelled(c))return STOP;
 for(size_t at=0;at<n;){int r=sceIoWrite(c->output,(const char*)p+at,n-at);if(r<=0)return r<0?r:BAD;at+=r;}
 c->job->written+=n;uint64_t now=sceKernelGetProcessTimeWide();
 if(now-c->reported>=1000000){c->reported=now;char sub[128];unsigned pc=c->job->total?(unsigned)((double)c->job->written*99/c->job->total):0;if(pc>99)pc=99;
  sceClibSnprintf(sub,sizeof(sub),"%s %u%% | %u MB",fm_native_progress_text("Extraindo...","Extracting..."),pc,(unsigned)(c->job->written/1000000));fm_native_progress_update((float)pc,sub);lp_extract_save(c->job);sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);sceKernelDelayThread(1000);}
 return 0;
}
static int end(void*u,int ok){auto*c=(Context*)u;int r=sceIoClose(c->output);c->output=-1;if(!ok)sceIoRemove(c->path);return r;}
static int remove_tree(char*p,size_t n,unsigned depth){
 if(depth>50)return BAD;SceIoStat st={};int r=sceIoGetstat(p,&st);if(r<0)return r==MISSING?0:r;if(!SCE_S_ISDIR(st.st_mode))return sceIoRemove(p);
 SceUID d=sceIoDopen(p);if(d<0)return d;auto*e=(SceIoDirent*)sce_paf_malloc(sizeof(SceIoDirent));if(!e){sceIoDclose(d);return BAD;}
 while((r=sceIoDread(d,e))>0){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;size_t z=sceClibStrnlen(e->d_name,sizeof(e->d_name));if(!z||z>=sizeof(e->d_name)||n+z+2>=1024||strchr(e->d_name,':')||strchr(e->d_name,'/')||strchr(e->d_name,'\\')){r=BAD;break;}p[n]='/';memcpy(p+n+1,e->d_name,z+1);r=remove_tree(p,n+z+1,depth+1);p[n]=0;if(r<0)break;}
 sce_paf_free(e);sceIoDclose(d);return r<0?r:sceIoRmdir(p);
}
static int owner_marker(const char*stage,uint32_t token,int create){
 char p[1024];int n=sceClibSnprintf(p,sizeof(p),"%s/.lp-extract-owner",stage);if(n<0||n>=(int)sizeof(p))return BAD;
 uint32_t marker[2]={LP_EXTRACT_MAGIC,token};SceUID f=sceIoOpen(p,create?SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL:SCE_O_RDONLY,0666);if(f<0)return f;
 int r;if(create)r=sceIoWrite(f,marker,sizeof(marker))==(int)sizeof(marker)?0:BAD;else{uint32_t read[2];r=sceIoRead(f,read,sizeof(read))==(int)sizeof(read)&&read[0]==marker[0]&&read[1]==token?0:BAD;}
 sceIoClose(f);return r;
}
static int process(Context*c){
 auto*j=c->job;if(!lp_extract_valid(j)||!fm_source_path_physical(j->source))return BAD;
 if(sceClibSnprintf(c->stage,sizeof(c->stage),"%s.extract-%08x.tmp",j->destination,(unsigned)j->token)>=(int)sizeof(c->stage))return BAD;
 SceIoStat st={};int present=sceIoGetstat(j->destination,&st);
 if(j->state==LP_EXTRACT_COMMIT&&present>=0&&owner_marker(j->destination,j->token,0)>=0)return 0;
 if(present>=0)return (int)0x80010011;if(present!=MISSING)return present;
 // A reboot interrupts extraction. Remove only an explicitly owned stage;
 // never guess ownership from a filename, and never replay a partial ZIP.
 if(j->state!=LP_EXTRACT_QUEUED){if(owner_marker(c->stage,j->token,0)>=0)remove_tree(c->stage,strlen(c->stage),0);return STOP;}
 FmSourceProof observed={};int r=fm_source_proof_file(j->source,&observed,sce_paf_malloc,sce_paf_free);if(r<0||!fm_source_proof_equal(&j->proof,&observed))return r<0?r:BAD;
 if(cancelled(c))return STOP;
 r=sceIoMkdir(c->stage,0777);if(r<0){if(owner_marker(c->stage,j->token,0)>=0)remove_tree(c->stage,strlen(c->stage),0);return r;}r=owner_marker(c->stage,j->token,1);if(r<0){sceIoRmdir(c->stage);return r;}
 j->state=LP_EXTRACT_RUNNING;j->written=0;r=lp_extract_save(j);if(r<0){remove_tree(c->stage,strlen(c->stage),0);return r;}
 c->input=sceIoOpen(j->source,SCE_O_RDONLY,0);if(c->input<0)r=c->input;
 else {FmZipIo io={c,j->source_size,read_at,begin,write,end,sce_paf_malloc,sce_paf_free,directory};r=fm_zip_extract_data(&io);if(c->output>=0)end(c,0);sceIoClose(c->input);c->input=-1;}
 if(r>=0){r=fm_source_proof_file(j->source,&observed,sce_paf_malloc,sce_paf_free);if(r>=0&&!fm_source_proof_equal(&j->proof,&observed))r=BAD;}
 if(r>=0&&cancelled(c))r=STOP;
 if(r>=0){j->state=LP_EXTRACT_COMMIT;r=lp_extract_save(j);}
 if(r>=0){int exists=sceIoGetstat(j->destination,&st);if(exists>=0)r=(int)0x80010011;else if(exists!=MISSING)r=exists;else r=sceIoRename(c->stage,j->destination);}
 if(r<0&&owner_marker(c->stage,j->token,0)>=0)remove_tree(c->stage,strlen(c->stage),0);
 return r;
}
void lp_extract_poll(volatile int*active){
 if(fm_native_progress_busy())return;
 lp_extract_prune();
 SceUID d=sceIoDopen(LP_EXTRACT_ROOT);if(d<0)return;
 SceIoDirent entry={};LpExtractJob job={};unsigned scanned=0;bool found=false;
 while(*active&&sceIoDread(d,&entry)>0&&++scanned<=512){uint32_t token=0;unsigned i;for(i=0;i<8&&entry.d_name[i];++i){char c=entry.d_name[i];unsigned digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:16;if(digit>15)break;token=(token<<4)|digit;}if(i!=8||entry.d_name[8]||lp_extract_read(token,&job)<0||job.state>=LP_EXTRACT_DONE)continue;found=true;break;}
 sceIoDclose(d);if(!found||!*active)return;
 int notice=fm_native_extract_begin(job.token,job.title);if(notice<0&&fm_native_progress_busy())return;
 auto*c=(Context*)sce_paf_malloc(sizeof(Context));int result=BAD;
 if(c){sceClibMemset(c,0,sizeof(*c));c->input=c->output=-1;c->job=&job;c->active=active;result=process(c);sce_paf_free(c);}
 job.state=result>=0?LP_EXTRACT_DONE:LP_EXTRACT_ERROR;job.result=result;
 int saved=lp_extract_save(&job);fm_install_trace("zip-extract-result",result);fm_install_trace("zip-extract-status",saved);
 if(saved>=0&&result>=0){char marker[1024];sceClibSnprintf(marker,sizeof(marker),"%s/.lp-extract-owner",job.destination);sceIoRemove(marker);}
 fm_native_progress_finish(result);
}
