/* GPL-3.0-or-later. Public download links; no account or quota bypass. */
#include "liveareaplus/transfer_url.h"
#include "liveareaplus/http.h"
#include <string.h>
#include <stdio.h>
#if defined(__vita__) || defined(FM_SHARED_DATA_SERVICE)
#include <psp2/kernel/clib.h>
#define snprintf sceClibSnprintf
#endif
static int lower_ascii(int c){return c>='A'&&c<='Z'?c+32:c;}
static int alnum_ascii(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');}
static int space_ascii(int c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\f';}
static int eq(const char*a,const char*b){while(*a&&*b){if(lower_ascii((unsigned char)*a++)!=lower_ascii((unsigned char)*b++))return 0;}return !*a&&!*b;}
static int value(const char*query,const char*key,char*out,size_t cap){
 size_t k=strlen(key);const char*p=strchr(query,'?');if(!p)return 0;
 for(++p;*p;){const char*e=strchr(p,'&');if(!e)e=p+strlen(p);if((size_t)(e-p)>k&&p[k]=='='&&!memcmp(p,key,k)){size_t n=e-p-k-1;if(!n||n>=cap)return -1;memcpy(out,p+k+1,n);out[n]=0;return 1;}p=*e?e+1:e;}
 return 0;
}
static int ident(const char*s){size_t n=0;for(;s[n];++n)if(n>=200||!(alnum_ascii((unsigned char)s[n])||s[n]=='_'||s[n]=='-'))return 0;return n>0;}
static int drive_id(const LpHttpsEndpoint*e,char id[201]){
 if(!eq(e->host,"drive.google.com")&&!eq(e->host,"drive.usercontent.google.com"))return 0;
 if(e->port!=443)return -1;
 if(!strncmp(e->target,"/file/d/",8)){const char*p=e->target+8,*end=p;while(*end&&*end!='/'&&*end!='?')end++;size_t n=end-p;if(!n||n>200)return -1;memcpy(id,p,n);id[n]=0;}
 else if(value(e->target,"id",id,201)!=1)return -1;
 return ident(id)?1:-1;
}
int lp_transfer_url(const char*input,char*out,size_t cap){
 LpHttpsEndpoint e;char id[201];if(!input||!out||lp_https_endpoint(input,strlen(input),&e)<0)return -1;
 int d=drive_id(&e,id),n;if(d<0)return -1;
 if(d){n=snprintf(out,cap,"https://drive.usercontent.google.com/download?id=%s&export=download&confirm=t",id);}
 else if(eq(e.host,"github.com")){
  const char*p=e.target+1,*owner=strchr(p,'/'),*repo=owner?strchr(owner+1,'/'):0;
  if(repo&&!strncmp(repo,"/blob/",6))n=snprintf(out,cap,"https://raw.githubusercontent.com%.*s/%s",(int)(repo-e.target),e.target,repo+6);
  else n=snprintf(out,cap,"%s",input);
 }else n=snprintf(out,cap,"%s",input);
 return n>0&&(size_t)n<cap?0:-1;
}
int lp_transfer_filename(const char*s){
 size_t n=0;if(!s||!*s||*s=='.')return 0;
 for(;s[n];++n)if(n>=127||(unsigned char)s[n]<32||s[n]==127||strchr("/\\:*?\"<>|",s[n]))return 0;
 return s[n-1]!='.'&&s[n-1]!=' ';
}
int lp_transfer_html_type(const char*s){
 if(!s)return 0;char type[64];size_t n=0;while(s[n]&&s[n]!=';'&&n<sizeof(type)-1){type[n]=(char)lower_ascii((unsigned char)s[n]);n++;}type[n]=0;return !strcmp(type,"text/html")||!strcmp(type,"application/xhtml+xml");
}
/* Parse only ordinary quoted/unquoted HTML attributes in a bounded tag. */
static int attr(const char*b,const char*end,const char*key,char*out,size_t cap){
 while(b<end){while(b<end&&(space_ascii((unsigned char)*b)||*b=='<'||*b=='/'))b++;const char*k=b;while(b<end&&(alnum_ascii((unsigned char)*b)||*b=='_'||*b=='-'))b++;size_t kn=b-k;if(!kn){b++;continue;}while(b<end&&space_ascii((unsigned char)*b))b++;if(b==end||*b!='=')continue;b++;while(b<end&&space_ascii((unsigned char)*b))b++;char quote=b<end&&(*b=='\''||*b=='"')?*b++:0;const char*v=b;while(b<end&&(quote?*b!=quote:(!space_ascii((unsigned char)*b)&&*b!='>')))b++;size_t vn=b-v;
  if(kn==strlen(key)){int same=1;for(size_t i=0;i<kn;i++)if(lower_ascii((unsigned char)k[i])!=key[i])same=0;if(same){if(vn>=cap)return -1;memcpy(out,v,vn);out[vn]=0;return 1;}}
  if(quote&&b<end)b++;
 }return 0;
}
int lp_transfer_drive_form(const char*url,const char*html,size_t bytes,char*out,size_t cap){
 LpHttpsEndpoint e;char expected[201];if(!url||!html||bytes>65536||memchr(html,0,bytes)||lp_https_endpoint(url,strlen(url),&e)<0||drive_id(&e,expected)!=1)return -1;
 char id[201]="",uuid[201]="",confirm[201]="",action[512];int form=0;
 for(size_t at=0;at<bytes;){const char*t=memchr(html+at,'<',bytes-at);if(!t)break;const char*end=memchr(t,'>',bytes-(t-html));if(!end)return -1;at=end-html+1;
  if(end-t>=5&&!memcmp(t,"<form",5)){
   if(form)return -1;if(attr(t,end,"action",action,sizeof(action))!=1||strcmp(action,"https://drive.usercontent.google.com/download"))continue;form=1;continue;
  }
  if(form&&end-t>=6&&!memcmp(t,"</form",6))break;
  if(!form||end-t<6||memcmp(t,"<input",6))continue;
  char name[32],v[201];if(attr(t,end,"name",name,sizeof(name))!=1||attr(t,end,"value",v,sizeof(v))!=1)continue;
  char*dest=!strcmp(name,"id")?id:!strcmp(name,"uuid")?uuid:!strcmp(name,"confirm")?confirm:0;
  if(dest){if(dest[0]||!ident(v))return -1;strcpy(dest,v);}
 }
 if(!form||!id[0]||strcmp(id,expected)||!confirm[0])return -1;
 int n=snprintf(out,cap,"https://drive.usercontent.google.com/download?id=%s&export=download&confirm=%s%s%s",id,confirm,uuid[0]?"&uuid=":"",uuid);
 return n>0&&(size_t)n<cap?0:-1;
}
