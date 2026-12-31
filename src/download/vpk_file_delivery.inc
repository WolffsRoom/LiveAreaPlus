/* Opaque file delivery only. Package interpretation stays in the existing app installer. */
static int vpk_destination(char target[192]){
 char original[128],candidate[128];sceClibSnprintf(original,sizeof(original),"%s",current->filename);
 for(unsigned i=0;i<=999;i++){
  if((current->reserved==LP_DATA_BETA_ZIP?lp_zip_candidate(original,i,candidate,sizeof(candidate)):lp_vpk_candidate(original,i,candidate,sizeof(candidate)))<0)return BAD;
  sceClibSnprintf(target,192,"ux0:Downloads/%s",candidate);SceIoStat st={};int r=sceIoGetstat(target,&st);
  if((uint32_t)r==0x80010002u){sceClibSnprintf(current->filename,sizeof(current->filename),"%s",candidate);return 0;}
  if(r<0)return r;
 }return EXISTS;
}
static int commit_vpk_download(const char*archive,char target[192]){
 if(stopped())return STOP;
 int r=vpk_destination(target);if(r<0)return r;
 current->state=LP_DATA_COMMIT;r=lp_data_save(current,"status",1);if(r<0)return r;
 r=sceIoSync("ux0:",0);if(r<0)return r;
 // Never overwrite a file that arrived after choosing the name.
 SceIoStat st={};r=sceIoGetstat(target,&st);if(r>=0)return EXISTS;if((uint32_t)r!=0x80010002u)return r;
 r=sceIoRename(archive,target);return r<0?r:sceIoSync("ux0:",0);
}
static int recover_vpk_download(const char*archive,const char*target){
 SceIoStat st={};int r=sceIoGetstat(target,&st);
 if(r>=0)return verify_download_target(target);
 if((uint32_t)r!=0x80010002u)return r;
 r=verify_download_target(archive);if(r<0)return r;
 r=sceIoRename(archive,target);return r<0?r:sceIoSync("ux0:",0);
}
