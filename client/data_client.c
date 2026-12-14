/* GPL-3.0-or-later. Client-side convenience API for the data1 queue. */
#include "liveareaplus/client.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <string.h>
#define BAD ((int)0x80010016)
#define EXISTS ((int)0x80010011)
#define MISSING ((int)0x80010002)
int lp_client_submit_data(LpDataJob*j,const char*icon){
 if(!j||j->reserved||!j->total||!j->root[0]||!j->sha256[0])return BAD;
 j->magic=LP_DATA_MAGIC;j->version=1;j->token=1;j->state=LP_DATA_QUEUED;j->result=0;j->reserved2=0;j->downloaded=j->unpacked=j->written=0;
 if(!lp_data_job_valid(j))return BAD;
 return lp_data_submit_icon(j,icon);
}
int lp_client_status(const char*owner,uint32_t token,LpDataJob*j){
 if(!lp_data_icon_title_valid(owner)||!token||!j)return BAD;
 int r=lp_data_read(token,"status",j);
 if(r<0)r=lp_data_read(token,"request",j);
 return r<0?r:strcmp(j->owner,owner)?BAD:0;
}
int lp_client_cancel(const char*owner,uint32_t token){
 LpDataJob j={0};int r=lp_client_status(owner,token,&j);
 if(r<0)return r;if(j.state>=LP_DATA_DONE)return BAD;
 return lp_data_cancel(token);
}
int lp_client_pause(const char*owner,uint32_t token,int pause){
 LpDataJob j={0};int r=lp_client_status(owner,token,&j);
 if(r<0)return r;if(!lp_data_can_pause(&j))return LP_DATA_PAUSE_STAGE;
 char path[192];lp_data_path(path,sizeof(path),token,"pause");
 if(!pause){
  if(j.reserved2!=LP_DATA_PAUSED)return LP_DATA_PAUSE_PENDING_ERROR;
  r=sceIoRemove(path);return r>=0||r==MISSING?0:r;
 }
 SceUID fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);
 if(fd==EXISTS)return 0;if(fd<0)return fd;
 int n=sceIoWrite(fd,"1",1);int c=sceIoClose(fd);
 if(n!=1||c<0){sceIoRemove(path);return n<0?n:c<0?c:(int)0x80010005;}
 return 0;
}
