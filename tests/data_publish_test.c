#include "data_publish.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {int stage,target,backup,fail_move,fail_sync,moves,syncs;} Fs;
static int*node(Fs*f,const char*p){return !strcmp(p,"stage")?&f->stage:!strcmp(p,"target")?&f->target:&f->backup;}
static int present(void*u,const char*p){return *node(u,p)!=0;}
static int owned(void*u,const char*p){return *node(u,p)==2;}
static int move(void*u,const char*a,const char*b){Fs*f=u;if(++f->moves==f->fail_move)return -5;int*x=node(f,a),*y=node(f,b);if(!*x||*y)return -17;*y=*x;*x=0;return 0;}
static int sync_fs(void*u){Fs*f=u;return ++f->syncs==f->fail_sync?-5:0;}
static int run(Fs*f){LpDataPublishIo io={f,present,owned,move,sync_fs};return lp_data_publish("stage","target","backup",&io);}
int main(void){
 Fs f={2,0,0,0,0,0,0};assert(!run(&f)&&f.target==2&&!f.stage);
 f=(Fs){2,1,0,0,0,0,0};assert(!run(&f)&&f.target==2&&f.backup==1);
 f=(Fs){2,0,1,0,0,0,0};assert(!run(&f)&&f.target==2&&f.backup==1);
 f=(Fs){0,2,1,0,0,0,0};assert(!run(&f)&&f.target==2&&!f.moves);
 f=(Fs){0,0,1,0,0,0,0};assert(run(&f)<0&&f.target==1&&!f.backup);
 f=(Fs){2,1,1,0,0,0,0};assert(run(&f)<0&&!f.moves);
 f=(Fs){2,1,0,2,0,0,0};assert(run(&f)<0&&f.target==1&&f.stage==2&&!f.backup);
 f=(Fs){2,1,0,0,1,0,0};assert(run(&f)<0&&f.target==1&&f.stage==2);
 f=(Fs){2,1,0,0,2,0,0};assert(run(&f)<0&&f.target==2&&f.backup==1);f.fail_sync=0;assert(!run(&f));
 puts("PASS data publication: fresh install, merged replacement, interrupted swap recovery, identity, rollback, conflict and sync failure");
}
