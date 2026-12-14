#ifndef LP_VITA_MOCK_H
#define LP_VITA_MOCK_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
typedef int SceUID;
typedef struct {int st_mode;int64_t st_size;} SceIoStat;
typedef struct {uint64_t tick;} SceRtcTick;
#define SCE_O_RDONLY 1
#define SCE_S_ISREG(x) ((x)==1)
#define sceClibSnprintf snprintf
int sceIoOpen(const char*,int,int);
int sceIoRead(int,void*,size_t);
int sceIoClose(int);
int sceIoRemove(const char*);
int sceIoGetstat(const char*,SceIoStat*);
int sceIoMkdir(const char*,int);
int sceIoSync(const char*,int);
int sceAppMgrGetIdByName(SceUID*,const char*);
int sceRtcGetCurrentTick(SceRtcTick*);
uint64_t sceKernelGetSystemTimeWide(void);
int sceKernelDelayThread(unsigned);
int taiLoadStartModuleForPid(SceUID,const char*,int,void*,int);
#endif
