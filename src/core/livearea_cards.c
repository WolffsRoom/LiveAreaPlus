/* GPL-3.0-or-later. Bounded native frame documents; no filesystem or UI state. */
#include "livearea_cards.h"
#include <string.h>
#include <stdio.h>
#ifdef FM_SHARED_DATA_SERVICE
#include <psp2/kernel/clib.h>
#define snprintf sceClibSnprintf
#endif
static int escaped(const char*s,char*out,size_t cap){size_t n=0;for(;*s;s++){
 const char *v=*s=='&'?"&amp;":*s=='<'?"&lt;":*s=='>'?"&gt;":*s=='\"'?"&quot;":*s=='\''?"&apos;":0;
 if((unsigned char)*s<32)return -1;size_t k=v?strlen(v):1;if(n+k>=cap)return -1;if(v)memcpy(out+n,v,k);else out[n]=*s;n+=k;
 }if(n>=cap)return -1;out[n]=0;return 0;}
int fm_card_activity_valid(const FmCardActivity*a){return a&&a->magic==FM_CARD_MAGIC&&a->phase>=1&&a->phase<=3&&a->percent<=100&&a->pt<=1&&memchr(a->title,0,sizeof(a->title))&&memchr(a->stage,0,sizeof(a->stage));}
int fm_card_target(const char*s){static const char*keys[]={"-fm-continue","-fm-activity","-fm-downloads","-fm-favorites","-fm-recent","-fm-ftp","-fm-storage"};if(!s)return 0;char folder[512];if(fm_card_folder_target(s,folder,sizeof(folder)))return 8;if(!strncmp(s,"psla:",5))s+=5;for(int i=0;i<7;i++)if(!strcmp(s,keys[i]))return i+1;return 0;}
int fm_card_path_valid(const char*s){
 if(!s||!*s||strlen(s)>511)return 0;
 static const char*vol[]={"ux0:","uma0:","imc0:","ur0:","ud0:","vs0:","vd0:","gro0:","grw0:"};int ok=0;
 for(unsigned i=0;i<sizeof(vol)/sizeof(vol[0]);i++)if(!strncmp(s,vol[i],strlen(vol[i])))ok=1;if(!ok)return 0;
 const char*p=strchr(s,':')+1;while(*p){if(*p=='/'||*p=='\\'){p++;continue;}const char*b=p;while(*p&&*p!='/'&&*p!='\\'){if((unsigned char)*p<32||*p==':')return 0;p++;}size_t n=p-b;if((n==1&&b[0]=='.')||(n==2&&b[0]=='.'&&b[1]=='.'))return 0;}return 1;
}
static int item(char*out,size_t cap,const char*head,const char*body,const char*target){
 char h[256],b[2048];if(escaped(head,h,sizeof(h))||escaped(body,b,sizeof(b)))return -1;
 int n=snprintf(out,cap,"<liveitem><background>la_panel.png</background><text origin=\"frame\" align=\"left\" valign=\"center\" margin-left=\"18\" margin-right=\"18\" word-wrap=\"off\" ellipsis=\"on\" line-break=\"on\"><str size=\"20\" color=\"#ffffffff\" bold=\"on\">%s</str><str size=\"16\" color=\"#c8d3dfff\">\n%s</str></text><target>psla:%s</target></liveitem>",h,b,target);return n>0&&(size_t)n<cap?n:-1;
}
int fm_card_frame(unsigned frame,const char*path,unsigned count,const FmCardActivity*a,int pt,char*out,size_t cap){
 if(!out||cap<64)return -1;char body[512];const char*head;int n=snprintf(out,cap,"<frame id=\"frame%u\" multi=\"o\" autoflip=\"%u\">",frame,frame==5?6:0);if(n<0||(size_t)n>=cap)return -1;
 if(frame==1){head=pt?"Continuar explorando":"Continue browsing";if(fm_card_path_valid(path)&&count==UINT32_MAX)snprintf(body,sizeof(body),"%s",path);else if(fm_card_path_valid(path))snprintf(body,sizeof(body),"%.440s — %u %s",path,count,pt?"itens":"items");else snprintf(body,sizeof(body),"%s",pt?"Abra uma pasta para continuar daqui":"Open a folder to continue here");int r=item(out+n,cap-n,head,body,"-fm-continue");if(r<0)return -1;n+=r;}
 else if(frame==3){head=pt?"Downloads e instalações":"Downloads and installations";if(fm_card_activity_valid(a))snprintf(body,sizeof(body),"%.90s — %.180s%s%u%s",a->title,a->stage,a->phase==1?" · ":"",a->phase==1?a->percent:0,a->phase==1?"%":"");else snprintf(body,sizeof(body),"%s",pt?"Nenhuma atividade registrada":"No activity recorded");if(fm_card_activity_valid(a)&&(a->phase!=1||strchr(a->stage,'%')))snprintf(body,sizeof(body),"%.90s — %.180s",a->title,a->stage);int r=item(out+n,cap-n,head,body,"-fm-activity");if(r<0)return -1;n+=r;}
 else if(frame==5){const char*labels[]={"Downloads","Favoritas","Arquivos recentes"},*en[]={"Downloads","Favorites","Recent files"},*targets[]={"-fm-downloads","-fm-favorites","-fm-recent"};for(unsigned i=0;i<3;i++){int r=item(out+n,cap-n,pt?"Acessos rápidos":"Quick access",pt?labels[i]:en[i],targets[i]);if(r<0)return -1;n+=r;}}
 else return -1;
 int r=snprintf(out+n,cap-n,"</frame>");return r>0&&(size_t)r<cap-n?n+r:-1;
}

/* Dashboard v3: one native multiline text block per liveitem. */
static int dashboard_item(char*out,size_t cap,const char*head,const char*body,const char*target){
 char h[256],b[2400];if(escaped(head,h,sizeof(h))||escaped(body,b,sizeof(b)))return -1;
 int n=snprintf(out,cap,"<liveitem><background>la_panel.png</background><text origin=\"frame\" align=\"left\" valign=\"center\" text-align=\"left\" margin-left=\"48\" margin-right=\"24\" margin-top=\"8\" margin-bottom=\"8\" word-wrap=\"on\" word-scroll=\"off\" ellipsis=\"on\" line-break=\"on\" line-space=\"2\"><str size=\"20\" color=\"#ffffffff\" bold=\"on\">%s&#10;</str><str size=\"16\" color=\"#dae1e8ff\">%s</str></text><target>psla:%s</target></liveitem>",h,b,target);
 return n>0&&(size_t)n<cap?n:-1;
}
static int dashboard_single(unsigned frame,const char*head,const char*body,const char*target,char*out,size_t cap){
 if(!out||cap<64)return -1;
 int n=snprintf(out,cap,"<frame id=\"frame%u\" multi=\"o\" autoflip=\"0\">",frame);if(n<0||(size_t)n>=cap)return -1;
 int k=dashboard_item(out+n,cap-n,head,body,target);if(k<0)return -1;n+=k;
 k=snprintf(out+n,cap-n,"</frame>");return k>0&&(size_t)k<cap-n?n+k:-1;
}
int fm_dashboard_frame(unsigned frame,const char*path,const char*ftp,uint64_t total,uint64_t free_bytes,int pt,char*out,size_t cap){
 const char *head,*target;char body[600];
 if(frame==1){head=pt?"Continuar explorando...":"Continue browsing...";target="-fm-continue";snprintf(body,sizeof(body),"%s",fm_card_path_valid(path)?path:"ux0:Downloads");}
 else if(frame==2){head=pt?"Habilitar FTP":"Enable FTP";target="-fm-ftp";snprintf(body,sizeof(body),"%s",ftp&&*ftp?ftp:pt?"Toque para iniciar":"Tap to start");}
 else if(frame==3){head=pt?"Armazenamento ux0:":"ux0: storage";target="-fm-storage";
  if(total){if(free_bytes>total)free_bytes=total;uint64_t used=total-free_bytes;const uint64_t unit=1073741824ull;
   snprintf(body,sizeof(body),pt?"Usado: %llu,%llu GB   Total: %llu,%llu GB":"Used: %llu.%llu GB   Total: %llu.%llu GB",(unsigned long long)(used/unit),(unsigned long long)((used%unit)*10/unit),(unsigned long long)(total/unit),(unsigned long long)((total%unit)*10/unit));}
  else snprintf(body,sizeof(body),"%s",pt?"Toque para abrir ux0:":"Tap to open ux0:");}
 else if(frame==4){head=pt?"Pastas favoritas":"Favorite folders";target="-fm-favorites";snprintf(body,sizeof(body),"%s",pt?"Toque para abrir suas favoritas":"Tap to open your favorites");}
 else return -1;
 return dashboard_single(frame,head,body,target,out,cap);
}
static int hex_digit(unsigned char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
int fm_card_folder_target(const char*command,char*out,size_t cap){
 static const char prefix[]="-fm-folder?path=";if(!command||!out||!cap)return 0;out[0]=0;
 if(!strncmp(command,"psla:",5))command+=5;if(strncmp(command,prefix,sizeof(prefix)-1))return 0;command+=sizeof(prefix)-1;
 size_t n=0;while(*command){unsigned char c=*command++;if(c=='%'){if(!command[0]||!command[1])return 0;int a=hex_digit(command[0]),b=hex_digit(command[1]);if(a<0||b<0)return 0;c=(unsigned char)(a*16+b);command+=2;}if(!c||n+1>=cap){out[0]=0;return 0;}out[n++]=(char)c;}
 out[n]=0;if(!fm_card_path_valid(out)){out[0]=0;return 0;}return 1;
}
static int folder_uri(const char*path,char*out,size_t cap){
 static const char hex[]="0123456789ABCDEF";int k=snprintf(out,cap,"-fm-folder?path=");if(k<0||(size_t)k>=cap)return -1;size_t n=(size_t)k;
 for(const unsigned char*p=(const unsigned char*)path;*p;++p){unsigned char c=*p;int safe=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~';size_t len=safe?1:3;if(n+len>=cap)return -1;if(safe)out[n++]=(char)c;else {out[n++]='%';out[n++]=hex[c>>4];out[n++]=hex[c&15];}}
 out[n]=0;return 0;
}
static void short_label(const char*in,char*out,size_t max){
 size_t n=strlen(in);int truncated=n>max;if(truncated){n=max;while(n&&((unsigned char)in[n]&0xc0)==0x80)--n;}
 memcpy(out,in,n);for(size_t i=0;i<n;++i)if((unsigned char)out[i]<32)out[i]=' ';
 if(truncated){memcpy(out+n,"...",3);n+=3;}out[n]=0;
}
int fm_dashboard_favorites(const char*const*paths,unsigned count,int pt,char*out,size_t cap){
 if(!out||cap<64)return -1;int n=snprintf(out,cap,"<frame id=\"frame4\" multi=\"o\" autoflip=\"6\">");if(n<0||(size_t)n>=cap)return -1;unsigned added=0;
 for(unsigned i=0;paths&&i<count&&i<8;++i){const char*path=paths[i];if(!fm_card_path_valid(path))continue;char target[1600],body[104],item[3072];
  if(folder_uri(path,target,sizeof(target))<0)continue;short_label(path,body,96);
  int k=dashboard_item(item,sizeof(item),pt?"Pastas favoritas":"Favorite folders",body,target);if(k<0||(size_t)n+k+sizeof("</frame>")>cap)continue;
  memcpy(out+n,item,k);n+=k;++added;
 }
 if(!added)return fm_dashboard_frame(4,"","",0,0,pt,out,cap);
 int k=snprintf(out+n,cap-n,"</frame>");return k>0&&(size_t)k<cap-n?n+k:-1;
}
int fm_dashboard_activity_frame(const FmCardActivity*a,uint64_t total,uint64_t available,int pt,char*out,size_t cap){
 if(!fm_card_activity_valid(a)||a->phase!=1)return fm_dashboard_frame(3,"","",total,available,pt,out,cap);
 char title[132],stage[196],body[400];short_label(a->title,title,127);short_label(a->stage,stage,191);
 snprintf(body,sizeof(body),"%u%% · %s · %s",a->percent,stage,title);
 return dashboard_single(3,pt?"Atividade em andamento":"Activity in progress",body,"-fm-activity",out,cap);
}
