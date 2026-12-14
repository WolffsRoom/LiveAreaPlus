#ifndef LP_CLIENT_H
#define LP_CLIENT_H
#include "liveareaplus/service.h"
#include "liveareaplus/data_job.h"
#include "liveareaplus/media_job.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Caller provides immutable HTTPS URL, explicit fresh data root, size and SHA.
 * The owner identifies a client for routing; it is not an authentication boundary. */
int lp_client_submit_data(LpDataJob *job,const char *icon_titleid);
int lp_client_status(const char *owner,uint32_t token,LpDataJob *job);
int lp_client_cancel(const char *owner,uint32_t token);
int lp_client_pause(const char *owner,uint32_t token,int pause);
#ifdef __cplusplus
}
#endif
#endif
