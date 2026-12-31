/* GPL-3.0-or-later. Recoverable directory publication after staging/merge. */
#include "data_publish.h"
#define BAD (-22)
#define BUSY (-16)
int lp_data_publish(const char*stage,const char*target,const char*backup,const LpDataPublishIo*io){
 if(!stage||!target||!backup||!io||!io->present||!io->owned||!io->rename||!io->sync)return BAD;
 int t=io->present(io->user,target),b=io->present(io->user,backup),s=io->present(io->user,stage);if(t<0||b<0||s<0)return t<0?t:b<0?b:s;
 if(t&&io->owned(io->user,target))return 0;
 if(!s||!io->owned(io->user,stage)){
  if(!t&&b){int r=io->rename(io->user,backup,target);if(r<0)return r;io->sync(io->user);}
  return BAD;
 }
 if(t&&b)return BUSY;
 int moved=b,r;
 if(t){r=io->rename(io->user,target,backup);if(r<0)return r;moved=1;r=io->sync(io->user);if(r<0){int restored=io->rename(io->user,backup,target);return restored<0?restored:r;}}
 r=io->rename(io->user,stage,target);
 if(r<0){if(moved){int restored=io->rename(io->user,backup,target);if(restored<0)return restored;io->sync(io->user);}return r;}
 return io->sync(io->user);
}
