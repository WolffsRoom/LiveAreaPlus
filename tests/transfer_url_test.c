#include "liveareaplus/transfer_url.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){char out[4096];
 assert(!lp_transfer_url("https://drive.google.com/file/d/1OJuyRLHyqmou2FMxREUEdvcgUqcbbkD7/view?usp=sharing",out,sizeof(out)));
 assert(!strcmp(out,"https://drive.usercontent.google.com/download?id=1OJuyRLHyqmou2FMxREUEdvcgUqcbbkD7&export=download&confirm=t"));
 assert(!lp_transfer_url("https://github.com/user/repo/blob/main/test.zip",out,sizeof(out))&&!strcmp(out,"https://raw.githubusercontent.com/user/repo/main/test.zip"));
 assert(!lp_transfer_url("https://github.com/user/repo/releases/latest/download/app.vpk",out,sizeof(out)));
 assert(!lp_transfer_url("https://example.r2.dev/data.zip",out,sizeof(out)));
 assert(lp_transfer_url("http://drive.google.com/file/d/abc/view",out,sizeof(out))<0);
 assert(lp_transfer_url("https://drive.google.com/file/d/ab%0d/view",out,sizeof(out))<0);
 const char*url="https://drive.google.com/file/d/abc_123/view";
 const char*form="<html><form id='download-form' action='https://drive.usercontent.google.com/download' method='get'><input type='hidden' name='id' value='abc_123'><input name=confirm value=t><input name='uuid' value='uuid-123'></form></html>";
 assert(!lp_transfer_drive_form(url,form,strlen(form),out,sizeof(out))&&strstr(out,"&uuid=uuid-123"));
 assert(lp_transfer_drive_form("https://evil.example/file/d/abc_123/view",form,strlen(form),out,sizeof(out))<0);
 assert(lp_transfer_drive_form("https://drive.google.com/file/d/other/view",form,strlen(form),out,sizeof(out))<0);
 assert(lp_transfer_filename("App v1.0 (1).vpk")&&!lp_transfer_filename("../app.vpk")&&!lp_transfer_filename("ux0:app.vpk"));
 assert(lp_transfer_html_type("Text/HTML; charset=utf-8")&&!lp_transfer_html_type("application/octet-stream"));
 puts("PASS provider links: catalog Drive share URL, confirmation form and ID binding, GitHub raw/release URL, R2, HTTPS and filename limits");
}
