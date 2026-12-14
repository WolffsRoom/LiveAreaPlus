#ifndef LP_DATA_WORKER_H
#define LP_DATA_WORKER_H
#ifdef __cplusplus
extern "C" {
#endif
int lp_network_ready(void);
void lp_data_ready_tick(void);
void lp_data_poll(volatile int *running);
#ifdef __cplusplus
}
#endif
#endif
