#include "liveareaplus/data_job.h"
#include <string.h>
static int same(const char*a,const char*b){while(*a&&*b){unsigned x=*a++,y=*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}return !*a&&!*b;}
int lp_data_root_valid(const char*s){
 static const char*deny[]={"FileManager","LiveAreaPlus","LiveAreaPlusService","WolffsStore","WolffsStoreBgTest","WolffsStoreService","VitaSSH","tai","pkg"};
 size_t n=0;if(!s||!s[0]||s[0]=='.')return 0;
 for(;s[n];++n)if(n>=95||!((s[n]>='a'&&s[n]<='z')||(s[n]>='A'&&s[n]<='Z')||(s[n]>='0'&&s[n]<='9')||s[n]=='_'||s[n]=='-'||s[n]=='.'||s[n]==' '))return 0;
 if(s[n-1]==' '||s[n-1]=='.')return 0;
 for(unsigned i=0;i<sizeof(deny)/sizeof(deny[0]);++i)if(same(s,deny[i]))return 0;
 return 1;
}
int lp_data_is_diagnostic(const LpDataJob*j){
 return j&&j->reserved==0&&!strcmp(j->owner,"WFFS90042")&&!strcmp(j->slug,LP_DIAG_SLUG)
 &&!strcmp(j->root,LP_DIAG_ROOT)&&!strcmp(j->url,LP_DIAG_URL)&&!strcmp(j->filename,LP_DIAG_FILE)
 &&!strcmp(j->sha256,LP_DIAG_HASH)&&(!j->total||j->total==LP_DIAG_SIZE);
}
int lp_data_job_valid(const LpDataJob*j){
 if(!j||j->magic!=LP_DATA_MAGIC||j->version!=1||!j->token||j->state>LP_DATA_CANCELLED||j->reserved>LP_DATA_BETA_ZIP||j->reserved2>LP_DATA_PAUSED||j->download_index<0||j->download_index>7)return 0;
 if(j->owner[9]||j->slug[47]||j->release[23]||j->title[127]||j->url[2047]||j->root[95]||j->sha256[64]||j->filename[127])return 0;
 if(!j->title[0]||!j->slug[0]||strncmp(j->url,"https://",8))return 0;
 if(!lp_data_icon_title_valid(j->owner))return 0;
 if(strcmp(j->owner,"WFFS00042")&&strcmp(j->owner,"WFFS90042")&&
    (j->reserved||!j->root[0]||!j->sha256[0]||!j->total))return 0;
 for(unsigned i=0;i<9;i++)if(!((j->owner[i]>='A'&&j->owner[i]<='Z')||(j->owner[i]>='0'&&j->owner[i]<='9')))return 0;
 if(j->reserved==LP_DATA_R2_RE4){
  if(strcmp(j->owner,"WFFS90042")||strcmp(j->slug,"resident-evil-4-livearea-manual")||strcmp(j->url,LP_DATA_R2_URL)||strcmp(j->filename,LP_DATA_R2_FILE)||strcmp(j->sha256,LP_DATA_R2_HASH)||j->root[0]||j->total!=LP_DATA_R2_SIZE)return 0;
 }
 if(j->reserved==LP_DATA_VPK_FILE&&(!lp_vpk_name_valid(j->filename)||j->root[0]||j->unpacked||j->written))return 0;
 if(j->reserved==LP_DATA_BETA_ZIP&&(!lp_zip_name_valid(j->filename)||!j->total||!j->sha256[0]||j->root[0]||j->unpacked||j->written))return 0;
 if(j->reserved2&&!lp_data_can_pause(j))return 0;
 if((j->total&&j->downloaded>j->total)||j->downloaded>UINT64_C(17179869184)||j->written>j->unpacked||j->total>UINT64_C(17179869184)||j->unpacked>UINT64_C(17179869184))return 0;
 if(j->root[0]&&!lp_data_root_valid(j->root))return 0;
 if(same(j->root,LP_DIAG_ROOT)&&!lp_data_is_diagnostic(j))return 0;
 if(j->sha256[0]){if(strlen(j->sha256)!=64)return 0;for(unsigned i=0;i<64;i++)if(!((j->sha256[i]>='0'&&j->sha256[i]<='9')||(j->sha256[i]>='a'&&j->sha256[i]<='f')))return 0;}
 return 1;
}
int lp_data_member(const char*name,char root[96],char*out,size_t cap){
 if(!name||!root||!out||!cap||!*name||*name=='/'||*name=='\\')return -1;
 const char*p=name;while(p[0]=='.'&&p[1]=='/')p+=2;
 for(const char*q=p;*q;q++)if(*q==':'||*q=='\\'||(unsigned char)*q<32)return -1;
 if(!strncmp(p,"ux0/data/",9))p+=9;else if(!strncmp(p,"data/",5))p+=5;
 if(!*p){out[0]=0;return 0;}
 const char*end=strchr(p,'/');size_t n=end?(size_t)(end-p):strlen(p);
 if(!end||n==0||n>=96)return -1;
 char candidate[96];memcpy(candidate,p,n);candidate[n]=0;
 if(!lp_data_root_valid(candidate))return -1;
 if(root[0]){if(!same(root,candidate))return -1;}else memcpy(root,candidate,n+1);
 p=end+1;if(!*p){out[0]=0;return 0;}
 for(const char*q=p;;){const char*e=strchr(q,'/');size_t len=e?(size_t)(e-q):strlen(q);if(!len||(len==1&&q[0]=='.')||(len==2&&q[0]=='.'&&q[1]=='.')||q[len-1]==' '||q[len-1]=='.')return -1;if(!e)break;q=e+1;if(!*q)break;}
 if(strlen(p)>=cap)return -1;
 memcpy(out,p,strlen(p)+1);return 1;
}
