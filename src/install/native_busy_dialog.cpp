/* GPL-3.0-or-later. Shell-owned CommonGuiDialog; no new PAF heap/runtime. */
#include <limits>
#include "native_busy_api.h"
#include "native_busy_dialog.h"
static void busy_callback(int32_t,sce::CommonGuiDialog::DIALOG_CB,void *) {}
int lp_busy_dialog_show(const char *heading,const char *message)
{
 paf::thread::RMutexLock lock(paf::thread::RMutex::MainThreadMutex());
 paf::Plugin *owner=paf::Plugin::Find("indicator_plugin");
 if(!owner)return -1;
 paf::wstring title,text;
 paf::common::Utf8ToUtf16(heading,&title);
 paf::common::Utf8ToUtf16(message,&text);
 return sce::CommonGuiDialog::Dialog::Show(owner,&title,&text,
  &sce::CommonGuiDialog::Param::s_dialogTextSmallBusy,busy_callback,nullptr);
}
int lp_busy_dialog_close(int slot)
{
 if(slot<0)return 0;
 paf::thread::RMutexLock lock(paf::thread::RMutex::MainThreadMutex());
 return sce::CommonGuiDialog::Dialog::Close(slot);
}
