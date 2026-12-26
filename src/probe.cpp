// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// libcpprobe.so — the cluster from a shell on hu-omap, as LD_PRELOAD of /bin/cat (the constructor does the work and exits; the host
// command never runs). A freestanding LD_PRELOAD like reboot.c (no crt for a standalone binary in this toolchain).
//
//   LD_PRELOAD=libcpprobe.so /bin/cat                 the installer's detection: prints one line
//       "kombi=1"           the KOMBI's route-guidance port answers (160.48.199.96:30502): G-series / J29, CarPlay directions go there
//       "kombi=0 <reason>"  no Ethernet KOMBI: the MOST HUDTerminal path (F-series)
//     only a TCP connect, closed at once: nothing is sent to the KOMBI.
//   CPM_CLEAR=<pid> [CPM_KOMBI_MARKER=<file>] LD_PRELOAD=libcpprobe.so /bin/cat
//       librghook's watcher (rg_watch_once, rghook.c), after the mm-ipod <pid> has ended. For each marker that still names that pid an
//       arrow it showed may still be up, and goes: the KOMBI's (RG_KOMBI_MARKER): the factory cancel (kombi.h Client::cancel); the
//       MOST HUDTerminal's (RG_MOST_MARKER, librghook-most / -both): the factory's end-of-route state (hud.h drawClear, through our own
//       MOST client). Then the marker goes. Logged to /var/iap/rghook.log. A newer session's marker is left alone.
//   CPM_SYNC=1 LD_PRELOAD=libcpprobe.so /bin/cat
//       1.5.3 (ghackt/Carplay-advanced-installer issue #45: "Note: sync is not installed; no explicit filesystem flush will be
//       requested", and the phone app reset the ECU right after the install): libc's sync(), as libcpreboot.so does before its
//       reboot, then "synced". The installer's flush on a unit without the sync command. Nothing else runs (no probe, no network).
//   NEXTHUD_RUN=1 LD_PRELOAD=libcpprobe.so /bin/cat
//       G30-3.9: NEXTHUD, our pictures in the G30 HUD through the picture-in-picture (src/nexthud.h); started by boot.sh at boot.
//   CPM_ICON=<path> LD_PRELOAD=libcpprobe.so /bin/cat
//       v1.7.6 (issue #22): writes the menu row's picture (CarPlayMenu_ALL_Images.zip, from src/menu_icon.png by build.sh) to <path>.
//       An update.sh of v1.7.5 and before copies only the files it knows, so the picture travels in this library and boot.sh puts it out.
//   CPM_KOMBI_ADDR=a.b.c.d:port   another KOMBI address (tests)
#ifdef KOMBI_HOST
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#else
extern "C" {
char *getenv(const char *);
int open(const char *, int, ...);
long read(int, void *, unsigned long);
long write(int, const void *, unsigned long);
int unlink(const char *);
void _exit(int);
int snprintf(char *, unsigned long, const char *, ...);
void sync(void);
}
#endif
#include "kombi.h"
#include "rgview.h"
#ifndef KOMBI_HOST
#include "hud.h"  // the MOST client and drawClear (head unit only: the Mac tests cover the KOMBI part)
#include "nexthud.h"  // G30-3.9: NEXTHUD_RUN=1, NEXTHUD's loop (pictures in the HUD through the G30 picture-in-picture)
#endif

// clang's EABI helpers for aligned block copies; QNX's libc.so.3 does not export them
extern "C" {
__attribute__((visibility("hidden"))) void __aeabi_memcpy8(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}
__attribute__((visibility("hidden"))) void __aeabi_memcpy4(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}
__attribute__((visibility("hidden"))) void __aeabi_memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}
__attribute__((visibility("hidden"))) void __aeabi_memclr8(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
__attribute__((visibility("hidden"))) void __aeabi_memclr4(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
__attribute__((visibility("hidden"))) void __aeabi_memclr(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
}

namespace {

void out(int fd, const char *s) {
  unsigned long n = 0;
  while (s[n])
    n++;
  write(fd, s, n);
}

void target(kombi::Client &c) {
  c.init();
  const char *a = getenv("CPM_KOMBI_ADDR");
  unsigned char ip[4];
  unsigned short port;
  if (a && kombi::parseAddr(a, ip, port))
    c.init(ip, port, 3000);
}

void logLine(const char *m) {
  int lf = open("/var/iap/rghook.log", 0x109 /* O_WRONLY | O_CREAT | O_APPEND */, 0644);
  if (lf < 0)
    return;
  out(lf, m);
  out(lf, "\n");
  close(lf);
}

// the marker exists and names pid (its first line)
bool names(const char *marker, const char *pid) {
  char b[16] = { 0 };
  int fd = open(marker, 0);
  if (fd < 0)
    return false;  // cleared by the session itself, or by the next one
  long n = read(fd, b, sizeof b - 1);
  close(fd);
  if (n <= 0)
    return false;
  for (int i = 0; b[i]; i++)
    if (b[i] == '\n')
      b[i] = 0;
  unsigned k = 0;
  while (pid[k] && b[k] == pid[k])
    k++;
  return !pid[k] && !b[k];
}

void clearKombi(const char *pid) {
  const char *marker = getenv("CPM_KOMBI_MARKER");
  if (!marker || !*marker)
    marker = RG_KOMBI_MARKER;
  if (!names(marker, pid))
    return;
  static kombi::Client c;
  static kombi::Graph g;
  target(c);
  g.init();
  bool ok = c.cancel(g);
  if (ok)
    unlink(marker);
  char m[160];
  snprintf(m, sizeof m, "kombi: mm-ipod %s ended with an arrow shown: %s", pid, ok ? "cleared" : "clear FAILED");
  logLine(m);
}

void clearMost(const char *pid) {
#ifndef KOMBI_HOST
  if (!names(RG_MOST_MARKER, pid))
    return;
  hud::g_log = logLine;
  hud::readCar();   // 1.5.3: the menu's car type first, so readInst makes the copies the sender made (MINI + HUD, 6WB + HUD)
  hud::readInst();  // the terminals and handles the sender drew with
  hud::readTx();    // and its transmission type (hud_tx, or the kept hud_tx_found; 1.5.2, issue #41)
  hud::loadKept();
  char m[160];
  bool ok = false;
  if (hud::dsiOpen()) {
    for (int i = 0; i < 80 && !(hud::g_registered && hud::g_host); i++)
      usleep(100000);  // 8 s for the client and the registry
    if (hud::g_registered && hud::g_host) {
      hud::drawClear();
      usleep(1000000);  // the cluster's answers
      ok = true;
      unlink(RG_MOST_MARKER);
    }
  }
  snprintf(m, sizeof m, "most: mm-ipod %s ended with an arrow shown: %s", pid, ok ? "cleared" : "clear FAILED (no MOST client)");
  logLine(m);
#else
  (void)pid;
#endif
}

#ifndef KOMBI_HOST
#include "../out/icon.inc"  // kIconZip, aligned (build.sh)
// CPM_ICON: the picture's file, whole or not at all; 0 = there
int putIcon(const char *to) {
  alignas(8) static char path[200];
  unsigned n = 0;
  while (to[n] && n + 1 < sizeof path)
    path[n] = to[n], n++;
  path[n] = 0;
  int fd = open(path, 1 | 0x100 | 0x200, 0644);  // QNX: O_WRONLY | O_CREAT | O_TRUNC
  if (fd < 0)
    return 1;
  long w = write(fd, kIconZip, sizeof kIconZip);
  close(fd);
  if (w == (long)sizeof kIconZip)
    return 0;
  unlink(path);
  return 1;
}
#endif

// v3.27: CPM_DF="path path ..": for each, the free and total space. QNX's struct statvfs64: two unsigned longs (f_bsize, f_frsize),
// then 64-bit f_blocks, f_bfree, f_bavail; statvfs (32-bit counts) as a fallback. The first 40 bytes go out raw too, in case the
// layout is another. The buffer 8-aligned (info15/16: SIGBUS on a misaligned buffer handed to the system).
alignas(8) unsigned char g_dfBuf[512];
void diskFree(const char *list) {
  typedef int (*StatFn)(const char *, void *);
  void *lc = dlopen(0, 2);  // the process and its libraries (QNX: libc.so.3 too)
  if (!lc)
    lc = dlopen("libc.so.3", 2);
  StatFn s64 = lc ? (StatFn)dlsym(lc, "statvfs64") : 0, s32 = lc ? (StatFn)dlsym(lc, "statvfs") : 0;
  alignas(8) char path[160], line[320];
  const char *p = list;
  while (*p) {
    while (*p == ' ')
      p++;
    unsigned n = 0;
    while (p[n] && p[n] != ' ' && n + 1 < sizeof path)
      path[n] = p[n], n++;
    path[n] = 0;
    p += n;
    while (*p && *p != ' ')
      p++;
    if (!n)
      continue;
    memset(g_dfBuf, 0, sizeof g_dfBuf);
    int r = -1;
    bool wide = false;
    if (s64)
      r = s64(path, g_dfBuf), wide = true;
    if (r != 0 && s32)
      memset(g_dfBuf, 0, sizeof g_dfBuf), r = s32(path, g_dfBuf), wide = false;
    if (r != 0) {
      snprintf(line, sizeof line, "%s: no statvfs (%d)\n", path, r);
      out(1, line);
      continue;
    }
    const unsigned long *ul = (const unsigned long *)g_dfBuf;
    unsigned long long fr = ul[1] ? ul[1] : ul[0], blocks, bfree, bavail;
    if (wide) {
      const unsigned long long *q = (const unsigned long long *)(g_dfBuf + 8);
      blocks = q[0], bfree = q[1], bavail = q[2];
    } else {
      const unsigned long *q = ul + 2;
      blocks = q[0], bfree = q[1], bavail = q[2];
    }
    snprintf(line, sizeof line, "%s: total %llu KB, free %llu KB, avail %llu KB (frsize %lu, %s) raw", path, blocks * fr >> 10,
             bfree * fr >> 10, bavail * fr >> 10, (unsigned long)fr, wide ? "statvfs64" : "statvfs");
    out(1, line);
    for (int i = 0; i < 40; i++) {
      snprintf(line, sizeof line, i % 4 ? "%02x" : " %02x", g_dfBuf[i]);
      out(1, line);
    }
    out(1, "\n");
  }
}

__attribute__((constructor)) void cpProbe() {
#ifndef KOMBI_HOST
  const char *nh = getenv("NEXTHUD_RUN");
  if (nh && nh[0] == '1' && !nh[1]) {  // G30-3.9: NEXTHUD's loop (src/nexthud.h), started by boot.sh; never returns but by _exit
    nexthud::run();
    _exit(0);
  }
#endif
  const char *sy = getenv("CPM_SYNC");
  if (sy && sy[0] == '1' && !sy[1]) {  // 1.5.3: the installer's flush (no sync command on hu-omap)
    sync();
    out(1, "synced\n");
    _exit(0);
  }
  const char *dfp = getenv("CPM_DF");
  if (dfp && *dfp) {  // v3.27: free space (the head unit has no df): statvfs64 / statvfs by dlsym (no new import), each path
    diskFree(dfp);
    _exit(0);
  }
#ifndef KOMBI_HOST
  const char *ic = getenv("CPM_ICON");
  if (ic && *ic)
    _exit(putIcon(ic));
#endif
  const char *pid = getenv("CPM_CLEAR");
  if (pid && *pid) {
    clearKombi(pid);
    clearMost(pid);
    _exit(0);
  }
  static kombi::Client c;
  target(c);
  out(1, c.probe(1500) ? "kombi=1\n" : "kombi=0 ");
  if (c.detail[0]) {
    out(1, c.detail);
    out(1, "\n");
  }
  _exit(0);
}

}  // namespace
