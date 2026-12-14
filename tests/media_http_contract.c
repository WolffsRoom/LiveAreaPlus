#include "liveareaplus/media_http.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static LpHttpHeaders parse(const char*s){LpHttpHeaders h={0};assert(lp_http_headers(s,strlen(s),&h)==LP_OK);return h;}
static void check(LpHttpHeaders*h,uint64_t a,uint64_t b,uint64_t e,int want,uint64_t len){
 uint64_t t=0,n=0;assert(lp_media_check_response(h,a,b,e,&t,&n)==want);
 if(!want){assert(n==len);assert(t>=n);}
}
int main(void){
 assert(sizeof(LpMediaJob)==4448);
 LpMediaJob job={0};job.magic=LP_MEDIA_MAGIC;job.version=1;job.token=5;job.mode=LP_MEDIA_MP3;
 strcpy(job.owner,"YTVCB0001");strcpy(job.video_id,"abcdefghijk");strcpy(job.title,"Host fixture");
 strcpy(job.url1,"https://r.googlevideo.com/videoplayback?test=1");assert(lp_media_valid(&job));
 strcpy(job.owner,"YTVCB0002");assert(lp_media_valid(&job));
 strcpy(job.owner,"FILEMGR01");assert(!lp_media_valid(&job));
 strcpy(job.owner,"YTVCB0001");job.state=LP_MEDIA_READY_TO_FINISH;assert(!lp_media_valid(&job));
 job.size1=10;memset(job.sha1,'a',64);assert(lp_media_valid(&job));
 job.mode=LP_MEDIA_HD;job.height=720;strcpy(job.url2,job.url1);assert(!lp_media_valid(&job));
 job.size2=20;memset(job.sha2,'b',64);assert(lp_media_valid(&job));

 assert(lp_media_url_valid("https://r.googlevideo.com/videoplayback?test=1"));
 assert(!lp_media_url_valid("https://r.googlevideo.com.evil.example/videoplayback?test=1"));
 assert(!lp_media_url_valid("http://r.googlevideo.com/videoplayback?test=1"));
 assert(!lp_media_url_valid("https://r.googlevideo.com/videoplayback?test=1#fragment"));

 assert(lp_media_expected_size("https://r.googlevideo.com/videoplayback?clen=3736951&c=IOS")==3736951);
 assert(lp_media_ios_source("https://r.googlevideo.com/videoplayback?clen=3736951&c=IOS"));
 assert(!lp_media_ios_source("https://r.googlevideo.com/videoplayback?xc=IOS&c=ANDROID"));
 assert(!lp_media_expected_size("https://r.googlevideo.com/videoplayback?xclen=42"));
 assert(!lp_media_expected_size("https://r.googlevideo.com/videoplayback?clen=4a"));
 LpHttpHeaders h=parse("HTTP/1.1 206 Partial Content\r\nContent-Length: 262144\r\nContent-Range: bytes 0-262143/3736951\r\n\r\n");
 check(&h,0,262143,3736951,0,262144);
 check(&h,0,262143,0,0,262144);
 check(&h,0,262143,3736952,-22,0);
 check(&h,262144,524287,3736951,-22,0);
 h=parse("HTTP/1.1 206 Partial Content\r\nContent-Length: 262144\r\nContent-Range: bytes 262144-524287/3736951\r\n\r\n");
 check(&h,262144,524287,3736951,0,262144);
 h=parse("HTTP/1.1 206 Partial Content\r\nContent-Length: 66935\r\nContent-Range: bytes 3670016-3736950/3736951\r\n\r\n");
 check(&h,3670016,3736950,3736951,0,66935);
 h=parse("HTTP/1.1 206 Partial Content\r\nContent-Length: 9\r\nContent-Range: bytes 0-8/9\r\n\r\n");
 check(&h,0,262143,0,0,9);
 h=parse("HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n");
 check(&h,0,262143,3736951,-403,0);
 h=parse("HTTP/1.1 200 OK\r\nContent-Length: 3736951\r\n\r\n");
 check(&h,0,262143,3736951,0,3736951);
 check(&h,262144,524287,3736951,-22,0);
 h=parse("HTTP/1.1 200 OK\r\nContent-Length: 262144\r\n\r\n");
 check(&h,0,262143,3736951,-22,0);
 h=parse("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n");
 check(&h,0,262143,0,-22,0);
 h=parse("HTTP/1.1 200 OK\r\nContent-Length: 536870913\r\n\r\n");
 check(&h,0,262143,0,-22,0);
 h=parse("HTTP/1.1 206 Partial Content\r\nContent-Length: 100\r\nContent-Range: bytes 0-99/3736951\r\n\r\n");
 check(&h,0,262143,3736951,-22,0);
 puts("PASS: query metadata, first/middle/last ranges, short file, changed total, wrong offset, short range, HTTP 403, valid complete 200, partial 200, chunked, max size");
}