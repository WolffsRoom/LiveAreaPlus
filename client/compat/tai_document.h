#ifndef FM_TAI_DOCUMENT_H
#define FM_TAI_DOCUMENT_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define FM_TAI_MAX_SIZE (256u*1024u)
#define FM_TAI_MAX_LINES 4096
enum { FM_TAI_OK=0, FM_TAI_INVALID=-21001, FM_TAI_NOMEM=-21002,
 FM_TAI_CHANGED=-21003, FM_TAI_IO=-21004, FM_TAI_ROLLBACK=-21005,
 FM_TAI_DUPLICATE=-21006, FM_TAI_MISSING=-21007 };
enum { FM_TAI_OTHER, FM_TAI_SECTION, FM_TAI_PLUGIN };
typedef struct FmTaiLine {
 char *bytes;size_t size;int kind,commented,section;
 char *toggle_restore;size_t toggle_size;
 size_t marker,path_begin,path_size;
} FmTaiLine;
typedef struct FmTaiDocument { FmTaiLine *lines;size_t count; } FmTaiDocument;
int fm_tai_document_parse(FmTaiDocument*,const char*,size_t);
void fm_tai_document_free(FmTaiDocument*);
int fm_tai_document_render(const FmTaiDocument*,char**,size_t*);
int fm_tai_document_path(const FmTaiDocument*,size_t,char*,size_t);
int fm_tai_document_section(const FmTaiDocument*,size_t,char*,size_t);
int fm_tai_document_toggle(FmTaiDocument*,size_t);
int fm_tai_document_remove(FmTaiDocument*,size_t);
int fm_tai_document_move(FmTaiDocument*,size_t,int);
int fm_tai_document_add(FmTaiDocument*,int,const char*);
int fm_tai_document_add_section(FmTaiDocument*,const char*);
int fm_tai_document_duplicates(const FmTaiDocument*,size_t);
/* Filesystem adapter. read allocates with malloc. write_new must be exclusive
 * and durable; rename must refuse an existing destination. */
typedef struct FmTaiFileIo {
 void *user;
 int (*read)(void*,const char*,char**,size_t*);
 int (*write_new)(void*,const char*,const char*,size_t);
 int (*rename_new)(void*,const char*,const char*);
 int (*remove)(void*,const char*);
 int (*exists)(void*,const char*);
} FmTaiFileIo;
/* Keeps a verified backup and swap if recovery itself fails. Does not delete
 * backups, restart, or reload plugins. nonce must be a unique safe filename. */
int fm_tai_document_commit(const FmTaiFileIo*,const char*,const char*,size_t,
 const char*,size_t,const char*,char*,size_t);
#ifdef __cplusplus
}
#endif
#endif
