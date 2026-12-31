#ifndef FM_CARD_MOCK_H
#define FM_CARD_MOCK_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
typedef int SceUID;
typedef struct {uint32_t st_mode;int64_t st_size;}SceIoStat;
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 4
#define SCE_O_TRUNC 8
#define SCE_SYSMODULE_LIVEAREA 0x23
#define sceClibSnprintf snprintf
uint64_t sceKernelGetProcessTimeWide(void);
int sceAppMgrGetDevInfo(const char*,uint64_t*,uint64_t*);
int sceSysmoduleIsLoaded(int);int sceSysmoduleLoadModule(int);
int sceIoGetstat(const char*,SceIoStat*);int sceIoOpen(const char*,int,int);
int sceIoWrite(int,const void*,size_t);int sceIoClose(int);int sceIoRemove(const char*);int sceIoRename(const char*,const char*);
#endif
