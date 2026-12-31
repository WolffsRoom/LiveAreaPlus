/* GPL-3.0-or-later. Bounded streaming HTTP/1.x body framing. */
#include "liveareaplus/http_body.h"
#include <string.h>
#define LIMIT UINT64_C(17179869184)
void lp_http_body_init(LpHttpBody*b,const LpHttpHeaders*h,void*u,LpBodyRead r){memset(b,0,sizeof(*b));b->user=u;b->read=r;b->remaining=h->length;b->mode=h->chunked?1:h->has_length?2:3;}
static int one(LpHttpBody*b,unsigned char*out){int r=b->read(b->user,out,1);return r==1?0:r<0?r:-5;}
static int line(LpHttpBody*b,char*out,size_t cap){size_t n=0;for(;;){unsigned char c;int r=one(b,&c);if(r<0)return r;if(c=='\r'){r=one(b,&c);if(r<0)return r;if(c!='\n')return -22;out[n]=0;return (int)n;}if(c=='\n'||!c||n+1>=cap)return -22;out[n++]=(char)c;}}
int lp_http_body_read(LpHttpBody*b,void*out,size_t cap){
 if(!b||!out||!b->read||!cap||cap>65536)return -22;if(b->done)return 0;
 if(b->mode==1){
  if(!b->chunk){
   if(b->need_crlf){unsigned char cr,lf;int r=one(b,&cr);if(r<0)return r;r=one(b,&lf);if(r<0)return r;if(cr!='\r'||lf!='\n')return -22;b->need_crlf=0;}
   char text[256];int n=line(b,text,sizeof(text));if(n<=0)return n<0?n:-22;uint64_t amount=0;size_t i=0;
   for(;text[i]&&text[i]!=';';++i){unsigned c=(unsigned char)text[i],d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(d>15||amount>(LIMIT-d)/16)return -22;amount=amount*16+d;}
   if(!i||amount>LIMIT-b->decoded)return -22;
   if(!amount){for(;;){n=line(b,text,sizeof(text));if(n<0)return n;if((b->trailer_bytes+=(unsigned)n+2)>16384)return -22;if(!n)break;if(!strchr(text,':'))return -22;for(int j=0;j<n;j++)if((unsigned char)text[j]<32||text[j]==127)return -22;}b->done=1;return 0;}
   b->chunk=amount;b->need_crlf=1;
  }
  if((uint64_t)cap>b->chunk)cap=(size_t)b->chunk;
 }else if(b->mode==2){if(!b->remaining){b->done=1;return 0;}if((uint64_t)cap>b->remaining)cap=(size_t)b->remaining;}
 int n=b->read(b->user,out,cap);if(n<0)return n;if((size_t)n>cap)return -22;
 if(!n){if(b->mode!=3)return -5;b->done=1;return 0;}
 if((uint64_t)n>LIMIT-b->decoded)return -22;b->decoded+=(unsigned)n;
 if(b->mode==1)b->chunk-=(unsigned)n;else if(b->mode==2)b->remaining-=(unsigned)n;
 return n;
}
