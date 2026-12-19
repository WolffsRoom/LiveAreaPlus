/* GPL-3.0-or-later. Quiesce shared-service work across system sleep.
 * Callbacks publish atomics only; never touch storage, PAF or notification IPC.
 */
#include "service_power.h"
#include <psp2/power.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <stdint.h>
#include <stddef.h>
extern void fm_install_trace(const char *, int);
static SceUID callback = -1;
/* 0 active, 1 suspended/resuming, 2 waiting for storage after system resume. */
static unsigned state, ready_at, events, task_active;
void lp_power_task_active(int active) {
    __atomic_store_n(&task_active, active != 0, __ATOMIC_RELEASE);
}
static int power_event(int id, int count, int flags, void *arg) {
    (void)id; (void)count; (void)arg;
    unsigned f = (unsigned)flags;
    /* Only SYSTEM events: switching apps must not pause background installs. */
    if (f & (SCE_POWER_CB_SYSTEM_SUSPEND | SCE_POWER_CB_SYSTEM_RESUMING))
        __atomic_store_n(&state, 1, __ATOMIC_RELEASE);
    else if ((f & SCE_POWER_CB_SYSTEM_RESUME) ||
             ((f & SCE_POWER_CB_AFTER_SYSTEM_RESUME) && __atomic_load_n(&state, __ATOMIC_ACQUIRE) == 1)) {
        __atomic_store_n(&ready_at, (unsigned)sceKernelGetSystemTimeWide() + 2000000u, __ATOMIC_RELEASE);
        __atomic_store_n(&state, 2, __ATOMIC_RELEASE);
    }
    __atomic_fetch_or(&events, f, __ATOMIC_ACQ_REL);
    return 0;
}
int lp_power_init(void) {
    callback = sceKernelCreateCallback("LP::Power", 0, power_event, NULL);
    if (callback < 0) return callback;
    int r = scePowerRegisterCallback(callback);
    if (r < 0) { sceKernelDeleteCallback(callback); callback = -1; }
    return r;
}
void lp_power_term(void) {
    if (callback >= 0) {
        scePowerUnregisterCallback(callback);
        sceKernelDeleteCallback(callback);
        callback = -1;
    }
}
int lp_power_available(void) {
    if (scePowerIsSuspendRequired() == SCE_TRUE) return 0;
    unsigned s = __atomic_load_n(&state, __ATOMIC_ACQUIRE);
    if (s == 2) {
        unsigned now = (unsigned)sceKernelGetSystemTimeWide();
        unsigned deadline = __atomic_load_n(&ready_at, __ATOMIC_ACQUIRE);
        if ((int32_t)(now - deadline) >= 0)
            __atomic_compare_exchange_n(&state, &s, 0, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
    }
    return __atomic_load_n(&state, __ATOMIC_ACQUIRE) == 0;
}
void lp_power_checkpoint(void) {
    /* Also dispatch callbacks during long copying/extraction operations. */
    sceKernelCheckCallback();
    while (!lp_power_available()) sceKernelDelayThreadCB(50000);
    /* Keep automatic deep sleep away from active jobs, but allow screen-off
     * and lock. Manual Power/system suspension still takes precedence. */
    if (__atomic_load_n(&task_active, __ATOMIC_ACQUIRE))
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
}
void lp_power_trace_pending(void) {
    if (!lp_power_available()) return;
    unsigned f = __atomic_exchange_n(&events, 0, __ATOMIC_ACQ_REL);
    if (f) fm_install_trace("power-events-after-settle", (int)f);
}
