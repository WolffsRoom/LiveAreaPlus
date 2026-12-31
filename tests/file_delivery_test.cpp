#include "liveareaplus/data_job.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
typedef int SceUID;struct SceIoStat{unsigned st_mode;long long st_size;};
#define BAD (-22)
#define STOP (-4)
#define EXISTS (-17)
#define sceClibSnprintf snprintf
static std::filesystem::path sandbox;
static LpDataJob state,*current=&state,saved;
static bool cancelled,failSave,failRename;
static int saves;
static std::filesystem::path map(const char*p){assert(!strncmp(p,"ux0:Downloads/",14)||!strcmp(p,"archive.part"));return sandbox/(!strcmp(p,"archive.part")?p:p+14);}
static int stopped(){return cancelled;}
static int sceIoGetstat(const char*p,SceIoStat*s){auto n=map(p);if(!std::filesystem::exists(n))return (int)0x80010002u;s->st_mode=1;s->st_size=std::filesystem::file_size(n);return 0;}
static int sceIoSync(const char*,int){return 0;}
static int sceIoRename(const char*a,const char*b){if(failRename)return -5;if(std::filesystem::exists(map(b)))return EXISTS;std::filesystem::rename(map(a),map(b));return 0;}
extern "C" int lp_data_save(const LpDataJob*j,const char*,int){if(failSave)return -5;saved=*j;saves++;return 0;}
static void put(const char*p,const char*text){std::ofstream f(map(p));f<<text;}
static std::string get(const char*p){std::ifstream f(map(p));return std::string(std::istreambuf_iterator<char>(f),{});}
static int verify_download_target(const char*p){return std::filesystem::exists(map(p))&&get(p)=="opaque VPK fixture"?0:BAD;}
#include "../src/download/vpk_file_delivery.inc"
static void reset(){state={};strcpy(state.filename,"Game.vpk");cancelled=failSave=failRename=false;saves=0;for(auto&e:std::filesystem::directory_iterator(sandbox))std::filesystem::remove(e.path());}
int main(){char dir[]="/tmp/lp-vpk-file-XXXXXX";assert(mkdtemp(dir));sandbox=dir;char target[192];
 reset();put("archive.part","opaque VPK fixture");put("ux0:Downloads/Game.vpk","existing file");assert(!commit_vpk_download("archive.part",target));assert(!strcmp(current->filename,"Game (1).vpk")&&get("ux0:Downloads/Game.vpk")=="existing file"&&get(target)=="opaque VPK fixture"&&saved.state==LP_DATA_COMMIT);
 reset();put("archive.part","opaque VPK fixture");failRename=true;assert(commit_vpk_download("archive.part",target)<0&&saves==1&&std::filesystem::exists(map("archive.part")));failRename=false;assert(!recover_vpk_download("archive.part",target)&&!recover_vpk_download("archive.part",target));
 put(target,"changed file");assert(recover_vpk_download("archive.part",target)==BAD&&get(target)=="changed file");
 reset();put("archive.part","opaque VPK fixture");cancelled=true;assert(commit_vpk_download("archive.part",target)==STOP&&!saves&&std::filesystem::exists(map("archive.part")));
 reset();put("archive.part","opaque VPK fixture");failSave=true;assert(commit_vpk_download("archive.part",target)<0&&std::filesystem::exists(map("archive.part"))&&!std::filesystem::exists(map("ux0:Downloads/Game.vpk")));
 for(auto&e:std::filesystem::directory_iterator(sandbox))std::filesystem::remove(e.path());std::filesystem::remove(sandbox);
 puts("PASS actual opaque file delivery: preserves existing VPK, numbered collision name, durable commit before move, interrupted recovery, changed-file rejection, cancellation and status failure");
}
