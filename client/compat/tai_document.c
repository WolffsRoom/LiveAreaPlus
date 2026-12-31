#include "tai_document.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
static size_t body(const FmTaiLine*l){size_t n=l->size;if(n&&l->bytes[n-1]=='\n')--n;if(n&&l->bytes[n-1]=='\r')--n;return n;}
static int plugin_path(const char*p,size_t n){
 if(!n||n>=1024||memchr(p,0,n)||memchr(p,'\n',n)||memchr(p,'\r',n)||memchr(p,'#',n)||memchr(p,'\\',n))return 0;
 const char*c=memchr(p,':',n);if(!c||c==p||c-p>7)return 0;
 for(const char*t=p;t<c;++t)if(!isalnum((unsigned char)*t))return 0;
 if(c+1==p+n)return 0;
 for(const char*t=c+1;t<p+n;++t)if((unsigned char)*t<32)return 0;
 const char*dot=NULL;for(size_t i=0;i<n;++i)if(p[i]=='.')dot=p+i;
 if(!dot)return 0;size_t z=p+n-dot;char ext[7];if(z>=sizeof(ext))return 0;
 for(size_t i=0;i<z;++i)ext[i]=(char)tolower((unsigned char)dot[i]);ext[z]=0;
 if(strcmp(ext,".suprx")&&strcmp(ext,".skprx")&&strcmp(ext,".prx"))return 0;
 /* Reject relative components; the loader must receive an absolute Vita path. */
 const char*t=c+1;if(*t=='/')++t;
 while(t<p+n){const char*e=memchr(t,'/',(size_t)(p+n-t));if(!e)e=p+n;
  size_t k=(size_t)(e-t);if(!k||(k==1&&t[0]=='.')||(k==2&&t[0]=='.'&&t[1]=='.'))return 0;t=e==p+n?e:e+1;}
 return 1;
}
static void classify(FmTaiDocument*d){
 int section=-1;for(size_t i=0;i<d->count;++i){FmTaiLine*l=d->lines+i;size_t n=body(l),s=0;
  l->kind=FM_TAI_OTHER;l->commented=0;l->section=section;l->marker=l->path_begin=l->path_size=0;
  if(!i&&n>=3&&!memcmp(l->bytes,"\xef\xbb\xbf",3))s=3;
  while(s<n&&(l->bytes[s]==' '||l->bytes[s]=='\t'))++s;
  l->marker=s;
  if(s<n&&l->bytes[s]=='*'){l->kind=FM_TAI_SECTION;section=(int)i;l->section=section;continue;}
  if(s<n&&l->bytes[s]=='#'){l->commented=1;++s;while(s<n&&(l->bytes[s]==' '||l->bytes[s]=='\t'))++s;}
  size_t end=n;const char*hash=memchr(l->bytes+s,'#',n-s);if(hash)end=(size_t)(hash-l->bytes);
  while(end>s&&(l->bytes[end-1]==' '||l->bytes[end-1]=='\t'))--end;
  if(plugin_path(l->bytes+s,end-s)){l->kind=FM_TAI_PLUGIN;l->path_begin=s;l->path_size=end-s;}
 }
}
void fm_tai_document_free(FmTaiDocument*d){if(!d)return;for(size_t i=0;i<d->count;++i){free(d->lines[i].bytes);free(d->lines[i].toggle_restore);}free(d->lines);memset(d,0,sizeof(*d));}
int fm_tai_document_parse(FmTaiDocument*d,const char*p,size_t n){
 if(!d||(!p&&n)||n>FM_TAI_MAX_SIZE||(n&&memchr(p,0,n)))return FM_TAI_INVALID;
 memset(d,0,sizeof(*d));size_t count=0;for(size_t i=0;i<n;++i)if(p[i]=='\n')++count;if(n&&p[n-1]!='\n')++count;
 if(count>FM_TAI_MAX_LINES)return FM_TAI_INVALID;
 d->lines=(FmTaiLine*)calloc(count+1,sizeof(FmTaiLine));if(!d->lines)return FM_TAI_NOMEM;
 for(size_t s=0;s<n;){size_t e=s;while(e<n&&p[e]!='\n')++e;if(e<n)++e;
  FmTaiLine*l=d->lines+d->count;l->size=e-s;l->bytes=(char*)malloc(l->size+1);
  if(!l->bytes){fm_tai_document_free(d);return FM_TAI_NOMEM;}memcpy(l->bytes,p+s,l->size);l->bytes[l->size]=0;++d->count;s=e;}
 classify(d);return 0;
}
int fm_tai_document_render(const FmTaiDocument*d,char**p,size_t*n){
 if(!d||!p||!n)return FM_TAI_INVALID;size_t z=0;for(size_t i=0;i<d->count;++i){if(d->lines[i].size>FM_TAI_MAX_SIZE-z)return FM_TAI_INVALID;z+=d->lines[i].size;}
 char*out=(char*)malloc(z+1);if(!out)return FM_TAI_NOMEM;size_t pos=0;for(size_t i=0;i<d->count;++i){memcpy(out+pos,d->lines[i].bytes,d->lines[i].size);pos+=d->lines[i].size;}out[z]=0;*p=out;*n=z;return 0;
}
int fm_tai_document_path(const FmTaiDocument*d,size_t i,char*out,size_t cap){if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_PLUGIN)return FM_TAI_INVALID;const FmTaiLine*l=d->lines+i;if(l->path_size>=cap)return FM_TAI_INVALID;memcpy(out,l->bytes+l->path_begin,l->path_size);out[l->path_size]=0;return 0;}
int fm_tai_document_section(const FmTaiDocument*d,size_t i,char*out,size_t cap){if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_SECTION)return FM_TAI_INVALID;const FmTaiLine*l=d->lines+i;size_t n=body(l)-l->marker;if(n>=cap)return FM_TAI_INVALID;memcpy(out,l->bytes+l->marker,n);out[n]=0;return 0;}
static int replace(FmTaiLine*l,const char*p,size_t n){char*b=(char*)malloc(n+1);if(!b)return FM_TAI_NOMEM;memcpy(b,p,n);b[n]=0;free(l->bytes);l->bytes=b;l->size=n;return 0;}
int fm_tai_document_toggle(FmTaiDocument*d,size_t i){
 if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_PLUGIN||d->lines[i].section<0)return FM_TAI_INVALID;
 FmTaiLine*l=d->lines+i;if(l->toggle_restore){free(l->bytes);l->bytes=l->toggle_restore;l->size=l->toggle_size;l->toggle_restore=NULL;l->toggle_size=0;classify(d);return 0;}
 char*p=(char*)malloc(l->size+2);if(!p)return FM_TAI_NOMEM;size_t n;
 if(l->commented){n=l->size-1;memcpy(p,l->bytes,l->marker);memcpy(p+l->marker,l->bytes+l->marker+1,l->size-l->marker-1);}
 else{n=l->size+1;memcpy(p,l->bytes,l->marker);p[l->marker]='#';memcpy(p+l->marker+1,l->bytes+l->marker,l->size-l->marker);}
 p[n]=0;l->toggle_restore=l->bytes;l->toggle_size=l->size;l->bytes=p;l->size=n;classify(d);return 0;
}
int fm_tai_document_remove(FmTaiDocument*d,size_t i){if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_PLUGIN)return FM_TAI_INVALID;
 FmTaiLine*l=d->lines+i;free(l->toggle_restore);l->toggle_restore=NULL;if(i==0&&l->size>=3&&!memcmp(l->bytes,"\xef\xbb\xbf",3)){int r=replace(l,"\xef\xbb\xbf",3);if(r<0)return r;}
 else{free(l->bytes);memmove(l,l+1,(d->count-i-1)*sizeof(*l));--d->count;}classify(d);return 0;}
int fm_tai_document_move(FmTaiDocument*d,size_t i,int direction){
 if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_PLUGIN||(direction!=-1&&direction!=1))return FM_TAI_INVALID;
 int sec=d->lines[i].section;long j=(long)i+direction;for(;j>=0&&j<(long)d->count;j+=direction){if(d->lines[j].section!=sec||d->lines[j].kind==FM_TAI_SECTION)break;if(d->lines[j].kind!=FM_TAI_PLUGIN)continue;
  FmTaiLine*a=d->lines+i,*b=d->lines+j;size_t x=body(a),y=body(b);char*aa=(char*)malloc(y+a->size-x+1),*bb=(char*)malloc(x+b->size-y+1);if(!aa||!bb){free(aa);free(bb);return FM_TAI_NOMEM;}
  memcpy(aa,b->bytes,y);memcpy(aa+y,a->bytes+x,a->size-x);memcpy(bb,a->bytes,x);memcpy(bb+x,b->bytes+y,b->size-y);size_t an=y+a->size-x,bn=x+b->size-y;aa[an]=bb[bn]=0;free(a->bytes);free(b->bytes);free(a->toggle_restore);free(b->toggle_restore);a->toggle_restore=b->toggle_restore=NULL;a->bytes=aa;a->size=an;b->bytes=bb;b->size=bn;classify(d);return 0;
 }return FM_TAI_INVALID;
}
static int same_scope(const FmTaiDocument*d,int a,int b){if(a==b)return 1;if(a<0||b<0)return 0;const FmTaiLine*x=d->lines+a,*y=d->lines+b;size_t nx=body(x),ny=body(y);while(nx>x->marker&&(x->bytes[nx-1]==' '||x->bytes[nx-1]=='\t'))--nx;while(ny>y->marker&&(y->bytes[ny-1]==' '||y->bytes[ny-1]=='\t'))--ny;nx-=x->marker;ny-=y->marker;return nx==ny&&!memcmp(x->bytes+x->marker,y->bytes+y->marker,nx);}
int fm_tai_document_duplicates(const FmTaiDocument*d,size_t i){if(!d||i>=d->count||d->lines[i].kind!=FM_TAI_PLUGIN)return 0;const FmTaiLine*l=d->lines+i;int n=0;
 for(size_t j=0;j<d->count;++j){const FmTaiLine*b=d->lines+j;if(j!=i&&b->kind==FM_TAI_PLUGIN&&!b->commented&&!l->commented&&same_scope(d,b->section,l->section)&&b->path_size==l->path_size&&!memcmp(b->bytes+b->path_begin,l->bytes+l->path_begin,l->path_size))++n;}return n;}
static int append_at(FmTaiDocument*d,size_t at,const char*p,size_t n){
 if(d->count>=FM_TAI_MAX_LINES)return FM_TAI_INVALID;char*raw=NULL;size_t z;int r=fm_tai_document_render(d,&raw,&z);if(r<0)return r;
 if(z>FM_TAI_MAX_SIZE-4||n>FM_TAI_MAX_SIZE-z-4){free(raw);return FM_TAI_INVALID;}size_t offset=0;for(size_t i=0;i<at;++i)offset+=d->lines[i].size;
 const char*eol="\n";size_t es=1;for(size_t i=0;i<d->count;++i){size_t b=body(d->lines+i);if(d->lines[i].size-b==2){eol="\r\n";es=2;break;}}
 int sep=offset&&raw[offset-1]!='\n';char*out=(char*)malloc(z+n+es*2+1);if(!out){free(raw);return FM_TAI_NOMEM;}size_t w=0;memcpy(out,raw,offset);w+=offset;if(sep){memcpy(out+w,eol,es);w+=es;}memcpy(out+w,p,n);w+=n;memcpy(out+w,eol,es);w+=es;memcpy(out+w,raw+offset,z-offset);w+=z-offset;
 FmTaiDocument next={0};r=fm_tai_document_parse(&next,out,w);free(raw);free(out);if(r<0)return r;fm_tai_document_free(d);*d=next;return 0;
}
int fm_tai_document_add(FmTaiDocument*d,int section,const char*path){
 if(!d||section<0||(size_t)section>=d->count||d->lines[section].kind!=FM_TAI_SECTION||!path||!plugin_path(path,strlen(path)))return FM_TAI_INVALID;
 if(d->lines[section].bytes[d->lines[section].marker+1]=='!')return FM_TAI_INVALID;
 size_t end=(size_t)section+1;for(;end<d->count&&d->lines[end].kind!=FM_TAI_SECTION;++end){FmTaiLine*l=d->lines+end;if(l->kind==FM_TAI_PLUGIN&&strlen(path)==l->path_size&&!memcmp(path,l->bytes+l->path_begin,l->path_size))return FM_TAI_DUPLICATE;}
 return append_at(d,end,path,strlen(path));
}
int fm_tai_document_add_section(FmTaiDocument*d,const char*s){
 if(!d||!s||s[0]!='*'||strlen(s)>64)return FM_TAI_INVALID;size_t n=strlen(s);if(n<2)return FM_TAI_INVALID;
 for(size_t i=1;i<n;++i)if(!isalnum((unsigned char)s[i])&&s[i]!='!'&&s[i]!='_')return FM_TAI_INVALID;
 if(strcmp(s,"*KERNEL")&&strcmp(s,"*main")&&strcmp(s,"*ALL")){
  const char*id=s+1;if(*id=='!')++id;if(strlen(id)!=9)return FM_TAI_INVALID;
  for(size_t i=0;i<9;++i)if(!((id[i]>='A'&&id[i]<='Z')||(id[i]>='0'&&id[i]<='9')))return FM_TAI_INVALID;
 }
 for(size_t i=0;i<d->count;++i)if(d->lines[i].kind==FM_TAI_SECTION&&body(d->lines+i)-d->lines[i].marker==n&&!memcmp(d->lines[i].bytes+d->lines[i].marker,s,n))return FM_TAI_DUPLICATE;
 return append_at(d,d->count,s,n);
}
static int equal_file(const FmTaiFileIo*io,const char*path,const char*p,size_t n){char*b=NULL;size_t z=0;int r=io->read(io->user,path,&b,&z);int eq=r>=0&&z==n&&(!n||!memcmp(b,p,n));free(b);return eq;}
int fm_tai_document_commit(const FmTaiFileIo*io,const char*path,const char*original,size_t n,const char*changed,size_t z,const char*nonce,char*backup,size_t cap){
 if(!io||!path||!original||!changed||!nonce||!backup||!io->read||!io->write_new||!io->rename_new||!io->remove||!io->exists||n>FM_TAI_MAX_SIZE||z>FM_TAI_MAX_SIZE)return FM_TAI_INVALID;
 for(const char*p=nonce;*p;++p)if(!isalnum((unsigned char)*p)&&*p!='-')return FM_TAI_INVALID;if(!*nonce||strlen(nonce)>40)return FM_TAI_INVALID;
 FmTaiDocument doc={0};int r=fm_tai_document_parse(&doc,changed,z);if(r<0)return r;fm_tai_document_free(&doc);
 char temp[1200],swap[1200];if(snprintf(backup,cap,"%s.fm-backup-%s",path,nonce)>=(int)cap||snprintf(temp,sizeof(temp),"%s.fm-tmp-%s",path,nonce)>=(int)sizeof(temp)||snprintf(swap,sizeof(swap),"%s.fm-swap-%s",path,nonce)>=(int)sizeof(swap))return FM_TAI_INVALID;
 if(!equal_file(io,path,original,n))return FM_TAI_CHANGED;
 if(io->exists(io->user,backup)||io->exists(io->user,temp)||io->exists(io->user,swap))return FM_TAI_DUPLICATE;
 if(io->write_new(io->user,backup,original,n)<0||!equal_file(io,backup,original,n))return FM_TAI_IO;
 if(io->write_new(io->user,temp,changed,z)<0||!equal_file(io,temp,changed,z))return FM_TAI_IO;
 if(!equal_file(io,path,original,n)){io->remove(io->user,temp);return FM_TAI_CHANGED;}
 if(io->rename_new(io->user,path,swap)<0){io->remove(io->user,temp);return FM_TAI_IO;}
 if(io->rename_new(io->user,temp,path)<0){int restore=io->rename_new(io->user,swap,path);io->remove(io->user,temp);return restore<0||!equal_file(io,path,original,n)?FM_TAI_ROLLBACK:FM_TAI_IO;}
 if(!equal_file(io,path,changed,z)){
  /* Never remove an unrecognised file after a concurrent external change. */
  return FM_TAI_ROLLBACK;
 }
 io->remove(io->user,swap);return 0;
}
