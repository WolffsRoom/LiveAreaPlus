#include <stdint.h>
struct SceNotificationUtilProgressInitParam {};
struct SceNotificationUtilProgressUpdateParam {uint16_t notificationText[63];int16_t z0;uint16_t notificationSubText[63];int16_t z1;float targetProgress;char reserved[56];};
struct SceNotificationUtilProgressFinishParam {uint16_t notificationText[63];int16_t z0;uint16_t notificationSubText[63];int16_t z1;char path[1000];};
int sceNotificationUtilProgressBegin(SceNotificationUtilProgressInitParam*);
int sceNotificationUtilProgressUpdate(SceNotificationUtilProgressUpdateParam*);
int sceNotificationUtilProgressFinish(SceNotificationUtilProgressFinishParam*);
int sceNotificationUtilSendNotification(const uint16_t*);
