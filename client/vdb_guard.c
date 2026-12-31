/* GPL-3.0-or-later. Client-side configuration advisory; no Shell hooks. */
#include "liveareaplus/vdb_guard.h"
#include "compat/tai_document.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#define PENDING "ux0:data/LiveAreaPlus/vdb-disabled.pending"
#define MISSING ((int)0x80010002u)
#define MARKER_MAGIC 0x56444231u
static const char*configs[]={"ur0:tai/config.txt","ux0:tai/config.txt"};
typedef struct {uint32_t magic,version;uint64_t boot,uptime;} Marker;
typedef struct {char*original,*changed;size_t original_size,changed_size;unsigned matches;} Edit;
static int match(const FmTaiDocument*d,size_t i){const FmTaiLine*l=d->lines+i;if(l->kind!=FM_TAI_PLUGIN||l->commented||l->section<0)return 0;char path[1024];if(fm_tai_document_path(d,i,path,sizeof(path))<0)return 0;char*b=strrchr(path,'/');if(!b)b=strchr(path,':');return b&&!strcasecmp(b+1,"vdb_daemon.suprx");}
static int load(const FmTaiFileIo*io,const char*path,Edit*edit,int change){
 int r=io->read(io->user,path,&edit->original,&edit->original_size);if(r==MISSING)return 0;if(r<0)return r;
 FmTaiDocument d={0};r=fm_tai_document_parse(&d,edit->original,edit->original_size);if(r<0)return r;
 for(size_t i=0;i<d.count;++i)if(match(&d,i)){++edit->matches;if(change){r=fm_tai_document_toggle(&d,i);if(r<0)break;}}
 if(r>=0&&change&&edit->matches)r=fm_tai_document_render(&d,&edit->changed,&edit->changed_size);fm_tai_document_free(&d);return r;
}
static int marker(const FmTaiFileIo*io,const LpVdbSession*session){
 char*b=NULL;size_t n=0;int r=io->read(io->user,PENDING,&b,&n);if(r==MISSING)return 0;if(r<0)return r;
 Marker m={0};if(n==sizeof(m))memcpy(&m,b,n);free(b);if(n!=sizeof(m)||m.magic!=MARKER_MAGIC||m.version!=1)return FM_TAI_INVALID;
 uint64_t difference=m.boot>session->boot_seconds?m.boot-session->boot_seconds:session->boot_seconds-m.boot;
 return difference<=2&&session->uptime>=m.uptime?1:0;
}
static void clean(Edit*e){for(unsigned i=0;i<2;++i){free(e[i].original);free(e[i].changed);}}
int lp_vdb_check(const FmTaiFileIo*io,const LpVdbSession*s,LpVdbReport*out){
 if(!io||!io->read||!s||!s->boot_seconds||!out)return FM_TAI_INVALID;memset(out,0,sizeof(*out));
 int pending=marker(io,s);if(pending<0)return pending;
 Edit edits[2]={{0}};int result=0;
 for(unsigned i=0;i<2;++i){result=load(io,configs[i],edits+i,0);if(result<0)break;out->references+=edits[i].matches;if(edits[i].matches)snprintf(out->config[i],sizeof(out->config[i]),"%s",configs[i]);}
 clean(edits);if(result<0)return result;out->state=pending?LP_VDB_RESTART:out->references?LP_VDB_ACTIVE:LP_VDB_CLEAR;return out->state;
}
int lp_vdb_disable(const FmTaiFileIo*io,const LpVdbSession*s,const char*nonce,LpVdbReport*out){
 if(!io||!s||!out||!nonce||!io->write_new||!io->remove||!io->exists)return FM_TAI_INVALID;
 for(const char*p=nonce;*p;++p)if(!isalnum((unsigned char)*p)&&*p!='-')return FM_TAI_INVALID;if(!*nonce||strlen(nonce)>40)return FM_TAI_INVALID;
 int r=lp_vdb_check(io,s,out);if(r!=LP_VDB_ACTIVE)return r;
 Edit edits[2]={{0}};
 for(unsigned i=0;i<2;++i){r=load(io,configs[i],edits+i,1);if(r<0){clean(edits);return r;}}
 unsigned matches=edits[0].matches+edits[1].matches;if(!matches){clean(edits);out->state=LP_VDB_CLEAR;return 0;}
 // Persist the restart requirement before changing either config. A different
 // app must not interpret commented lines as an unloaded resident module.
 if(io->exists(io->user,PENDING)){int current=marker(io,s);if(current!=0){clean(edits);out->state=current>0?LP_VDB_RESTART:LP_VDB_ACTIVE;return current>0?LP_VDB_RESTART:current;}r=io->remove(io->user,PENDING);if(r<0){clean(edits);return r;}}
 Marker pending={MARKER_MAGIC,1,s->boot_seconds,s->uptime};r=io->write_new(io->user,PENDING,(const char*)&pending,sizeof(pending));
 if(r<0){clean(edits);return r;}
 if(r>=0){char*b=NULL;size_t n=0;r=io->read(io->user,PENDING,&b,&n);if(r>=0&&(n!=sizeof(pending)||memcmp(b,&pending,n)))r=FM_TAI_IO;free(b);}
 if(r<0){io->remove(io->user,PENDING);clean(edits);return r;}
 for(unsigned i=0;i<2;++i)if(edits[i].matches){r=fm_tai_document_commit(io,configs[i],edits[i].original,edits[i].original_size,edits[i].changed,edits[i].changed_size,nonce,out->backup[i],sizeof(out->backup[i]));if(r<0)break;++out->changed;}
 if(r<0&&!out->changed){int unchanged=1;for(unsigned i=0;i<2;++i)if(edits[i].original){char*b=NULL;size_t n=0;int read=io->read(io->user,configs[i],&b,&n);if(read<0||n!=edits[i].original_size||(n&&memcmp(b,edits[i].original,n)))unchanged=0;free(b);}if(unchanged)io->remove(io->user,PENDING);}
 clean(edits);out->state=r<0&&!out->changed?LP_VDB_ACTIVE:LP_VDB_RESTART;return r<0?r:LP_VDB_RESTART;
}
