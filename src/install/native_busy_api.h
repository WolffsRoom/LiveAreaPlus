/* Declarations from File Manager's ScePaf-RE / CommonGuiDialog headers.
 * Keep the real PAF string implementation and mutex; no guessed UI layouts. */
#ifndef LP_NATIVE_BUSY_API_H
#define LP_NATIVE_BUSY_API_H
#include <paf/std/ngp/wchar.h>
#include <paf/std/ngp/string>
#include <paf/thread/rmutex.h>
namespace paf {
class Plugin { public: static Plugin *Find(const char *); };
namespace common { int32_t Utf8ToUtf16(const char *, paf::wstring *); }
}
namespace sce { namespace CommonGuiDialog {
enum DIALOG_CB : int32_t { DIALOG_CB_X=1, DIALOG_CB_OK, DIALOG_CB_CANCEL,
 DIALOG_CB_YES,DIALOG_CB_NO,DIALOG_CB_UNK6,DIALOG_CB_JOINPSPLUS,DIALOG_CB_ABOUTPSPLUS };
class BaseHashTable; class ContentsHashTable;
class Param { public: BaseHashTable *base_list; int32_t unk_04;
 ContentsHashTable *contents_list; static Param s_dialogTextSmallBusy; };
class Dialog { public:
 static int32_t Show(paf::Plugin *,paf::wstring *,paf::wstring *,Param *,
                    void (*)(int32_t,DIALOG_CB,void *),void *);
 static int32_t Close(int32_t);
};
}}
#endif
