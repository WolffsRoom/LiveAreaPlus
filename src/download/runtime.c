/* Shell-owned libc bridge. Never link an application's heap/CRT into Shell. */
#include <psp2/kernel/clib.h>
#include <stddef.h>
char *strchr(const char *s,int c){return sceClibStrchr(s,c);}
char *strstr(const char *s,const char *n){return sceClibStrstr(s,n);}
char *strcpy(char *d,const char *s){sceClibMemcpy(d,s,sceClibStrnlen(s,(size_t)-1)+1);return d;}
void *memchr(const void *s,int c,size_t n){return sceClibMemchr(s,c,n);}

void *memcpy(void*d,const void*s,size_t n){return sceClibMemcpy(d,s,n);}
void *memmove(void*d,const void*s,size_t n){return sceClibMemmove(d,s,n);}
void *memset(void*d,int c,size_t n){return sceClibMemset(d,c,n);}
int memcmp(const void*a,const void*b,size_t n){return sceClibMemcmp(a,b,n);}
int strcmp(const char*a,const char*b){return sceClibStrcmp(a,b);}
int strncmp(const char*a,const char*b,size_t n){return sceClibStrncmp(a,b,n);}
size_t strlen(const char*s){return sceClibStrnlen(s,(size_t)-1);}
