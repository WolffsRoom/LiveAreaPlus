#include <cassert>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <cstdio>
#include "liveareaplus/vdb_guard.h"
#include "compat/tai_document.h"
struct Memory {std::map<std::string,std::string>files;int writes=0,failWrite=0;std::string failRead;bool raceMarker=false,raceConfig=false;};
static int read(void*u,const char*p,char**out,size_t*n){auto&m=*(Memory*)u;if(m.failRead==p)return -55;auto it=m.files.find(p);if(it==m.files.end())return(int)0x80010002;*n=it->second.size();*out=(char*)malloc(*n+1);memcpy(*out,it->second.data(),*n);(*out)[*n]=0;return 0;}
static int write(void*u,const char*p,const char*b,size_t n){auto&m=*(Memory*)u;if(m.raceMarker&&strstr(p,"vdb-disabled.pending")){m.files[p]=std::string(b,n);return -88;}if(++m.writes==m.failWrite)return -77;if(m.files.count(p))return -88;m.files[p]=std::string(b,n);if(m.raceConfig&&strstr(p,".fm-tmp-"))m.files["ur0:tai/config.txt"]+="# external edit\n";return 0;}
static int rename_file(void*u,const char*a,const char*b){auto&m=*(Memory*)u;if(!m.files.count(a)||m.files.count(b))return -99;m.files[b]=m.files[a];m.files.erase(a);return 0;}
static int remove_file(void*u,const char*p){((Memory*)u)->files.erase(p);return 0;}
static int exists(void*u,const char*p){return ((Memory*)u)->files.count(p);}
static FmTaiFileIo io(Memory&m){return FmTaiFileIo{&m,read,write,rename_file,remove_file,exists};}
int main(){LpVdbSession boot{100000,5000000};LpVdbReport report{};Memory m;
 const std::string original="\xEF\xBB\xBF*main\r\n  ur0:tai/vdb_daemon.suprx # keep this note\r\n#ur0:tai/vdb_daemon.suprx\r\nur0:tai/not_vdb_daemon.suprx\r\nur0:tai/other.suprx\r\n";
 m.files["ur0:tai/config.txt"]=original;m.files["ux0:tai/config.txt"]="*main\nux0:tai/VDB_DAEMON.SUPRX\n";auto api=io(m);
 assert(lp_vdb_check(&api,&boot,&report)==LP_VDB_ACTIVE&&report.references==2&&!m.writes);
 assert(lp_vdb_disable(&api,&boot,"0000000000000011",&report)==LP_VDB_RESTART&&report.changed==2);
 assert(m.files["ur0:tai/config.txt"]=="\xEF\xBB\xBF*main\r\n  #ur0:tai/vdb_daemon.suprx # keep this note\r\n#ur0:tai/vdb_daemon.suprx\r\nur0:tai/not_vdb_daemon.suprx\r\nur0:tai/other.suprx\r\n");
 assert(m.files[report.backup[0]]==original);boot.uptime+=1000;assert(lp_vdb_check(&api,&boot,&report)==LP_VDB_RESTART);
 LpVdbSession next{101000,1000};assert(lp_vdb_check(&api,&next,&report)==LP_VDB_CLEAR);
 Memory failure;failure.files["ur0:tai/config.txt"]="*main\nur0:tai/vdb_daemon.suprx\n";auto fail=io(failure);failure.failWrite=2;assert(lp_vdb_disable(&fail,&boot,"0000000000000012",&report)<0);assert(failure.files["ur0:tai/config.txt"].find("#")==std::string::npos);assert(lp_vdb_check(&fail,&boot,&report)==LP_VDB_ACTIVE);
 Memory unreadable;unreadable.files["ur0:tai/config.txt"]="*main\nur0:tai/vdb_daemon.suprx\n";unreadable.failRead="ux0:tai/config.txt";auto deny=io(unreadable);assert(lp_vdb_disable(&deny,&boot,"0000000000000013",&report)<0&&!unreadable.writes);
 Memory other;other.files["ur0:tai/config.txt"]="#vdb_daemon.suprx\n*main\n#ur0:tai/vdb_daemon.suprx\nur0:tai/vdb_daemon.suprx.backup\n";auto clean=io(other);assert(lp_vdb_check(&clean,&boot,&report)==0&&!other.writes);
 Memory race;race.files["ur0:tai/config.txt"]="*main\nur0:tai/vdb_daemon.suprx\n";race.raceMarker=true;auto concurrent=io(race);assert(lp_vdb_disable(&concurrent,&boot,"0000000000000014",&report)<0);assert(lp_vdb_check(&concurrent,&boot,&report)==LP_VDB_RESTART);
 Memory external;external.files["ur0:tai/config.txt"]="*main\nur0:tai/vdb_daemon.suprx\n";external.raceConfig=true;auto editor=io(external);assert(lp_vdb_disable(&editor,&boot,"0000000000000015",&report)==FM_TAI_CHANGED);assert(external.files["ur0:tai/config.txt"].find("# external edit")!=std::string::npos);
 Memory partial;partial.files["ur0:tai/config.txt"]="*main\nur0:tai/vdb_daemon.suprx\n";partial.files["ux0:tai/config.txt"]="*main\nux0:tai/vdb_daemon.suprx\n";partial.failWrite=4;auto two=io(partial);assert(lp_vdb_disable(&two,&boot,"0000000000000016",&report)<0&&report.changed==1);assert(lp_vdb_check(&two,&boot,&report)==LP_VDB_RESTART&&report.references==1);
 puts("PASS shared vdb guard: exact active reference, comments/BOM/CRLF, two configs, verified backup, restart binding, failed write and unreadable config");
}
