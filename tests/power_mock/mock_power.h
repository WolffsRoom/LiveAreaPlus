#ifndef LP_POWER_MOCK
#define LP_POWER_MOCK
#include <stdint.h>
typedef int SceUID;
#define SCE_TRUE 1
#define SCE_POWER_CB_AFTER_SYSTEM_RESUME 0x80
#define SCE_POWER_CB_SYSTEM_SUSPEND 0x10000
#define SCE_POWER_CB_SYSTEM_RESUMING 0x20000
#define SCE_POWER_CB_SYSTEM_RESUME 0x40000
#define SCE_POWER_CB_UNK_0x100000 0x100000
#define SCE_POWER_CB_APP_RESUME 0x200000
#define SCE_POWER_CB_APP_SUSPEND 0x400000
#define SCE_POWER_CB_APP_RESUMING 0x800000
#define SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND 1
int sceKernelCreateCallback(const char*,int,int(*)(int,int,int,void*),void*);
int scePowerRegisterCallback(int);
int scePowerUnregisterCallback(int);
int sceKernelDeleteCallback(int);
int scePowerIsSuspendRequired(void);
uint64_t sceKernelGetSystemTimeWide(void);
int sceKernelCheckCallback(void);
int sceKernelDelayThreadCB(unsigned);
int sceKernelPowerTick(int);
#endif
