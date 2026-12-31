#include "liveareaplus/http_body.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {const char*p;size_t n,at,fragment;} Source;
static int read_source(void*u,void*out,size_t n){Source*s=u;if(n>s->fragment)n=s->fragment;if(n>s->n-s->at)n=s->n-s->at;memcpy(out,s->p+s->at,n);s->at+=n;return (int)n;}
static int decode(const char*wire,unsigned mode,uint64_t length,char*out){Source s={wire,strlen(wire),0,2};LpHttpHeaders h={0};h.chunked=mode==1;h.has_length=mode==2;h.length=length;LpHttpBody b;lp_http_body_init(&b,&h,&s,read_source);int total=0,n;while((n=lp_http_body_read(&b,out+total,64))>0){total+=n;assert(total<200);}out[total]=0;return n<0?n:total;}
int main(void){char out[256];
 assert(decode("4\r\nWiki\r\n5;ext=yes\r\npedia\r\n0\r\nETag: x\r\n\r\n",1,0,out)==9&&!strcmp(out,"Wikipedia"));
 assert(decode("hello",2,5,out)==5&&!strcmp(out,"hello"));assert(decode("close body",3,0,out)==10);
 assert(decode("short",2,8,out)<0);assert(decode("4\r\nabc",1,0,out)<0);assert(decode("Z\r\n",1,0,out)<0);
 assert(decode("4\nWiki",1,0,out)<0);assert(decode("0\r\nbad trailer\r\n\r\n",1,0,out)<0);assert(decode("FFFFFFFFFFFFFFFF\r\n",1,0,out)<0);
 assert(decode("",2,0,out)==0);puts("PASS streaming bodies: fragmented length/chunks/EOF, extensions/trailers, truncation, malformed framing and size bounds");
}
