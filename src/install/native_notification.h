#ifndef LP_NATIVE_NOTIFICATION_H
#define LP_NATIVE_NOTIFICATION_H
#include <stdint.h>
#define LP_NOTICE_REVISION 4
#ifdef __cplusplus
extern "C" {
#endif
/* Optional metadata extension, leaving the base 2.2 producer ABI unchanged. */
void lp_notice_prepare(uint32_t token,const char*target);
void lp_notice_before(void);
void lp_notice_after(const uint16_t*title,const uint16_t*stage);
void lp_notice_validate(void);
void lp_notice_end(void);
void lp_notice_abort(void);
void lp_notice_poll(void);
void lp_notice_ready_tick(void);
#ifdef __cplusplus
}
#endif
#endif
