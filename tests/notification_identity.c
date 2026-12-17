#include "notification_identity.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 LpNoticeCandidate r={321,20,"NPXS19999","g00","GitHub Vita","Preparando instalação... (GHUB00001)"};
 assert(lp_notice_created(&r,320,19,r.title,r.description));
 assert(!lp_notice_created(&r,321,20,r.title,r.description));
 assert(lp_notice_bound(&r,321,r.title,r.description));assert(!lp_notice_bound(&r,320,r.title,r.description));
 assert(!lp_notice_match(&r,"Other app",r.description));assert(!lp_notice_match(&r,r.title,"Other stage"));
 r.owner="PCSA00001";assert(!lp_notice_match(&r,r.title,r.description));r.owner="NPXS19999";
 r.item="g01";assert(!lp_notice_match(&r,r.title,r.description));r.item="g00";
 r.row=0;assert(!lp_notice_created(&r,0,0,r.title,r.description));
 puts("PASS notification identity: exact channel, native title/stage, new creation evidence, bound row; rejects other apps/events and stale rows");
}
