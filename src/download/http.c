#include "liveareaplus/http.h"
#include <string.h>
static int number(const char *s, size_t n, uint64_t *out) {
  uint64_t v = 0;
  size_t i;
  if (!n)
    return 0;
  for (i = 0; i < n; i++) {
    unsigned digit = (unsigned char)s[i] - '0';
    if (digit > 9 || v > (UINT64_MAX - digit) / 10)
      return 0;
    v = v * 10 + digit;
  }
  *out = v;
  return 1;
}
static int same(const char *a, const char *b) {
  while (*a && *b) {
    unsigned x = (unsigned char)*a++, y = (unsigned char)*b++;
    if (x >= 'A' && x <= 'Z')
      x += 32;
    if (y >= 'A' && y <= 'Z')
      y += 32;
    if (x != y)
      return 0;
  }
  return !*a && !*b;
}
LpResult lp_https_endpoint(const char *s, size_t n, LpHttpsEndpoint *out) {
  LpHttpsEndpoint next;
  size_t i, authority, hostend, target;
  unsigned label = 0;
  uint64_t port = 443;
  if (!s || !out || n < 9 || n >= LP_HTTP_URL_CAP || memcmp(s, "https://", 8) ||
      !lp_utf8_valid(s, n))
    return LP_INVALID;
  for (i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c <= 32 || c == 127 || c == '\\' || c == '#')
      return LP_INVALID;
  }
  for (authority = 8;
       authority < n && s[authority] != '/' && s[authority] != '?'; authority++)
    ;
  hostend = authority;
  for (i = 8; i < authority; i++)
    if (s[i] == ':') {
      hostend = i;
      if (!number(s + i + 1, authority - i - 1, &port) || !port || port > 65535)
        return LP_INVALID;
      break;
    }
  if (hostend == 8 || hostend - 8 >= sizeof(next.host))
    return LP_INVALID;
  for (i = 8; i < hostend; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c == '.') {
      if (!label || s[i - 1] == '-')
        return LP_INVALID;
      label = 0;
    } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
               (c >= '0' && c <= '9') || (c == '-' && label)) {
      if (++label > 63)
        return LP_INVALID;
    } else
      return LP_INVALID;
  }
  if (!label || s[hostend - 1] == '-')
    return LP_INVALID;
  memset(&next, 0, sizeof(next));
  memcpy(next.host, s + 8, hostend - 8);
  next.port = (unsigned)port;
  target = n - authority;
  if (!target) {
    strcpy(next.target, "/");
  } else if (s[authority] == '?') {
    if (target + 1 >= sizeof(next.target))
      return LP_LIMIT;
    next.target[0] = '/';
    memcpy(next.target + 1, s + authority, target);
  } else
    memcpy(next.target, s + authority, target);
  *out = next;
  return LP_OK;
}
LpResult lp_https_redirect(const char *base, const char *location, char *out,
                           size_t capacity) {
  LpHttpsEndpoint ep;
  char candidate[LP_HTTP_URL_CAP], next[LP_HTTP_URL_CAP];
  size_t base_n = 0, n = 0, origin = 8, prefix, i, path_end, used;
  int trailing = 0;
  if (!base || !location || !out)
    return LP_INVALID;
  while (base_n < LP_HTTP_URL_CAP && base[base_n])
    base_n++;
  while (n < LP_HTTP_URL_CAP && location[n])
    n++;
  if (!n || base_n >= LP_HTTP_URL_CAP || n >= LP_HTTP_URL_CAP ||
      lp_https_endpoint(base, base_n, &ep) != LP_OK)
    return LP_INVALID;
  while (origin < base_n && base[origin] != '/' && base[origin] != '?')
    origin++;
  if (n >= 8 && !memcmp(location, "https://", 8)) {
    memcpy(candidate, location, n + 1);
  } else if (n >= 2 && location[0] == '/' && location[1] == '/') {
    if (n + 6 >= sizeof(candidate))
      return LP_LIMIT;
    memcpy(candidate, "https:", 6);
    memcpy(candidate + 6, location, n + 1);
  } else {
    for (i = 0; i < n && location[i] != '/' && location[i] != '?'; i++)
      if (location[i] == ':')
        return LP_INVALID;
    prefix = origin;
    if (location[0] == '?') {
      while (prefix < base_n && base[prefix] != '?')
        prefix++;
    } else if (location[0] != '/') {
      size_t end = origin;
      while (end < base_n && base[end] != '?')
        end++;
      while (end > origin && base[end - 1] != '/')
        end--;
      prefix = end;
    }
    if (prefix + n + 2 >= sizeof(candidate))
      return LP_LIMIT;
    memcpy(candidate, base, prefix);
    if (prefix == origin && location[0] != '/')
      candidate[prefix++] = '/';
    memcpy(candidate + prefix, location, n + 1);
  }
  n = strlen(candidate);
  if (lp_https_endpoint(candidate, n, &ep) != LP_OK)
    return LP_INVALID;
  origin = 8;
  while (origin < n && candidate[origin] != '/' && candidate[origin] != '?')
    origin++;
  memcpy(next, candidate, origin);
  used = origin;
  next[used++] = '/';
  path_end = 0;
  while (ep.target[path_end] && ep.target[path_end] != '?')
    path_end++;
  i = 1;
  while (i < path_end) {
    size_t start = i, len;
    while (i < path_end && ep.target[i] != '/')
      i++;
    len = i - start;
    trailing = (i < path_end) || (len == 1 && ep.target[start] == '.') ||
               (len == 2 && !memcmp(ep.target + start, "..", 2));
    if (len == 2 && !memcmp(ep.target + start, "..", 2)) {
      if (used > origin + 1) {
        if (next[used - 1] == '/')
          used--;
        while (used > origin + 1 && next[used - 1] != '/')
          used--;
      }
    } else if (len && !(len == 1 && ep.target[start] == '.')) {
      if (used > origin + 1 && next[used - 1] != '/')
        next[used++] = '/';
      if (used + len >= sizeof(next))
        return LP_LIMIT;
      memcpy(next + used, ep.target + start, len);
      used += len;
    }
    if (i < path_end)
      i++;
  }
  if (trailing && next[used - 1] != '/')
    next[used++] = '/';
  n = strlen(ep.target + path_end);
  if (used + n >= sizeof(next))
    return LP_LIMIT;
  memcpy(next + used, ep.target + path_end, n + 1);
  used += n;
  if (used >= capacity)
    return LP_LIMIT;
  memcpy(out, next, used + 1);
  return LP_OK;
}
static int token(const char *s) {
  if (!*s)
    return 0;
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || strchr("!#$%&'*+-.^_`|~", c)))
      return 0;
  }
  return 1;
}
LpResult lp_http_headers(const char *s, size_t n, LpHttpHeaders *out) {
  char input[LP_HTTP_HEADERS_MAX + 1], *line, *end;
  LpHttpHeaders next;
  int transfer = 0, encoding = 0, location = 0, content_type = 0;
  if (!s || !out || n < 16 || n > LP_HTTP_HEADERS_MAX || memchr(s, 0, n) ||
      memcmp(s + n - 4, "\r\n\r\n", 4))
    return LP_INVALID;
  memcpy(input, s, n);
  input[n] = 0;
  if (memcmp(input, "HTTP/1.1 ", 9) && memcmp(input, "HTTP/1.0 ", 9))
    return LP_INVALID;
  if (input[9] < '1' || input[9] > '5' || input[10] < '0' || input[10] > '9' ||
      input[11] < '0' || input[11] > '9' || input[12] != ' ')
    return LP_INVALID;
  memset(&next, 0, sizeof(next));
  next.status = (unsigned)(input[9] - '0') * 100 +
                (unsigned)(input[10] - '0') * 10 + (unsigned)(input[11] - '0');
  end = strstr(input, "\r\n");
  if (!end)
    return LP_INVALID;
  for (line = input; line < end; line++)
    if ((unsigned char)*line < 32 || (unsigned char)*line == 127)
      return LP_INVALID;
  line = end + 2;
  while (line < input + n - 2) {
    char *key = line, *value, *tail;
    size_t i;
    end = strstr(line, "\r\n");
    if (!end || end == line)
      return LP_INVALID;
    *end = 0;
    value = strchr(key, ':');
    if (!value)
      return LP_INVALID;
    *value++ = 0;
    if (!token(key))
      return LP_INVALID;
    while (*value == ' ' || *value == '\t')
      value++;
    tail = value + strlen(value);
    while (tail > value && (tail[-1] == ' ' || tail[-1] == '\t'))
      *--tail = 0;
    for (i = 0; value[i]; i++) {
      unsigned char c = (unsigned char)value[i];
      if ((c < 32 && c != '\t') || c == 127)
        return LP_INVALID;
    }
    if (same(key, "Content-Length")) {
      if (next.has_length || !number(value, strlen(value), &next.length))
        return LP_INVALID;
      next.has_length = 1;
    } else if (same(key, "Transfer-Encoding")) {
      if (transfer++)
        return LP_INVALID;
      if (!same(value, "chunked"))
        return LP_UNSUPPORTED;
      next.chunked = 1;
    } else if (same(key, "Content-Encoding")) {
      if (encoding++)
        return LP_INVALID;
      if (!same(value, "identity"))
        return LP_UNSUPPORTED;
    } else if (same(key, "Content-Type")) {
      size_t z = strlen(value);
      if (content_type++ || z >= sizeof(next.content_type)) return LP_INVALID;
      memcpy(next.content_type, value, z + 1);
    } else if (same(key, "Location")) {
      size_t z = strlen(value);
      if (location++ || !z || z >= sizeof(next.location))
        return LP_INVALID;
      memcpy(next.location, value, z + 1);
    } else if (same(key, "Content-Range")) {
      char *dash, *slash;
      if (next.has_range || strncmp(value, "bytes ", 6))
        return LP_INVALID;
      value += 6;
      dash = strchr(value, '-');
      slash = strchr(value, '/');
      if (!dash || !slash || dash >= slash ||
          !number(value, (size_t)(dash - value), &next.range_start) ||
          !number(dash + 1, (size_t)(slash - dash - 1), &next.range_end) ||
          !number(slash + 1, strlen(slash + 1), &next.range_total) ||
          next.range_start > next.range_end ||
          next.range_end >= next.range_total)
        return LP_INVALID;
      next.has_range = 1;
    }
    line = end + 2;
  }
  if (line != input + n - 2 || (next.has_length && next.chunked))
    return LP_INVALID;
  if (next.has_range &&
      (next.status != 206 ||
       (next.has_length &&
        next.length != next.range_end - next.range_start + 1)))
    return LP_INVALID;
  *out = next;
  return LP_OK;
}
