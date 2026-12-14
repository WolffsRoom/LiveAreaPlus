#include "liveareaplus/data_job.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(sizeof(LpDataJob)==2616);
 LpDataJob j={0};
 j.magic=LP_DATA_MAGIC;j.version=1;j.token=1;j.state=LP_DATA_QUEUED;
 strcpy(j.owner,"WFFS90042");strcpy(j.slug,"resident-evil-4-livearea-manual");strcpy(j.title,"RE4");
 strcpy(j.url,LP_DATA_R2_URL);strcpy(j.filename,LP_DATA_R2_FILE);strcpy(j.sha256,LP_DATA_R2_HASH);
 j.reserved=LP_DATA_R2_RE4;j.total=LP_DATA_R2_SIZE;
 assert(lp_data_job_valid(&j));
 j.total--;assert(!lp_data_job_valid(&j));j.total++;
 strcpy(j.owner,"WFFS00042");assert(!lp_data_job_valid(&j));strcpy(j.owner,"WFFS90042");
 strcpy(j.url,"https://example.org/re4gc.zip");assert(!lp_data_job_valid(&j));strcpy(j.url,LP_DATA_R2_URL);
 strcpy(j.filename,"another.zip");assert(!lp_data_job_valid(&j));strcpy(j.filename,LP_DATA_R2_FILE);
 j.sha256[0]='0';assert(!lp_data_job_valid(&j));strcpy(j.sha256,LP_DATA_R2_HASH);
 strcpy(j.root,"RE4");assert(!lp_data_job_valid(&j));j.root[0]=0;
 j.reserved=0;strcpy(j.owner,"FILEMGR01");assert(!lp_data_job_valid(&j));strcpy(j.root,"NewGame");assert(lp_data_job_valid(&j));strcpy(j.root,"LiveAreaPlusService");assert(!lp_data_job_valid(&j));j.root[0]=0;strcpy(j.owner,"WFFS00042");
 strcpy(j.root,"WolffsStoreService");assert(!lp_data_job_valid(&j));strcpy(j.root,"NewGame");assert(lp_data_job_valid(&j));
 strcpy(j.owner,"WFFS90042");strcpy(j.slug,LP_DIAG_SLUG);strcpy(j.root,LP_DIAG_ROOT);
 strcpy(j.url,LP_DIAG_URL);strcpy(j.filename,LP_DIAG_FILE);strcpy(j.sha256,LP_DIAG_HASH);j.total=LP_DIAG_SIZE;
 assert(lp_data_job_valid(&j)&&lp_data_is_diagnostic(&j));
 strcpy(j.owner,"WFFS00042");assert(!lp_data_job_valid(&j));strcpy(j.owner,"WFFS90042");
 strcpy(j.url,"https://example.org/diagnostic.zip");assert(!lp_data_job_valid(&j));strcpy(j.url,LP_DIAG_URL);
 j.sha256[0]='0';assert(!lp_data_job_valid(&j));strcpy(j.sha256,LP_DIAG_HASH);
 j.total--;assert(!lp_data_job_valid(&j));j.total++;
 assert(lp_data_job_valid(&j));
 assert(lp_data_can_pause(&j));j.state=LP_DATA_DOWNLOAD;j.reserved2=LP_DATA_PAUSED;assert(lp_data_job_valid(&j));
 j.state=LP_DATA_EXTRACT;assert(!lp_data_can_pause(&j)&&!lp_data_job_valid(&j));j.state=LP_DATA_DOWNLOAD;
 j.reserved2=2;assert(!lp_data_job_valid(&j));j.reserved2=0;
 j.total=0;assert(!lp_data_can_pause(&j));
 assert(lp_data_icon_title_valid("RE4GC0001"));assert(lp_data_icon_title_valid("WFFS90042"));
 assert(!lp_data_icon_title_valid("NPXS19999"));assert(!lp_data_icon_title_valid("../bad"));assert(!lp_data_icon_title_valid("RE4GC00012"));assert(!lp_data_icon_title_valid(""));
 puts("PASS: validated owners, protected root, fixed R2 contract, pinned diagnostic-only replacement and pause eligibility");
 return 0;
}
