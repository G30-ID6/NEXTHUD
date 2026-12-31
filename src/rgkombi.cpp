// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// rgkombi.cpp — part of librghook-kombi.so (with rghook.c built with RGHOOK_KOMBI): CarPlay directions to an Ethernet KOMBI (G-series,
// J29), from mm-ipod. The installer installs this variant as librghook.so when its probe (libcpprobe.so) finds the KOMBI; MOST cars get
// the plain librghook.so, without any of this.
//
// The KOMBI's route-guidance service (SOME/IP 0xB006, kombi.h) is driven from here, not from the menu plugin, so it works with the
// installer's HUD-only mode (no menu plugin; the default on iDrive 6, which is what the KOMBI cars have) as well as with the full one.
//   * rghook.c calls rgk_kick() after every route-guidance message; the first starts the worker thread (mm-ipod's own threads never
//     wait on the network).
//   * every 500 ms: the state from rg_view_get(), while "CarPlay directions in HUD" is on (carplaymenu/hud_guidance), into
//     kombi::Output (route graph, in-place updates, distance, lanes, cancel).
//   * gaps in the guidance keep the arrow (1.3.1): iOS sends route state 0 between a reroute and the new route and for a moment during
//     a route (mib2q-carplay-rgi: "periodically during active navigation"); each one cleared the KOMBI and drew the whole graph again,
//     the arrow and lane row going off and on. Now the arrow stays up to kGapMs, as NBT-AAD's grace_s (car-proven, 8 s), before the
//     cancel; Arrived (2), "CarPlay directions in HUD" off and a new session still end it at once. A maneuver whose own data has not
//     arrived yet (0x5201 names it before its 0x5202) is waited for up to kUnknownMs instead of drawing a straight arrow for it
//     (1.6.3 waited 8 s while an arrow was shown; 1.6.4 is back to kUnknownMs: that arrow is the turn just made).
//   * the worker runs at priority 10 at most (it inherits the iAP2 reader thread's, and so did sloginfo): KOMBI frames are not urgent.
//   * mm-ipod lives for one CarPlay session (Connectivity starts it per session). A session that ends with an arrow shown would leave
//     it on the cluster, so while one is shown the file kMarker holds this process's pid, and a watcher (rg_watch_once in rghook.c,
//     outliving mm-ipod) waits for the pid to end and then runs libcpprobe.so with CPM_CLEAR=<pid>: the factory cancel, only if the
//     marker still names that pid (a new session's arrow is left alone). A new worker also clears a marker it finds before it draws.
//   * the BMW navigation wins: while it guides a route (seen in the system log, `sloginfo -w`, as NBT-AAD does) nothing is sent and
//     our state is forgotten without a cancel (the factory graph replaces ours); when its route ends, CarPlay's arrow comes back with a
//     whole graph. A CarPlay route started while a BMW route runs takes over (as NBT-AAD: the driver chose it).
// Test hooks (tests/test_rgkombi.py): RGHOOK_KOMBI=a.b.c.d:port, RGHOOK_CFG=<switch folder>, RGHOOK_MARKER=<file>, RGHOOK_NO_WATCH=1,
// RGHOOK_SLOG=<file> (read instead of sloginfo), RGHOOK_SLOG_SETTLE_MS.
// The menu plugin (hud.h) only draws on a MOST HUDTerminal, which a KOMBI car does not have: one sender.
#ifdef KOMBI_HOST
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#else
extern "C" {
char *getenv(const char *);
int getpid(void);
int snprintf(char *, unsigned long, const char *, ...);
int spawn(const char *, int, const int *, const void *, char *const *, char *const *);
int pipe(int *);
int open(const char *, int, ...);
int pthread_create(int *, const void *, void *(*)(void *), void *);
struct rgk_timespec {
  long sec, nsec;
};
int clock_gettime(int, struct rgk_timespec *);
}
#endif
#include "kombi.h"
#include "rgview.h"

#ifndef KOMBI_HOST
extern "C" {  // clang's EABI helpers for aligned block copies; QNX's libc.so.3 does not export them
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
#endif

namespace {

typedef unsigned u32;
typedef unsigned short u16;
typedef unsigned char u8;
const char *const kCfg = "/var/opt/hmi/data/rw/carplaymenu";
const char *const kMarker = RG_KOMBI_MARKER;

kombi::Output g_out;
volatile int g_started;
const u32 kGapMs = 8000;      // guidance gap kept on the KOMBI (NBT-AAD grace_s)
const u32 kUnknownMs = 3000;  // a current maneuver without its data waited for
// 1.6.4: 1.6.3's kUnknownHoldMs (8 s with an arrow shown) is gone. During the wait the KOMBI keeps the arrow and the lane row of
// the turn just made: 8 s of a left arrow and a left-turn lane row while CarPlay already says the right turn that follows
// (J29 / A90 Supra: "lane guidance shows a left turn when CarPlay navigation says make a right"). Back to kUnknownMs, as 1.6.2.

#ifdef KOMBI_HOST
u32 nowMs() {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (u32)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}
u32 daySec() {
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t);
  return (u32)(t.tv_sec % 86400);
}
#else
u32 nowMs() {
  rgk_timespec t;
  clock_gettime(2 /* CLOCK_MONOTONIC */, &t);
  return (u32)(t.sec * 1000 + t.nsec / 1000000);
}
u32 daySec() {
  rgk_timespec t;
  clock_gettime(0 /* CLOCK_REALTIME */, &t);
  return (u32)t.sec % 86400;
}
#endif
// 1.6.3: the KOMBI's lines carry the head unit's time of day (UTC), so that what the cluster and the HUD showed can be lined up
// with what was sent (the J29 / A90 Supra's speed limit sign: see Output::showManeuver)
void stampLog(const char *s) {
  char b[260];
  u32 d = daySec();
  snprintf(b, sizeof b, "%02u:%02u:%02u UTC %s", d / 3600, d / 60 % 60, d % 60, s);
  rg_log_line(b);
}

const char *env(const char *n) {
  const char *v = getenv(n);
  return v && *v ? v : 0;
}
bool exists(const char *path) {
  char b[4];
  return rg_file_read(path, b, sizeof b) >= 0;
}
void logLine(const char *fmt, const char *a = "", int n = 0) {
  char b[200];
  snprintf(b, sizeof b, fmt, a, n);
  stampLog(b);
}

// ---- the BMW navigation's routes, from the system log -------------------------------------------------------------------------
// NBT-AAD's FactoryRouteWatch (nav_core.cpp; NavNBTEvoController / MapViewer lines, car-seen on a J29 2026-10-31): "RouteGuidanceStarted"
// = a route is active; it ends with "disable route: routeId N" for the route shown since that start ("NaviRouteVisibleInMap
// sourceHandle = N"). A start is followed ~1 s later by a disable of the OLD preview route, so a bare disable does not end it. Lines in
// the first settle ms after the log opens are its backlog dump and are skipped.
const char *findStr(const char *s, const char *p) {
  for (; *s; s++) {
    u32 i = 0;
    while (p[i] && s[i] == p[i])
      i++;
    if (!p[i])
      return s;
  }
  return 0;
}
struct RouteWatch {
  bool active, haveFirst;
  u32 tFirst, settleMs;
  char route[24];
  void reset() {
    active = haveFirst = false;
    route[0] = 0;
  }
  void release() {
    active = false;
    route[0] = 0;
  }
  void line(const char *s, u32 now) {
    if (!haveFirst) {
      haveFirst = true;
      tFirst = now;
    }
    if (now - tFirst < settleMs)
      return;
    if (findStr(s, "RouteGuidanceStarted")) {
      active = true;
      route[0] = 0;
      return;
    }
    static const char kVis[] = "NaviRouteVisibleInMap sourceHandle = ", kDis[] = "disable route: routeId ";
    const char *p = findStr(s, kVis);
    if (p && active) {
      p += sizeof kVis - 1;
      u32 n = 0;
      while (p[n] >= '0' && p[n] <= '9' && n + 1 < sizeof route) {
        route[n] = p[n];
        n++;
      }
      if (n)
        route[n] = 0;
      return;
    }
    p = findStr(s, kDis);
    if (p && active && route[0]) {
      p += sizeof kDis - 1;
      u32 n = 0;
      while (route[n] && p[n] == route[n])
        n++;
      if (!route[n] && !(p[n] >= '0' && p[n] <= '9'))
        release();
    }
  }
};
// 1.6.5: the car's chassis, from Connectivity's carplay.ini, which it writes from the coding ("[General] Model=J29-NBTEvo-0319" on
// the Supra, "F20-NBTEvo-0716", "F56-NBTEvo-0716" in NBT-AAD's tests; RGHOOK_CARPLAY_INI for the tests). Empty: no file or no
// Model.
void carModel(char *out, u32 cap) {
  static const char *const kIni[] = { "/var/opt/conn/carplay/carplay.ini", "/fs/sda1/opt/conn/carplay/carplay.ini" };
  static char ini[4096];
  const char *t = env("RGHOOK_CARPLAY_INI");
  out[0] = 0;
  for (u32 i = 0; i < 2; i++) {
    int n = rg_file_read(t ? t : kIni[i], ini, sizeof ini);
    if (n > 0) {
      for (const char *q = ini; *q; q++) {
        if ((q == ini || q[-1] == '\n') && q[0] == 'M' && q[1] == 'o' && q[2] == 'd' && q[3] == 'e' && q[4] == 'l' && q[5] == '=') {
          u32 k = 0;
          for (q += 6; *q && *q != '\r' && *q != '\n' && k + 1 < cap; q++)
            out[k++] = *q;
          out[k] = 0;
          return;
        }
      }
    }
    if (t)
      return;
  }
}
// 1.6.5 (bugfinderx issue #10): kombi.h restoreMs, the maneuver sent again every 10 s after the car's speed camera warning. On by
// itself on a G30 only (carModel "G30-..."): not on the J29 / A90 Supra, whose report was flicker from redraws (1.6.3). The file
// kombi_alert_restore turns it on on any car (its number: the seconds, 3..60; else 10), kombi_no_alert_restore off on any.
void tlog(const char *s);
void alertRestore(const char *cfg) {
  char model[48], p[170], nb[16], line[200];
  carModel(model, sizeof model);
  bool g30 = model[0] == 'G' && model[1] == '3' && model[2] == '0' && (model[3] == '-' || !model[3]);
  snprintf(p, sizeof p, "%s/kombi_no_alert_restore", cfg);
  bool off = exists(p);
  snprintf(p, sizeof p, "%s/kombi_alert_restore", cfg);
  int n = rg_file_read(p, nb, sizeof nb);
  u32 secs = 0;
  for (int q = 0; q < n && q < 2 && nb[q] >= '0' && nb[q] <= '9'; q++)
    secs = secs * 10 + (u32)(nb[q] - '0');
  bool zero = n > 0 && nb[0] == '0';  // 1.6.5-lanes7: 0 = off (the menu's "Resend after a camera warning: Off")
  if (secs < 3 || secs > 60)
    secs = 10;
  bool on = !off && !zero && (n >= 0 || g30);
  kombi::restoreMs() = on ? secs * 1000 : 0;
  if (on)
    snprintf(line, sizeof line, "kombi: car %s: the maneuver sent again every %u s without a redraw, for the speed camera warning "
             "(%s)", model[0] ? model : "not known", secs, n >= 0 ? "kombi_alert_restore" : "a G30");
  else
    snprintf(line, sizeof line, "kombi: car %s: the maneuver not sent again (%s)", model[0] ? model : "not known",
             off ? "kombi_no_alert_restore" : zero ? "kombi_alert_restore 0" : "only on a G30, or with kombi_alert_restore");
  tlog(line);
}
// 1.6.5 (bugfinderx issue #10, G30): with the debug log, the system log's lines that name a camera or a danger zone go into
// rghook.log, at most kDiagMax a session and 10 a minute: the car's own speed camera warning may show there, which would let a
// later version send the maneuver again when it ends instead of every restoreMs (kombi.h). Read only, nothing acted on.
const u32 kDiagMax = 200;
void diagLine(const char *s, u32 now) {
  static u32 count, minute, inMinute;
  if (count >= kDiagMax || !rg_debug_log())
    return;
  // info7: also a safety / enforcement / speed-limit warning's words (issue: the HUD info's next page hides the camera warning;
  // a later version holds the page while it shows, once its line is known)
  static const char *const kWords[] = { "amera", "AMERA", "peedCam", "peedcam", "SPEEDCAM", "Blitz", "BLITZ", "Danger", "DANGER",
                                        "danger", "adar", "ADAR", "afety", "AFETY", "nforce", "NFORCE", "peedLimit", "SPEEDLIMIT",
                                        "SCW", "SLI", "Kamera" };
  bool hit = false;
  for (u32 i = 0; i < sizeof kWords / sizeof kWords[0] && !hit; i++)
    hit = findStr(s, kWords[i]) != 0;
  if (!hit)
    return;
  if (now - minute >= 60000) {
    minute = now;
    inMinute = 0;
  }
  if (inMinute >= 10)
    return;
  inMinute++;
  count++;
  char b[220];
  snprintf(b, sizeof b, "kombi: system log: %.190s", s);
  stampLog(b);
}
// `sloginfo -w` on a pipe (QNX spawn: its stdout = the pipe, non-blocking on our side), or RGHOOK_SLOG's file (tests). Ends with
// mm-ipod (the next write gets SIGPIPE). Restarted 10 s after it ended; no sloginfo: logged once, tried again every 60 s.
struct Slog {
  int fd;
  bool file, noted;
  u32 nextTry;
  u32 n;
  char buf[512];
  RouteWatch w;
  void init() {
    fd = -1;
    file = false;
    noted = false;
    nextTry = 0;
    n = 0;
    w.reset();
    const char *ms = env("RGHOOK_SLOG_SETTLE_MS");
    w.settleMs = 3000;
    if (ms) {
      u32 v = 0;
      while (*ms >= '0' && *ms <= '9')
        v = v * 10 + (u32)(*ms++ - '0');
      w.settleMs = v;
    }
  }
  void start(u32 now) {
    const char *f = env("RGHOOK_SLOG");
    if (f) {
      fd = open(f, 0);
      file = true;
      if (fd < 0)
        nextTry = now + 1000;
      return;
    }
#ifdef KOMBI_HOST
    if (!noted) {
      stampLog("kombi: no system log on this host: no BMW-route yield");
      noted = true;
    }
    nextTry = now + 60000;
#else
    int p[2];
    if (pipe(p) != 0) {
      nextTry = now + 60000;
      return;
    }
    fcntl(p[0], kombi::kFSetfl, fcntl(p[0], kombi::kFGetfl, 0) | kombi::kNonblock);
    alignas(8) int map[3] = { -1, p[1], -1 };  // the child's stdin and stderr closed, stdout the pipe (v1.8: 8-byte aligned too)
    // struct inheritance, all zero: defaults. FULL-slim2: 8-byte aligned (a G30's core, FULL-slim1: SIGBUS in libc's spawn() on the
    // worker thread, this buffer at an odd address; as u8[] it lay wherever the linker put it, 4-aligned by luck until info12)
    static unsigned long long inherit[64];
    alignas(8) static char a0[] = "sloginfo";  // v1.4: everything handed to spawn() 8-byte aligned
    alignas(8) static char a1[] = "-w";
    alignas(8) static char *const argv[] = { a0, a1, 0 };
    alignas(8) static char e0[] = "PATH=/bin:/usr/bin:/proc/boot";  // v1.9: the strings 8-byte aligned too
    alignas(8) static char *const envp[] = { e0, 0 };
    alignas(8) static const char kP0[] = "/usr/bin/sloginfo", kP1[] = "/bin/sloginfo", kP2[] = "/proc/boot/sloginfo";  // v1.8
    alignas(8) static const char *const kPaths[] = { kP0, kP1, kP2 };
    int pid = -1;
    for (u32 i = 0; i < 3 && pid == -1; i++)
      pid = spawn(kPaths[i], 3, map, inherit, argv, envp);
    close(p[1]);
    if (pid == -1) {
      close(p[0]);
      if (!noted) {
        stampLog("kombi: sloginfo not started: no BMW-route yield (do not start a BMW route while CarPlay guides)");
        noted = true;
      }
      nextTry = now + 60000;
      return;
    }
    fd = p[0];
    logLine("kombi: BMW-route watch: sloginfo -w (pid %s%d)", "", pid);
#endif
  }
  // reads what is there; false = nothing more for now
  void poll(u32 now) {
    if (fd < 0) {
      if ((int)(now - nextTry) >= 0)
        start(now);
      if (fd < 0)
        return;
    }
    for (int rounds = 0; rounds < 64; rounds++) {
      char t[256];
      long r = rg_fd_read(fd, t, sizeof t);
      if (r == 0 && !file) {  // sloginfo ended
        close(fd);
        fd = -1;
        nextTry = now + 10000;
        w.haveFirst = false;
        stampLog("kombi: sloginfo ended: the BMW-route watch restarts in 10 s");
        return;
      }
      if (r <= 0)
        return;  // nothing waiting (or the end of the test file)
      for (long i = 0; i < r; i++) {
        if (t[i] == '\n') {
          buf[n] = 0;
          w.line(buf, now);
          diagLine(buf, now);
          n = 0;
        } else if (n + 1 < sizeof buf)
          buf[n++] = t[i];
      }
    }
  }
};

// info13: the car's own warning, from the head unit's traffic to the KOMBI (kombi.h AlertState). The BMW navigation sends it on the
// guidance service as method 0x0D with a UTF-16 text ("80 km/h구간", "과속주의 "), and the same with an empty text when it goes (a G30
// drive's KOMBI record, info11). A tcpdump started by a ksh (as rghook.c's capture: it ends tcpdump when mm-ipod ends), read only and
// without promiscuous mode, prints the head unit's TCP segments with data to the KOMBI on a pipe (FULL-slim3: the capture's filter);
// here, on the worker's thread, each SOME/IP message in their first 300 bytes is looked at: a 0x0D, or the BMW navigation's own
// destination info without a route (method 0x09, info 0x11 with -1.0: seen often while driving, it shows the watch works). Nothing
// sent. A warning missed is still covered by kAlertFallbackMs. No tcpdump or the switch kombi_alert_watch_off: no watch,
// the resend every restoreMs() as before. RGHOOK_ALERT=<file> (tests): tcpdump -x lines read from the file.
// G30-3.9: NEXTHUD (src/nexthud.h, a process of its own started by boot.sh) draws its pictures from what this worker knows: the
// iPhone's guidance (rg_view), the song (rg_np_get), the car's warning (Alert below) and the BMW-route yield. It is written to
// /dev/shmem/nexthud.state ("key=value" lines, "end" last: a reader that finds no "end" read it half written and tries again) when it
// changes, at most every 500 ms, and once a second anyway (t= is this worker's nowMs, so a stale file shows). Only while the switch
// nexthud_off is absent (read every 2 s). Statics only: the worker's frame stays as it was (FULL-slim1).
alignas(8) const char kNhState[] = "/dev/shmem/nexthud.state";
alignas(8) const char kNhAlive[] = "/dev/shmem/nexthud.alive";
alignas(8) const char kNhRelease[] = "/dev/shmem/nexthud.release";  // v3.6: NEXTHUD gave the HUD away on purpose
alignas(8) char g_nhWarn[96];
// v1.5: how far the BMW navigation says its warning is (its own distance text, 0x0A info 0x1D000006 "500", unit byte 3 = m; it comes
// just before the warning's text and then every 50 m), and when it came; -1 none
alignas(8) int g_nhWarnD = -1;
alignas(8) u32 g_nhWarnDT = 0;
alignas(8) u32 g_nhGen;  // v1.0: how often the CarPlay arrows stepped aside for NEXTHUD (each time after drawing something of ours)
void nhWarnText(const char *t) {
  u32 i = 0;
  for (; t[i] && i + 1 < sizeof g_nhWarn; i++)
    g_nhWarn[i] = t[i] == '\n' ? ' ' : t[i];
  g_nhWarn[i] = 0;
}
// a field's text without line breaks (a street or a song never has one, but the file's lines must stay lines)
__attribute__((noinline)) void nhClean(char *s) {
  for (; *s; s++)
    if (*s == '\n' || *s == '\r')
      *s = ' ';
}
__attribute__((noinline)) bool nhOn(u32 now, const char *cfg) {
  alignas(8) static u32 tRead;
  alignas(8) static bool read, on;
  if (!read || now - tRead >= 2000) {
    alignas(8) static char p[170];
    snprintf(p, sizeof p, "%s/nexthud_off", cfg);
    bool o = !exists(p);
    if (read && o != on)
      stampLog(o ? "kombi: NEXTHUD on (menu)" : "kombi: NEXTHUD off (menu)");
    on = o;
    read = true;
    tRead = now;
  }
  return on;
}
__attribute__((noinline)) void nhWrite(u32 now, const char *cfg, bool got, bool have, const rg_view *v, bool bmw) {
  if (!nhOn(now, cfg))
    return;
  alignas(8) static char buf[1600], prev[1600], title[96], artist[96], road[128], ds[32], rs[32], ex[16];
  alignas(8) static u32 tLast;
  unsigned stat = 255;
  title[0] = artist[0] = 0;
  rg_np_get(title, sizeof title, artist, sizeof artist, &stat);
  nhClean(title);
  nhClean(artist);
  road[0] = ds[0] = rs[0] = ex[0] = 0;
  if (got) {
    memcpy(road, v->road, sizeof road);
    road[sizeof road - 1] = 0;
    memcpy(ds, v->dist_s, sizeof ds);
    ds[sizeof ds - 1] = 0;
    memcpy(rs, v->rem_s, sizeof rs);
    rs[sizeof rs - 1] = 0;
    memcpy(ex, v->exitno, sizeof ex);
    ex[sizeof ex - 1] = 0;
    nhClean(road);
    nhClean(ds);
    nhClean(rs);
    nhClean(ex);
  }
  int n = snprintf(buf, sizeof buf,
                   "bmw=%d\nhave=%d\nrs=%u\nknown=%u\ntype=%u\nangle=%d\nside=%u\ndist=%u\nunits=%u\ndist_s=%s\nroad=%s\nexit=%s\n"
                   "rem=%u\nrem_u=%u\nrem_s=%s\nnl=%u\n",
                   bmw ? 1 : 0, have ? 1 : 0, got ? v->rs : 0, got ? v->known : 0, got ? v->type : 0, got ? v->angle : 0,
                   got ? v->side : 0, got ? v->dist : 0, got ? v->units : 0, ds, road, ex, got ? v->rem : 0, got ? v->rem_units : 0,
                   rs, got ? (v->nl > 8 ? 8 : v->nl) : 0);
  for (u32 i = 0; got && i < v->nl && i < 8 && n > 0 && (u32)n + 64 < sizeof buf; i++) {
    const rg_lane &l = v->lanes[i];
    n += snprintf(buf + n, sizeof buf - (u32)n, "lane%u=%u %d %u %d %d %d %d\n", i, l.status, l.hl, l.na, l.ang[0], l.ang[1],
                  l.ang[2], l.ang[3]);
  }
  // v1.0: the car's speed from the GPS sentences to the iPhone (rghook.c nmea_scan); -1 = unknown or none for 3 s
  alignas(8) static u32 spSeq, spT;
  unsigned kmh10 = 0xffffffffu, sq = rg_speed_get(&kmh10);
  if (sq != spSeq) {
    spSeq = sq;
    spT = now;
  }
  int speed = kmh10 != 0xffffffffu && now - spT < 3000 ? (int)kmh10 : -1;
  const int gps = !sq || now - spT >= 3000 ? 0 : speed >= 0 ? 2 : 1;  // v1.8-test20: the sentences to the iPhone: none, without a fix, with one
  int lat = 0, lon = 0, crs = -1;
  if (speed >= 0) {
    rg_pos_get(&lat, &lon);  // v1.0: where the car is, for the place under the car (fresh as the speed)
    crs = rg_course_get();   // v2.1: its course, for the speed cameras ahead
  }
  alignas(8) static char who[64];
  rg_devname_get(who, sizeof who);  // v1.0: the iPhone's name, for the greeting
  if (n > 0 && (u32)n + 400 < sizeof buf)
    n += snprintf(buf + n, sizeof buf - (u32)n, "warn=%d\nwarn_s=%s\nsong=%s\nartist=%s\nplay=%u\ngen=%u\nspeed=%d\nlat=%d\nlon=%d\ncourse=%d\nwho=%s\n"
                  "warn_n=%u\nlane_live=%u\nlane_own=%u\nwarn_d=%d\nang_txt=%u\nlane_m=%u\nwarn_e=%u\ngps=%d\nwarn_f=%u\n",  // v3.5: the BMW navigation's rewrites under its warning; the lanes' kind
                  kombi::alert().on ? 1 : 0, kombi::alert().on ? g_nhWarn : "", title, artist, stat, g_nhGen, speed, lat, lon, crs, who,
                  kombi::alert().bmwDesc, got ? v->lanes_live : 0u, got ? v->lanes_own : 0u, kombi::alert().on ? g_nhWarnD : -1,
                  got ? v->angle_txt : 0u, got ? v->lanes_m : 0u, kombi::alert().ends, gps, kombi::alert().bmwWhole);  // warn_e: v1.7, how many warnings ended
  if (got && n > 0 && (u32)n + 120 < sizeof buf)  // v2.0.2-test49 (issue #40): the maneuver after this one
    n += snprintf(buf + n, sizeof buf - (u32)n, "nx_type=%d\nnx_angle=%d\nnx_side=%u\nnx_dist=%u\nleft_s=%u\n", v->next_known ? (int)v->next_type : -1,
                  v->next_known ? v->next_angle : 0, v->next_known ? v->next_side : 0u, v->next_known ? v->next_dist : 0u, (v->left_s + 5) / 10 * 10);
  if (n <= 0 || (u32)n + 24 >= sizeof buf)
    return;
  bool same = true;  // no memcmp: nothing new imported into mm-ipod
  for (u32 i = 0; i <= (u32)n && same; i++)
    same = buf[i] == prev[i];
  if (same && now - tLast < 1000)
    return;
  // v3.43 (the driver: "the lanes sooner"; the car's warning reclaimed sooner): a change of the lanes or of the BMW navigation's
  // rewrites goes at once; other changes at most every 500 ms (the change goes at the next tick)
  alignas(8) static u32 lastUrgent;
  u32 urgent = (kombi::alert().bmwDesc + kombi::alert().ends * 7919u) * 2654435761u;
  if (got)
    for (u32 i = 0; i < v->nl && i < 8; i++)
      urgent = (urgent ^ (v->lanes[i].status * 31u + (u32)v->lanes[i].hl)) * 16777619u;
  urgent ^= got ? v->nl * 7u + v->lanes_live : 0u;
  if (got)  // v1.5.2: another maneuver at once too (it waited up to 0.5 s)
    urgent = (urgent ^ (v->index * 131u + v->type * 7u + v->known)) * 16777619u;
  bool urgentNow = urgent != lastUrgent;
  lastUrgent = urgent;
  if (!same && tLast && now - tLast < 500 && !urgentNow)
    return;
  memcpy(prev, buf, (u32)n + 1);
  alignas(8) static char out[1640];
  snprintf(out, sizeof out, "t=%u\n%send\n", now, buf);
  rg_file_write(kNhState, out);
  tLast = now;
}
// NEXTHUD shows its picture: it writes its own nowMs (the same monotonic clock) to kNhAlive about every second while its session
// is up, and from just before it opens it. Fresh within 10 s (v1.0; 3 s until G30-3.10) = CarPlay arrows step aside, as for a BMW route (no cancel: NEXTHUD's
// own route start replaces ours, and its cancel clears it when it ends); stale = back, the whole graph again at the next tick.
// v1.1 (the first drive of v1.0: the CarPlay arrows and their street names flashed in now and then, and NEXTHUD's route start
// again after each = the blink): a read that finds the file empty (NEXTHUD writes it 4 times a second) or a time just after
// ours (NEXTHUD wrote between our clock and our read: now - t went round to 4 billion) read as "stopped". Now the last good time
// counts, and a time ahead of ours is fresh.
// v1.9: the USB log's keeper. boot.sh starts the logger at boot only; the head unit wakes from standby without a boot, and the
// logger can be gone (2026-12-17: a morning drive with nothing written). The logger writes a beat (its token and a count) at every
// look, at most a minute apart; unchanged for 5 minutes (or none at all), "ksh boot.sh usblog" is started from here, at most once in
// 10 minutes (the newest logger's token wins: an old one still there ends at its next look). Read only on the car's side; the
// spawn as the warning watch's: everything handed to it 8-byte aligned (info15 / 16: the inheritance struct at an odd address)
__attribute__((noinline)) void usbLogKeep(u32 now) {
  alignas(8) static char b[48], seen[48];
  alignas(8) static u32 tSeen, tTry;
  alignas(8) static bool init;
  int n = rg_file_read("/dev/shmem/carplaymenu-usblog.beat", b, sizeof b);
  if (n < 0)
    b[0] = 0;
  bool same = true;
  for (u32 i = 0; i < sizeof b && (b[i] || seen[i]); i++)
    if (b[i] != seen[i]) {
      same = false;
      break;
    }
  if (!init || !same) {
    init = true;
    tSeen = now;
    for (u32 i = 0; i < sizeof b; i++)
      seen[i] = b[i];
    return;
  }
  if (now - tSeen < 90000 || (tTry && now - tTry < 180000))  // v2.3: 90 s (the logger beats at least every 60 s), at most once in 3 minutes (v1.9: 5, 10)
    return;
  tTry = now;
  tSeen = now;
#ifdef KOMBI_HOST
  stampLog("kombi: USB log keeper: no beat for 5 min (host: not started)");
#else
  alignas(8) static int map[3] = { -1, -1, -1 };  // the child's stdin, stdout and stderr closed
  static unsigned long long inherit[64];          // all zero: defaults; 8-byte aligned (spawn() reads it as a struct)
  alignas(8) static char a0[] = "ksh";
  alignas(8) static char a1[] = "-c";
  alignas(8) static char a2[] = "B=/var/opt/hmi/data/rw/Plugins/CarPlayMenu/boot.sh; [ -f $B ] || B=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu/boot.sh; "
                                "[ -f $B ] && exec /bin/ksh $B usblog";
  alignas(8) static char *argv[] = { a0, a1, a2, 0 };
  alignas(8) static char e0[] = "PATH=/bin:/usr/bin:/sbin:/usr/sbin:/proc/boot";
  alignas(8) static char *const envp[] = { e0, 0 };
  alignas(8) static const char kKsh[] = "/bin/ksh";
  int pid = spawn(kKsh, 3, map, inherit, argv, envp);
  stampLog(pid == -1 ? "kombi: USB log keeper: no beat for 90 s, the logger could not be started"
                     : "kombi: USB log keeper: no beat for 90 s (a wake from standby?): the logger and the update helper started again (boot.sh usblog)");
#endif
}

// v3.1: the update helper again at once when the menu's request waits: after a wake from standby (no boot) the helper loop is gone,
// and "Install from USB" did nothing until the USB logger's beat (a stick put in again) or usbLogKeep's 90 s started it. A live
// helper takes the request within 2 s; one still there after 4 s means none runs: "boot.sh helper" starts it (it keeps the
// request, which it then does). At most once in 20 s. Looked at once a second.
__attribute__((noinline)) void updateKick(u32 now) {
  alignas(8) static u32 tLook, tSeen, tKick;
  alignas(8) static char b[16];
  if (tLook && now - tLook < 1000)
    return;
  tLook = now ? now : 1;
  if (rg_file_read("/dev/shmem/carplaymenu-update.req", b, sizeof b) < 0) {
    tSeen = 0;
    return;
  }
  if (!tSeen) {
    tSeen = now ? now : 1;
    return;
  }
  if (now - tSeen < 4000 || (tKick && now - tKick < 20000))
    return;
  tKick = now ? now : 1;
#ifdef KOMBI_HOST
  stampLog("kombi: update request waits: the update helper would be started (host: not started)");
#else
  alignas(8) static int map[3] = { -1, -1, -1 };
  alignas(8) static unsigned long long inherit[64];  // all zero: defaults; 8-byte aligned (spawn() reads it as a struct)
  alignas(8) static char a0[] = "ksh";
  alignas(8) static char a1[] = "-c";
  alignas(8) static char a2[] = "B=/var/opt/hmi/data/rw/Plugins/CarPlayMenu/boot.sh; [ -f $B ] || B=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu/boot.sh; "
                                "[ -f $B ] && exec /bin/ksh $B helper";
  alignas(8) static char *argv[] = { a0, a1, a2, 0 };
  alignas(8) static char e0[] = "PATH=/bin:/usr/bin:/sbin:/usr/sbin:/proc/boot";
  alignas(8) static char *const envp[] = { e0, 0 };
  alignas(8) static const char kKsh[] = "/bin/ksh";
  int pid = spawn(kKsh, 3, map, inherit, argv, envp);
  stampLog(pid == -1 ? "kombi: update request waits: the update helper could not be started"
                     : "kombi: update request waited 4 s (no helper, a wake from standby?): the update helper started (boot.sh helper)");
#endif
}

__attribute__((noinline)) bool nhAlive(u32 now) {
  alignas(8) static char b[24];
  alignas(8) static u32 lastT;
  int n = rg_file_read(kNhAlive, b, sizeof b);
  u32 t = 0;
  for (int i = 0; i < n && b[i] >= '0' && b[i] <= '9'; i++)
    t = t * 10 + (u32)(b[i] - '0');
  if (n > 0 && t)
    lastT = t;
  // v3.2: NEXTHUD closed: the arrows at once, not 10 s later (기존 경로 안내 at a route's start). v3.6: only when NEXTHUD marked it
  // as given away on purpose (kNhRelease); a refused open at the start (every boot) keeps the 10 s as before v3.2
  alignas(8) static char rb[8];
  if (n < 0 && rg_file_read(kNhRelease, rb, sizeof rb) >= 0)
    lastT = 0;
  return lastT && (int)(now - lastT) < 10000;  // v1.0: 10 s (3 s was shorter than NEXTHUD's waits on the cluster)
}

struct Alert {
  int fd;
  bool file, noted, seenAny;
  u32 nextTry, tLast, tStart, natives;
  u32 ln, pn, need;
  char line[256];
  u8 pkt[300];
  void init() {
    fd = -1;
    file = noted = seenAny = false;
    nextTry = tLast = tStart = natives = 0;
    ln = pn = need = 0;
    kombi::alert().live = kombi::alert().on = false;
    kombi::alert().ends = 0;
  }
  __attribute__((noinline)) void start(u32 now, const char *cfg) {
    alignas(8) static char p[170];
    // FULL-slim1: on again (info16 had it off: mm-ipod stopped with it off as well, at the worker's first spawn; the worker's
    // stack is now below info12's, see worker()); the switch file kombi_alert_watch_off turns it off
    snprintf(p, sizeof p, "%s/kombi_alert_watch_off", cfg);
    const char *f = env("RGHOOK_ALERT");
    if (exists(p)) {
      if (!noted)
        stampLog("kombi: car warning watch off (kombi_alert_watch_off): the resend every few seconds as before");
      noted = true;
      nextTry = now + 600000;
      return;
    }
    if (f) {
      fd = open(f, 0);
      file = true;
      nextTry = now + 600000;
      return;
    }
#ifdef KOMBI_HOST
    nextTry = now + 600000;
#else
    int pp[2];
    if (pipe(pp) != 0) {
      nextTry = now + 60000;
      return;
    }
    fcntl(pp[0], kombi::kFSetfl, fcntl(pp[0], kombi::kFGetfl, 0) | kombi::kNonblock);
    alignas(8) int map[3] = { -1, pp[1], -1 };  // v1.8: 8-byte aligned
    static unsigned long long inherit[64];  // FULL-slim2: 8-byte aligned, as Slog's (spawn() reads it as a struct)
    alignas(8) static char sc[900];
    // the TCP payload starts at (tcp[12] >> 4) * 4: the SOME/IP method at +2, the info id at +33 (0x11) and the first byte of its
    // distance (a double) at +38 (0xbf: -1.0, no route)
    // FULL-slim3 (a G30's HU log with FULL-slim2): the watch's tcpdump ended within 3 s each time, so nothing was ever seen and
    // the resend stayed every few seconds. Its filter now is the capture's own (rghook.c rg_capture_once, which runs the whole
    // drive in that car): no variable offsets, which this head unit's old libpcap may refuse; the SOME/IP method and info are
    // picked here (packet()), every message of a segment within 300 bytes. Its stdin /dev/null as the capture's, and tcpdump's
    // own errors in /dev/shmem/kombi_alert.err (into rghook.log when it ends).
    snprintf(sc, sizeof sc,
             // v1.3 -> v1.4: each line with its mm-ipod (v1.2's file: an older session's watch, ending as its mm-ipod went, wrote
             // "ended at once" into the new session's file), appended, not started over
             "E=/dev/shmem/kombi_alert.err; M=%d; T=; for d in /usr/sbin /usr/bin /bin /sbin; do [ -x $d/tcpdump ] && T=$d/tcpdump; done; "
             "if [ -z \"$T\" ]; then echo $M no tcpdump >> $E; exit 0; fi; echo $M started $(date -u) >> $E; "
             "$T -p -n -l -x -s 300 -i vlan73 'dst host 160.48.199.96 and tcp[13] & 8 != 0' < /dev/null 2>> $E & P=$!; "
             "sleep 3; if kill -0 $P 2>/dev/null; then echo $M tcpdump running >> $E; else echo $M tcpdump ended at once >> $E; fi; "
             "while kill -0 $M 2>/dev/null && kill -0 $P 2>/dev/null; do sleep 3; done; kill $P 2>/dev/null; echo $M ended $(date -u) >> $E",
             (int)getpid());
    alignas(8) static char a0[] = "ksh";  // v1.4: everything handed to spawn() 8-byte aligned
    alignas(8) static char a1[] = "-c";
    alignas(8) static char *argv[] = { a0, a1, sc, 0 };
    alignas(8) static char e0[] = "PATH=/bin:/usr/bin:/sbin:/usr/sbin:/proc/boot";  // v1.9: the strings 8-byte aligned too
    alignas(8) static char *const envp[] = { e0, 0 };
    alignas(8) static const char kKsh[] = "/bin/ksh";  // v1.8
    int pid = spawn(kKsh, 3, map, inherit, argv, envp);
    close(pp[1]);
    if (pid == -1) {
      close(pp[0]);
      if (!noted)
        stampLog("kombi: car warning watch not started: the resend every few seconds as before");
      noted = true;
      nextTry = now + 60000;
      return;
    }
    fd = pp[0];
    tStart = now;
    logLine("kombi: car warning watch: tcpdump, read only (pid %s%d)", "", pid);
#endif
  }
  static u32 be(const u8 *p, u32 n) {
    u32 v = 0;
    for (u32 i = 0; i < n; i++)
      v = v << 8 | p[i];
    return v;
  }
  // the text of a 0x0D body (a UTF-16 string after its 4-byte length, from its byte-order mark), as UTF-8 into o; its characters
  // (without the terminator and spaces at its ends); -1 = no text in it
  static int text(const u8 *b, u32 n, char *o, u32 cap) {
    for (u32 i = 4; i + 1 < n; i++) {
      if (b[i] != 0xfe || b[i + 1] != 0xff)
        continue;
      u32 len = be(b + i - 4, 4);
      if (len < 2 || len > 512)
        continue;
      u32 end = i + len < n ? i + len : n, k = 0;
      int chars = 0;
      for (u32 j = i + 2; j + 1 < end; j += 2) {
        u32 c = (u32)b[j] << 8 | b[j + 1];
        if (!c)
          break;
        if (c != ' ')
          chars++;
        if (c < 0x80 && k + 1 < cap)
          o[k++] = (char)c;
        else if (c < 0x800 && k + 2 < cap) {
          o[k++] = (char)(0xc0 | c >> 6);
          o[k++] = (char)(0x80 | (c & 0x3f));
        } else if (c >= 0x800 && k + 3 < cap) {
          o[k++] = (char)(0xe0 | c >> 12);
          o[k++] = (char)(0x80 | (c >> 6 & 0x3f));
          o[k++] = (char)(0x80 | (c & 0x3f));
        }
      }
      o[k] = 0;
      return chars;
    }
    return -1;
  }
  void seen(u32 now) {
    if (!seenAny) {
      seenAny = true;
      stampLog("kombi: car warning watch works: the maneuver goes again when the car's warning has ended");
    }
    kombi::alert().live = true;
    tLast = now;
  }
  // v1.5: digits, a 0, the unit byte 3 (m) after the BOM; anything else (km, a section's average speed) is no distance
  __attribute__((noinline)) static int warnDist(const u8 *b, u32 n)  /* -2: no figure in it */ {
    for (u32 i = 16; i + 5 < n; i++) {
      if (b[i] != 0xfe || b[i + 1] != 0xff)
        continue;
      int v = 0;
      u32 k = i + 2, digits = 0;
      for (; k + 2 < n && !b[k] && b[k + 1] >= '0' && b[k + 1] <= '9' && digits < 5; k += 2, digits++)
        v = v * 10 + (b[k + 1] - '0');
      bool ok = digits && k + 2 < n && !b[k] && !b[k + 1] && b[k + 2] == 3 && v >= 10 && v <= 3000;
      return ok ? v : -1;
    }
    return -2;
  }
  // v1.7.8 (issue #28; the KOMBI records of 2026-12-26 .. 28): the BMW navigation gives each warning after its start the next models:
  // text 0x25000001 with distance 0x1d000006, then 0x25000002 with 0x1d000007 .. (always 5 more). Only ..06 was read: no distance from
  // the second warning on. Now every one is kept (the distance comes just before its text) and the one of the warning shown is told
  __attribute__((noinline)) static void warnDistAny(const u8 *b, u32 n, u32 now) {
    alignas(8) static u32 id[8], at[8];
    alignas(8) static int v[8];
    const u32 no = b ? be(b + 4, 4) & 0xffffff : (kombi::alert().warnId & 0xffffff) + 5, k = no & 7;
    if (b) {
      const int d = warnDist(b, n);  // (g_nhWarnD is read by another thread: only the finished value goes into it)
      if (d == -2)
        return;
      id[k] = no, at[k] = now, v[k] = d;
      if (kombi::alert().on && (kombi::alert().warnId & 0xffffff) + 5 == no)
        g_nhWarnD = d, g_nhWarnDT = now;
    } else if (id[k] == no && now - at[k] <= 3000)
      g_nhWarnD = v[k], g_nhWarnDT = at[k];
    else
      g_nhWarnD = -1;
  }
  __attribute__((noinline)) void packet(u32 now) {
    const u8 *b = pkt;
    u32 n = pn;
    if (n < 20 || (b[0] >> 4) != 4 || b[9] != 6)
      return;
    u32 ih = (b[0] & 15) * 4;
    if (ih + 20 > n)
      return;
    u32 th = (u32)(b[ih + 12] >> 4) * 4, at = ih + th;
    while (at + 16 <= n) {
      const u8 *m = b + at;
      u32 sid = be(m, 2), mid = be(m + 2, 2), len = be(m + 4, 4), mt = m[14];
      if (len < 8 || len > 100000)  // v1.7.8: no message: never past the packet
        break;
      u32 bn = len - 8 < n - at - 16 ? len - 8 : n - at - 16;
      // v3.5 (the KOMBI record of 2026-12-17 16:46: the BMW navigation wrote maneuver 0's description again every 3 s while its
      // warning showed, over NEXTHUD's picture): counted, so NEXTHUD puts its picture back after each (nexthud.state warn_n)
      if (sid == 0xb006 && mt == 0 && mid == 0x0a && be(m + 8, 2) == 0x0001 && kombi::alert().on)
        kombi::alert().bmwDesc++;
      if (sid == 0xb006 && mt == 0 && mid == 0x0a && be(m + 8, 2) == 0x0001 && kombi::alert().on && bn > 8 && m[16 + 4] == 0x0f)
        kombi::alert().bmwWhole++;  // v2.0.2 (issue #37): maneuver 0 itself anew: our picture's place in it gone
      if (sid == 0xb006 && mt == 0 && mid == 0x0a && be(m + 8, 2) == 0x0001 && bn > 28 && m[16 + 4] == 0x1d)
        warnDistAny(m + 16, bn, now);
      if (sid == 0xb006 && mt == 0 && mid == 0x0d) {
        alignas(8) static char t[96];
        int c = text(m + 16, bn, t, sizeof t);
        if (c >= 0) {
          seen(now);
          kombi::AlertState &a = kombi::alert();
          alignas(8) static char lb[160];
          if (c > 0) {
            const u32 idWas = a.warnId;
            if (bn >= 8 && m[16 + 4] == 0x25)
              a.warnId = be(m + 16 + 4, 4);  // G30-3.6: the warning model named (kombi.h warnLanes)
            nhWarnText(t);  // G30-3.9: NEXTHUD's state file
            if (!a.on || a.warnId != idWas)
              warnDistAny(0, 0, now);  // v1.7.8: its own distance, never an earlier warning's
            if (!a.on)
              snprintf(lb, sizeof lb, "kombi: car warning on: \"%.100s\"", t);
            else
              snprintf(lb, sizeof lb, "kombi: car warning now: \"%.100s\"", t);
            a.on = true;
            stampLog(lb);
          } else if (a.on) {
            a.on = false;
            g_nhWarnD = -1;
            a.endAt = now;
            a.ends++;
            stampLog("kombi: car warning ended");
          }
        }
      } else if (sid == 0xb006 && mt == 0 && mid == 0x09 && bn > 22 && m[16 + 17] == 0x11 && m[16 + 22] == 0xbf) {
        seen(now);
        natives++;
      } else if (sid == 0xb006 && mt == 0 && mid == 0x0a && kombi::alert().on && kombi::alertYield()) {
        // G30-2.6 (a G30's section speed check: the average speed and the distance left, "90km/h" / "200 m"): the BMW navigation's
        // own distance (0x0A) while its warning shows counts as news of it, so a warning whose distance still counts down is never
        // taken as ended; nothing of ours goes then (alertYield), so a 0x0A then is the BMW navigation's
        seen(now);
      }
      at += 8 + len;
    }
  }
  // one line of tcpdump -x: a packet's header line starts a packet, its hex lines ("\t0x0010:  4500 0038 ...") fill it
  __attribute__((noinline)) void lineIn(u32 now) {
    line[ln] = 0;
    const char *q = line;
    while (*q == ' ' || *q == '\t')
      q++;
    if (q == line) {  // a header line: the packet before it is complete (shorter than its length: the snap length)
      if (pn && need != 0xffffffffu)
        packet(now);
      pn = need = 0;
      return;
    }
    if (q[0] != '0' || q[1] != 'x')
      return;
    while (*q && *q != ':')
      q++;
    if (*q)
      q++;
    for (;;) {
      while (*q == ' ')
        q++;
      int h = -1, l = -1;
      auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
      if (!*q || (h = hex(q[0])) < 0 || (l = hex(q[1])) < 0)
        break;
      if (pn < sizeof pkt)
        pkt[pn++] = (u8)(h << 4 | l);
      q += 2;
    }
    if (!need && pn >= 4) {
      need = be(pkt + 2, 2);
      if (need > 280)  // -s 300 less the link header (Ethernet and VLAN tag): what tcpdump has of a longer one
        need = 280;
    }
    if (need && pn >= need) {
      packet(now);
      pn = 0;
      need = 0xffffffffu;  // the rest of this packet's lines (none: snap length) until the next header
    }
  }
  // FULL-slim3: what the watch's ksh and tcpdump wrote (/dev/shmem/kombi_alert.err), into rghook.log, one line each
  __attribute__((noinline)) static void errNote() {
    alignas(8) static char eb[400];
    alignas(8) static char lb[200];
    int n = rg_file_read("/dev/shmem/kombi_alert.err", eb, sizeof eb);
    if (n <= 0) {
      stampLog("kombi: car warning watch: no /dev/shmem/kombi_alert.err");
      return;
    }
    char *q = eb;
    for (int lines = 0; *q && lines < 6; lines++) {
      char *e = q;
      while (*e && *e != '\n')
        e++;
      char c = *e;
      *e = 0;
      snprintf(lb, sizeof lb, "kombi: car warning watch: tcpdump said: %.150s", q);
      stampLog(lb);
      if (!c)
        break;
      q = e + 1;
    }
  }
  __attribute__((noinline)) void poll(u32 now, const char *cfg) {
    if (fd < 0) {
      if ((int)(now - nextTry) >= 0)
        start(now, cfg);
      if (fd < 0)
        return;
    }
    kombi::AlertState &a = kombi::alert();
    if (a.on && now - tLast >= kombi::kAlertMaxMs) {  // no news of it for kAlertMaxMs (G30-2.0: 5 min): taken as ended
      a.on = false;
      a.endAt = now;
      a.ends++;
      stampLog("kombi: car warning without news for 300 s: taken as ended");
    }
    for (int rounds = 0; rounds < 32; rounds++) {  // FULL-slim3: 16 KB a poll (every segment to the KOMBI now, as hex text)
      alignas(8) static char t[512];
      long r = rg_fd_read(fd, t, sizeof t);
      if (r == 0 && !file) {
        close(fd);
        fd = -1;
        a.live = a.on = false;
        nextTry = now + 60000;
        stampLog("kombi: car warning watch ended (no tcpdump?): the resend every few seconds as before; again in 60 s");
        errNote();
        return;
      }
      if (r <= 0)
        return;
      for (long i = 0; i < r; i++) {
        if (t[i] == '\n') {
          lineIn(now);
          ln = 0;
        } else if (ln + 1 < sizeof line)
          line[ln++] = t[i];
      }
    }
  }
};

bool g_tuneLog = true;  // readTuning's per-setting lines (at the connection only)

// FULL-slim4: the menu's lane row settings and "Fill toward the turn" as one short text (each file's first bytes, or '-' for none), to
// see a change within a route: until FULL-slim3 they counted only from the next route (a G30 driver changed them while guided and
// saw no change).
__attribute__((noinline)) static void tuneSig(const char *cfg, char *o, u32 cap) {
  static const char *const kFiles[] = { "kombi_lanes_within", "kombi_warn_lanes" };  // G30-1.0: the menu's one lane row setting (G30-3.0: again the only one)
  static char p[170], nb[8];
  u32 k = 0;
  for (u32 i = 0; i < sizeof kFiles / sizeof kFiles[0]; i++) {
    snprintf(p, sizeof p, "%s/%s", cfg, kFiles[i]);
    int n = rg_file_read(p, nb, sizeof nb);
    if (n < 0) {
      if (k + 1 < cap)
        o[k++] = '-';
    } else
      for (int q = 0; q < n && q < 5 && k + 1 < cap; q++)
        o[k++] = nb[q];
    if (k + 1 < cap)
      o[k++] = '|';
  }
  o[k] = 0;
}
void quietLog(const char *) {}
void tlog(const char *s) {
  if (g_tuneLog)
    stampLog(s);
}
void tlogN(const char *fmt, const char *a, int v) {
  if (g_tuneLog)
    logLine(fmt, a, v);
}
// info1: a small number from a settings file (digits only; none or anything else = def)
u32 numFile(const char *cfg, const char *name, u32 def, u32 max) {
  char p[170], nb[16];
  snprintf(p, sizeof p, "%s/%s", cfg, name);
  int n = rg_file_read(p, nb, sizeof nb);
  if (n <= 0)
    return def;
  u32 v = 0;
  int d = 0;
  for (int i = 0; i < n && nb[i] >= '0' && nb[i] <= '9' && d < 6; i++, d++)
    v = v * 10 + (u32)(nb[i] - '0');
  return d && v <= max ? v : def;
}
// info7: the same for a setting that is read again and again (the HUD info's, every 2 s): no file = def; a file that reads back empty
// or without a valid number (the menu writing it at that moment, before info7's rename) keeps the value read before
u32 numFileKeep(const char *cfg, const char *name, u32 def, u32 max, u32 last, bool haveLast) {
  char p[170], nb[16];
  snprintf(p, sizeof p, "%s/%s", cfg, name);
  int n = rg_file_read(p, nb, sizeof nb);
  if (n < 0)
    return def;
  u32 v = 0;
  int d = 0;
  for (int i = 0; i < n && nb[i] >= '0' && nb[i] <= '9' && d < 6; i++, d++)
    v = v * 10 + (u32)(nb[i] - '0');
  if (d && v <= max)
    return v;
  return haveLast ? last : def;
}
// 1.6.5-lanes7: the lane row's settings ("Lane row tuning" in the menu, cpm.cpp; or the files by hand), read when CarPlay connects and
// again at each route start, so a change in the menu applies from the next route. Each starts from its default: a file removed
// (the menu's "Recommended settings") is the default again. log: the lines of each setting (at the connection; a route start logs
// one summary line).
const u32 kNpOffMs = 3000;
const u32 kPageMs = 3000;  // info2: a song longer than the street line: the next part every 3 s  // info1: stopped / paused this long: the song goes from the HUD info
bool anyJunction;  // info15: kombi_lanes_within 1
void readTuning(const char *cfg, bool log) {
  char p[170], nb[16];
  int n;
  u32 val;
  kombi::lanesWithin() = 800;
  kombi::backHold() = true;
  kombi::backHoldM() = 30;
  kombi::restoreWithLanes() = true;
  kombi::laneWaitMs() = 1500;
  kombi::distSync() = true;
  // 1.6.5-lanes10: the factory-like periodic position, faster (a G30 + TMAP write-up: 1000 -> 180 ms). info13: 100 ms (a G30 drive
  // log: the BMW navigation's own destination info without a route, sent while CarPlay's lane row shows, stayed on the KOMBI until
  // the next position, 130 ms on average; kombi_feed_ms 180 as info12)
  kombi::feedMs() = 100;
  kombi::lanesSingle() = false;
  kombi::posFollow() = true;
  kombi::destText() = false;
  g_tuneLog = log;
    // 1.6.1 (bugfinderx issue #3): kombi_lanes_within, the metres from the turn within which the lane row shows (0 = at any
    // distance, as until 1.6.0; else 100..5000; default 800)
    snprintf(p, sizeof p, "%s/kombi_lanes_within", cfg);
    n = rg_file_read(p, nb, sizeof nb);
    val = 0;
    int digits = 0;
    for (int q = 0; q < n && q < 4 && nb[q] >= '0' && nb[q] <= '9'; q++, digits++)
      val = val * 10 + (u32)(nb[q] - '0');
    rg_lanes_any_junction(0);
    anyJunction = false;
    if (digits && val == 1) {
      // info15: "Lane row from: Always, every junction (as TMAP)": at any distance, and the lanes TMAP shows whichever junction they
      // are for (rghook.c lanes_judge off), as until info12 with kombi_lanes_within 0
      kombi::lanesWithin() = 0;
      rg_lanes_any_junction(1);
      anyJunction = true;
      tlog("kombi: lane row always, every junction's lanes as TMAP shows them (kombi_lanes_within 1)");
    } else if (digits && (val == 0 || (val >= 100 && val <= 5000))) {
      kombi::lanesWithin() = val;
      tlogN("kombi: lane row %s%d m from the turn at most, 0 = any (kombi_lanes_within)", "", (int)val);
    }
    // G30-1.0 (the driver: "the defaults work; keep only the lane row's distance in the menu"): the menu's other lane row tuning
    // (GPS jitter hold, wait for lanes, resend while lanes shown, sync, shared arrows, position follows distance, destination
    // distance) is gone, and its files are not read: a file left by an older menu cannot change them unseen. The defaults above.
    // The test switches kombi_feed_ms, kombi_feed_slow and kombi_lane_feed_still (no menu rows) stay.
    // 1.6.5-lanes2: kombi_feed_ms, the lane row's position at most this often (100..5000; default 500, the tick)
    {
      snprintf(p, sizeof p, "%s/kombi_feed_ms", cfg);
      char fb[8] = "";
      int fn = rg_file_read(p, fb, sizeof fb);
      u32 fv = 0;
      int fd = 0;
      for (int q = 0; q < fn && q < 4 && fb[q] >= '0' && fb[q] <= '9'; q++, fd++)
        fv = fv * 10 + (u32)(fb[q] - '0');
      if (fd && fv >= 100 && fv <= 5000) {
        kombi::feedMs() = fv;
        tlogN("kombi: the lane row's position at most every %s%d ms (kombi_feed_ms)", "", (int)fv);
      }
    }
    // 1.6.5-lanes10: kombi_feed_slow, the lane row's position as lanes9 (at most every 500 ms, only a moved one). Without it the
    // position goes every feedMs() (180 ms) between the 500 ms ticks, moved or not, as the factory navigation's periodic one
    // (every 1000 ms; a write-up of a working G30 lane row with TMAP: 180 ms, the row's up-and-down pull smaller).
    snprintf(p, sizeof p, "%s/kombi_feed_slow", cfg);
    if (exists(p)) {
      kombi::feedMs() = 500;
      tlog("kombi: the lane row's position as lanes9: every 500 ms at most, a moved one only (kombi_feed_slow)");
    }
    snprintf(p, sizeof p, "%s/kombi_lane_feed_still", cfg);
    kombi::laneFeedStill() = kombi::feedMs() < 500 || exists(p);
  alertRestore(cfg);
  // G30-3.0: the menu's "Lane row moves toward the turn", "Lane row under the car's warning", "Redraw after a warning" and "Lane
  // position as before" are gone (the driver: no confusing options). Fixed: the row stays where it came, nothing of ours under the car's
  // warning (G30-2.0's record: the HUD went off and on under it), one whole graph 3 s after it, the car position -1 (kombi.h posBmw).
  // Their files, if left from an older version, are not read.
  kombi::alertYield() = true;
  {
    // G30-3.6: the menu's "Lanes under the car's warning (test)" (off by default)
    static char wp[170];
    snprintf(wp, sizeof wp, "%s/kombi_warn_lanes", cfg);
    bool w = exists(wp);
    if (w != kombi::warnLanes() || w)
      tlog(w ? "kombi: G30-3.6: lanes under the car's warning: ON (test: its description with our lane list, once a warning)"
             : "kombi: G30-3.6: lanes under the car's warning: off");
    kombi::warnLanes() = w;
  }
  kombi::smoothOn() = true;
  kombi::laneFixed() = true;
  kombi::alertRedraws() = 1;
  kombi::posBmw() = true;
  g_tuneLog = true;
  char line[260];
  snprintf(line, sizeof line, "kombi: lane row tuning: from %u m (0 = any)%s, hold %u m%s, wait %u ms, shared %s, sync %s, follow %s, destination %s, "
           "resend %u s%s, position every %u ms%s",
           kombi::lanesWithin(), anyJunction ? ", every junction" : "", kombi::backHold() ? kombi::backHoldM() : 0, kombi::backHold() ? "" : " (off)", kombi::laneWaitMs(),
           kombi::lanesSingle() ? "off" : "on", kombi::distSync() ? "on" : "off", kombi::posFollow() ? "on" : "off",
           kombi::destText() ? "on" : "off", kombi::restoreMs() / 1000,
           kombi::restoreWithLanes() ? "" : " (not with lanes)", kombi::feedMs() < 500 ? kombi::feedMs() : 500,
           kombi::laneFeedStill() ? "" : " (moved only)");
  stampLog(line);
  snprintf(line, sizeof line, "kombi: G30-3.6: under the car's warning %s; after it %u whole graph(s) (%s); lane row %s",
           kombi::alertYield() ? "nothing of ours" : "lane row and distance (kombi_lanes_under_alert)", kombi::alertRedrawN(), kombi::alertRedraws() == 2 ? "1.5 s and 6 s" : "3 s",
           kombi::laneFixed() ? "fixed where it came (kombi_lane_move: moving)"
                              : kombi::smoothOn() ? "moving, smoothed" : "moving (kombi_no_smooth)");
  stampLog(line);
  stampLog("kombi: G30-3.6: the car position -1 in every 0x11 and 0x21 (the BMW navigation's own value: its 0x11 changes nothing); "
           "maneuver 0 the section's span below it; the lane section up to 3000 (the car's warning positions inside it)");
}
void *worker(void *) {
  kombi::g_log = stampLog;
  kombi::g_debug = rg_debug_log;
  {
    int was = rg_lower_priority(10);
    if (was > 10)
      logLine("kombi: worker priority %s%d -> 10", "", was);
  }
  g_out.init();
  rg_capture_once();  // info10: with the HUD debug log on, a read-only record of the traffic with the KOMBI (rghook.c)
  const char *a = env("RGHOOK_KOMBI");
  u8 ip[4];
  u16 port;
  if (a && kombi::parseAddr(a, ip, port))
    g_out.c.init(ip, port, 3000);
  const char *cfg = env("RGHOOK_CFG"), *marker = env("RGHOOK_MARKER");
  if (!marker)
    marker = kMarker;
  char enabled[160], fill[160];
  snprintf(enabled, sizeof enabled, "%s/hud_guidance", cfg ? cfg : kCfg);
  snprintf(fill, sizeof fill, "%s/hud_fill", cfg ? cfg : kCfg);
  stampLog("kombi: CarPlay directions to the Ethernet KOMBI (SOME/IP 0xB006), from mm-ipod");
  {  // The street's width in the windscreen HUD (kombi.h fitRoad), read once per CarPlay session. kombi_road_ruler: a row of digits
     // instead of every street; kombi_road_max: how many of them the HUD showed whole, 8..60 (else kombi::kRoadDigits)
    char p[170], nb[16];
    snprintf(p, sizeof p, "%s/kombi_road_max", cfg ? cfg : kCfg);
    int n = rg_file_read(p, nb, sizeof nb);
    u32 val = 0;
    for (int q = 0; q < n && q < 3 && nb[q] >= '0' && nb[q] <= '9'; q++)
      val = val * 10 + (u32)(nb[q] - '0');
    kombi::g_roadDigits = val >= 8 && val <= 60 ? val : 0;
    if (kombi::g_roadDigits)
      logLine("kombi: street at most %s%d digits wide (kombi_road_max)", "", (int)val);
    readTuning(cfg ? cfg : kCfg, true);
    // 1.6.4: kombi_lane_feed_still, the lane row's position every second even unmoved (as 1.5.7 to 1.6.3; kombi.h Output::feed)
    // 1.6.5-lanes10: kombi_lane_feed_still is read with the tuning (readTuning above, each route)
    if (kombi::laneFeedStill())
      stampLog(kombi::feedMs() < 500 ? "kombi: the lane row's position every 100 ms or so, moved or not (info13; kombi_feed_slow: as lanes9)"
                                     : "kombi: the lane row's position at each tick, moved or not (kombi_lane_feed_still)");
    // 1.6.4: "HUD effects > Fill toward the turn" (hud_fill) as the KOMBI's red distance bar (kombi.h Output::barFor); read
    // again at each route start below, so the menu's switch counts from the next route on
    // G30-1.0: off: a G30 KOMBI takes the bar's values and shows no bar (a G30 drive: 0..100 sent over the last 300 m, nothing seen)
    kombi::fillBar() = false;
    if (kombi::fillBar())
      stampLog("kombi: Fill toward the turn: the KOMBI's red distance bar over the last 300 m (hud_fill)");
    snprintf(p, sizeof p, "%s/kombi_road_ruler", cfg ? cfg : kCfg);
    kombi::g_ruler = exists(p);
    if (kombi::g_ruler)
      stampLog("kombi: digits instead of the street (kombi_road_ruler): the count of whole ones in the HUD goes into "
               "kombi_road_max");
  }
  char mine[16];
  snprintf(mine, sizeof mine, "%d\n", (int)getpid());
  char old[16];
  if (rg_file_read(marker, old, sizeof old) > 0) {  // a session that ended with an arrow shown, and no watcher cleared it
    for (char *q = old; *q; q++)
      if (*q == '\n')
        *q = 0;
    bool ok = g_out.c.cancel(g_out.g);
    logLine(ok ? "kombi: arrow of an earlier session (pid %s) cleared" : "kombi: arrow of an earlier session (pid %s) not cleared",
            old);
    if (ok)
      rg_file_unlink(marker);
  }
  bool watching = false, prevHave = false, yielded = false, everActive = false, inGap = false, waiting = false;
  u32 lastActive = 0, waitSince = 0, waitIdx = 0;
  // info1: "HUD info without a route" (kombi_info 1 clock, 2 now playing, 3 both; kombi_clock_utc hours, default 9), read every 2 s
  u32 infoMode = 0, infoTz = 9, tInfoRead = 0, tHave = 0, tPlaying = 0;
  // info5: the song (kombi_info_song): 0 the title, a long one in parts every kPageMs; 1 the title cut with ".."; 2 the title and
  // the artist in turn every kPageMs (title first), each cut; 3 "Artist - Title" in parts
  u32 page = 0, tPage = 0, npSeen = 0, infoSong = 0;
  bool infoRead = false, everHave = false;
  static Slog slog;
  slog.init();
  static Alert alertWatch;  // info13
  alertWatch.init();
  u32 tMain = 0;
  for (;;) {
    // 1.6.5-lanes10: while a lane row is shown, its position every feedMs() (180 ms) between the 500 ms ticks (Output::feedQuick)
    bool fast = kombi::feedMs() < 500 && g_out.lanesShown();
    usleep(fast ? kombi::feedMs() * 1000 : 500000);
    static rg_view v;  // FULL-slim1: off the worker's stack (info13-16 grew its frame by 264 bytes; mm-ipod then stopped at the first spawn)
    u32 now = nowMs();
    alertWatch.poll(now, cfg ? cfg : kCfg);  // info13: the car's warning (kombi.h AlertState)
    if (fast && tMain && now - tMain < 450) {
      if (exists(enabled) && rg_view_get(&v) && v.active && v.known) {
        static kombi::Man mq;
        kombi::manOf(v, mq);
        g_out.feedQuick(mq, now);
      }
      continue;
    }
    tMain = now;
    bool on = exists(enabled), got = on && rg_view_get(&v), active = got && v.active;
    if (active) {
      lastActive = now;
      everActive = true;
    }
    // 1.4.6 (ghackt issue #5, G30 rghook.log: route state 1, 0, 3, 0, 3, 0, 3, 1, ... all through a route): Loading / Locating
    // within a route is the route going on, so it restarts the gap's 8 s too. Until 1.4.6 only Route Set did, the time in Loading
    // counted, and a route that kept going 0 / 3 / 0 was "ended" every few seconds: the arrow went off until the next maneuver.
    if (got && everActive && v.hold)
      lastActive = now;
    // a gap: not guiding now, but it was less than kGapMs ago and the route did not end (Arrived) or wait (Loading / Locating)
    bool gap = !active && got && everActive && !v.hold && v.rs != 2 && now - lastActive < kGapMs;
    bool have = active || gap;
    // within a route (a gap, or Loading / Locating after guidance): the arrow is kept and still updated from what the
    // iPhone sends (distance, the next maneuver), as while guiding (1.4.6); before, nothing was sent until Route Set came back
    bool within = gap || (got && everActive && v.hold && v.rs != 2);
    slog.poll(now);
    nhWrite(now, cfg ? cfg : kCfg, got, have, &v, slog.w.active);  // G30-3.9: NEXTHUD's state file
    usbLogKeep(now);  // v1.9: the USB log again after a wake from standby
    updateKick(now);  // v3.1: the update helper at once for a waiting request
    bool started = have && !prevHave;
    prevHave = have;
    bool retune = false;
    {  // FULL-slim4: a change in the menu within 2 s, mid-route too (not only from the next route)
      static char sigNow[128], sigSeen[128];
      static u32 tSig;
      static bool sigRead;
      if (!sigRead || now - tSig >= 2000) {
        tuneSig(cfg ? cfg : kCfg, sigNow, sizeof sigNow);
        u32 d = 0;
        while (sigNow[d] && sigNow[d] == sigSeen[d])
          d++;
        if (sigRead && sigNow[d] != sigSeen[d]) {
          retune = true;
          stampLog("kombi: the menu's lane row settings changed: applied now");
        }
        memcpy(sigSeen, sigNow, sizeof sigSeen);
        sigRead = true;
        tSig = now;
      }
    }
    if (started || retune)
      readTuning(cfg ? cfg : kCfg, false);  // 1.6.5-lanes7: the menu's lane row tuning, from this route on (FULL-slim4: or now)
    if (false && (started || retune) && exists(fill) != kombi::fillBar()) {
      kombi::fillBar() = !kombi::fillBar();
      stampLog(kombi::fillBar() ? "kombi: Fill toward the turn on (hud_fill): the KOMBI's red distance bar"
                                : "kombi: Fill toward the turn off (hud_fill)");
    }
    if (slog.w.active && started) {
      slog.w.release();
      stampLog("kombi: BMW-route yield released: a new CarPlay route");
    }
    if (slog.w.active) {  // the BMW navigation guides: its graph replaces ours, no cancel
      if (!yielded) {
        stampLog("kombi: BMW navigation route: CarPlay arrows step aside");
        g_out.reset();
        g_out.c.closeFd();
        rg_file_unlink(marker);
        yielded = true;
      }
      continue;
    }
    if (yielded) {
      stampLog("kombi: BMW route ended: CarPlay arrows back");
      yielded = false;
    }
    {  // G30-3.9: NEXTHUD draws the HUD (its alive file is fresh): nothing of ours goes to the KOMBI meanwhile
      alignas(8) static bool nhYielded;
      if (nhAlive(now)) {
        if (!nhYielded) {
          // v1.0: NEXTHUD takes maneuver 0 back when this goes up. v1.3: only when our arrows had really been shown meanwhile
          // (v1.2 in the car: mm-ipod started again as CarPlay connected, stepped aside again with nothing drawn, and NEXTHUD's
          // route start again after its greeting blinked the whole picture)
          if (g_out.shown)
            g_nhGen++;
          stampLog(g_out.shown ? "kombi: NEXTHUD draws the HUD: CarPlay arrows step aside (they had drawn: NEXTHUD takes it back)"
                               : "kombi: NEXTHUD draws the HUD: CarPlay arrows step aside");
          g_out.reset();
          g_out.c.closeFd();
          rg_file_unlink(marker);
          nhYielded = true;
        }
        continue;
      }
      if (nhYielded) {
        stampLog("kombi: NEXTHUD stopped: CarPlay arrows back");
        nhYielded = false;
      }
    }
    if (!have && !within && got && v.hold && g_out.shown && !g_out.infoShown)
      continue;  // Loading / Locating between routes: keep the last arrow (info1: not the info, the clock goes on)
    if (within) {
      if (!inGap && g_out.shown && rg_debug_log())
        logLine("kombi: guidance gap (route state %s%d): the arrow stays", "", (int)v.rs);
      inGap = true;
      if (!v.known || !g_out.shown || (!v.dist && !v.dist_s[0]))
        continue;  // nothing to update (or no distance: never a "0 m" from a no-route message): the KOMBI keeps what it shows
    } else {
      if (inGap && !active && g_out.shown)
        stampLog("kombi: guidance gap longer than 8 s: route ended");
      inGap = false;
    }
    // G30-1.2 (a G30 after a motorway exit and in a section speed check: the HUD showed the distance alone, no arrow; the record
    // lost): taken to be the iPhone naming a maneuver it sent no data for (0x5201 without its 0x5202), the distance going on alone.
    // After the wait that maneuver goes as a whole graph (a straight arrow, as before, but drawn for certain), and when its data
    // (or another maneuver's) comes, that goes as a whole graph too: in-place frames after the distance alone may leave the arrow
    // out. Statics, not locals: the worker's frame stays as it was (FULL-slim1).
    static bool noData;
    static u32 noDataIdx;
    if (active && !v.known) {  // the maneuver named before its data: wait a little rather than draw a straight arrow for it
      if (!waiting || waitIdx != v.index) {
        waiting = true;
        waitIdx = v.index;
        waitSince = now;
      }
      if (now - waitSince < kUnknownMs)
        continue;
      if (!noData || noDataIdx != v.index) {
        noData = true;
        noDataIdx = v.index;
        g_out.wholeNext = true;
        logLine("kombi: maneuver %s%d still without its data after 3 s (the distance alone from the iPhone): a straight arrow, "
                "as a whole graph", "", (int)v.index);
      }
    } else {
      waiting = false;
      if (noData && active) {
        g_out.wholeNext = true;
        logLine("kombi: maneuver %s%d with its data again: as a whole graph", "", (int)v.index);
      }
      noData = false;
    }
    have = active || within;
    if (have) {
      tHave = now;
      everHave = true;
    }
    if (!infoRead || now - tInfoRead >= 2000) {
      const char *cd = cfg ? cfg : kCfg;
      u32 md = numFileKeep(cd, "kombi_info", 0, 3, infoMode, infoRead), tz = numFileKeep(cd, "kombi_clock_utc", 9, 14, infoTz, infoRead);
      u32 sg = numFileKeep(cd, "kombi_info_song", 0, 4, infoSong, infoRead);
      u32 nt = numFileKeep(cd, "kombi_info_note", 0, 3, kombi::infoNote(), infoRead);  // info6: a sign before the song (kombi::infoNote)
      if (!infoRead || md != infoMode || tz != infoTz || sg != infoSong || nt != kombi::infoNote()) {
        static const char *const kName[4] = { "off", "clock", "now playing", "clock and now playing" };
        static const char *const kSong[5] = { "title in parts", "title cut", "title and artist in turn", "artist - title in parts",
                                              "title - artist cut" };
        static const char *const kNote[4] = { "none", "note U+266A", "notes U+266B", "triangle U+25B6" };
        char b[200];
        snprintf(b, sizeof b, "kombi: HUD info without a route: %s (clock UTC+%u, song: %s, sign: %s)", kName[md], tz, kSong[sg],
                 kNote[nt]);
        stampLog(b);
        if (infoRead && sg != infoSong) {  // info7: which song setting it was, so a change nobody made shows in the log
          snprintf(b, sizeof b, "kombi: song setting changed: %s -> %s (file kombi_info_song)", kSong[infoSong], kSong[sg]);
          stampLog(b);
        }
      }
      kombi::infoNote() = nt;
      infoMode = md;
      infoTz = tz;
      if (sg != infoSong)
        page = 0;
      infoSong = sg;
      infoRead = true;
      tInfoRead = now;
    }
    // info1: no route (and 3 s after one, so the end of a route is not covered at once): the info in the street line
    // G30-NEXTHUD v1.0: the plugin's own song line ("HUD info without a route") is gone: NEXTHUD shows the song (the driver)
    if (false && !have && on && infoMode && !g_out.infoRefused && !g_out.failed && (!everHave || now - tHave >= 3000)) {
      static char title[96], artist[96], text[96];
      char clk[8];
      title[0] = artist[0] = 0;
      if (infoMode & 2) {
        // the song only while it plays: stopped or paused for kNpOffMs, it goes (not at once: a short pause, a track change)
        unsigned stat = 255;
        u32 seq = rg_np_get(title, sizeof title, artist, sizeof artist, &stat);
        kombi::dropWide(title);  // FULL-slim3: no emoji (a G30 KOMBI showed nothing for a title with one)
        kombi::dropWide(artist);
        if (seq != npSeen) {  // another song (or status): its first page
          npSeen = seq;
          page = 0;
          tPage = now;
        }
        if (stat == 1 || stat == 3 || stat == 4 || stat == 255)  // playing, seeking; 255: no status from this phone, the title
          tPlaying = now;
        else if (now - tPlaying >= kNpOffMs)
          title[0] = artist[0] = 0;
      }
      kombi::clockText((daySec() + infoTz * 3600) % 86400, clk);
      if (infoSong == 1 || infoSong == 2) {  // one line, cut to the width with ".."; 2: the title, then the artist, in turn
        bool two = infoSong == 2 && title[0] && artist[0];
        if (!two)
          page = 0;
        else if (now - tPage >= kPageMs) {
          page = page ? 0 : 1;
          tPage = now;
        }
        static char all[200];
        static const char none[1] = { 0 };
        // info7: "Title (long: cut)" is the title alone: no artist in its place while the phone has no title (it showed the artist
        // then, which read as title and artist in turn); "in turn" still shows the artist when there is no title
        if (page == 1)
          kombi::infoPage(infoMode, clk, none, artist, 0xffffffu, 0, all, sizeof all);
        else
          kombi::infoPage(infoMode, clk, none, title[0] || infoSong == 1 ? title : artist, 0xffffffu, 0, all, sizeof all);
        kombi::fitInfo(all, text, sizeof text, kombi::roadWidth());
      } else if (infoSong == 4) {
        // info9: "Title - Artist" on one line, never in parts: cut to the width as "Title (long: cut)" is
        static char all4[200];
        page = 0;
        kombi::infoPage(infoMode, clk, title, artist, 0xffffffu, 0, all4, sizeof all4);
        kombi::fitInfo(all4, text, sizeof text, kombi::roadWidth());
      } else {
        if (infoSong == 0)
          artist[0] = 0;  // the title alone
        // info6: 3 = "Artist - Title" in parts (info8: 4, "Title - Artist", is one line, above)
        const char *first = artist, *second = title;
        u32 pages = kombi::infoPage(infoMode, clk, first, second, kombi::roadWidth(), page, text, sizeof text);
        if (pages > 1 && now - tPage >= kPageMs) {  // the next page
          page = page + 1 < pages ? page + 1 : 0;
          tPage = now;
          kombi::infoPage(infoMode, clk, first, second, kombi::roadWidth(), page, text, sizeof text);
        } else if (pages <= 1)
          page = 0;
      }
      if (text[0] && !(g_out.shown && !g_out.infoShown)) {
        bool was = g_out.shown;
        // info3: no icon (direction 0) and an empty distance field (unit m): "test A" of info2, car-seen on the G30 (both gone);
        // a KOMBI that refuses them gets the flag and "0 m" (Output::showInfo)
        g_out.showInfo(text, now, 0, "\x01", kombi::kUnitM);
        if (g_out.shown && !was) {
          rg_file_write(marker, mine);
          if (!watching) {
            rg_watch_once();
            watching = true;
          }
        }
        continue;
      }
    }
    static kombi::Man m;
    if (have)
      kombi::manOf(v, m);
    else
      memset(&m, 0, sizeof m);
    bool was = g_out.shown;
    g_out.tick(have, m, now);
    if (g_out.shown && !was) {
      rg_file_write(marker, mine);
      if (!watching) {
        rg_watch_once();
        watching = true;
      }
    }
    if (!g_out.shown && was && !g_out.clearFailed)
      rg_file_unlink(marker);
    if (g_out.failed) {
      stampLog("kombi: output off for this session");
      return 0;
    }
  }
  return 0;
}

}  // namespace

extern "C" void rgk_kick(void) {
  if (__atomic_exchange_n(&g_started, 1, __ATOMIC_ACQ_REL))
    return;
#ifdef KOMBI_HOST
  pthread_t t;
  if (pthread_create(&t, 0, worker, 0) != 0)
    stampLog("kombi: worker thread failed");
#else
  int t;
  if (pthread_create(&t, 0, worker, 0) != 0)
    stampLog("kombi: worker thread failed");
#endif
}
