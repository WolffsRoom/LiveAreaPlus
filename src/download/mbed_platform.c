/* GPL-3.0-or-later. No libc heap, application TLS or stdio in SceShell. */
#include "mbedtls/platform_time.h"
#include "mbedtls/platform_util.h"
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/rtc.h>
#include <psp2/net/net.h>
#include <arpa/inet.h>
#include <stdint.h>
extern void *sce_paf_malloc(size_t);
extern void sce_paf_free(void *);
int inet_pton(int family,const char *text,void *out) {
  /* The public profile parser currently permits IPv4/DNS authorities only.
   * Still preserve the SDK parser's result for certificate IP SAN checks. */
  return sceNetInetPton(family,text,out);
}
void *lp_mbed_calloc(size_t n, size_t bytes) {
  void *p;
  if (bytes && n > SIZE_MAX / bytes)
    return NULL;
  p = sce_paf_malloc(n * bytes);
  if (p)
    sceClibMemset(p, 0, n * bytes);
  return p;
}
void lp_mbed_free(void *p) {
  if (p)
    sce_paf_free(p);
}
int lp_mbed_vsnprintf(char *out, size_t n, const char *format, va_list ap) {
  return sceClibVsnprintf(out, n, format, ap);
}
int lp_mbed_snprintf(char *out, size_t n, const char *format, ...) {
  int r;
  va_list ap;
  va_start(ap, format);
  r = lp_mbed_vsnprintf(out, n, format, ap);
  va_end(ap);
  return r;
}
int64_t lp_mbed_time(int64_t *out) {
  SceDateTime date;
  SceUInt64 value;
  int64_t result = -1;
  if (sceRtcGetCurrentClock(&date, 0) >= 0 && date.year >= 2000 &&
      sceRtcGetTime64_t(&date, &value) >= 0 && value <= INT64_MAX)
    result = (int64_t)value;
  if (out)
    *out = result;
  return result;
}
struct tm *mbedtls_platform_gmtime_r(const mbedtls_time_t *value,
                                     struct tm *out) {
  SceDateTime date;
  if (!value || !out || *value < 0 ||
      sceRtcSetTime64_t(&date, (SceUInt64)*value) < 0)
    return NULL;
  sceClibMemset(out, 0, sizeof(*out));
  out->tm_year = date.year - 1900;
  out->tm_mon = date.month - 1;
  out->tm_mday = date.day;
  out->tm_hour = date.hour;
  out->tm_min = date.minute;
  out->tm_sec = date.second;
  out->tm_isdst = 0;
  return out;
}
mbedtls_ms_time_t mbedtls_ms_time(void) {
  return (mbedtls_ms_time_t)(sceKernelGetProcessTimeWide() / 1000);
}
