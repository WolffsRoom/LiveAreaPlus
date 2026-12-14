/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "liveareaplus/media_job.h"
#include <string.h>
static int alnum(unsigned c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9');}
int lp_media_url_valid(const char*u){
 if(!u||strncmp(u,"https://",8))return 0;
 const char*h=u+8,*p=strchr(h,'/');static const char suffix[]=".googlevideo.com",path[]="/videoplayback?";
 size_t n=sizeof(suffix)-1,k=sizeof(path)-1;
 if(!p||p-h>255||(size_t)(p-h)<=n)return 0;
 if(memcmp(p-n,suffix,n)||strncmp(p,path,k)||!p[k])return 0;
 for(const char*q=h;q<p;q++)if(!alnum((unsigned char)*q)&&*q!='-'&&*q!='.')return 0;
 for(;*p;p++)if((unsigned char)*p<=32||(unsigned char)*p>=127||*p=='\\'||*p=='#')return 0;
 return 1;
}
static int sha(const char*s){if(!*s)return 1;if(strlen(s)!=64)return 0;for(;*s;s++)if(!(*s>='0'&&*s<='9')&&!(*s>='a'&&*s<='f'))return 0;return 1;}
int lp_media_valid(const LpMediaJob*j){
 if(!j||j->magic!=LP_MEDIA_MAGIC||j->version!=1||!j->token||j->state>LP_MEDIA_FINISHED||j->track>2)return 0;
 if(j->owner[9]||j->owner[10]||j->owner[11]||j->video_id[11]||j->title[127]||j->url1[2047]||j->url2[2047]||j->sha1[64]||j->sha2[64])return 0;
 if(strcmp(j->owner,"YTVCB0001")&&strcmp(j->owner,"YTVCB0002"))return 0;
 for(unsigned i=0;i<11;i++)if(!alnum((unsigned char)j->video_id[i])&&j->video_id[i]!='-'&&j->video_id[i]!='_')return 0;
 if(!j->title[0]||!lp_media_url_valid(j->url1)||!sha(j->sha1)||!sha(j->sha2))return 0;
 for(const unsigned char*p=(const unsigned char*)j->title;*p;p++)if(*p<32||*p==127)return 0;
 if(j->mode==LP_MEDIA_MP3){if(j->height||j->url2[0]||j->size2||j->sha2[0])return 0;}
 else if(j->mode==LP_MEDIA_HD){if((j->height!=480&&j->height!=720&&j->height!=360)||!lp_media_url_valid(j->url2))return 0;}
 else return 0;
 if(j->downloaded>j->total||j->total>LP_MEDIA_MAX_TRACK||j->size1>LP_MEDIA_MAX_TRACK||j->size2>LP_MEDIA_MAX_TRACK)return 0;
 if(j->state==LP_MEDIA_READY_TO_FINISH||j->state==LP_MEDIA_FINISHED){
  if(!j->size1||!j->sha1[0]||(j->mode==LP_MEDIA_HD&&(!j->size2||!j->sha2[0])))return 0;
 }
 return 1;
}
