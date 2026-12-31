#ifndef LP_BETA_TRANSFER_H
#define LP_BETA_TRANSFER_H
#include "data_job.h"
#include <stdio.h>
#include <string.h>
#if defined(__vita__) || defined(FM_SHARED_DATA_SERVICE)
#include <psp2/kernel/clib.h>
#define LP_BETA_PRINT sceClibSnprintf
#else
#define LP_BETA_PRINT snprintf
#endif
#define LP_BETA_PREFIX "https://wolffs-store-beta.gabrielfwchaves.workers.dev/v1/download/"
#define LP_BETA_READY "ux0:data/LiveAreaPlusService/beta-download.ready"
#define LP_BETA_TAG "LiveAreaBetaDownload1"
static inline int lp_beta_hex(const char*s,size_t n){if(!s||strlen(s)!=n)return 0;for(size_t i=0;i<n;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return 0;return 1;}
static inline int lp_beta_url(const char*u){
 if(!u||strncmp(u,LP_BETA_PREFIX,sizeof(LP_BETA_PREFIX)-1))return 0;
 const char*p=u+sizeof(LP_BETA_PREFIX)-1,*sep=strchr(p,'/');
 if(!sep||sep==p||sep-p>63||!sep[1]||strlen(sep+1)>63||strchr(sep+1,'/'))return 0;
 for(const char*q=p;*q;q++)if(!((*q>='a'&&*q<='z')||(*q>='0'&&*q<='9')||*q=='-'||*q=='/'))return 0;return 1;
}
static inline int lp_beta_job(const LpDataJob*j){return j&&(j->reserved==LP_DATA_VPK_FILE||j->reserved==LP_DATA_BETA_ZIP)&&(!strcmp(j->owner,"WFFS00042")||!strcmp(j->owner,"WFFS90042"))&&lp_beta_url(j->url)&&lp_beta_hex(j->sha256,64)&&j->total>0;}
/* Transfer IDs identify accounting events, not authorization. Stable per queue token. */
static inline void lp_beta_transfer(const LpDataJob*j,char out[33]){LP_BETA_PRINT(out,33,"%08x%.24s",(unsigned)j->token,j->sha256);}
static inline int lp_beta_request(const LpDataJob*j,const char*url,const char*device,const char*credential,unsigned long long at,char*out,size_t cap){
 if(!lp_beta_job(j)||!url||strcmp(url,j->url)||!lp_beta_hex(device,64)||!lp_beta_hex(credential,64)||at>=j->total)return -1;
 char transfer[33];lp_beta_transfer(j,transfer);
 int n=LP_BETA_PRINT(out,cap,"GET /v1/download/%s HTTP/1.1\r\nHost: wolffs-store-beta.gabrielfwchaves.workers.dev\r\nRange: bytes=%llu-\r\nAuthorization: Bearer %s\r\nX-Wolffs-Device: %s\r\nX-Wolffs-Transfer: %s\r\nAccept: application/octet-stream\r\nAccept-Encoding: identity\r\nUser-Agent: LiveAreaPlus-Transfer/1\r\nConnection: close\r\n\r\n",url+sizeof(LP_BETA_PREFIX)-1,at,credential,device,transfer);
 return n>0&&(size_t)n<cap?n:-1;
}
#undef LP_BETA_PRINT
#endif
