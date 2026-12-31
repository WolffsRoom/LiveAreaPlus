#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <filesystem>
#include <fstream>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
using SceUID=int;
struct SceIoStat{int st_mode;int64_t st_size;};
struct SceIoDirent{char d_name[256];};
#define SCE_S_ISREG(m) ((m)==1)
#define SCE_S_ISDIR(m) ((m)==2)
#define SCE_O_RDONLY 1
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 4
#define SCE_O_EXCL 8
#define BAD (-22)
#define STOP (-4)
#define NOSPACE (-28)
#define sceClibSnprintf snprintf
static bool cancelled,lowSpace,failWrite;
static unsigned reads,stopAfterReads;
static std::map<int,DIR*> dirs;
static int nextDir=10000;
static int stopped(){return cancelled||(stopAfterReads&&reads>=stopAfterReads);}
static void*sce_paf_malloc(size_t n){return malloc(n);}
static void sce_paf_free(void*p){free(p);}
static size_t sceClibStrnlen(const char*s,size_t n){return strnlen(s,n);}
static int sceIoGetstat(const char*p,SceIoStat*out){struct stat s;if(lstat(p,&s)<0)return errno==ENOENT?(int)0x80010002u:-5;out->st_mode=S_ISREG(s.st_mode)?1:S_ISDIR(s.st_mode)?2:0;out->st_size=s.st_size;return 0;}
static int sceAppMgrGetDevInfo(const char*,uint64_t*c,uint64_t*f){*c=UINT64_C(1000000000);*f=lowSpace?1:*c;return 0;}
static int sceIoOpen(const char*p,int flags,int mode){int f=flags&SCE_O_WRONLY?O_WRONLY:O_RDONLY;if(flags&SCE_O_CREAT)f|=O_CREAT;if(flags&SCE_O_EXCL)f|=O_EXCL;int fd=open(p,f,mode);return fd<0?-5:fd;}
static int sceIoRead(int fd,void*p,size_t n){++reads;return (int)read(fd,p,n);}
static int sceIoClose(int fd){return close(fd);}
static int sceIoRemove(const char*p){return unlink(p);}
static int sceIoMkdir(const char*p,int m){return mkdir(p,m);}
static int sceIoDopen(const char*p){DIR*d=opendir(p);if(!d)return -5;int id=nextDir++;dirs[id]=d;return id;}
static int sceIoDread(int fd,SceIoDirent*out){errno=0;dirent*e=readdir(dirs.at(fd));if(!e)return errno?-5:0;snprintf(out->d_name,sizeof(out->d_name),"%s",e->d_name);return 1;}
static int sceIoDclose(int fd){closedir(dirs.at(fd));dirs.erase(fd);return 0;}
static int write_all(int fd,const void*p,size_t n){if(failWrite)return -5;const char*b=(const char*)p;while(n){ssize_t k=write(fd,b,n);if(k<=0)return -5;b+=k;n-=k;}return 0;}
static const char*fm_native_progress_text(const char*,const char*en){return en;}
static int fm_native_progress_update(float,const char*){return 0;}
#include "../src/download/data_merge.inc"
static void put(const std::filesystem::path&p,const std::string&s){std::filesystem::create_directories(p.parent_path());std::ofstream f(p,std::ios::binary);f<<s;}
static std::string get(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});}
int main(){
 char name[]="/tmp/lp-data-merge-XXXXXX";char*base=mkdtemp(name);assert(base);std::filesystem::path root(base),old=root/"old",stage=root/"stage";
 put(old/"data.pak","old data");put(old/"config/user.ini","keep configuration");put(old/".liveareaplus-install","old marker");std::filesystem::create_directories(old/"empty");put(stage/"data.pak","new data");
 assert(!merge_target(old.c_str(),stage.c_str()));assert(get(stage/"data.pak")=="new data"&&get(stage/"config/user.ini")=="keep configuration"&&get(old/"data.pak")=="old data");assert(std::filesystem::is_directory(stage/"empty")&&!std::filesystem::exists(stage/".liveareaplus-install"));
 put(old/"conflict","file");std::filesystem::create_directories(stage/"conflict");assert(merge_target(old.c_str(),stage.c_str())<0&&get(old/"conflict")=="file");std::filesystem::remove(stage/"conflict");std::filesystem::remove(old/"conflict");
 put(old/"new.cfg","unchanged");lowSpace=true;assert(merge_target(old.c_str(),stage.c_str())==NOSPACE&&!std::filesystem::exists(stage/"new.cfg"));lowSpace=false;
 failWrite=true;assert(merge_target(old.c_str(),stage.c_str())<0&&!std::filesystem::exists(stage/"new.cfg")&&get(old/"new.cfg")=="unchanged");failWrite=false;
 reads=0;stopAfterReads=1;assert(merge_target(old.c_str(),stage.c_str())==STOP&&!std::filesystem::exists(stage/"new.cfg"));stopAfterReads=0;
 std::filesystem::create_symlink(old/"data.pak",old/"link");assert(merge_target(old.c_str(),stage.c_str())<0&&!std::filesystem::exists(stage/"link"));std::filesystem::remove(old/"link");
 assert(!merge_target(old.c_str(),stage.c_str())&&get(stage/"new.cfg")=="unchanged"&&dirs.empty());
 std::filesystem::remove_all(root);puts("PASS real merge code: replacement payload wins, old config/empty dirs preserved, marker excluded, file/dir conflict, low space, write failure, cancellation and symlink rejection");
}
