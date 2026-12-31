#include "liveareaplus/beta_transfer.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 LpDataJob j={0};j.magic=LP_DATA_MAGIC;j.version=1;j.token=42;j.reserved=LP_DATA_VPK_FILE;j.total=100;
 strcpy(j.owner,"WFFS00042");strcpy(j.url,LP_BETA_PREFIX "game/vpk");memset(j.sha256,'a',64);
 char device[65]={0},credential[65]={0},request[2048];memset(device,'b',64);memset(credential,'c',64);
 assert(lp_beta_request(&j,j.url,device,credential,20,request,sizeof(request))>0);
 assert(strstr(request,"Range: bytes=20-\r\n")&&strstr(request,"X-Wolffs-Device:")&&strstr(request,"Authorization: Bearer")&&strstr(request,"X-Wolffs-Transfer:"));
 assert(lp_beta_request(&j,"https://example.org/file.vpk",device,credential,0,request,sizeof(request))<0);
 assert(lp_beta_request(&j,LP_BETA_PREFIX "other/vpk",device,credential,0,request,sizeof(request))<0);
 strcpy(j.owner,"FILEMGR01");assert(!lp_beta_job(&j));strcpy(j.owner,"WFFS90042");assert(lp_beta_job(&j));
 assert(lp_beta_request(&j,j.url,"bad",credential,0,request,sizeof(request))<0);
 assert(lp_beta_request(&j,j.url,device,"bad\r\nInjected: yes",0,request,sizeof(request))<0);
 assert(lp_beta_request(&j,j.url,device,credential,100,request,sizeof(request))<0);
 assert(lp_beta_request(&j,j.url,device,credential,0,request,8)<0);
 assert(!lp_beta_url(LP_BETA_PREFIX "game/vpk?extra=1")&&!lp_beta_url(LP_BETA_PREFIX "../vpk"));
 char a[33],b[33];lp_beta_transfer(&j,a);j.token++;lp_beta_transfer(&j,b);assert(strlen(a)==32&&strcmp(a,b));
 puts("PASS authenticated beta range requests: exact origin/path, main+isolated owners, no credential forwarding, validation and stable transfer tracking");
}
