#include "tai_file_io.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <stdlib.h>
#include <string.h>
static int sync_device(const char*path){const char*c=strchr(path,':');if(!c||c-path>12)return FM_TAI_INVALID;char dev[16];size_t n=c-path+1;memcpy(dev,path,n);dev[n]=0;return sceIoSync(dev,0);}
static int read_file(void*u,const char*path,char**p,size_t*n){
 (void)u;*p=NULL;*n=0;SceIoStat st={0};int r=sceIoGetstat(path,&st);if(r<0)return r;
 if(!SCE_S_ISREG(st.st_mode)||st.st_size<0||st.st_size>FM_TAI_MAX_SIZE)return FM_TAI_INVALID;
 SceUID fd=sceIoOpen(path,SCE_O_RDONLY,0);if(fd<0)return fd;
 size_t z=(size_t)st.st_size;char*b=malloc(z+1);if(!b){sceIoClose(fd);return FM_TAI_NOMEM;}
 size_t done=0;while(done<z){int got=sceIoRead(fd,b+done,z-done);if(got<=0){free(b);sceIoClose(fd);return got<0?got:FM_TAI_IO;}done+=got;}
 char extra;int tail=sceIoRead(fd,&extra,1);sceIoClose(fd);if(tail!=0){free(b);return FM_TAI_CHANGED;}b[z]=0;*p=b;*n=z;return 0;
}
static int exists(void*u,const char*path){(void)u;SceIoStat st={0};return sceIoGetstat(path,&st)>=0;}
static int write_new(void*u,const char*path,const char*p,size_t n){
 (void)u;SceUID fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0600);if(fd<0)return fd;
 size_t done=0;int result=0;while(done<n){int w=sceIoWrite(fd,p+done,n-done);if(w<=0){result=w<0?w:FM_TAI_IO;break;}done+=w;}
 int close=sceIoClose(fd);if(result>=0&&close<0)result=close;
 if(result>=0){int sync=sync_device(path);if(sync<0)result=sync;}return result;
}
/* A failed sync after a successful rename must not be reported as "not moved".
 * The transaction verifies the final contents and retains a separate backup. */
static int rename_new(void*u,const char*from,const char*to){if(exists(u,to))return FM_TAI_DUPLICATE;int r=sceIoRename(from,to);if(r>=0)sync_device(to);return r;}
static int remove_file(void*u,const char*path){(void)u;return sceIoRemove(path);}
static const FmTaiFileIo io={NULL,read_file,write_new,rename_new,remove_file,exists};
const FmTaiFileIo *fm_tai_vita_io(void){return &io;}
