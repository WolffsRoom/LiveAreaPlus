/* GPL-3.0-or-later. Shared layout for the Shell library and its callers. */
#ifndef LP_MBED_CONFIG_H
#define LP_MBED_CONFIG_H
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
/* Use TLS 1.2's classic crypto API, with per-connection DRBG state. No PSA
 * process-global random pool, disk key store or application CRT in SceShell. */
#undef MBEDTLS_SSL_PROTO_TLS1_3
#undef MBEDTLS_SSL_TLS1_3_COMPATIBILITY_MODE
#undef MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_ENABLED
#undef MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL_ENABLED
#undef MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_EPHEMERAL_ENABLED
#undef MBEDTLS_PSA_CRYPTO_C
#undef MBEDTLS_PSA_CRYPTO_STORAGE_C
#undef MBEDTLS_PSA_ITS_FILE_C
#undef MBEDTLS_PSA_KEY_STORE_DYNAMIC
#undef MBEDTLS_LMS_C
#undef MBEDTLS_FS_IO
#undef MBEDTLS_NET_C
#undef MBEDTLS_TIMING_C
#undef MBEDTLS_DEBUG_C
#undef MBEDTLS_SELF_TEST
#if defined(__vita__)
/* Shell's reserved ARM registers conflict with the generic bignum asm.
 * Use the library's portable implementation rather than changing its ABI. */
#undef MBEDTLS_HAVE_ASM
#endif
#undef MBEDTLS_ENTROPY_C
#define MBEDTLS_PLATFORM_NO_STD_FUNCTIONS
#define MBEDTLS_PLATFORM_MEMORY
#define MBEDTLS_PLATFORM_CALLOC_MACRO lp_mbed_calloc
#define MBEDTLS_PLATFORM_FREE_MACRO lp_mbed_free
#define MBEDTLS_PLATFORM_SNPRINTF_MACRO lp_mbed_snprintf
#define MBEDTLS_PLATFORM_VSNPRINTF_MACRO lp_mbed_vsnprintf
#define MBEDTLS_PLATFORM_TIME_TYPE_MACRO int64_t
#define MBEDTLS_PLATFORM_TIME_MACRO lp_mbed_time
#define MBEDTLS_PLATFORM_GMTIME_R_ALT
#define MBEDTLS_PLATFORM_MS_TIME_ALT
#ifdef __cplusplus
extern "C" {
#endif
void *lp_mbed_calloc(size_t, size_t);
void lp_mbed_free(void *);
int lp_mbed_snprintf(char *, size_t, const char *, ...);
int lp_mbed_vsnprintf(char *, size_t, const char *, va_list);
int64_t lp_mbed_time(int64_t *);
#ifdef __cplusplus
}
#endif
#endif
