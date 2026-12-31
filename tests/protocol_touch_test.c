#include "liveareaplus/data_job.h"
#include "download_choice.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 LpDataJob j={0};j.magic=LP_DATA_MAGIC;j.version=1;j.token=123;j.reserved=LP_DATA_VPK_FILE;
 strcpy(j.owner,"WFFS90042");strcpy(j.slug,"pizza");strcpy(j.title,"Pizza Tower 19 Plus");strcpy(j.url,"https://github.com/owner/repo/releases/download/test/game.vpk");strcpy(j.filename,"Pizza Tower.vpk");
 assert(sizeof(j)==2616&&lp_data_job_valid(&j));j.root[0]='x';assert(!lp_data_job_valid(&j));j.root[0]=0;
 j.unpacked=1;assert(!lp_data_job_valid(&j));j.unpacked=0;strcpy(j.filename,"../app.vpk");assert(!lp_data_job_valid(&j));strcpy(j.filename,"game.zip");assert(!lp_data_job_valid(&j));strcpy(j.filename,"game.VPK");assert(lp_data_job_valid(&j));
 strcpy(j.owner,"FILEMGR01");assert(!lp_data_job_valid(&j));strcpy(j.owner,"WFFS00042");assert(lp_data_job_valid(&j));
 char name[128];assert(!lp_vpk_candidate("Game.vpk",0,name,sizeof(name))&&!strcmp(name,"Game.vpk"));assert(!lp_vpk_candidate("Game.vpk",2,name,sizeof(name))&&!strcmp(name,"Game (2).vpk"));
 assert(!lp_vpk_name_valid(".vpk")&&!lp_vpk_name_valid("bad/name.vpk")&&!lp_vpk_name_valid("bad:game.vpk")&&!lp_vpk_name_valid("bad\nname.vpk"));
 for(int row=0;row<2;row++){WsDownloadChoiceRect r=ws_download_choice_rect(row);assert(ws_download_choice_hit(r.x,r.y)==row&&ws_download_choice_hit(r.x+r.w-1,r.y+r.h-1)==row&&ws_download_choice_hit(r.x+r.w,r.y)==-1);assert(!ws_download_choice_outside(r.x,r.y));}
 assert(ws_download_choice_hit(480,280)==-1&&ws_download_choice_hit(200,324)==-1&&ws_download_choice_outside(100,200));
 puts("PASS background VPK contract: unchanged record size, Store-only file delivery, no data roots, safe names/collisions and exact native-screen modal touch bounds");
}
