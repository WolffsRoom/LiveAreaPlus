#include "livearea_cards.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(fm_card_target("-fm-continue")==1&&fm_card_target("psla:-fm-activity")==2);
 assert(fm_card_target("-fm-downloads")==3&&fm_card_target("-fm-favorites")==4&&fm_card_target("-fm-recent")==5);
 assert(!fm_card_target("-fm-continue extra")&&!fm_card_target("ux0:app")&&!fm_card_target(NULL));
 assert(fm_card_path_valid("ux0:Downloads")&&fm_card_path_valid("uma0:folder/a.png"));
 assert(!fm_card_path_valid("pfs0:private")&&!fm_card_path_valid("ux0:Downloads/../app")&&!fm_card_path_valid("ux0:./data")&&!fm_card_path_valid("ux0:bad\npath"));
 char b[4096];int n=fm_card_frame(1,"ux0:Downloads/A&B <folder>",15,NULL,1,b,sizeof(b));
 assert(n>0&&strstr(b,"A&amp;B &lt;folder&gt;")&&strstr(b,"15 itens")&&strstr(b,"psla:-fm-continue"));
 assert(fm_card_frame(1,"ux0:Downloads",UINT32_MAX,NULL,1,b,sizeof(b))>0&&!strstr(b,"4294967295"));
 FmCardActivity a={FM_CARD_MAGIC,1,68,1,"RE4","Extraindo..."};assert(fm_card_activity_valid(&a));
 assert(fm_card_frame(3,"",0,&a,1,b,sizeof(b))>0&&strstr(b,"68%")&&strstr(b,"RE4"));
 a.phase=2;assert(fm_card_frame(3,"",0,&a,0,b,sizeof(b))>0&&!strstr(b,"68%")&&!strstr(b,"Extraindo...0"));
 a.percent=101;assert(!fm_card_activity_valid(&a));a.percent=0;memset(a.title,'a',sizeof(a.title));assert(!fm_card_activity_valid(&a));
 assert(fm_card_frame(5,"",0,NULL,1,b,sizeof(b))>0&&strstr(b,"autoflip=\"6\"")&&strstr(b,"psla:-fm-favorites")&&strstr(b,"psla:-fm-downloads")&&strstr(b,"psla:-fm-recent"));
 assert(fm_card_frame(7,"",0,NULL,1,b,sizeof(b))<0&&fm_card_frame(5,"",0,NULL,1,b,64)<0);
 puts("PASS native card documents: exact launch targets, path bounds/traversal, XML escaping, unknown count, progress/terminal states, malformed activity and buffer limits");
}
