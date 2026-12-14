/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "liveareaplus/media_http.h"
#include <string.h>
static const char*query(const char*u,const char*k,size_t*n){
 const char*p=strchr(u,'?');size_t kl=strlen(k);if(!p)return 0;
 for(++p;*p;){const char*end=strchr(p,'&');if(!end)end=p+strlen(p);
  if((size_t)(end-p)>kl&&p[kl]=='='&&!memcmp(p,k,kl)){*n=(size_t)(end-p)-kl-1;return p+kl+1;}
  p=*end?end+1:end;
 }return 0;
}
uint64_t lp_media_expected_size(const char*u){
 size_t n=0;const char*p=query(u,"clen",&n);if(!p||!n||n>10)return 0;
 uint64_t x=0;for(size_t i=0;i<n;i++){unsigned d=(unsigned char)p[i]-'0';if(d>9)return 0;x=x*10+d;}
 return x;
}
int lp_media_ios_source(const char*u){size_t n=0;const char*p=query(u,"c",&n);return p&&n==3&&!memcmp(p,"IOS",3);}
int lp_media_check_response(const LpHttpHeaders*h,uint64_t start,uint64_t end,uint64_t expected,uint64_t*total,uint64_t*bytes){
 if(!h||!total||!bytes||start>end||end>=LP_MEDIA_MAX_TRACK||expected>LP_MEDIA_MAX_TRACK)return -22;
 if(h->status!=200&&h->status!=206)return -(int)h->status;
 if(!h->has_length||!h->length||h->chunked)return -22;
 uint64_t t=h->status==206?h->range_total:h->length;
 if(!t||t>LP_MEDIA_MAX_TRACK||(expected&&expected!=t)||start>=t)return -22;
 if(h->status==206){
  uint64_t last=end<t-1?end:t-1;
  if(!h->has_range||h->range_start!=start||h->range_end!=last||h->length!=last-start+1)return -22;
 }else if(start||h->has_range||h->length!=t)return -22;
 *total=t;*bytes=h->length;return 0;
}
