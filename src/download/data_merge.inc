struct Merge {char source[1024],stage[1024];unsigned char*buffer;unsigned files;};
static int merge_existing(Merge*x,size_t sn,size_t dn,unsigned depth){
 if(depth>64||stopped())return stopped()?STOP:BAD;
 SceIoStat source={},dest={};int r=sceIoGetstat(x->source,&source);if(r<0)return r;
 int found=sceIoGetstat(x->stage,&dest);if(found<0&&(uint32_t)found!=0x80010002u)return found;
 if(SCE_S_ISREG(source.st_mode)){
  if(found>=0)return SCE_S_ISREG(dest.st_mode)?0:BAD;
  if(++x->files>100000||source.st_size<0)return BAD;
  uint64_t cap=0,free=0;r=sceAppMgrGetDevInfo("ux0:",&cap,&free);if(r<0)return r;if(free<(uint64_t)source.st_size+8*1024*1024)return NOSPACE;
  SceUID in=sceIoOpen(x->source,SCE_O_RDONLY,0);if(in<0)return in;SceUID out=sceIoOpen(x->stage,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_EXCL,0666);if(out<0){sceIoClose(in);return out;}
  uint64_t done=0;while(done<(uint64_t)source.st_size){if(stopped()){r=STOP;break;}unsigned take=(uint64_t)source.st_size-done>65536?65536:(unsigned)((uint64_t)source.st_size-done);int got=sceIoRead(in,x->buffer,take);if(got<=0){r=BAD;break;}r=write_all(out,x->buffer,got);if(r<0)break;done+=got;fm_native_progress_update(97,fm_native_progress_text("Finalizando arquivos...","Finalizing files..."));}
  if(r>=0&&stopped())r=STOP;
  if(r>=0){unsigned char extra;if(sceIoRead(in,&extra,1)!=0)r=BAD;}int c=sceIoClose(out);if(r>=0&&c<0)r=c;c=sceIoClose(in);if(r>=0&&c<0)r=c;if(r<0)sceIoRemove(x->stage);return r;
 }
 if(!SCE_S_ISDIR(source.st_mode)||(found>=0&&!SCE_S_ISDIR(dest.st_mode)))return BAD;
 if(found<0){r=sceIoMkdir(x->stage,0777);if(r<0)return r;}
 SceUID dir=sceIoDopen(x->source);if(dir<0)return dir;SceIoDirent e={};
 while((r=sceIoDread(dir,&e))>0){
  if(!strcmp(e.d_name,".")||!strcmp(e.d_name,"..")||(!depth&&!strcmp(e.d_name,".liveareaplus-install")))continue;
  size_t n=sceClibStrnlen(e.d_name,sizeof(e.d_name));if(!n||n>=sizeof(e.d_name)||strchr(e.d_name,':')||strchr(e.d_name,'/')||strchr(e.d_name,'\\')||sn+n+2>=sizeof(x->source)||dn+n+2>=sizeof(x->stage)){r=BAD;break;}
  x->source[sn]='/';memcpy(x->source+sn+1,e.d_name,n+1);x->stage[dn]='/';memcpy(x->stage+dn+1,e.d_name,n+1);
  r=merge_existing(x,sn+n+1,dn+n+1,depth+1);x->source[sn]=0;x->stage[dn]=0;if(r<0)break;
 }sceIoDclose(dir);return r<0?r:0;
}
static int merge_target(const char*target,const char*stage){
 SceIoStat st={};int r=sceIoGetstat(target,&st);if((uint32_t)r==0x80010002u)return 0;if(r<0)return r;if(!SCE_S_ISDIR(st.st_mode))return BAD;
 Merge*x=(Merge*)sce_paf_malloc(sizeof(Merge));if(!x)return (int)0x8001000c;memset(x,0,sizeof(*x));x->buffer=(unsigned char*)sce_paf_malloc(65536);if(!x->buffer){sce_paf_free(x);return (int)0x8001000c;}
 sceClibSnprintf(x->source,sizeof(x->source),"%s",target);sceClibSnprintf(x->stage,sizeof(x->stage),"%s",stage);r=merge_existing(x,strlen(x->source),strlen(x->stage),0);sce_paf_free(x->buffer);sce_paf_free(x);return r;
}
