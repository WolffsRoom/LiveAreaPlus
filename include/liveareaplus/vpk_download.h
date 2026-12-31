#ifndef LP_VPK_DOWNLOAD_H
#define LP_VPK_DOWNLOAD_H
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#ifdef FM_SHARED_DATA_SERVICE
#include <psp2/kernel/clib.h>
#define LP_VPK_SNPRINTF sceClibSnprintf
#else
#define LP_VPK_SNPRINTF snprintf
#endif
#define LP_DATA_VPK_FILE 2u
#define LP_DATA_BETA_ZIP 3u
#define LP_ZIP_READY "ux0:data/LiveAreaPlusService/beta-zip.ready"
#define LP_ZIP_TAG "LiveAreaBetaZip1"
static inline int lp_zip_name_valid(const char*s){
 if(!s||!*s||*s=='.')return 0;
 size_t n=0;
 for(;s[n];n++)if(n>=127||(unsigned char)s[n]<32||s[n]==127||strchr("/\\:*?\"<>|",s[n]))return 0;
 return n>4&&!strcmp(s+n-4,".zip");
}
static inline int lp_zip_candidate(const char*name,unsigned number,char*out,size_t cap){
 if(!lp_zip_name_valid(name)||number>999||cap<8)return -1;
 int n=number?LP_VPK_SNPRINTF(out,cap,"%.*s (%u).zip",(int)strlen(name)-4,name,number):LP_VPK_SNPRINTF(out,cap,"%s",name);
 return n>0&&(size_t)n<cap?0:-1;
}
#define LP_VPK_READY "ux0:data/LiveAreaPlusService/vpk-download.ready"
#define LP_VPK_TAG "LiveAreaVpkDownload1"
static inline int lp_vpk_name_valid(const char*s){
 if(!s||!*s||*s=='.')return 0;size_t n=0;
 for(;s[n];n++)if(n>=127||(unsigned char)s[n]<32||s[n]==127||strchr("/\\:*?\"<>|",s[n]))return 0;
 return n>4&&s[n-4]=='.'&&(s[n-3]=='v'||s[n-3]=='V')&&(s[n-2]=='p'||s[n-2]=='P')&&(s[n-1]=='k'||s[n-1]=='K');
}
static inline int lp_vpk_candidate(const char*name,unsigned number,char*out,size_t cap){
 if(!lp_vpk_name_valid(name)||number>999||cap<8)return -1;
 int n;if(!number)n=LP_VPK_SNPRINTF(out,cap,"%s",name);
 else{char suffix[20];int k=LP_VPK_SNPRINTF(suffix,sizeof(suffix)," (%u).vpk",number);if(k<0||(size_t)k+1>=cap)return -1;size_t stem=strlen(name)-4,limit=cap-k-1;if(stem>limit)stem=limit;while(stem&&((unsigned char)name[stem]&0xc0)==0x80)stem--;if(!stem)return -1;n=LP_VPK_SNPRINTF(out,cap,"%.*s%s",(int)stem,name,suffix);}
 return n>0&&(size_t)n<cap?0:-1;
}
#undef LP_VPK_SNPRINTF
#endif
