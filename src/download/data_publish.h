#ifndef LP_DATA_PUBLISH_H
#define LP_DATA_PUBLISH_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {void*user;int(*present)(void*,const char*);int(*owned)(void*,const char*);int(*rename)(void*,const char*,const char*);int(*sync)(void*);} LpDataPublishIo;
int lp_data_publish(const char*,const char*,const char*,const LpDataPublishIo*);
#ifdef __cplusplus
}
#endif
#endif
