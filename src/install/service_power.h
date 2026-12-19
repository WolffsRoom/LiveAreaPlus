#ifndef LP_SERVICE_POWER_H
#define LP_SERVICE_POWER_H
#ifdef __cplusplus
extern "C" {
#endif
/* Init/term belong to the queue thread, which dispatches its power callback. */
int lp_power_init(void);
void lp_power_term(void);
int lp_power_available(void);
void lp_power_checkpoint(void);
void lp_power_trace_pending(void);
void lp_power_task_active(int active);
#ifdef __cplusplus
}
#endif
#endif
