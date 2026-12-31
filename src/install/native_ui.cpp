/* GPL-3.0-or-later. One native notification channel and a bounded busy modal
 * only while the existing promotion call finalizes the installation. */
#include "native_ui.h"
#include "native_queue.h"
#include "native_progress.h"
#include "native_busy_dialog.h"
#include <psp2/kernel/clib.h>
static char installed_title[128];
static int finalizing_dialog=-1;
static void close_busy_dialog(){
 if(finalizing_dialog<0)return;
 int r=lp_busy_dialog_close(finalizing_dialog);
 fm_install_trace("finalizing-dialog-close",r);
 if(r>=0)finalizing_dialog=-1;
}
extern "C" void fm_native_runtime_init(void){}
extern "C" void fm_native_runtime_fini(void){close_busy_dialog();}
extern "C" void fm_native_local_notice(const char*title,const char*titleid,const char*icon,const char*message){
 (void)icon;fm_native_status_notice(titleid,title,message);
}
extern "C" int fm_native_installer_open(const char*title,const char*icon_path){
 close_busy_dialog();
 (void)icon_path;sceClibSnprintf(installed_title,sizeof(installed_title),"%s",title);
 fm_install_trace("ui-native-progress-only",0);return 0;
}
extern "C" void fm_native_installer_finalizing(const char*title){
 fm_native_progress_update(100,fm_native_progress_text("Finalizando instalação...","Finalizing installation..."));
 if(finalizing_dialog>=0)return;
 char heading[640];
 sceClibSnprintf(heading,sizeof(heading),fm_native_progress_text("Finalizando instalação do %s.","Finalizing installation of %s."),title?title:installed_title);
 finalizing_dialog=lp_busy_dialog_show(heading,fm_native_progress_text("Aguarde...","Please wait..."));
 fm_install_trace("finalizing-dialog",finalizing_dialog);
}
extern "C" void fm_native_installer_close(int result,const char*titleid){
 close_busy_dialog();
 fm_native_status_notice(titleid,installed_title,result>=0?fm_native_progress_text("Instalação concluída","Installation complete"):fm_native_progress_text("Instalação interrompida","Installation interrupted"));
}
