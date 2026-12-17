#ifndef LP_NOTICE_MOCK_H
#define LP_NOTICE_MOCK_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
typedef int SceUID;
struct SceIoStat {uint32_t st_mode;int64_t st_size;};
struct SceIoDirent {SceIoStat d_stat;char d_name[256];};
#define SCE_O_RDONLY 1
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 4
#define SCE_O_EXCL 8
#define SCE_S_ISREG(m) ((m)==1)
#define sceClibSnprintf snprintf
int sceIoGetstat(const char*,SceIoStat*);
int sceIoOpen(const char*,int,int);
int sceIoRead(int,void*,size_t);
int sceIoWrite(int,const void*,size_t);
int sceIoClose(int);
int sceIoRename(const char*,const char*);
int sceIoRemove(const char*);
int sceIoMkdir(const char*,int);
int sceIoDopen(const char*);
int sceIoDread(int,SceIoDirent*);
int sceIoDclose(int);
#endif
