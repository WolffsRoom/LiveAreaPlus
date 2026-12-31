#ifndef FM_LIVEAREA_CARDS_H
#define FM_LIVEAREA_CARDS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define FM_CARD_DIR "ux0:data/FileManager/livearea"
#define FM_CARD_ACTIVITY FM_CARD_DIR "/activity.bin"
#define FM_CARD_ENABLED FM_CARD_DIR "/enabled"
#define FM_CARD_DASHBOARD_ENABLED FM_CARD_DIR "/dashboard-v3"
#define FM_CARD_MAGIC 0x464d4c31u
typedef struct {uint32_t magic,phase,percent,pt;char title[128],stage[192];} FmCardActivity;
int fm_card_folder_target(const char *command,char *out,size_t cap);
int fm_dashboard_favorites(const char *const *paths,unsigned count,int pt,char *xml,size_t cap);
int fm_dashboard_activity_frame(const FmCardActivity *activity,uint64_t total,uint64_t available,int pt,char *xml,size_t cap);
int fm_card_activity_valid(const FmCardActivity *a);
int fm_card_target(const char *command);
int fm_card_path_valid(const char *path);
int fm_card_frame(unsigned frame,const char *path,unsigned count,const FmCardActivity *activity,int pt,char *xml,size_t cap);
int fm_dashboard_frame(unsigned frame,const char *path,const char *ftp,uint64_t total,uint64_t free_bytes,int pt,char *xml,size_t cap);
#ifdef __cplusplus
}
#endif
#endif
