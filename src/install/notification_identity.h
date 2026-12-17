#ifndef LP_NOTIFICATION_IDENTITY_H
#define LP_NOTIFICATION_IDENTITY_H
#include <stdint.h>
#include <string.h>
/* ProgressBegin's own channel, observed on FW 3.65. No enumeration, SQL writes
 * or system-owner hook. Exact native strings include the app Title ID. */
typedef struct LpNoticeCandidate {
 int64_t row;
 uint32_t hash;
 const char *owner,*item,*title,*description;
} LpNoticeCandidate;
static inline int lp_notice_match(const LpNoticeCandidate*r,const char*title,const char*description){
 return r&&r->row>0&&r->owner&&r->item&&r->title&&r->description&&title&&description&&
  !strcmp(r->owner,"NPXS19999")&&!strcmp(r->item,"g00")&&!strcmp(r->title,title)&&!strcmp(r->description,description);
}
static inline int lp_notice_created(const LpNoticeCandidate*r,int64_t before,uint32_t old_hash,const char*title,const char*description){
 return lp_notice_match(r,title,description)&&(r->row!=before||r->hash!=old_hash);
}
static inline int lp_notice_bound(const LpNoticeCandidate*r,int64_t row,const char*title,const char*description){
 return row>0&&r&&r->row==row&&lp_notice_match(r,title,description);
}
#endif
