#ifndef FM_NATIVE_PROGRESS_H
#define FM_NATIVE_PROGRESS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int fm_native_extract_begin(uint32_t token,const char *title);
int fm_native_progress_begin(uint32_t token,const char *title,const char *titleid);
int lp_native_download_begin(uint32_t token,const char *title,const char *target,const char *owner);
void fm_native_progress_language(int pt);
const char *fm_native_progress_text(const char *pt,const char *en);
int fm_native_progress_icon_hook(void);
int fm_native_progress_icon_applied(void);
/* Literal-text fallback. The active progress owner already reports its result. */
int fm_native_status_notice(const char *titleid,const char *title,const char *message);
int fm_native_progress_update(float percent,const char *stage);
int fm_native_progress_finish(int result);
int fm_native_progress_cancelled(void);
int fm_native_progress_busy(void);
int fm_native_progress_can_unload(void);
int fm_native_progress_matches(uint32_t token);
#ifdef __cplusplus
}
#endif
#endif
