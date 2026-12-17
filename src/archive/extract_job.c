#include "liveareaplus/extract_job.h"
#include <string.h>
int lp_extract_destination(const char*p){
 static const char prefix[]="ux0:Downloads/";if(!p||strncmp(p,prefix,sizeof(prefix)-1))return 0;
 size_t n=0;while(n<1024&&p[n])++n;if(n>=960||n<=sizeof(prefix)-1)return 0;
 const char*s=p+sizeof(prefix)-1;unsigned depth=0;
 for(const char*q=s;;++q){if(*q==':'||*q=='\\'||((unsigned char)*q<32&&*q))return 0;if(*q=='/'||!*q){size_t z=q-s;if(!z||(z==1&&s[0]=='.')||(z==2&&s[0]=='.'&&s[1]=='.')||++depth>32)return 0;if(!*q)return 1;s=q+1;}}
}
int lp_extract_valid(const LpExtractJob*j){
 if(!j||j->magic!=LP_EXTRACT_MAGIC||j->version!=1||!j->token||j->state>LP_EXTRACT_ERROR||j->reserved||!j->source_size||j->proof.magic!=0x31504653u||j->proof.version!=1||j->proof.reserved||j->proof.size!=j->source_size)return 0;
 if(!memchr(j->source,0,sizeof(j->source))||!memchr(j->destination,0,sizeof(j->destination))||!memchr(j->title,0,sizeof(j->title))||!j->title[0])return 0;
 return lp_extract_destination(j->destination)&&j->source[0]&&!strstr(j->source,"/../")&&!strstr(j->source,"/./")&&strcmp(j->source,j->destination);
}
