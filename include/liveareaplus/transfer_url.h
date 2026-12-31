#ifndef LP_TRANSFER_URL_H
#define LP_TRANSFER_URL_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
int lp_transfer_url(const char *input,char *output,size_t capacity);
int lp_transfer_drive_form(const char *url,const char *html,size_t bytes,char *output,size_t capacity);
int lp_transfer_html_type(const char *content_type);
int lp_transfer_filename(const char *name);
#ifdef __cplusplus
}
#endif
#endif
