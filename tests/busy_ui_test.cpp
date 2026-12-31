#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/install/native_ui.h"
#include "../src/install/native_progress.h"
static int next_slot=0,close_result=0,shows,closes,notices,updates;
static bool portuguese=true;
static std::string heading,message;
static std::vector<std::string> events;
int lp_busy_dialog_show(const char*h,const char*m){++shows;heading=h;message=m;events.push_back("show");return next_slot;}
int lp_busy_dialog_close(int slot){assert(slot>=0);++closes;events.push_back("close");return close_result;}
extern "C" const char*fm_native_progress_text(const char*pt,const char*en){return portuguese?pt:en;}
extern "C" int fm_native_progress_update(float value,const char*){assert(value==100);++updates;return 0;}
extern "C" int fm_native_status_notice(const char*,const char*,const char*){++notices;events.push_back("notice");return 0;}
extern "C" void fm_install_trace(const char*,int){}
int main(){
 fm_native_runtime_init();
 fm_native_installer_open("App Teste",nullptr);fm_native_installer_finalizing("App Teste");
 assert(shows==1&&closes==0&&heading=="Finalizando instalação do App Teste."&&message=="Aguarde...");
 fm_native_installer_finalizing("App Teste");assert(shows==1); // slot zero is valid, no duplicate modal
 fm_native_installer_close(0,"TEST00001");assert(closes==1&&events[events.size()-2]=="close"&&events.back()=="notice");
 fm_native_installer_close(-1,"TEST00001");assert(closes==1); // no double-close
 portuguese=false;next_slot=7;fm_native_installer_open("Next",nullptr);fm_native_installer_finalizing("Next");
 assert(heading=="Finalizing installation of Next."&&message=="Please wait...");
 fm_native_installer_close(-123,"TEST00002");assert(closes==2); // error also clears busy modal
 next_slot=-1;fm_native_installer_open("Missing UI",nullptr);fm_native_installer_finalizing("Missing UI");
 fm_native_installer_close(0,"TEST00003");assert(closes==2&&notices==4); // fallback does not block installer
 next_slot=9;fm_native_installer_open("Again",nullptr);fm_native_installer_finalizing("Again");
 close_result=-5;fm_native_installer_close(0,"TEST00004");int before=shows;
 fm_native_installer_finalizing("Again");assert(shows==before); // retain ownership on close failure
 close_result=0;fm_native_installer_open("Recover",nullptr);assert(closes==4);
 fm_native_installer_finalizing("Recover");assert(shows==before+1);fm_native_runtime_fini();assert(closes==5);
 assert(updates>=shows);
 puts("PASS native busy lifecycle: slot zero, duplicate suppression, success/error cleanup, translated text, missing UI fallback, close-failure ownership and sequential installs");
}
