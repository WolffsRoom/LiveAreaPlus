/* GPL-3.0-or-later. Verified TLS using a complete X509 server verifier. */
#include "liveareaplus/tls.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include <string.h>
extern const unsigned char lp_mbed_ca_bundle[];
extern const size_t lp_mbed_ca_bundle_size;
struct LpTlsStream {
  LpTlsPlatform platform;
  uintptr_t socket;
  int connected, verified, failed, error, seed_ready;
  unsigned char seed[64];
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config config;
  mbedtls_x509_crt roots;
  mbedtls_ctr_drbg_context random;
};
static int entropy(void *context, unsigned char *out, size_t n) {
  LpTlsStream *s = context;
  unsigned char seed[64];
  while (n) {
    size_t take = n < sizeof(seed) ? n : sizeof(seed);
    if (s->seed_ready) {
      memcpy(seed, s->seed, sizeof(seed));
      s->seed_ready = 0;
      mbedtls_platform_zeroize(s->seed, sizeof(s->seed));
    } else if (s->platform.entropy(s->platform.context, seed)) {
      mbedtls_platform_zeroize(seed, sizeof(seed));
      return -1;
    }
    memcpy(out, seed, take);
    out += take;
    n -= take;
    mbedtls_platform_zeroize(seed, sizeof(seed));
  }
  return 0;
}
static int receive(void *context, unsigned char *out, size_t n) {
  LpTlsStream *s = context;
  int r = s->platform.receive(s->platform.context, s->socket, out, n);
  if (r <= 0 || (size_t)r > n) {
    s->failed = 1;
    return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  }
  return r;
}
static int send(void *context, const unsigned char *data, size_t n) {
  LpTlsStream *s = context;
  int r = s->platform.send(s->platform.context, s->socket, data, n);
  if (r <= 0 || (size_t)r > n) {
    s->failed = 1;
    return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  }
  return r;
}
static int handshake(LpTlsStream *s) {
  if (s->verified)
    return 0;
  s->error = mbedtls_ssl_handshake(&s->ssl);
  if (s->error || mbedtls_ssl_get_verify_result(&s->ssl)) {
    s->failed = 1;
    return -1;
  }
  s->verified = 1;
  return 0;
}
LpResult lp_tls_open(const LpTlsPlatform *p, const char *url, size_t bytes,
                     LpTlsStream **out) {
  LpHttpsEndpoint ep;
  LpTlsStream *s;
  LpResult r;
  unsigned char seed[64];
  uint32_t days, seconds;
  if (!out)
    return LP_INVALID;
  *out = NULL;
  r = lp_https_endpoint(url, bytes, &ep);
  if (r != LP_OK)
    return r;
  if (!p || !p->connect || !p->receive || !p->send || !p->close ||
      !p->entropy || !p->utc || !p->allocate || !p->release)
    return LP_INVALID;
  if (p->entropy(p->context, seed)) {
    mbedtls_platform_zeroize(seed, sizeof(seed));
    return LP_IO;
  }
  if (p->utc(p->context, &days, &seconds) || days < 730485 ||
      seconds >= 86400) {
    mbedtls_platform_zeroize(seed, sizeof(seed));
    return LP_IO;
  }
  s = p->allocate(p->context, sizeof(*s));
  if (!s) {
    mbedtls_platform_zeroize(seed, sizeof(seed));
    return LP_IO;
  }
  memset(s, 0, sizeof(*s));
  s->platform = *p;
  s->seed_ready = 1;
  memcpy(s->seed, seed, sizeof(seed));
  mbedtls_platform_zeroize(seed, sizeof(seed));
  mbedtls_ssl_init(&s->ssl);
  mbedtls_ssl_config_init(&s->config);
  mbedtls_x509_crt_init(&s->roots);
  mbedtls_ctr_drbg_init(&s->random);
  s->error = mbedtls_ctr_drbg_seed(&s->random, entropy, s,
                                   (const unsigned char *)"LiveAreaPlus", 12);
  if (!s->error)
    s->error = mbedtls_x509_crt_parse(&s->roots, lp_mbed_ca_bundle,
                                      lp_mbed_ca_bundle_size);
  if (!s->error)
    s->error = mbedtls_ssl_config_defaults(&s->config, MBEDTLS_SSL_IS_CLIENT,
                                           MBEDTLS_SSL_TRANSPORT_STREAM,
                                           MBEDTLS_SSL_PRESET_DEFAULT);
  if (s->error) {
    lp_tls_close(s);
    return LP_IO;
  }
  mbedtls_ssl_conf_authmode(&s->config, MBEDTLS_SSL_VERIFY_REQUIRED);
  mbedtls_ssl_conf_ca_chain(&s->config, &s->roots, NULL);
  mbedtls_ssl_conf_rng(&s->config, mbedtls_ctr_drbg_random, &s->random);
  mbedtls_ssl_conf_min_tls_version(&s->config, MBEDTLS_SSL_VERSION_TLS1_2);
  mbedtls_ssl_conf_max_tls_version(&s->config, MBEDTLS_SSL_VERSION_TLS1_2);
  /* A new context per connection: no cross-host session resumption. X509's
   * serverAuth EKU, DNS/IP SAN, dates, chain and key usage are all enforced. */
  s->error = mbedtls_ssl_setup(&s->ssl, &s->config);
  if (!s->error)
    s->error = mbedtls_ssl_set_hostname(&s->ssl, ep.host);
  if (s->error) {
    lp_tls_close(s);
    return LP_IO;
  }
  if (p->connect(p->context, ep.host, ep.port, &s->socket)) {
    lp_tls_close(s);
    return LP_IO;
  }
  s->connected = 1;
  mbedtls_ssl_set_bio(&s->ssl, s, send, receive, NULL);
  *out = s;
  return LP_OK;
}
/* Authenticate the peer before constructing an authenticated HTTP request. */
LpResult lp_tls_handshake(LpTlsStream *s) {
  if (!s || !s->connected || s->failed) return LP_INVALID;
  return handshake(s) ? LP_IO : LP_OK;
}
LpResult lp_tls_write(LpTlsStream *s, const void *data, size_t n) {
  const unsigned char *p = data;
  if (!s || (!data && n) || !s->connected || s->failed ||
      n > LP_HTTP_HEADERS_MAX)
    return LP_INVALID;
  if (handshake(s))
    return LP_IO;
  while (n) {
    int r = mbedtls_ssl_write(&s->ssl, p, n);
    if (r <= 0) {
      s->error = r;
      s->failed = 1;
      return LP_IO;
    }
    p += r;
    n -= (size_t)r;
  }
  return LP_OK;
}
int lp_tls_read(LpTlsStream *s, void *data, size_t n) {
  int r;
  if (!s || !data || !n || n > 65536 || !s->connected || s->failed)
    return -1;
  if (handshake(s))
    return -1;
  r = mbedtls_ssl_read(&s->ssl, data, n);
  if (r == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
    return 0;
  if (r <= 0) {
    s->error = r;
    s->failed = 1;
    return -1;
  }
  return r;
}
int lp_tls_verified(const LpTlsStream *s) {
  return s && s->verified && !s->failed;
}
int lp_tls_error(const LpTlsStream *s) { return s ? s->error : -1; }
void lp_tls_close(LpTlsStream *s) {
  LpTlsPlatform p;
  if (!s)
    return;
  p = s->platform;
  if (s->connected)
    p.close(p.context, s->socket);
  mbedtls_ssl_free(&s->ssl);
  mbedtls_ssl_config_free(&s->config);
  mbedtls_x509_crt_free(&s->roots);
  mbedtls_ctr_drbg_free(&s->random);
  mbedtls_platform_zeroize(s, sizeof(*s));
  p.release(p.context, s);
}
