#include <map>
#include <set>
#include <string>
#include <vector>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include "../src/install/native_notification.cpp"
extern "C" void lp_power_checkpoint(void){}
static std::set<void*> allocated;
extern "C" void*sce_paf_malloc(size_t n){void*p=malloc(n);if(p)allocated.insert(p);return p;}
extern "C" void sce_paf_free(void*p){if(p){assert(allocated.erase(p)==1);free(p);}}
extern "C" void fm_install_trace(const char*,int){}
extern "C" void fm_queue_path(char*out,size_t n,uint32_t token,const char*leaf){snprintf(out,n,"ux0:data/FileManager/bginstall/install-queue-v8/%08x/%s",token,leaf);}
struct FileHandle {std::string path;size_t offset;};
static std::map<std::string,std::vector<unsigned char>> files;
static std::map<int,FileHandle> handles;
static std::map<int,std::vector<std::string>> dirs;
static int nextFd=10,opened=0,closed=0,updates=0;static bool dbFail=false;
int sceIoGetstat(const char*p,SceIoStat*s){auto i=files.find(p);if(i==files.end())return -1;s->st_mode=1;s->st_size=i->second.size();return 0;}
int sceIoOpen(const char*p,int flags,int){if((flags&SCE_O_EXCL)&&files.count(p))return -1;if(!(flags&SCE_O_CREAT)&&!files.count(p))return -1;if(flags&SCE_O_CREAT)files[p]={};int fd=nextFd++;handles[fd]={p,0};return fd;}
int sceIoRead(int fd,void*p,size_t n){auto&h=handles.at(fd);auto&b=files.at(h.path);n=std::min(n,b.size()-h.offset);memcpy(p,b.data()+h.offset,n);h.offset+=n;return n;}
int sceIoWrite(int fd,const void*p,size_t n){auto&h=handles.at(fd);auto&b=files.at(h.path);const auto*x=(const unsigned char*)p;b.insert(b.end(),x,x+n);return n;}
int sceIoClose(int fd){handles.erase(fd);return 0;}
int sceIoRename(const char*a,const char*b){if(!files.count(a)||files.count(b))return -1;files[b]=files[a];files.erase(a);return 0;}
int sceIoRemove(const char*p){return files.erase(p)?0:-1;}
int sceIoMkdir(const char*,int){return 0;}
int sceIoDopen(const char*p){int fd=nextFd++;for(auto&f:files)if(f.first.find(std::string(p)+"/")==0)dirs[fd].push_back(f.first);return fd;}
int sceIoDread(int fd,SceIoDirent*e){auto&d=dirs[fd];if(d.empty())return 0;std::string p=d.back();d.pop_back();e->d_stat.st_mode=1;snprintf(e->d_name,sizeof(e->d_name),"%s",p.c_str());return 1;}
int sceIoDclose(int fd){dirs.erase(fd);return 0;}
struct Stored {int64_t row=10;uint32_t hash=1;std::string owner="NPXS19999",item="g00",title="Previous",stage="Complete",icon,target="NPXS19999";uint32_t mode=0x20000,action=2,high=14;int64_t type=128;uint8_t fresh=1,popup=1;};
static Stored stored;
static Stored deferred;static int deferredTicks=0,delayCalls=0;
static uint64_t clock_us=1000000;
uint64_t sceKernelGetProcessTimeWide(){return clock_us;}
int sceKernelDelayThread(unsigned us){clock_us+=us;++delayCalls;if(deferredTicks&&!--deferredTicks)stored=deferred;return 0;}
extern "C" int sceLsdbNewEventDatabaseOpen(Db*d){if(dbFail)return -1;d->flag=(void*)1;++opened;return 0;}
extern "C" int sceLsdbNewEventDatabaseClose(Db*d){assert(d->flag);d->flag=nullptr;++closed;return 0;}
extern "C" int sceLsdbGetNewEvent(Db*,Event*e){
 bool matches=e->row?e->row==stored.row:e->owner.data&&e->item.data&&stored.owner==e->owner.data&&stored.item==e->item.data;if(!matches)return -1;
 clear(*e);*e={};e->row=stored.row;e->hash=stored.hash;e->message=stored.type;e->action=stored.action;e->action_high=stored.high;e->mode=stored.mode;e->fresh=stored.fresh;e->popup=stored.popup;
 assert(!set(e->owner,stored.owner.c_str())&&!set(e->item,stored.item.c_str())&&!set(e->title,stored.title.c_str())&&!set(e->description,stored.stage.c_str())&&!set(e->icon,stored.icon.c_str())&&!set(e->target,stored.target.c_str()));return 0;
}
extern "C" int sceLsdbUpdateNewEvents(const Ref*r,uint32_t n,uint32_t mask){
 assert(n==1&&r->control==nullptr&&r->object->row==stored.row);assert(mask==(0x400|0x40)||mask==(0x400|0x40|3));const Event&e=*r->object;
 // Never change native message/action/popup routing while applying metadata.
 assert(e.message==stored.type&&e.action==stored.action&&e.action_high==stored.high&&e.popup==0);
 if(mask&0x400)stored.popup=e.popup;
 if(mask&1)stored.icon=e.icon.data?e.icon.data:"";stored.mode=e.mode;stored.target=e.target.data?e.target.data:"";++stored.hash;++updates;return 0;
}
static void native(const char*title,const char*stage,bool replace=false){stored.popup=1;if(replace)++stored.row;++stored.hash;stored.title=title;stored.stage=stage;stored.target="NPXS19999";stored.mode=0x20000;stored.icon.clear();}
static const uint16_t*U(const char16_t*s){return reinterpret_cast<const uint16_t*>(s);}
int main(){
 std::ifstream f("tests/notice_mock/icon.png",std::ios::binary);std::vector<unsigned char> pngBytes((std::istreambuf_iterator<char>(f)),{});assert(png(pngBytes.data(),pngBytes.size()));
 char package[256];fm_queue_path(package,sizeof(package),0x1234,"package");std::string source=std::string(package)+"/sce_sys/icon0.png";files[source]=pngBytes;
 lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();native("GitHub Vita","Preparing (GHUB00001)",true);lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));
 assert(stored.target=="GHUB00001"&&stored.mode==0&&stored.icon=="ux0:data/LiveAreaPlusService/icons/GHUB00001.png"&&updates==1&&allocated.empty());
 lp_notice_before();native("GitHub Vita","Extracting");lp_notice_after(U(u"GitHub Vita"),U(u"Extracting"));assert(updates==2&&allocated.empty());
 lp_notice_before();native("GitHub Vita","Installation complete",true);stored.type=128;lp_notice_after(U(u"GitHub Vita"),U(u"Installation complete"));assert(updates==3&&stored.target=="GHUB00001"&&stored.high==14&&allocated.empty());lp_notice_end();
 lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();native("Another app","Other stage",true);lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));assert(updates==3&&allocated.empty());
 lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();native("GitHub Vita","Preparing (GHUB00001)",true);lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));assert(updates==4);
 stored.title="Other task";lp_notice_before();native("GitHub Vita","Extracting");lp_notice_after(U(u"GitHub Vita"),U(u"Extracting"));assert(updates==4&&allocated.empty());lp_notice_end();
 dbFail=true;lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));assert(updates==4&&allocated.empty());dbFail=false;
 lp_notice_end();lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();deferred=stored;++deferred.row;++deferred.hash;deferred.title="GitHub Vita";deferred.stage="Preparing (GHUB00001)";deferredTicks=2;
 lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));assert(updates==5&&delayCalls>=2&&!deferredTicks&&allocated.empty());
 lp_notice_before();deferred=stored;++deferred.row;++deferred.hash;deferred.stage="Installation complete";deferred.target="NPXS19999";deferred.icon.clear();deferredTicks=15;
 lp_notice_after(U(u"GitHub Vita"),U(u"Installation complete"));assert(updates==5&&binding.pending);lp_notice_end();assert(binding.ending);
 clock_us+=1000000;lp_notice_poll();assert(updates==6&&!binding.enabled&&stored.target=="GHUB00001"&&allocated.empty());
 unsigned char*bad=pngBytes.data();bad[pngBytes.size()-1]^=1;assert(!png(bad,pngBytes.size()));bad[pngBytes.size()-1]^=1;
 lp_notice_prepare(0x1234,"GHUB00001");lp_notice_before();native("GitHub Vita","Preparing (GHUB00001)",true);lp_notice_after(U(u"GitHub Vita"),U(u"Preparing (GHUB00001)"));
 lp_notice_before();native("GitHub Vita","Preparing (GHUB00001)");lp_notice_after(U(u"GitHub Vita"),U(u"Extracting"));
 assert(stored.icon=="ux0:data/LiveAreaPlusService/icons/GHUB00001.png"&&stored.target=="GHUB00001"&&stored.popup==0);
 lp_notice_before();native("GitHub Vita","Installation complete",true);lp_notice_after(U(u"GitHub Vita"),U(u"Installation complete"));lp_notice_end();
 assert(stored.icon=="ux0:data/LiveAreaPlusService/icons/GHUB00001.png"&&stored.target=="GHUB00001"&&stored.popup==0&&allocated.empty());

 // Project icon is independent of the download's launch target (Store).
 files[LP_DATA_ROOT "/00004321/notification.png"]=pngBytes;
 files["ux0:app/WFFS00042/sce_sys/icon0.png"]=pngBytes;
 lp_notice_prepare(0x4321,"WFFS00042");lp_notice_before();native("Beta project","Downloading",true);lp_notice_after(U(u"Beta project"),U(u"Downloading"));
 assert(stored.target=="WFFS00042"&&stored.icon=="ux0:data/LiveAreaPlusService/icons/download-00004321.png");lp_notice_end();
 // Corrupt project imagery falls back to the installed owner icon.
 files[LP_DATA_ROOT "/00004322/notification.png"]={1,2,3};
 lp_notice_prepare(0x4322,"WFFS00042");lp_notice_before();native("Beta fallback","Downloading",true);lp_notice_after(U(u"Beta fallback"),U(u"Downloading"));
 assert(stored.target=="WFFS00042"&&stored.icon=="ux0:data/LiveAreaPlusService/icons/WFFS00042.png");lp_notice_end();
 assert(opened==closed&&handles.empty()&&dirs.empty()&&stored.fresh==1&&stored.popup==0);
 puts("PASS real native metadata adapter: PNG cache, first install, update, replaced completion row, app launch ID, unrelated task rejection, lost ownership, missing API, allocator/DB cleanup");
}
