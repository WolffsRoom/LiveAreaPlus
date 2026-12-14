/* GPL-3.0-or-later. The shared service uses one native notification channel.
 * The optional File Manager finalization dialog is intentionally not used. */
#include "native_ui.h"
#include "native_queue.h"
#include "native_progress.h"
#include <psp2/kernel/clib.h>
static char installed_title[128];
extern "C" void fm_native_runtime_init(void){}
extern "C" void fm_native_runtime_fini(void){}
extern "C" void fm_native_local_notice(const char*title,const char*titleid,const char*icon,const char*message){
 (void)icon;fm_native_status_notice(titleid,title,message);
}
extern "C" int fm_native_installer_open(const char*title,const char*icon_path){
 (void)icon_path;sceClibSnprintf(installed_title,sizeof(installed_title),"%s",title);
 fm_install_trace("ui-native-progress-only",0);return 0;
}
extern "C" void fm_native_installer_finalizing(const char*title){
 (void)title;fm_native_progress_update(100,fm_native_progress_text("Finalizando instalação...","Finalizing installation..."));
}
extern "C" void fm_native_installer_close(int result,const char*titleid){
 fm_native_status_notice(titleid,installed_title,result>=0?fm_native_progress_text("Instalação concluída","Installation complete"):fm_native_progress_text("Instalação interrompida","Installation interrupted"));
}
