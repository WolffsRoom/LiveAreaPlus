#include "liveareaplus/extract_job.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <string.h>
#define BAD ((int)0x80010016)
#define MISSING ((int)0x80010002)
void lp_extract_path(char*out,size_t size,uint32_t token,const char*leaf){sceClibSnprintf(out,size,LP_EXTRACT_ROOT "/%08x/%s",(unsigned)token,leaf);}
static int read_file(const char*path,void*out,size_t size){SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return fd;int result=0;size_t at=0;while(at<size){int n=sceIoRead(fd,(char*)out+at,size-at);if(n<=0){result=n<0?n:BAD;break;}at+=n;}if(!result){char extra;int n=sceIoRead(fd,&extra,1);if(n)result=n<0?n:BAD;}int closed=sceIoClose(fd);return result<0?result:closed;}
int lp_extract_read(uint32_t token,LpExtractJob*j){char path[192];lp_extract_path(path,sizeof(path),token,"job");int r=read_file(path,j,sizeof(*j));if(r<0){lp_extract_path(path,sizeof(path),token,"job.bak");r=read_file(path,j,sizeof(*j));}return r<0?r:lp_extract_valid(j)&&j->token==token?0:BAD;}
int lp_extract_save(const LpExtractJob*j){
 if(!lp_extract_valid(j))return BAD;char path[192],tmp[192],backup[192];lp_extract_path(path,sizeof(path),j->token,"job");lp_extract_path(tmp,sizeof(tmp),j->token,"job.tmp");lp_extract_path(backup,sizeof(backup),j->token,"job.bak");
 SceUID fd=sceIoOpen(tmp,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);if(fd<0)return fd;int result=0;
 for(size_t at=0;at<sizeof(*j);){int n=sceIoWrite(fd,(const char*)j+at,sizeof(*j)-at);if(n<=0){result=n<0?n:BAD;break;}at+=n;}
 int closed=sceIoClose(fd);if(result>=0&&closed<0)result=closed;if(result<0){sceIoRemove(tmp);return result;}
 SceIoStat st={};int old=sceIoGetstat(path,&st);if(old>=0){int r=sceIoRemove(backup);if(r<0&&r!=MISSING)return r;r=sceIoRename(path,backup);if(r<0)return r;}else if(old!=MISSING)return old;
 result=sceIoRename(tmp,path);if(result<0){if(old>=0)sceIoRename(backup,path);return result;}return 0;
}
int lp_extract_probe(void){
 int r=sceIoRemove(LP_EXTRACT_READY);if(r<0&&r!=MISSING)return r;
 for(unsigned i=0;i<30;++i){char tag[32]={0};SceUID fd=sceIoOpen(LP_EXTRACT_READY,SCE_O_RDONLY,0);if(fd>=0){int n=sceIoRead(fd,tag,sizeof(tag));sceIoClose(fd);if(n==(int)(sizeof(LP_EXTRACT_TAG)-1)&&!memcmp(tag,LP_EXTRACT_TAG,n))return 0;}sceKernelDelayThread(100000);}
 return -10002; /* Existing compatible base service needs an extension-capable reboot. */
}
void lp_extract_ready_tick(void){SceIoStat st={};if(sceIoGetstat(LP_EXTRACT_READY,&st)>=0)return;SceUID fd=sceIoOpen(LP_EXTRACT_READY,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);if(fd>=0){sceIoWrite(fd,LP_EXTRACT_TAG,sizeof(LP_EXTRACT_TAG)-1);sceIoClose(fd);}}
int lp_extract_source_busy(const char*path){
 if(!path||!*path)return 0;SceUID d=sceIoDopen(LP_EXTRACT_ROOT);if(d<0)return d==MISSING?0:1;SceIoDirent ent={0};unsigned scanned=0;int busy=0;
 while(sceIoDread(d,&ent)>0){if(++scanned>512){busy=1;break;}uint32_t token=0;unsigned i;for(i=0;i<8&&ent.d_name[i];++i){char c=ent.d_name[i];unsigned digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:16;if(digit>15)break;token=(token<<4)|digit;}if(i!=8||ent.d_name[8])continue;
  LpExtractJob j={0};if(lp_extract_read(token,&j)<0)continue;if(j.state>=LP_EXTRACT_DONE)continue;size_t n=strlen(path);if(!strncmp(path,j.source,n)&&(j.source[n]==0||j.source[n]=='/')){busy=1;break;}}
 sceIoDclose(d);return busy;
}

void lp_extract_prune(void){
 /* Keep the latest twenty terminal records. Pending jobs and unknown files
  * are untouched; no recursive cleanup or source/destination deletion. */
 for(unsigned round=0;round<512;++round){SceUID d=sceIoDopen(LP_EXTRACT_ROOT);if(d<0)return;SceIoDirent ent={0};unsigned total=0,seen=0;uint32_t oldest=0;uint64_t oldestTime=UINT64_MAX;
  while(sceIoDread(d,&ent)>0&&++seen<=512){uint32_t token=0;unsigned i;for(i=0;i<8&&ent.d_name[i];++i){char c=ent.d_name[i];unsigned digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:16;if(digit>15)break;token=(token<<4)|digit;}if(i!=8||ent.d_name[8])continue;LpExtractJob j={0};if(lp_extract_read(token,&j)<0||j.state<LP_EXTRACT_DONE)continue;++total;if(!oldest||j.created<oldestTime||(j.created==oldestTime&&token<oldest)){oldest=token;oldestTime=j.created;}}
  sceIoDclose(d);if(total<=20||!oldest)return;char p[192];const char*leaves[]={"job","job.bak","job.tmp","cancel"};for(unsigned i=0;i<4;++i){lp_extract_path(p,sizeof(p),oldest,leaves[i]);sceIoRemove(p);}lp_extract_path(p,sizeof(p),oldest,"");if(sceIoRmdir(p)<0)return;
 }
}
