/* GPL-3.0-or-later. Uses Shell-owned SceNet; never initializes/terminates it.
 */
#include "tls_platform.h"
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/rng.h>
#include <psp2/net/net.h>
#include <stdint.h>
extern void *sce_paf_malloc(size_t);
extern void sce_paf_free(void *);
extern int64_t lp_mbed_time(int64_t *);
static int budget(LpVitaTlsContext *c, int maximum) {
  uint64_t now = sceKernelGetProcessTimeWide(), left;
  if (now >= c->deadline) {
    c->error = -1;
    return -1;
  }
  left = c->deadline - now;
  return left < (uint64_t)maximum ? (int)left : maximum;
}
static void *resolver_allocate(unsigned n, int id, const char *name,
                               void *ctx) {
  (void)id;
  (void)name;
  (void)ctx;
  return sce_paf_malloc(n);
}
static void resolver_free(void *p, int id, const char *name, void *ctx) {
  (void)id;
  (void)name;
  (void)ctx;
  sce_paf_free(p);
}
static int connect_socket(void *context, const char *host, unsigned port,
                          uintptr_t *out) {
  LpVitaTlsContext *c = context;
  SceNetSockaddrIn address;
  SceNetResolverParam resolver_ops = {resolver_allocate, resolver_free, NULL};
  SceNetEpollEvent event;
  int resolver = -1, fd = -1, poll = -1, nonblocking = 1, error = 0, result;
  unsigned error_size = sizeof(error);
  int timeout = 10000000;
  c->stage = 1;
  c->error = 0;
  if (budget(c, 10000000) <= 0)
    return -1;
  sceClibMemset(&address, 0, sizeof(address));
  address.sin_len = sizeof(address);
  address.sin_family = SCE_NET_AF_INET;
  address.sin_port = sceNetHtons((unsigned short)port);
  if (sceNetInetPton(SCE_NET_AF_INET, host, &address.sin_addr) != 1) {
    resolver = sceNetResolverCreate("LiveAreaPlus::DNS", &resolver_ops, 0);
    if (resolver < 0) {
      c->error = resolver;
      return -1;
    }
    result = sceNetResolverStartNtoa(resolver, host, &address.sin_addr, 2000000,
                                     1, 0);
    sceNetResolverDestroy(resolver);
    resolver = -1;
    if (result < 0) {
      c->error = result;
      return -1;
    }
  }
  c->stage = 2;
  if (budget(c, 10000000) <= 0)
    return -1;
  fd = sceNetSocket("LiveAreaPlus::TLS", SCE_NET_AF_INET, SCE_NET_SOCK_STREAM,
                    0);
  if (fd < 0) {
    c->error = fd;
    return -1;
  }
  result = sceNetSetsockopt(fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_NBIO,
                            &nonblocking, sizeof(nonblocking));
  if (result < 0)
    goto failed;
  result = sceNetConnect(fd, (SceNetSockaddr *)&address, sizeof(address));
  if (result < 0) {
    int *socket_error = sceNetErrnoLoc();
    if (!socket_error || (*socket_error != SCE_NET_EINPROGRESS &&
                          *socket_error != SCE_NET_EWOULDBLOCK))
      goto failed;
    poll = sceNetEpollCreate("LiveAreaPlus::Connect", 0);
    result = poll;
    if (poll < 0)
      goto failed;
    sceClibMemset(&event, 0, sizeof(event));
    event.events = SCE_NET_EPOLLOUT | SCE_NET_EPOLLERR | SCE_NET_EPOLLHUP;
    event.data.fd = fd;
    result = sceNetEpollControl(poll, SCE_NET_EPOLL_CTL_ADD, fd, &event);
    if (result < 0)
      goto failed;
    timeout = budget(c, timeout);
    if (timeout <= 0) {
      result = -1;
      goto failed;
    }
    result = sceNetEpollWait(poll, &event, 1, timeout);
    if (result <= 0 || (event.events & (SCE_NET_EPOLLERR | SCE_NET_EPOLLHUP))) {
      if (!result)
        result = -1;
      goto failed;
    }
    result = sceNetGetsockopt(fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_ERROR, &error,
                              &error_size);
    if (result < 0 || error_size != sizeof(error) || error) {
      if (error)
        result = -error;
      else if (result >= 0)
        result = -1;
      goto failed;
    }
    sceNetEpollDestroy(poll);
    poll = -1;
  }
  nonblocking = 0;
  result = sceNetSetsockopt(fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_NBIO,
                            &nonblocking, sizeof(nonblocking));
  if (result < 0)
    goto failed;
  result = sceNetSetsockopt(fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_RCVTIMEO,
                            &timeout, sizeof(timeout));
  if (result < 0)
    goto failed;
  result = sceNetSetsockopt(fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_SNDTIMEO,
                            &timeout, sizeof(timeout));
  if (result < 0)
    goto failed;
  c->stage = 3;
  *out = (uintptr_t)fd;
  return 0;
failed:
  c->error = result;
  if (poll >= 0)
    sceNetEpollDestroy(poll);
  sceNetSocketClose(fd);
  return -1;
}
static int receive(void *ctx, uintptr_t fd, void *out, size_t bytes) {
  LpVitaTlsContext *c = ctx;
  int timeout = budget(c, 10000000);
  if (timeout <= 0)
    return -1;
  int configured =
      sceNetSetsockopt((int)fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_RCVTIMEO,
                       &timeout, sizeof(timeout));
  if (configured < 0) {
    c->error = configured;
    return -1;
  }
  int r = sceNetRecv((int)fd, out, (unsigned)bytes, 0);
  if (r < 0)
    c->error = r;
  return r;
}
static int send(void *ctx, uintptr_t fd, const void *data, size_t bytes) {
  LpVitaTlsContext *c = ctx;
  int timeout = budget(c, 10000000);
  if (timeout <= 0)
    return -1;
  int configured =
      sceNetSetsockopt((int)fd, SCE_NET_SOL_SOCKET, SCE_NET_SO_SNDTIMEO,
                       &timeout, sizeof(timeout));
  if (configured < 0) {
    c->error = configured;
    return -1;
  }
  int r = sceNetSend((int)fd, data, (unsigned)bytes, 0);
  if (r < 0)
    c->error = r;
  return r;
}
static void close_socket(void *ctx, uintptr_t fd) {
  (void)ctx;
  sceNetSocketClose((int)fd);
}
static int entropy(void *ctx, unsigned char out[64]) {
  (void)ctx;
  return sceKernelGetRandomNumber(out, 64) < 0 ? -1 : 0;
}
static int utc(void *ctx, uint32_t *days, uint32_t *seconds) {
  int64_t now = lp_mbed_time(NULL);
  (void)ctx;
  if (now < 946684800 || now / 86400 > UINT32_MAX - 719528)
    return -1;
  *days = (uint32_t)(now / 86400) + 719528;
  *seconds = (uint32_t)(now % 86400);
  return 0;
}
static void *allocate(void *ctx, size_t n) {
  (void)ctx;
  return sce_paf_malloc(n);
}
static void release(void *ctx, void *p) {
  (void)ctx;
  sce_paf_free(p);
}
void lp_vita_tls_platform(LpVitaTlsContext *c, LpTlsPlatform *out) {
  LpTlsPlatform value = {c,    connect_socket, receive,
                         send, close_socket,   entropy,
                         utc,  allocate,       release};
  *out = value;
  c->stage = c->error = 0;
  /* One aggregate budget across redirects/handshake/header reads. */
  c->deadline = sceKernelGetProcessTimeWide() + UINT64_C(60000000);
}
