#ifndef WS_DOWNLOAD_CHOICE_H
#define WS_DOWNLOAD_CHOICE_H
typedef struct {float x,y,w,h;} WsDownloadChoiceRect;
static inline WsDownloadChoiceRect ws_download_choice_rect(int row){WsDownloadChoiceRect r={184+306*row,250,286,74};return r;}
static inline int ws_download_choice_hit(float x,float y){for(int row=0;row<2;row++){WsDownloadChoiceRect r=ws_download_choice_rect(row);if(x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return row;}return -1;}
static inline int ws_download_choice_outside(float x,float y){return x<150||x>=810||y<118||y>=426;}
#endif
