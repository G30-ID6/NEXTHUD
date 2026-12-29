// the head unit's libc for the simulator: a small file system in memory (the state file, the car file, the menu's switches), the
// clock from the page, the log to the page, snprintf; usleep returns to the page (Asyncify) so the loop runs at the car's pace
#include <stdarg.h>
typedef unsigned long size_t;
__attribute__((import_module("env"), import_name("sim_sleep"))) void sim_sleep(unsigned ms);
__attribute__((import_module("env"), import_name("sim_now"))) double sim_now(void);
__attribute__((import_module("env"), import_name("sim_wall"))) double sim_wall(void);  // the date and time (ms since 1970)
__attribute__((import_module("env"), import_name("sim_log"))) void sim_log(const char *s, int n);
__attribute__((import_module("env"), import_name("sim_exit"))) void sim_exit(int c);

void *memcpy(void *d, const void *s, size_t n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) {
  unsigned char *a = d; const unsigned char *b = s;
  if (a < b) while (n--) *a++ = *b++; else { a += n; b += n; while (n--) *--a = *--b; }
  return d;
}
void *memset(void *d, int c, size_t n) { unsigned char *a = d; while (n--) *a++ = (unsigned char)c; return d; }
int memcmp(const void *x, const void *y, size_t n) { const unsigned char *a = x, *b = y; for (; n; n--, a++, b++) if (*a != *b) return *a - *b; return 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
static int streq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }

// ---- memory
static unsigned char g_heap[4 << 20];
static size_t g_hp;
void *calloc(size_t n, size_t s) { size_t b = (n * s + 15) & ~(size_t)15; if (g_hp + b > sizeof g_heap) return 0; void *p = g_heap + g_hp; g_hp += b; memset(p, 0, b); return p; }
void *malloc(size_t n) { return calloc(1, n); }
void free(void *p) { (void)p; }

// ---- files
#define NF 96
#define FCAP 4096
struct F { char path[128]; int used, len; char data[FCAP]; };
static struct F g_f[NF];
struct D { int f, pos, open, wr, log; };
static struct D g_d[32];
static struct F *find(const char *p) { for (int i = 0; i < NF; i++) if (g_f[i].used && streq(g_f[i].path, p)) return &g_f[i]; return 0; }
static struct F *make(const char *p) {
  struct F *f = find(p);
  if (f) return f;
  for (int i = 0; i < NF; i++) if (!g_f[i].used) { f = &g_f[i]; f->used = 1; f->len = 0; size_t k = 0; for (; p[k] && k + 1 < sizeof f->path; k++) f->path[k] = p[k]; f->path[k] = 0; return f; }
  return 0;
}
static int islog(const char *p) { size_t n = strlen(p); return n > 4 && streq(p + n - 4, ".log"); }
// a large file (the map): given by the page, read only
static unsigned char g_big[8 << 20];
static int g_bigLen;
__attribute__((export_name("sim_big"))) unsigned char *sim_big(int len) { g_bigLen = len; return g_big; }
static int ismap(const char *p) { size_t n = strlen(p); return n > 11 && streq(p + n - 11, "nexthud.map"); }
int open(const char *p, int fl, ...) {
  int fd = -1;
  for (int i = 3; i < 32; i++) if (!g_d[i].open) { fd = i; break; }
  if (fd < 0) return -1;
  struct D *d = &g_d[fd];
  d->log = islog(p), d->wr = (fl & 3) != 0, d->pos = 0;
  if (d->log) { d->open = 1; d->f = -1; return fd; }
  if (ismap(p)) { if (!g_bigLen) return -1; d->open = 1; d->f = -2; return fd; }
  struct F *f = find(p);
  if (!f) { if (!(fl & 0x100)) return -1; f = make(p); if (!f) return -1; }
  if (fl & 0x200) f->len = 0;
  if (fl & 0x8) d->pos = f->len;
  d->f = (int)(f - g_f), d->open = 1;
  return fd;
}
long lseek(int fd, long o, int w) {
  if (fd < 3 || fd >= 32 || !g_d[fd].open) return -1;
  int len = g_d[fd].f == -2 ? g_bigLen : g_d[fd].f >= 0 ? g_f[g_d[fd].f].len : 0;
  return g_d[fd].pos = (int)(w == 2 ? len + o : w == 1 ? g_d[fd].pos + o : o);
}
long read(int fd, void *b, unsigned long n) {
  if (fd >= 3 && fd < 32 && g_d[fd].open && g_d[fd].f == -2) {
    long k = g_bigLen - g_d[fd].pos; if (k < 0) k = 0; if ((unsigned long)k > n) k = (long)n;
    memcpy(b, g_big + g_d[fd].pos, (size_t)k); g_d[fd].pos += (int)k; return k;
  }
  if (fd < 3 || fd >= 32 || !g_d[fd].open || g_d[fd].f < 0) return -1;
  struct F *f = &g_f[g_d[fd].f];
  long k = f->len - g_d[fd].pos; if (k < 0) k = 0; if ((unsigned long)k > n) k = (long)n;
  memcpy(b, f->data + g_d[fd].pos, (size_t)k); g_d[fd].pos += (int)k; return k;
}
long write(int fd, const void *b, unsigned long n) {
  if (fd < 3 || fd >= 32 || !g_d[fd].open) return -1;
  if (g_d[fd].log) { sim_log((const char *)b, (int)n); return (long)n; }
  struct F *f = &g_f[g_d[fd].f];
  unsigned long k = 0;
  for (; k < n && g_d[fd].pos < FCAP; k++) f->data[g_d[fd].pos++] = ((const char *)b)[k];
  if (g_d[fd].pos > f->len) f->len = g_d[fd].pos;
  return (long)k;
}
int close(int fd) { if (fd >= 3 && fd < 32) g_d[fd].open = 0; return 0; }
int unlink(const char *p) { struct F *f = find(p); if (!f) return -1; f->used = 0; return 0; }
int fcntl(int fd, int c, ...) { (void)fd; (void)c; return 0; }
void sync(void) {}
char *getenv(const char *n) { (void)n; return 0; }
int pthread_create(void *a, const void *b, void *(*c)(void *), void *d) { (void)a; (void)b; (void)c; (void)d; return -1; }
void _exit(int c) { sim_exit(c); for (;;) {} }
int usleep(unsigned us) { sim_sleep(us / 1000); return 0; }
struct Ts { long sec, nsec; };
int clock_gettime(int id, struct Ts *t) { double ms = id == 0 ? sim_wall() : sim_now(); long long m = (long long)ms; t->sec = (long)(m / 1000); t->nsec = (long)((m % 1000) * 1000000); return 0; }
void *dlopen(const char *n, int f) { (void)n; (void)f; return (void *)1; }
void *dlsym(void *h, const char *n) { (void)h; if (streq(n, "clock_gettime")) return (void *)clock_gettime; return 0; }

// ---- snprintf (d i u x X c s p, flags - 0 + space, width, .precision, l ll h)
static void put(char *o, size_t cap, size_t *k, char c) { if (*k + 1 < cap) o[*k] = c; (*k)++; }
int vsnprintf(char *o, size_t cap, const char *f, va_list ap) {
  size_t k = 0;
  for (; *f; f++) {
    if (*f != '%') { put(o, cap, &k, *f); continue; }
    f++;
    int left = 0, zero = 0, plus = 0, space = 0, w = 0, prec = -1, lng = 0;
    for (;; f++) { if (*f == '-') left = 1; else if (*f == '0') zero = 1; else if (*f == '+') plus = 1; else if (*f == ' ') space = 1; else break; }
    if (*f == '*') { w = va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') w = w * 10 + (*f++ - '0');
    if (*f == '.') { f++; prec = 0; if (*f == '*') { prec = va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') prec = prec * 10 + (*f++ - '0'); }
    while (*f == 'l' || *f == 'h' || *f == 'z') { if (*f == 'l') lng++; f++; }
    char buf[40]; const char *s = buf; int n = 0, neg = 0;
    switch (*f) {
    case 'd': case 'i': {
      long long v = lng >= 2 ? va_arg(ap, long long) : lng ? va_arg(ap, long) : va_arg(ap, int);
      unsigned long long u = v < 0 ? (neg = 1, -(unsigned long long)v) : (unsigned long long)v;
      do buf[n++] = (char)('0' + u % 10); while (u /= 10);
      goto num;
    }
    case 'u': case 'x': case 'X': case 'p': {
      unsigned long long u = *f == 'p' ? (unsigned long)va_arg(ap, void *) : lng >= 2 ? va_arg(ap, unsigned long long) : lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
      unsigned base = *f == 'u' ? 10 : 16; const char *dg = *f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
      do buf[n++] = dg[u % base]; while (u /= base);
    num:
      while (n < prec) buf[n++] = '0';
      int sign = neg || plus || space;
      int pad = w - n - sign;
      if (!left && !zero) while (pad-- > 0) put(o, cap, &k, ' ');
      if (neg) put(o, cap, &k, '-'); else if (plus) put(o, cap, &k, '+'); else if (space) put(o, cap, &k, ' ');
      if (!left && zero) while (pad-- > 0) put(o, cap, &k, '0');
      while (n) put(o, cap, &k, buf[--n]);
      if (left) while (pad-- > 0) put(o, cap, &k, ' ');
      continue;
    }
    case 'c': buf[0] = (char)va_arg(ap, int); n = 1; break;
    case 's': s = va_arg(ap, const char *); if (!s) s = "(null)"; while (s[n] && (prec < 0 || n < prec)) n++; break;
    case '%': buf[0] = '%'; n = 1; break;
    default: buf[0] = *f; n = 1; break;
    }
    int pad = w - n;
    if (!left) while (pad-- > 0) put(o, cap, &k, ' ');
    for (int i = 0; i < n; i++) put(o, cap, &k, s[i]);
    if (left) while (pad-- > 0) put(o, cap, &k, ' ');
  }
  if (cap) o[k < cap ? k : cap - 1] = 0;
  return (int)k;
}
int snprintf(char *o, size_t cap, const char *f, ...) { va_list ap; va_start(ap, f); int r = vsnprintf(o, cap, f, ap); va_end(ap); return r; }

// ---- the page's side
static char g_io[65536];
__attribute__((export_name("sim_io"))) char *sim_io(void) { return g_io; }
// set a file: path NUL data in g_io (len bytes of data)
__attribute__((export_name("sim_file_set"))) void sim_file_set(int plen, int dlen) {
  struct F *f = make(g_io);
  if (!f) return;
  if (dlen > FCAP) dlen = FCAP;
  memcpy(f->data, g_io + plen + 1, (size_t)dlen); f->len = dlen;
}
__attribute__((export_name("sim_file_del"))) void sim_file_del(void) { unlink(g_io); }
static unsigned char g_async[1 << 20];
__attribute__((export_name("sim_async"))) unsigned char *sim_async(void) {
  unsigned *h = (unsigned *)g_async; h[0] = (unsigned)(unsigned long)(g_async + 8); h[1] = (unsigned)(unsigned long)(g_async + sizeof g_async); return g_async;
}
