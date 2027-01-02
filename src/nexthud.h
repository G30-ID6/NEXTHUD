// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// NEXTHUD (G30-3.9): our own pictures in the G30 windscreen HUD through the "IC High" picture-in-picture (pip.h, pipscreen.h:
// st1ng's 2.0.0-beta.14 port of NBT-AAD's PR 232). Car-verified on this car (NBT EVO 006.025.001, G30-3.8, 2026-12-16): Screen's
// display 1 800 x 480, newDisplaySink HUD 277 x 160 (selection 0), the PiP resource on the factory guidance instance 0xC8, 20
// pictures in 20 s, the captured cancel; the colours as sent (blue-green-red bytes).
//
//   NEXTHUD_RUN=1 LD_PRELOAD=libcpprobe.so /bin/cat      (boot.sh, once a boot; the constructor never returns)
//
// The loop (every 250 ms):
//   - reads the menu's switches every 2 s (nexthud_off, nexthud_no_song, nexthud_artist, nexthud_no_date, nexthud_no_clock,
//     nexthud_side, nexthud_wheels) and the state file
//     librghook-kombi writes from mm-ipod (/dev/shmem/nexthud.state: the iPhone's guidance, the song, the car's warning, the BMW-route
//     yield; rgkombi.cpp nhWrite). The picture is wanted while it is on, the file is fresh (CarPlay connected) and no BMW route runs;
//   - opening: writes its alive file first (/dev/shmem/nexthud.alive, its monotonic ms), so the KOMBI worker steps aside (rgkombi.cpp
//     nhAlive) before our route start, then Screen, DisplaySink, Guidance and the window as in G30-3.8's test. A refusal closes what
//     was opened and drops the alive file (the CarPlay arrows come back within 3 s); tried again after 30 s, after 3 refusals in a
//     row every 5 minutes, after 6 not again this boot;
//   - while open: the picture of the moment (no route: the car and the chosen info, in turn every 5 s; a route: the street, the
//     distance, the maneuver and its lanes from the plugin's own drawings (hudshapes.h) laid flat as on the road, what is left; the car's
//     warning: the car with its headlights blinking, the limit or the average speed from the warning's text), posted when it changed
//     (at most every 400 ms) and every 5 s anyway; the alive file every second; DisplaySink renewed every 10 s;
//   - the car's warning (v1.0: the driver turned the BMW navigation's own warning box off): the warning picture, the headlights
//     blinking every 300 ms; our route start again when it comes, when its text changes and 3 s after it ends (the BMW navigation
//     writes its warning into maneuver 0's description, which holds our picture), and whenever the CarPlay arrows stepped aside
//     again (the state file's gen: they drew something meanwhile);
//   - closing (off, CarPlay gone, a broken connection): the captured cancel unless a BMW route runs (that route owns the guidance then),
//     the window and the sockets closed, the alive file removed.
// Log: /dev/shmem/nexthud.log (started over past 1 MB; the USB log copies it every minute). No spawn() but one (v3.28 helperKick: the update helper, by dlsym, aligned buffers); every struct and buffer handed to the system is 8-byte aligned;
// no division by a variable (the head unit's libc has no __aeabi_uidiv); no floating point.
#pragma once
#include "pip.h"
#include "pipscreen.h"
#include "nexthudart.h"
#include "nexthudgeo.h"
#include "nexthudsec.h"  // test9: the section checks, start and end paired (tools/nexthud_sections.py)
#include "nexthudcams.h"  // v2.1: the police's speed cameras (tools/nexthud_cams.py)

namespace nexthud {
using namespace pip;

// ---- small things -----------------------------------------------------------------------------------------------------------------
alignas(8) u32 g_logBytes;
int logStamp(char *b);  // v3.6: below, with the clock
// v1.5: what is logged while the HUD is opened (failNote)
alignas(8) char g_why[400];
alignas(8) u32 g_whyN = 0;
alignas(8) bool g_whyOn = false;
void logLine(const char *s) {
  if (g_whyOn && g_whyN + 3 < sizeof g_why) {
    g_why[g_whyN++] = ' ', g_why[g_whyN++] = '|';
    for (u32 q = 0; s[q] && g_whyN + 1 < sizeof g_why; q++)
      g_why[g_whyN++] = s[q];
    g_why[g_whyN] = 0;
  }
  unsigned long n = 0;
  while (s[n])
    n++;
  alignas(8) char ts[24];
  int tn = logStamp(ts);  // v3.6: every line with its time (KST, ms), to match a video or the KOMBI record
  int flags = g_logBytes > 1024 * 1024 ? 0x301 /* O_WRONLY | O_CREAT | O_TRUNC */ : 0x109 /* O_WRONLY | O_CREAT | O_APPEND */;
  if (flags == 0x301)
    g_logBytes = 0;
  int fd = open("/dev/shmem/nexthud.log", flags, 0666);
  if (fd < 0)
    return;
  if (tn > 0)
    write(fd, ts, (unsigned long)tn);
  write(fd, s, n);
  write(fd, "\n", 1);
  close(fd);
  g_logBytes += (u32)n + 1 + (u32)(tn > 0 ? tn : 0);
}
struct alignas(8) Ts {
  long sec, nsec;
};
alignas(8) int (*g_clock)(int, Ts *);
bool clockInit() {
  if (!g_clock)
    g_clock = (int (*)(int, Ts *))dlsym(dlopen("libc.so.3", 2), "clock_gettime");
  return g_clock != 0;
}
// v3.6: "21:03:07.412 " (the wall clock, KST = UTC + 9) for the log; 0 without the clock yet
int logStamp(char *b) {
  if (!g_clock)
    return 0;
  alignas(8) Ts t;
  if (g_clock(0, &t) != 0)  // CLOCK_REALTIME
    return 0;
  u32 d = (u32)((unsigned long)(t.sec + 9 * 3600) % 86400u);
  u32 ms = (u32)((unsigned long)t.nsec / 1000000u);
  return snprintf(b, 24, "%02u:%02u:%02u.%03u ", d / 3600u, d / 60u % 60u, d % 60u, ms);
}
u32 nowMs() {  // CLOCK_MONOTONIC, as rgkombi.cpp's nowMs: the alive file and the state file compare across the two processes
  alignas(8) static Ts t;
  if (!g_clock || g_clock(2, &t))
    return 0;
  return (u32)t.sec * 1000u + (u32)t.nsec / 1000000u;
}
u32 epochSec() {
  alignas(8) static Ts t;
  if (!g_clock || g_clock(0, &t))
    return 0;
  return (u32)t.sec;
}
void sleepMs(u32 ms) {
  usleep(ms * 1000);
}
int readFile(const char *path, char *buf, u32 cap) {
  int fd = open(path, 0);
  if (fd < 0)
    return -1;
  u32 n = 0;
  while (n + 1 < cap) {
    long r = read(fd, buf + n, cap - 1 - n);
    if (r <= 0)
      break;
    n += (u32)r;
  }
  close(fd);
  buf[n] = 0;
  return (int)n;
}
void writeFile(const char *path, const char *text) {
  int fd = open(path, 0x301, 0666);
  if (fd < 0)
    return;
  unsigned long n = 0;
  while (text[n])
    n++;
  write(fd, text, n);
  close(fd);
}
const char *const kCfgDirs[2] = { "/var/opt/hmi/data/rw/carplaymenu", "/fs/sda1/opt/hmi/data/ID5/carplaymenu" };
bool cfgHas(const char *name) {
  for (int i = 0; i < 2; i++) {
    alignas(8) char p[128], b[4];
    snprintf(p, sizeof p, "%s/%s", kCfgDirs[i], name);
    if (readFile(p, b, sizeof b) >= 0)
      return true;
  }
  return false;
}
u32 cfgNum(const char *name, u32 def, u32 max) {
  for (int i = 0; i < 2; i++) {
    alignas(8) char p[128], b[16];
    snprintf(p, sizeof p, "%s/%s", kCfgDirs[i], name);
    int n = readFile(p, b, sizeof b);
    if (n > 0 && b[0] >= '0' && b[0] <= '9') {
      u32 v = 0;
      for (int k = 0; k < n && b[k] >= '0' && b[k] <= '9'; k++)
        v = v * 10 + (u32)(b[k] - '0');
      return v <= max ? v : def;
    }
  }
  return def;
}

// ---- the state file (rgkombi.cpp nhWrite) -----------------------------------------------------------------------------------------
struct Lane {
  u32 status, na;
  int hl, ang[4];
};
struct State {
  u32 t;
  int bmw, have, rs, known, type, angle, side, dist, units, rem, remU, nl, warn, play, gen, speed;  // speed km/h x10, -1 unknown
  int angTxt, laneM;  // v1.5.2: the angle read from the maneuver's words ("1시 방향"); metres to the lanes' own junction when it is not the turn's (0: the turn's)
  u32 warnF;  // v2.0.2 (issue #37): how often the BMW navigation wrote the whole of maneuver 0 under its warning
  u32 warnE;  // v1.7: how many of the car's warnings ended
  u32 warnN, laneLive, laneOwn;  // v3.5: the BMW navigation's rewrites under its warning; the lanes: the iPhone's own now, their junction
  int lat, lon;  // v1.0: where the car is, 1e-5 degree (0 0 unknown)
  int warnD;     // v1.5: how far the car's warning is, m (-1 not told)
  int gps;       // v1.8-test20: the sentences to the iPhone: 0 none, 1 without a fix, 2 with one
  int course;    // v2.1: its course, whole degrees from north (-1 unknown)
  int nxType, nxAngle, nxSide, nxDist, leftS;  // v2.0.2-test49 (issue #40): the maneuver after this one (its type + 1, 0 none), metres from this one to it; seconds left
  Lane lanes[8];
  char distS[32], road[128], exitNo[16], remS[32], warnS[96], song[96], artist[96];
  char who[64];  // v1.0: the iPhone's name (the greeting)
};
alignas(8) State g_st;
alignas(8) State g_arrSt;  // v3.43: the route as it was near its end (the arrival after it ended)
bool startsWith(const char *s, const char *p) {
  while (*p)
    if (*s++ != *p++)
      return false;
  return true;
}
int toInt(const char *s, const char **end = 0) {
  int sign = 1, v = 0;
  if (*s == '-') {
    sign = -1;
    s++;
  }
  while (*s >= '0' && *s <= '9')
    v = v * 10 + (*s++ - '0');
  if (end)
    *end = s;
  return sign * v;
}
void copyLine(char *dst, u32 cap, const char *s) {
  u32 i = 0;
  while (s[i] && s[i] != '\n' && i + 1 < cap) {
    dst[i] = s[i];
    i++;
  }
  dst[i] = 0;
}
// v1.8-test20: the car's warning stuck (2026-12-27: the BMW navigation wrote its box every 1 .. 2 s, then stopped without the end; "200 m"
// stayed for a minute of driving, until the reverse gear): 15 s of driving without a word of it: over. By the records it is never silent for
// more than 10 s while the car drives; standing it is, for minutes: that time does not count. A new word: it is back at once
void warnStale(State &st) {
  extern int g_carSpeed;
  alignas(8) static u32 n = 0, e = 0, t = 0, ms = 0;
  alignas(8) static int d = -2, len = 0;
  alignas(8) static bool over = false;
  const u32 now = nowMs(), dt = now - t > 1000 ? 1000 : now - t;
  t = now;
  int l = 0;
  for (; st.warnS[l]; l++)
    ;
  if (!st.warn || st.warnN != n || st.warnE != e || st.warnD != d || l != len) {
    n = st.warnN, e = st.warnE, d = st.warnD, len = l, ms = 0, over = false;
    return;
  }
  const int v = g_carSpeed >= 0 ? g_carSpeed : st.speed > 0 ? st.speed / 10 : 0;
  if (v >= 5 && ms < 60000)
    ms += dt;
  if (ms > 15000) {
    if (!over)
      logLine("nexthud: the car's warning: 15 s of driving without a word of it: taken as over");
    over = true;
  }
  if (over)
    st.warn = 0, st.warnS[0] = 0, st.warnD = -1;
}
// false: no file, or half written (no "end")
void tollShort(char *s) {  // v2.0-test19 (the driver): "서산 톨게이트" is "서산TG", in the text and on the sign
  static const char w[] = "톨게이트";
  char *o = s;
  const char *const b = s;
  while (*s) {
    u32 i = 0;
    while (w[i] && s[i] == w[i])
      i++;
    if (!w[i]) {
      if (o > b && o[-1] == ' ')
        o--;
      *o++ = 'T', *o++ = 'G', s += i;
    } else
      *o++ = *s++;
  }
  *o = 0;
}
bool readState(State &st) {
  alignas(8) static char b[2048];
  int n = readFile("/dev/shmem/nexthud.state", b, sizeof b);
  if (n <= 0)
    return false;
  bool end = false;
  for (const char *l = b; *l;) {
    if (startsWith(l, "end"))
      end = true;
    while (*l && *l != '\n')
      l++;
    if (*l)
      l++;
  }
  if (!end)
    return false;
  memset(&st, 0, sizeof st);
  st.speed = -1;
  st.warnD = -1;
  for (const char *l = b; *l;) {
    const char *eq = l;
    while (*eq && *eq != '=' && *eq != '\n')
      eq++;
    if (*eq == '=') {
      const char *v = eq + 1;
      u32 k = (u32)(eq - l);
#define NH_KEY(name) (k == sizeof(name) - 1 && startsWith(l, name))
      if (NH_KEY("t"))
        st.t = (u32)toInt(v);
      else if (NH_KEY("bmw"))
        st.bmw = toInt(v);
      else if (NH_KEY("have"))
        st.have = toInt(v);
      else if (NH_KEY("rs"))
        st.rs = toInt(v);
      else if (NH_KEY("known"))
        st.known = toInt(v);
      else if (NH_KEY("type"))
        st.type = toInt(v);
      else if (NH_KEY("angle"))
        st.angle = toInt(v);
      else if (NH_KEY("side"))
        st.side = toInt(v);
      else if (NH_KEY("dist"))
        st.dist = toInt(v);
      else if (NH_KEY("units"))
        st.units = toInt(v);
      else if (NH_KEY("rem"))
        st.rem = toInt(v);
      else if (NH_KEY("rem_u"))
        st.remU = toInt(v);
      else if (NH_KEY("nl"))
        st.nl = toInt(v) > 8 ? 8 : toInt(v);
      else if (NH_KEY("warn"))
        st.warn = toInt(v);
      else if (NH_KEY("play"))
        st.play = toInt(v);
      else if (NH_KEY("gen"))
        st.gen = toInt(v);
      else if (NH_KEY("speed"))
        st.speed = toInt(v);
      else if (NH_KEY("warn_e"))
        st.warnE = (u32)toInt(v);
      else if (NH_KEY("warn_n"))
        st.warnN = (u32)toInt(v);
      else if (NH_KEY("warn_f"))
        st.warnF = (u32)toInt(v);
      else if (NH_KEY("warn_d"))
        st.warnD = toInt(v);
      else if (NH_KEY("lane_live"))
        st.laneLive = (u32)toInt(v);
      else if (NH_KEY("ang_txt"))
        st.angTxt = toInt(v);
      else if (NH_KEY("lane_m"))
        st.laneM = toInt(v);
      else if (NH_KEY("nx_type"))
        st.nxType = toInt(v) + 1;  // 0: none (an older plugin's file too)
      else if (NH_KEY("nx_angle"))
        st.nxAngle = toInt(v);
      else if (NH_KEY("nx_side"))
        st.nxSide = toInt(v);
      else if (NH_KEY("left_s"))
        st.leftS = toInt(v);
      else if (NH_KEY("nx_dist"))
        st.nxDist = toInt(v);
      else if (NH_KEY("lane_own"))
        st.laneOwn = (u32)toInt(v);
      else if (NH_KEY("who"))
        copyLine(st.who, sizeof st.who, v);
      else if (NH_KEY("gps"))
        st.gps = toInt(v);
      else if (NH_KEY("lat"))
        st.lat = toInt(v);
      else if (NH_KEY("lon"))
        st.lon = toInt(v);
      else if (NH_KEY("course"))
        st.course = toInt(v);
      else if (NH_KEY("dist_s"))
        copyLine(st.distS, sizeof st.distS, v);
      else if (NH_KEY("road"))
        copyLine(st.road, sizeof st.road, v), tollShort(st.road);
      else if (NH_KEY("exit"))
        copyLine(st.exitNo, sizeof st.exitNo, v);
      else if (NH_KEY("rem_s"))
        copyLine(st.remS, sizeof st.remS, v);
      else if (NH_KEY("warn_s"))
        copyLine(st.warnS, sizeof st.warnS, v);
      else if (NH_KEY("song"))
        copyLine(st.song, sizeof st.song, v);
      else if (NH_KEY("artist"))
        copyLine(st.artist, sizeof st.artist, v);
      else if (k == 5 && startsWith(l, "lane") && l[4] >= '0' && l[4] <= '7') {
        Lane &ln = st.lanes[l[4] - '0'];
        const char *p = v;
        ln.status = (u32)toInt(p, &p);
        ln.hl = toInt(*p == ' ' ? p + 1 : p, &p);
        ln.na = (u32)toInt(*p == ' ' ? p + 1 : p, &p);
        for (int a = 0; a < 4; a++)
          ln.ang[a] = toInt(*p == ' ' ? p + 1 : p, &p);
      }
#undef NH_KEY
    }
    while (*l && *l != '\n')
      l++;
    if (*l)
      l++;
  }
  return true;
}

// ---- drawing: a 277 x 160 BGRA picture, black = nothing in the HUD -----------------------------------------------------------------
const int W = kHudW, H = kHudH;
alignas(8) u8 g_hud[kHudW * kHudH * 4];
struct Rgb {
  u8 r, g, b;
};
alignas(8) const Rgb kWhite = { 240, 240, 240 }, kCyan = { 40, 224, 255 }, kAmber = { 255, 178, 24 }, kGrey = { 120, 120, 120 },
          kRoad = { 232, 236, 240 }, kRed = { 229, 65, 61 }, kDark = { 20, 20, 20 };
alignas(8) const Rgb kSkyBlue = { 120, 198, 255 };  // v3.47: eco pro's colour
// v1.7.6 (another car's ADAPTIVE; the driver chose the flowing colour): its colour is no one colour: sky blue and violet in turn along the
// columns, moving on slowly (once round in 7 s). kAdapt stands for it (and is its mean, for a light); flowAt gives a column's colour
alignas(8) const Rgb kAdapt = { 149, 171, 253 };
alignas(8) bool g_flowOn = false;  // drawn in this frame: the loop looks again every 120 ms
alignas(8) u32 g_flowMs = 0;
inline Rgb flowAt(Rgb c, int x) {
  if (c.r != kAdapt.r || c.g != kAdapt.g || c.b != kAdapt.b)
    return c;
  alignas(8) static Rgb tab[210];
  alignas(8) static bool made = false;
  if (!made) {
    for (int i = 0; i < 210; i++) {
      const int v = 512 + (hud::isin(i * 12 / 7) >> 1);  // 0 .. 1024: sky blue .. violet, a fifth of white in both
      tab[i] = { (u8)(133 + (52 * v >> 10)), (u8)(202 - (31 * v >> 10)), 253 };
    }
    made = true;
  }
  g_flowOn = true;
  return tab[(u32)(x + 420 + (int)(210 - (g_flowMs / 33) % 210)) % 210];
}
alignas(8) const Rgb kSportRed = { 236, 96, 112 }, kSportRedDeep = { 196, 70, 88 };  // v3.44 / v3.47: sport's red (the car, its floor light)
alignas(8) u32 g_arrivedUntil = 0;  // v3.43: the arrival shown after the route ended at its destination
alignas(8) bool g_routeM = false;  // the carpet in the M colours (nexthud_route_style 10)
alignas(8) u8 g_routeArrow = 0;  // v3.37: the route's arrows (menu 길안내 방식): 0 the carpet, 1 floating darts, 2 the cards' screen
alignas(8) bool g_mtv = false;  // v1.1 beta: the M TrackView theme (nexthud_theme 8; nexthudmtv.h), drawn over the basic theme's rules
void mtvIdle(const struct State &st, const struct Info &in, u32 now);
alignas(8) bool g_mbLight = false;  // the M beams alone (nexthud_theme 10)
alignas(8) bool g_dvOn = false;  // v1.8: the drive view (nexthud_theme 11)
extern int g_mbBar;
extern bool g_mHz;  // v2.1: the M line (nexthud_theme 12): of the M light's family (g_mbLight too), its own gauge
extern int g_mhShape;
extern int g_mbRange;  // v2.0.2: the M light's and the M line's engine speeds (nexthudmback.h)
// the engine (nexthud_engine): a diesel turns slower (the 520d's full power at 4000 rpm, the 520i's at 5000 .. 6500): the gauges, their
// colours and the shift light on 3/4 of the petrol engine's speeds (full scale 5250 for 7000, the shift light 4500 for 6000)
alignas(8) bool g_diesel = false;
inline int rpmEq(int v) { return g_diesel ? v * 4 / 3 : v; }  // the petrol engine's speed this one stands for
void mbeamIdle(const struct State &st, u32 now);
void clear() {
  memset(g_hud, 0, sizeof g_hud);
  for (u32 i = 0; i < (u32)(W * H); i++)
    g_hud[i * 4 + 3] = 255;
}
// cover 0..16: how much of the pixel the colour takes
// v1.2: a horizontal clip (the scrolling lines draw only inside their box)
alignas(8) int g_clipL = 0, g_clipR = 4096;
void blend(int x, int y, Rgb c, u32 cover) {
  if (x < 7 || y < 0 || x > 269 || y > 148 || !cover || x < g_clipL || x >= g_clipR)  // v3.23: the HUD's sight only (x 7 .. 269, rows .. 148)
    return;
  u8 *p = g_hud + (y * W + x) * 4;
  if (cover >= 16) {
    p[0] = c.b;
    p[1] = c.g;
    p[2] = c.r;
    return;
  }
  p[0] = (u8)((p[0] * (16 - cover) + c.b * cover) >> 4);
  p[1] = (u8)((p[1] * (16 - cover) + c.g * cover) >> 4);
  p[2] = (u8)((p[2] * (16 - cover) + c.r * cover) >> 4);
}
// a convex polygon, points in 1/8 px, 4 x 4 samples a pixel (either winding)
struct P8 {
  int x, y;
};
// v3.8: every picture in one colour while on (the close-up theme: the drive mode's), its lamps keeping theirs
alignas(8) bool g_tintOn = false;
alignas(8) Rgb g_tint = { 255, 255, 255 };
// v3.37 (the driver: "the brake and the turn signal hard to tell apart at the rear"; "the lights' effect in another colour"): a lamp's
// colour by its kind, from the pictures' palettes (green to red: headlight yellow 0.83, turn signal amber 0.59, tail / brake red 0.16):
// the headlights LED white-blue, the turn signal a yellow amber, the tail and the brake a deep red; at the palette entry's strength
inline bool isLamp(const u8 *c) { return c[2] > 150 && c[2] > c[0] + 60; }
inline Rgb lampCol(const u8 *c) {  // c: b, g, r
  u32 r = c[2], q = (u32)c[1] * 256;
  if (q >= r * 190)
    return { (u8)(200 * r >> 8), (u8)(232 * r >> 8), (u8)(255 * r >> 8) };
  if (q >= r * 100)  // v3.38: white; v3.62 (the driver: "the turn signals amber, all of them"): amber, as the car's own
    return { 255, 150, 24 };
  return { (u8)(255 * r >> 8), (u8)(18 * r >> 8), (u8)(30 * r >> 8) };
}
// v3.38 (the driver: "the same tones, richer"): the deep colour at the line's brightness, its brightest lines up to ~25 % towards white
inline Rgb metalTint(Rgb t, u32 v) {
  u32 w = v > 225 ? (v - 225) * 2 : 0;  // 0 .. 60 of 256
  u32 r = t.r * v >> 8, g = t.g * v >> 8, b = t.b * v >> 8;
  return { (u8)(r + ((255 - r) * w >> 8)), (u8)(g + ((255 - g) * w >> 8)), (u8)(b + ((255 - b) * w >> 8)) };
}
inline Rgb tinted(const u8 *c) {  // c: b, g, r
  Rgb rgb = { c[2], c[1], c[0] };
  if (isLamp(c))
    return lampCol(c);
  if (!g_tintOn)
    return rgb;
  u32 v = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
  return metalTint(g_tint, v);  // v3.38: as the close-up car
}
// v3.27: the pictures are 4 bits a pixel (tools/nexthud_assets.py pack4): pixel i in byte i / 2, low nibble even, high odd
inline u32 picIdx(const Pic &pc, u32 x, u32 y) {
  u32 i = y * pc.w + x;
  u32 b = pc.px[i >> 1];
  return i & 1 ? b >> 4 : b & 15;
}
// v3.56 (the driver: "the headlights, the turn signals and the brake lights, all classier"): the lamps eased instead of switched, each
// 0 .. 256 (set each frame in the loop, lampEnvelopes): the headlights fade up over 400 ms (LED lines lit, headSteady), the turn signal
// comes on in 50 ms sweeping out from the car's middle over 150 ms and fades out over 150 ms, the brake comes on in 80 ms with a red
// halo and goes out over 250 ms. The lit pictures (filled blobs, drawn rays) are no longer drawn: the unlit car and its lamps over it
alignas(8) u32 g_headE = 0, g_blinkE = 0, g_blinkSweep = 256, g_brakeE = 0;
alignas(8) u32 g_lampWake = 0;  // v3.71: the turn lamp's next change (0 none)
alignas(8) u32 g_blinkT = 0;  // v3.60: the time in the turn signal's 700 ms cycle (the sequential arrows)
alignas(8) u32 g_lampRed = 0;  // v3.60 (the driver: "the lights red at a speed camera"): during a warning the lamps red, pulsing (0 none)
alignas(8) bool g_lampGreen = false;  // v3.61: under the limit green, now light sky blue (over it, or no limit known, red)
alignas(8) bool g_lampWarn = false;  // v3.61: a warning on (the lamps blink in its colour)
alignas(8) u32 g_lampOnly = 0, g_lampA = 0;  // v3.56: pictureScaled: only these lamp kinds, at g_lampA (of 256)
alignas(8) const Pic *g_lampMask = 0;  // v3.56: and only where this (the unlit car) has a line within 1 px: no drawn rays in the air
// v3.56: the drawings' lit pictures have short rays drawn in the air round the lamps: a lamp pixel counts only on the car (the unlit
// picture of the same size has a line at or next to it)
inline bool onCar(const Pic *m, u32 x, u32 y) {
  if (!m)
    return true;
  // v3.61 (the driver: "cleaner lines"): on the car's own line exactly (within 1 px the short rays by the mirror still passed)
  return x < m->w && y < m->h && picIdx(*m, x, y) != 0;
}
// a lamp's kind by its palette colour: 1 headlight, 2 turn signal, 4 tail / brake (0 not a lamp)
inline u32 lampKind(const u8 *c) {
  if (!isLamp(c))
    return 0;
  u32 r = c[2], q = (u32)c[1] * 256;
  return q >= r * 190 ? 1u : q >= r * 100 ? 2u : 4u;
}
void blend256(int x, int y, Rgb c, u32 a);
// only the lamps of these kinds, at a (of 256), with a soft halo round them (5 x 3); sweep: only within r px of cx (r < 0: all)
void lampEllipse(int cx, int cy, int rx, int ry, Rgb c, u32 a256, int yMax, bool soft);
void picture(const Pic &pc, int x0, int y0) {
  for (u32 y = 0; y < pc.h; y++)
    for (u32 x = 0; x < pc.w; x++) {
      u32 i = picIdx(pc, x, y);
      if (!i)
        continue;
      blend(x0 + (int)x, y0 + (int)y, tinted(pc.pal + i * 4), 16);
    }
}
// v1.0: a picture, mirrored left to right or not, at a16 / 16 (the greeting fades one drawing into the next)
void pictureA(const Pic &pc, int x0, int y0, bool mirror, u32 a16) {
  for (u32 y = 0; y < pc.h; y++)
    for (u32 x = 0; x < pc.w; x++) {
      u32 i = picIdx(pc, x, y);
      if (!i)
        continue;
      blend(x0 + (int)(mirror ? pc.w - 1 - x : x), y0 + (int)y, tinted(pc.pal + i * 4), a16);
    }
}
// v1.4: a picture in one colour, each pixel at its own brightness (the speed warning's red car)
void pictureTint(const Pic &pc, int x0, int y0, Rgb tint) {
  for (u32 y = 0; y < pc.h; y++)
    for (u32 x = 0; x < pc.w; x++) {
      u32 i = picIdx(pc, x, y);
      if (!i)
        continue;
      const u8 *c = pc.pal + i * 4;  // b, g, r
      if (isLamp(c)) {  // the lamps keep their colour: the headlights, the turn signal, v3.5 the red tail / brake (v3.37: lampCol)
        Rgb lamp = lampCol(c);
        blend(x0 + (int)x, y0 + (int)y, lamp, 16);
        continue;
      }
      u32 v = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);  // its brightness 0..255
      const Rgb tc = flowAt(tint, x0 + (int)x);
      Rgb rgb = { (u8)(tc.r * v >> 8), (u8)(tc.g * v >> 8), (u8)(tc.b * v >> 8) };
      blend(x0 + (int)x, y0 + (int)y, rgb, 16);
    }
}
// v3.44: a picture during the mode colour's change: each line in the colour by its column (sweepMix), its lamps their own
void pictureSweep(const Pic &pc, int x0, int y0, Rgb nw, Rgb old, int R);
// UTF-8 -> code point; s moves on
u32 utf8(const char *&s) {
  const u8 *u = (const u8 *)s;
  u32 c = *u;
  if (c < 0x80) {
    s += 1;
    return c;
  }
  if ((c & 0xe0) == 0xc0 && (u[1] & 0xc0) == 0x80) {
    s += 2;
    return (c & 0x1f) << 6 | (u[1] & 0x3f);
  }
  if ((c & 0xf0) == 0xe0 && (u[1] & 0xc0) == 0x80 && (u[2] & 0xc0) == 0x80) {
    s += 3;
    return (c & 0x0f) << 12 | (u[1] & 0x3f) << 6 | (u[2] & 0x3f);
  }
  if ((c & 0xf8) == 0xf0 && u[1] && u[2] && u[3]) {
    s += 4;
    return 0xfffd;  // no glyphs beyond the BMP (emoji): skipped
  }
  s += 1;
  return 0xfffd;
}
const Glyph *glyph(const Font &f, u32 cp) {
  u32 lo = 0, hi = f.n;
  while (lo < hi) {
    u32 mid = (lo + hi) >> 1;
    if (f.g[mid].cp < cp)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo < f.n && f.g[lo].cp == cp ? &f.g[lo] : 0;
}
// v1.7.3 (issue #16: "the song's title and the rest are too small"): the info lines' letters larger, g_tz / 16 (16: as they are). The
// letters are made from the small font's own by sampling between its pixels, so no second Korean font is needed
alignas(8) int g_tz = 16;
alignas(8) bool g_mapOff = false;  // v2.0-test15: nexthud_map_off: the real map not used (the menu)
alignas(8) u32 g_warnBig = 0;  // v1.7.8: nexthud_warn_size: 0 normal, 1 large
alignas(8) u32 g_infoBig = 0;  // nexthud_info_size: 0 normal, 1 large
extern u32 g_nextBig;          // nexthud_next_size: the guidance's: the next turn's arrow and distance, and with them its words
// v1.7.3 (the driver: "the guidance and the turn's size together, larger or smaller"): the letters of the guidance's words (the street, what
// is left, "우회전"). hi: how large at most, where the rows are near one another. tzY: the row's top for the same foot
alignas(8) u32 g_nameBig = 0;  // nexthud_name_size: the junction's and the place's names: 0 with the distance, 1 normal, 2 large (here: 0 / 1)
int guideTz() { return g_nameBig ? 20 : 16; }
int tzY(int y, int tz) { return y - ((tz - 16) * 5 >> 2); }
// v1.7.3 (issue #15): the blind spot's picture: which sides show it (1 left, 2 right) and how (nexthudblind.h). The lines at its rows keep
// clear of it: rowBox narrows a line's box about its own middle
enum { kBlLight, kBlCorner, kBlRoute, kBlBeside, kBlGap, kBlMtv, kBlMtvLow, kBlSgA, kBlSgC, kBlDrive };  // the light at the edge; the picture's places
alignas(8) int g_blSides = 0, g_blKind = kBlLight;
// v1.7.4 (the driver: "the gauges in the route's bottom line"): a route's gauge (nexthud_route_gauge): the gear alone, the sport gauges, the
// engine speed's bar over the line's items, M TrackView's band made small. Not on the cards' screen (no room)
enum { kRgOff, kRgGear, kRgSport, kRgBar, kRgMtv };
alignas(8) u32 g_rg = 0;
alignas(8) u32 g_blTri = 0, g_blLight = 0;  // the mirror lamp's triangle (else the car); or the light alone (nexthud_blind_pic)
void rowBox(int &x, int &w, int y) {
  if (!g_blSides || (g_blKind == kBlMtvLow ? y < 31 || y >= 68 : y < 80 || (g_blKind != kBlCorner && g_blKind != kBlRoute && g_blKind != kBlMtv)))
    return;
  const int e = g_blKind == kBlRoute ? (g_blTri ? 63 : 67) : g_blTri ? 47 : 49, c2 = x * 2 + w;
  int h2 = w;  // twice half the width
  h2 = c2 - 2 * e < h2 ? c2 - 2 * e : h2;
  h2 = 2 * (276 - e) - c2 < h2 ? 2 * (276 - e) - c2 : h2;
  x = (c2 - h2) / 2, w = h2;
}
alignas(8) u32 g_itName[10];  // of the items to draw: 1 a name of the guidance (the street, the place, what is left), 0 the rest
int itemTz(u32 i) { return g_itName[i] ? guideTz() : g_infoBig ? 20 : 16; }
int glyphAdv(const Glyph *g) { return g_tz == 16 ? g->adv : (g->adv * g_tz + 8) >> 4; }
int textWidth(const Font &f, const char *s) {
  int w = 0;
  while (*s) {
    const Glyph *g = glyph(f, utf8(s));
    if (g)
      w += glyphAdv(g);
  }
  return w;
}
int drawGlyph(const Font &f, const Glyph *g, int x, int y, Rgb c) {
  static const u32 kLv[4] = { 0, 5, 11, 16 };
  if (g_tz != 16) {
    const int dw = ((int)g->w * g_tz + 15) >> 4, dh = ((int)g->h * g_tz + 15) >> 4;
    const int step = (int)hud::udiv(16u * 256u, (u32)g_tz);  // source px (x 256) for one px drawn
    const int ox = x + (g->x * g_tz >> 4), oy = y + (g->y * g_tz >> 4);
    for (int r = 0; r < dh; r++)
      for (int q = 0; q < dw; q++) {
        const int sx = q * step + step / 2 - 128, sy = r * step + step / 2 - 128;
        const int ix = sx >> 8, iy = sy >> 8, fx = sx & 255, fy = sy & 255;
        u32 v = 0;
        for (int k = 0; k < 4; k++) {
          const int px = ix + (k & 1), py = iy + (k >> 1);
          if (px < 0 || py < 0 || px >= (int)g->w || py >= (int)g->h)
            continue;
          const u32 i = (u32)py * g->w + (u32)px;
          v += kLv[f.data[g->off + (i >> 2)] >> ((i & 3) * 2) & 3] * (u32)((k & 1 ? fx : 256 - fx) * (k >> 1 ? fy : 256 - fy));
        }
        v = v * 5 >> 18;  // a little firmer than the plain mean
        if (v)
          blend(ox + q, oy + r, c, v > 16 ? 16 : v);
      }
    return glyphAdv(g);
  }
  for (u32 r = 0; r < g->h; r++)
    for (u32 q = 0; q < g->w; q++) {
      u32 i = r * g->w + q;
      u32 lv = f.data[g->off + (i >> 2)] >> ((i & 3) * 2) & 3;
      if (lv)
        blend(x + g->x + (int)q, y + g->y + (int)r, c, kLv[lv]);
    }
  return g->adv;
}
// the text from (x, top y); cut with ".." to maxW (0 = no limit); its width
int text(const Font &f, int x, int y, const char *s, Rgb c, int maxW = 0) {
  if (maxW && textWidth(f, s) > maxW) {
    const Glyph *dot = glyph(f, '.');
    int dots = dot ? glyphAdv(dot) * 2 : 0, w = 0;
    const char *p = s;
    while (*p) {
      const char *q = p;
      const Glyph *g = glyph(f, utf8(q));
      int a = g ? glyphAdv(g) : 0;
      if (w + a + dots > maxW)
        break;
      if (g)
        drawGlyph(f, g, x + w, y, c);
      w += a;
      p = q;
    }
    if (dot) {
      w += drawGlyph(f, dot, x + w, y, c);
      w += drawGlyph(f, dot, x + w, y, c);
    }
    return w;
  }
  int w = 0;
  while (*s) {
    const Glyph *g = glyph(f, utf8(s));
    if (g)
      w += drawGlyph(f, g, x + w, y, c);
  }
  return w;
}
// v1.2: a text too long for its box scrolls to the left (it was cut with ".."): 1.5 s still at its start, then 20 px a second,
// round again with a 40 px gap. Each text keeps its own start time (4 at a time, by a hash of the text); g_scrolling tells run()
// to post every 250 ms while one moves. Divisions by constants only.
alignas(8) u32 g_now, g_scrollHash[4], g_scrollT[4], g_scrollNext;
// v2.8: the gear letter/number shown in the gear row ('-' until a source gives it: the CDS, or reverse from the camera)
alignas(8) char g_gear = '-';
alignas(8) u32 g_banUntil = 0;   // the drive mode's name is on till then (the M light's turn signal stands over it)
alignas(8) int g_turnNow = 0;      // v3.2: the turn signal now: 0 off, 1 left, 2 right, 3 hazard (cdsTurnState, before the screens)
alignas(8) bool g_blinkLit = false;  // v3.2: its lamp lit in this frame (350 ms on, 350 ms off)
alignas(8) bool g_carSignal = false; // v3.2: this frame's front car showed it
alignas(8) bool g_rotRear = false;   // v3.5: the front car is turned to its rear now (the turn signal)
// v2.9: the car's headlights are on, so the front car shows lit (kCarOn140). No head-unit source yet: set when the CDS gives it
alignas(8) bool g_lights = false;
alignas(8) bool g_brake = false;  // v3.5: the brake pressed (driving.brakeContact, CarPlayMenu -> nexthud.car)
alignas(8) bool g_scrolling;
extern u32 g_fastUntil;
// the offset of a scrolling text of width w, kept by its hash h (v1.7: apart, for the joined line too)
int scrollOff(u32 h, int w) {
  u32 k = 0;
  while (k < 4 && g_scrollHash[k] != h)
    k++;
  if (k == 4) {
    k = g_scrollNext;
    g_scrollNext = (g_scrollNext + 1) & 3;
    g_scrollHash[k] = h;
    g_scrollT[k] = g_now;
  }
  const int gap = 40;
  u32 el = g_now - g_scrollT[k];
  int off = el < 1500 ? 0 : (int)((el - 1500) / 50);  // 20 px a second
  if (off >= w + gap) {  // once round: still again at the start
    g_scrollT[k] = g_now;
    off = 0;
  }
  g_scrolling = true;
  if (off > 0)
    g_fastUntil = g_now + 300;  // v3.54 (the driver: "smoother"): moving, a frame every 40 .. 80 ms (was 250 ms: 5 px jumps)
  return off;
}
u32 strHash(u32 h, const char *s) {
  for (const char *p = s; *p; p++)
    h = (h ^ (u8)*p) * 16777619u;
  return h;
}
// v3.54 (the driver: "anything that jars"): a scrolling text's ends faded (the line cut off as with a knife): the right always, the
// left once it moves. v1.5 (a user: "a long title looks slightly cut"): also the joined line, over 20 px, black at the very end
alignas(8) bool g_noEnds = false;  // M TrackView's idle lines fade their own sides (fadeSides): not twice
alignas(8) bool g_noLeft = false;  // v2.0.2-test59 (the driver: the radio in the drive view: "no fade at the left"): the drive view's song lines
void endsFade(int x, int y, int maxW, int h, bool left) {
  if (g_noEnds)
    return;
  left = left && !g_noLeft;
  alignas(8) static const u8 kM[20] = { 0, 4, 11, 20, 31, 43, 57, 72, 88, 104, 121, 138, 155, 171, 187, 202, 216, 229, 240, 250 };  // of 256
  for (int yy = y < 0 ? 0 : y; yy < y + h && yy < H; yy++)
    for (int k = 0; k < 20; k++)
      for (int side = left ? 0 : 1; side < 2; side++) {
        int xx = side ? x + maxW - 1 - k : x + k;
        if (xx < 0 || xx >= W)
          continue;
        u8 *p = g_hud + (yy * W + xx) * 4;
        u32 m = kM[k];
        p[0] = (u8)(p[0] * m >> 8), p[1] = (u8)(p[1] * m >> 8), p[2] = (u8)(p[2] * m >> 8);
      }
}
int textFit(const Font &f, int x, int y, const char *s, Rgb c, int maxW) {
  int w = textWidth(f, s);
  if (!maxW || w <= maxW)
    return text(f, x, y, s, c);
  const int gap = 40;
  int off = scrollOff(strHash(2166136261u, s), w);
  int l = g_clipL, r = g_clipR;
  g_clipL = x;
  g_clipR = x + maxW;
  text(f, x - off, y, s, c);
  if (x - off + w + gap < x + maxW)
    text(f, x - off + w + gap, y, s, c);
  g_clipL = l;
  g_clipR = r;
  const int up = g_tz > 16 ? 7 : 0;  // larger letters' rows run into the one above: not its foot
  endsFade(x, y + up, maxW, ((int)f.height * g_tz >> 4) - up, off != 0);
  return maxW;
}
void textCentre(const Font &f, int cx, int y, const char *s, Rgb c, int maxW) {
  int w = textWidth(f, s);
  if (w > maxW)
    w = maxW;
  textFit(f, cx - w / 2, y, s, c, maxW);
}

// ---- the screens ------------------------------------------------------------------------------------------------------------------
// G30-3.10, the safe area (the driver's photos of G30-3.9): the HUD shows rows 4.., and from about row 123 down the car's own speed
// line runs through the picture (the song and the date there were hidden). So: a top line 4..20, the middle 22..107, a bottom line
// 108..122, nothing below.
// v1.2 (the driver's photo of v1.1's test mark): the red speed line stays at about row 155 and curves up only at the right edge, so
// the safe area goes down to row 148, and the song can have a line of its own there (rows 121..148, x 12..255).
const int kMidTop = 22, kLineY = 108, kSafeBottom = 148, kLeft = 7, kRight = 270;
const int kSongY = 121, kSongL = 12, kSongR = 255;

// the civil date from the seconds since 1970-01-01 (Howard Hinnant's days_from_civil, inverted), divisions by constants only
void civilDate(u32 t, u32 &y, u32 &m, u32 &d) {
  u32 days = t / 86400;
  u32 z = days + 719468, era = z / 146097, doe = z - era * 146097;
  u32 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  u32 doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = yoe + era * 400 + (m <= 2 ? 1 : 0);
}
#include "nexthudlang.h"  // v2.0: the HUD in English
// v2.0.2-test39 (issue #36: "the time is Korea's"): the car's own clock (CDS vehicle.time, every 5 s): how far it is from the head unit's UTC, kept
// for the next start. It may count to 12 without telling the half: then the half that fits the longitude
alignas(8) int g_clkOff = 0, g_clkCand = 0;
alignas(8) bool g_clkOk = false, g_clkRead = false, g_clkCandOk = false;
void clockLoad() {
  if (g_clkRead)
    return;
  g_clkRead = true;
  alignas(8) static char v[24];
  alignas(8) char p[96];
  snprintf(p, sizeof p, "%s/nexthud_clock_off", kCfgDirs[0]);
  if (readFile(p, v, sizeof v) > 0)
    g_clkOff = toInt(v), g_clkOk = g_clkOff > -54000 && g_clkOff < 54000;
}
void clockTake(const int *c) {  // year, month, day, hour, minute, second, longitude (999 none)
  if (c[0] < 2020 || c[0] > 2099 || c[1] < 1 || c[1] > 12 || c[2] < 1 || c[2] > 31 || c[3] < 0 || c[3] > 24 || c[4] < 0 || c[4] > 59 || c[5] > 60)
    return;
  clockLoad();
  const int y = c[1] <= 2 ? c[0] - 1 : c[0], m = c[1] > 2 ? c[1] - 3 : c[1] + 9;  // days_from_civil
  const u32 yoe = (u32)(y - 2000), days = 10957u + 60u - 0u + yoe * 365u + yoe / 4u - yoe / 100u + yoe / 400u + (u32)(153 * m + 2) / 5u + (u32)c[2] - 1u;
  int d = (int)(days * 86400u + (u32)c[3] * 3600u + (u32)c[4] * 60u + (u32)(c[5] < 0 ? 0 : c[5]) - epochSec());
  int lon = c[6];
  if (lon > 180 && g_st.lon)
    lon = g_st.lon / 100000;
  if (d > -100000 && d < 100000 && lon >= -180 && lon <= 180) {
    const int e = d - lon * 240;  // the sun's time there
    d += e > 21600 ? -43200 : e < -21600 ? 43200 : 0;
  }
  if (d < -54000 || d > 54000)  // the head unit's UTC is not set: as before
    return;
  const int far = d - g_clkOff, near = d - g_clkCand;
  const bool twice = g_clkCandOk && near < 4 && near > -4;
  g_clkCand = d, g_clkCandOk = true;
  if (!twice || (g_clkOk && far <= 20 && far >= -20))
    return;
  g_clkOff = d, g_clkOk = true;
  alignas(8) char p[96], v[24], l[120];
  snprintf(p, sizeof p, "%s/nexthud_clock_off", kCfgDirs[0]);
  snprintf(v, sizeof v, "%d\n", d);
  writeFile(p, v);
  snprintf(l, sizeof l, "the car's clock: %d-%d-%d %d:%d:%d, longitude %d: %d s from UTC", c[0], c[1], c[2], c[3], c[4], c[5], c[6], d);
  logLine(l);
}
u32 localSec() {
  clockLoad();
  return epochSec() + (g_clkOk ? (u32)g_clkOff : cfgNum("kombi_clock_utc", 9, 14) * 3600);
}
void timeText(char *tm, u32 cap, u32 min, bool us) {  // min: minutes of the day
  if (us) {  // v2.0.2 (issue #36): 9:23 AM, 12:10 AM, 2:05 PM
    const u32 h = min / 60, h12 = h % 12;
    snprintf(tm, cap, "%u:%02u %s", h12 ? h12 : 12, min % 60, h < 12 ? "AM" : "PM");
  } else
    snprintf(tm, cap, "%02u:%02u", min / 60, min % 60);
}
// the local date and time (the plugin's own clock setting, kombi_clock_utc, rgkombi.cpp): "12.16 (수)", "17:11"
void dateTime(char *date, u32 dcap, char *tm, u32 tcap, bool log = false) {  // log: for a log, never the US way
  u32 t = log ? epochSec() + cfgNum("kombi_clock_utc", 9, 14) * 3600 : localSec();
  u32 days = t / 86400, sec = t % 86400;
  u32 y, m, d;
  civilDate(t, y, m, d);
  alignas(8) static const char *const kDayE[7] = { "Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed" };
  alignas(8) static const char *const kMon[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  alignas(8) static const char *const kDay[7] = { "목", "금", "토", "일", "월", "화", "수" };  // 1970-01-01 was a Thursday
  // v1.7.7 (the driver): the info letters normal: 2026.12.16.(수), large: 26.12.16.(수)
  if (g_dateUs && !log)  // v2.0.2 (issue #36): 12/30/2026; large 12/30/26
    snprintf(date, dcap, g_infoBig ? "%02u/%02u/%02u" : "%02u/%02u/%u", m, d, g_infoBig ? y % 100 : y);
  else if (g_en)  // v2.0: "Mon 28 Dec 2026"; large without the year
    snprintf(date, dcap, g_infoBig ? "%s %u %s" : "%s %u %s %u", kDayE[days % 7], d, kMon[(m ? m - 1 : 0) % 12], y);
  else
  snprintf(date, dcap, g_infoBig ? "%02u.%u.%u.(%s)" : "%u.%u.%u.(%s)", g_infoBig ? y % 100 : y, m, d, kDay[days % 7]);
  timeText(tm, tcap, sec / 60, g_dateUs && !log);
}

// v2.0.2-test53 (issue #40): when we arrive: the car's own clock and the time the iPhone says is left; the minute shown changes only once it is 20 s
// into another one (it went to and fro). false: not told
bool etaText(const State &st, char *t, u32 cap) {
  alignas(8) static u32 shown = 0;  // minutes since 1970, local
  if (!st.have || st.leftS <= 0)
    return shown = 0, false;
  const u32 e = localSec() + (u32)st.leftS, m = e / 60;
  if (!shown || (m != shown && (e >= shown * 60 + 80 || e + 20 < shown * 60)))
    shown = m;
  timeText(t, cap, shown % 1440, g_dateUs);
  return true;
}
// v1.7: the info lines. Seven items, each on the top line (under the car; top right during a route), the bottom line (under it;
// under the route) or off (the menu's "Top line info" / "Bottom line info" pages); each line shows its items in turn every 4 s or
// joined in one line that scrolls on (its colours kept).
enum { kItDate, kItTime, kItSong, kItArtist, kItPlace, kItDrive, kItDist, kItN };
alignas(8) static const char *const kItFile[kItN] = { "nexthud_line_date",  "nexthud_line_time",  "nexthud_line_song", "nexthud_line_artist",
                                                      "nexthud_line_place", "nexthud_line_drive", "nexthud_line_dist" };
alignas(8) static const u8 kItDef[kItN] = { 1, 1, 2, 2, 1, 1, 1 };  // the date, the time, the place and the drive on top; the song below
struct Info {
  u8 line[kItN];       // v1.7: 0 off, 1 the top line, 2 the bottom line
  u8 mode[2];          // v1.7: the top / bottom line: 0 in turn, 1 joined and scrolling
  bool side, wheels;   // v1.0: the side view, its wheels turning (v2.9: one menu page, "인트로")
  bool rear, turnRear; // v3.5: the rear view (its lamps, the brake); the front car turns to its rear for the turn signal
  bool close;          // v3.34: the car picture's close-up (정면 + 클로즈업, 뒷모습 + 클로즈업)
  u8 gearLine;         // v2.9: the gear row on 0 off, 1 the top line, 2 the bottom line; v3.3: 3 a column left (also during a route)
  u8 theme;            // nexthud_theme: 0 basic, 7 the close-up, 8 M TrackView (drawn on the basic theme's rules: 0 here)
  u32 wheel;           // the wheels' frame (run() turns it with the car's speed)
  const char *placeName;  // run(): the place found (nullptr: none yet)
  u32 driveMin, distM;    // run(): minutes since the head unit started, metres driven
  // v2.1: during a route its own items: the street, what is left of the route and the seven, each top (right of the distance), bottom
  // (under the route) or off; and the two lines' modes (until v2.0 the no-route lines' items, with "top line info during a route")
  u8 rline[9];
  u8 rmode[2];
  u8 gearR;  // v1.7.3-test4: gearLine for a route: its own bottom line the gear alone (2)
  u8 rg;     // v1.7.4: a route's gauge (kRg*)
  u8 speedSrc;  // v2.1: the speed warning from 0 the car (its own warning box, read), 1 the police's cameras, 2 the car's, else the cameras
  bool learn;   // v2.1: where the car's warnings come, kept (nexthud_learned) and used with the cameras
  bool mback;  // the M light theme
  bool hz;     // v2.1: the M line (mback too)
  bool routeM;
  bool gauges;  // the Sport screen's gauges in every drive mode (nexthud_gauges)
  bool drive;  // v1.8: the drive view theme
  bool mtv, routeHide;  // v1.1 beta: the M TrackView theme; the route not shown (nexthud_route_style 9)
  u8 nearMode;  // v1.1 beta: the distance screen from the sensors: 0 automatic (v1.7.7: driving forward too), 1 in R only, 2 off (R still shows the reverse view)
  bool mtvBottom;  // v1.3 beta: M TrackView's gauge at the bottom (nexthud_mtv_gauge 1)
  bool songOnce;     // v3.14: the song only for 5 s after it changes (nexthud_song_once)
  u8 routeArrow;     // v3.37: 0 the carpet, 1 floating darts, 2 the cards' screen, 255 none kept (the carpet)
  bool legacyRoute;  // v2.9: route guidance as the flat maneuver arrow (the "기존 경로 안내") instead of the AR road
};
enum { kRtStreet, kRtRem };  // rline[0], [1]; rline[2 ..] as kIt*
alignas(8) static const char *const kRtFile[9] = { "nexthud_rline_street", "nexthud_rline_rem",   "nexthud_rline_date",
                                                   "nexthud_rline_time",   "nexthud_rline_song",  "nexthud_rline_artist",
                                                   "nexthud_rline_place",  "nexthud_rline_drive", "nexthud_rline_dist" };
alignas(8) static const u8 kRtDef[9] = { 1, 0, 0, 0, 2, 2, 0, 0, 0 };  // the street on top, the song under the route (as v2.0's defaults)
// the items of a line now (line 1 top, 2 bottom): their texts and colours; first: one more item before them (the route's street,
// white), last: one more after (what is left of the route); their count
alignas(8) static char g_itText[10][200];
alignas(8) bool g_songVisible = true;  // v3.14: false: the song is hidden (shown only 5 s after it changes)
alignas(8) u32 g_songUntil = 0, g_songKey = 0;
alignas(8) static Rgb g_itCol[10];
alignas(8) static u8 g_itDate[16];  // v1.7.7: 1 the date: made smaller where it does not fit (it scrolled, both ends cut)
// the info lines in the M colours (with the M light theme; during a route with its M colours): the place and the drive light blue, the
// song the M blue made lighter (the true one is too dark for letters)
Rgb mtvInfoCol(Rgb plain, bool song);  // nexthudmtv.h
u32 lineItemsCfg(const State &st, const Info &in, const u8 *cfg, int line, const char *first, const char *last) {
  alignas(8) static char dt[32], tm[16];
  u32 n = 0;
  for (int i = 0; i < 16; i++)
    g_itDate[i] = 0;
  bool playing = st.play == 1 || st.play == 3 || st.play == 4 || st.play == 255;
  if (first && first[0])
    snprintf(g_itText[n], sizeof g_itText[0], "%s", first), g_itName[n] = 1, g_itCol[n++] = kWhite;
  if (cfg[kItDate] == line || cfg[kItTime] == line)
    dateTime(dt, sizeof dt, tm, sizeof tm);
  const bool mCol = cfg == in.line ? g_mbLight : in.routeM;
  alignas(8) static const Rgb kMSky = { 58, 176, 255 }, kMBlue = { 122, 142, 255 };
  const Rgb cInfo = mCol ? kMSky : in.mtv && cfg == in.line ? mtvInfoCol(kCyan, false) : kCyan, cSong = mCol ? kMBlue : in.mtv && cfg == in.line ? mtvInfoCol(kAmber, true) : kAmber;
  bool songHere = cfg[kItSong] == line && playing && st.song[0] && g_songVisible;
  for (int it = 0; it < kItN; it++) {
    if (cfg[it] != line)
      continue;
    char *d = g_itText[n];
    const u32 cap = sizeof g_itText[0];
    Rgb c = cInfo;
    if (it == kItDate)
      snprintf(d, cap, "%s", dt), c = kWhite;
    else if (it == kItTime)
      snprintf(d, cap, "%s", tm), c = kWhite;
    else if (it == kItSong) {
      if (!songHere)
        continue;
      snprintf(d, cap, "♪ %s", st.song), c = cSong;
    } else if (it == kItArtist) {
      if (!playing || !st.artist[0] || !g_songVisible)
        continue;
      snprintf(d, cap, songHere ? "%s" : "♪ %s", st.artist), c = cSong;  // after the song on its line: no second note
    } else if (it == kItPlace) {
      if (!in.placeName || g_en)  // v2.0: the names are Korean
        continue;
      snprintf(d, cap, "%s", in.placeName);
    } else if (it == kItDrive)
      snprintf(d, cap, tr("주행시간 %u:%02u"), in.driveMin / 60, in.driveMin % 60);
    else
      if (g_us) {  // v2.0.2
        const u32 mi10 = in.distM < 400000000u ? (in.distM * 10 + 804) / 1609 : 0;
        snprintf(d, cap, tr("주행거리 %u.%umi"), mi10 / 10, mi10 % 10);
      } else
      snprintf(d, cap, tr("주행거리 %u.%ukm"), in.distM / 1000, in.distM / 100 % 10);
    g_itName[n] = it == kItPlace;
    g_itDate[n] = it == kItDate;
    g_itCol[n++] = c;
  }
  if (last && last[0] && n < 10)
    snprintf(g_itText[n], sizeof g_itText[0], "%s", last), g_itName[n] = 1, g_itCol[n++] = mCol ? kMSky : kAmber;
  return n;
}
u32 lineItems(const State &st, const Info &in, int line, const char *first, const char *last) {
  return lineItemsCfg(st, in, in.line, line, first, last);
}
// v2.1: a route's line (1 top, 2 bottom): the street first and what is left last where they are set to be
u32 routeItems(const State &st, const Info &in, int line, const char *street, const char *rem) {
  return lineItemsCfg(st, in, in.rline + 2, line, in.rline[kRtStreet] == line ? street : nullptr, in.rline[kRtRem] == line ? rem : nullptr);
}
// a line's items in the box x .. x + maxW at row y (align 0 centred, 1 to the right): in turn (one every 4 s, a long one scrolling
// on its own) or joined with " · " and scrolling as one when too long. key: what keeps the scroll going while the line's texts change
// (the clock): the song and the place, not the time
// v1.7.3-test3 (the driver: "the place and the junction are not the same size", "run together, all take the small one"): each item has the
// size chosen for its kind, in turn and joined alike, all on one foot
alignas(8) bool g_itOver = false;  // v1.7.7 / v1.8-test22: the line drawn last was longer than its box (it scrolls or is cut): M TrackView fades only such a line's ends
void drawItems(u32 n, int mode, int x, int maxW, int y, int align, u32 key, u32 now) {
  g_itOver = false;
  if (!n)
    return;
  rowBox(x, maxW, y);
  const int low = y >= 100 ? 3 : 0;  // the lowest row: its y and g off the screen's foot
  if (!mode || n == 1) {
    u32 slot = now / 4000, i = slot - (u32)hud::udiv((int)slot, (int)n) * n;  // slot mod n (no division by a variable)
    const char *t = g_itText[i];
    int tz = itemTz(i);
    g_tz = tz;
    int w = textWidth(kSmall, t);
    while (w > maxW && tz > (g_itDate[i] ? 12 : g_itName[i] ? 16 : 13))  // v1.8-test22, v1.7.7: a little too wide: a little smaller, all of it
      g_tz = --tz, w = textWidth(kSmall, t);
    g_itOver = w > maxW;
    w = w > maxW ? maxW : w;
    textFit(kSmall, align == 2 ? x : align ? x + maxW - w : x + (maxW - w) / 2, tz > 16 ? tzY(y, tz) - low : tz < 16 ? tzY(y, tz) : y, t, g_itCol[i], maxW);
    g_tz = 16;
    return;
  }
  const char *sep = " · ";
  int sw = textWidth(kSmall, sep), w = 0, top = 16;
  for (u32 i = 0; i < n; i++) {
    g_tz = itemTz(i);
    top = g_tz > top ? g_tz : top;
    w += textWidth(kSmall, g_itText[i]) + (i ? sw : 0);
  }
  g_tz = 16;
  const int foot = top > 16 ? y - low : y;
  int l = g_clipL, r = g_clipR;
  g_clipL = x;
  g_clipR = x + maxW;
  int x0 = align == 2 ? x : align ? x + maxW - w : x + (maxW - w) / 2, rounds = 1;
  bool moved = false;
  g_itOver = w > maxW;
  if (w > maxW) {
    g_itOver = true;
    int so = scrollOff(key, w);
    x0 = x - so;
    moved = so > 0;
    rounds = 2;  // and again after a 40 px gap
  }
  for (int k = 0; k < rounds; k++) {
    int px = x0 + k * (w + 40);
    for (u32 i = 0; i < n && px < x + maxW; i++) {
      if (i)
        px += text(kSmall, px, foot, sep, kGrey);
      g_tz = itemTz(i);
      px += text(kSmall, px, tzY(foot, g_tz), g_itText[i], g_itCol[i]);
      g_tz = 16;
    }
  }
  g_clipL = l;
  g_clipR = r;
  if (rounds == 2) {  // v1.5
    g_tz = top;
    const int cut = top > 16 || y == 25 ? 7 : 0;  // v1.8: the drive view's second line: the first one's feet are over it
    endsFade(x, tzY(foot, top) + cut, maxW, ((int)kSmall.height * top >> 4) - cut, moved);
    g_tz = 16;
  }
}
u32 lineKey(const State &st, const Info &in, int line) {
  u32 h = strHash(2166136261u + (u32)line, st.song);
  h = strHash(h, st.artist);
  return in.placeName ? strHash(h, in.placeName) : h;
}
// v1.0 no route (made larger after the first drive: 13 px text and a 104 px car were too small in the HUD): the car large (140 px from
// the front, rows 2..90; 233 px from the side), and under it one line in 20 px text (rows 92..121): first "<name>님 안전운전하세요."
// alone for 4 s, then in turn every 4 s the chosen ones of: the date and the time, the song and the artist (while playing), the
// place, the drive time, the distance.
const int kCarY = 2, kCarBottom = 90, kInfoY = 92;

// v2.9: a P R N D gear row centred in [x, x+maxW] at row y; the current gear bright cyan, the rest grey. A manual number (D2) after D.
// Shown on the top or bottom info line when the menu puts the gear there (g_gear is '-' until a gear source gives it)
// v3.79 (the driver: "the gear: not S, only M"): M in D's place while manual is known. The car's values never tell S or M (the
// 2026-12-19 tests); M shows itself only by a gear change at a standstill (D stays in 1st when stopped, M changes with + / -): from such
// a change until P, R or N, or 1st again at a standstill for 3 s
alignas(8) bool g_manual = false;
// v1.7: with the gear lever's gate known (nexthudcds.h g_lever): D in the automatic gate, S in the M/S gate, M there once + or - changed
// the gear (at a standstill, or caught pressed); unknown: as before, D or M
extern int g_lever, g_leverTaps;
char driveLetter() { return g_manual ? 'M' : g_lever == 1 ? 'S' : 'D'; }
char gearLetter() { return g_gear == 'D' || (g_gear >= '1' && g_gear <= '8') ? driveLetter() : g_gear; }
const char *const *gearLetters() {
  alignas(8) static const char *const gD[4] = { "P", "R", "N", "D" }, *const gM[4] = { "P", "R", "N", "M" }, *const gS[4] = { "P", "R", "N", "S" };
  const bool dr = g_gear == 'D' || (g_gear >= '1' && g_gear <= '8');
  const char l = driveLetter();
  return !dr || l == 'D' ? gD : l == 'M' ? gM : gS;
}
void drawGearRow(int x, int maxW, int y) {
  const char *const *g = gearLetters();
  bool digit = g_gear >= '1' && g_gear <= '8';
  const int gap = 14;
  int total = 0;
  for (int i = 0; i < 4; i++)
    total += textWidth(kSmall, g[i]) + (i ? gap : 0);
  if (digit)
    total += textWidth(kSmall, "8") + 2;
  int px = x + (maxW - total) / 2;
  for (int i = 0; i < 4; i++) {
    bool on = i == 3 ? digit || g_gear == 'D' : g_gear == g[i][0];
    px += text(kSmall, px, y, g[i], on ? kCyan : kGrey);
    if (digit && i == 3) {
      alignas(8) char d[2] = { g_gear, 0 };
      px += 2 + text(kSmall, px, y, d, kCyan);
    }
    px += gap;
  }
}
// v3.3: the gear as a column, P R N D top to bottom from row y at x (the current one bright, D with its number: D3), dy rows apart
void drawGearCol(int x, int y, int dy) {
  const char *const *g = gearLetters();
  bool digit = g_gear >= '1' && g_gear <= '8';
  // v3.22: a black plate behind it first: on the HUD black is no light, so whatever was drawn there (the road, the picture) goes and
  // the letters stand clear (the driver: the column was lost in the picture)
  alignas(8) const Rgb black = { 0, 0, 0 };
  for (int yy = y + 2; yy < y + 3 * dy + 26; yy++)
    for (int xx = x - 4; xx < x + 20; xx++)
      blend(xx, yy, black, 16);
  for (int i = 0; i < 4; i++) {
    bool on = i == 3 ? digit || g_gear == 'D' : g_gear == g[i][0];
    text(kSmall, x, y + i * dy, g[i], on ? kCyan : kGrey);  // v3.5: D alone in the column (no gear number)
  }
}

// v1.2, "the song on its own line": the song alone on a line under the date (rows 121..148, clear of the car's red speed line), the
// car as large as without it; the date and the rest in turn under the car.
void boxFill(int x0, int y0, int x1, int y1, Rgb c, u32 a);
// v3.37 (the driver: "the cards look like borders left undeleted"): a card is a panel: a faint blue glass face, a bright top edge
// fading out to its ends, a cyan bar down its left and a soft rim
void blend256(int x, int y, Rgb c, u32 a);
// v3.11: the drive mode's look (the CDS driving.mode: 2 Comfort, 3 basic, 4 Sport, 5 Sport+, 6 Race, 7 Eco Pro, 8 Eco Pro+,
// 9 Comfort+): cool white (comfort), red (sport), teal (eco)
alignas(8) int g_driveMode = -1;  // nexthudcds.h carRead: the CDS driving.mode, -1 not known
struct ModeLook {
  Rgb a, b, glow;
  const char *name;
};
// v3.34: the drive mode's kind from the car's number: 1 sport (2, 3), 2 eco pro (9), 0 comfort and the rest. v1.7.1: 1 as sport and
// 7, 8 as eco pro: a guess by their places beside those (never seen in a log; they showed no name at all)
inline bool modeAdaptive() { return g_driveMode == 10; }  // v1.7.7: 10 by the log of a car with ADAPTIVE (4, 3, 10, 7; 6 never seen)
inline int modeKind(int m) { return m >= 1 && m <= 3 ? 1 : m >= 7 && m <= 9 ? 2 : 0; }
ModeLook modeLook() {
  int m = g_driveMode;
  alignas(8) const Rgb cA = { 205, 230, 255 }, cB = { 150, 200, 255 }, cG = { 110, 170, 255 };
  alignas(8) const Rgb sA = { 255, 185, 160 }, sB = { 255, 95, 80 }, sG = { 255, 60, 40 };
  alignas(8) const Rgb eA = { 165, 235, 255 }, eB = { 100, 235, 195 }, eG = { 40, 205, 200 };
  // v3.34 (the driver, 2026-12-18: comfort showed SPORT, sport COMFORT, eco COMFORT+); v3.36 by the log of that drive (comfort
  // 4 at the start, then 3, 4, 9, 4 as the driver went through them): 4 comfort, 3 sport, 9 eco pro; 2 sport plus, 5 comfort plus,
  // by its place; v1.7.7: 10 adaptive, 7 eco pro (a log of a car with the ADAPTIVE button)
  int k = modeKind(m);
  if (k == 1)
    return { sA, sB, sG, m == 2 ? "SPORT+" : "SPORT" };
  if (k == 2)
    return { eA, eB, eG, "ECO PRO" };
  return { cA, cB, cG, m == 4 ? "COMFORT" : m == 5 ? "COMFORT+" : m == 10 ? "ADAPTIVE" : "" };
}
void blend256(int x, int y, Rgb c, u32 a);  // below, with the layer
// v3.13: a soft light on the floor under the car (row cy, half width hw px, strength 0..256 at its middle)
// v1.3 beta (the driver: "with the gear column at the side the car is covered"): the car moved right beside the column (its black
// plate cut the close-up's left side): 0, or the shift in px while the column shows (screenIdle sets it; run() clears it each frame); the car's floor light moves with it
alignas(8) int g_carDx = 0;
void floorGlow(int cy, int hw, Rgb c, int strength) {
  if (modeKind(g_driveMode) == 0)  // v1.8: under the real car only a drive mode's colour
    return;
  int hw2 = hw * hw;
  u32 inv = hud::udiv(1u << 20, (u32)hw2);  // 2^20 / hw2: no division by a variable in the loop
  for (int y = cy - 10; y <= cy + 3; y++) {
    int dy = y - cy, fy = 16 - (dy < 0 ? -dy * 16 / 10 : dy * 16 / 3);
    if (fy <= 0)
      continue;
    int cx = W / 2 + g_carDx;  // v1.3 beta: under the car where it is
    for (int x = cx - hw; x < cx + hw; x++) {
      int dx = x - cx, f = hw2 - dx * dx;
      if (f > 0)
        blend256(x, y, c, (u32)(((hud::u64)f * inv >> 12) * (u32)strength >> 8) * (u32)fy >> 4);  // f / hw2 * 256
    }
  }
}
alignas(8) bool g_gearColOn = false;  // v3.22: the gear column is on 
void drawRear(int sig, u32 a16 = 16);  // v3.5: below, with the greeting's pictures
// v3.25 (the driver: "the car further forward, as the sport mode, and backing away as it changes for the turn signal and reverse"):
// the close-up theme (7). The front car comes forward, 1.3 x larger (kClosePic, 182 px, drawn from the driver's drawings at that
// size), its top at row -2, its lower front fading out over rows 68 .. 91 so both info lines keep their place. For the turn signal
// (and the turn to its rear) it backs away to the plain car's size and place (0.4 s) and shows the signal there; after, it comes
// forward again. Reverse: it backs away first (playCloseBack), then turns up to the top view as before. g_closeK 0 back .. 256 close.
// v3.26 (the driver chose it from the drafts): 1.7 x (238 px), its top at row -24, and the info lines 10 px higher (rows 82 and
// 111) while it is close: car and lines rise together as it comes forward and sink back as it backs away (g_closeUp)
alignas(8) int g_closeK = 0;
alignas(8) u32 g_closeT = 0;
alignas(8) int g_closeUp = 0;  // px the info lines rise now: 0 .. 10
alignas(8) u32 g_smoothUntil = 0;  // v3.26: 40 ms frames while the close-up car moves (80 ms looked steppy: 20 px a frame)
extern u32 g_fastUntil;
void pictureScaled(const Pic &pc, int cx, int bottom, int dw, int tintMode, Rgb tint, bool mirror);
// v3.34 (the driver: "the close-up belongs to the car picture, not the theme"; "the rear close-up enlarged as the front"; "in that
// state the colour changes with the drive mode"): g_closeOn from the car picture (정면 + 클로즈업, 뒷모습 + 클로즈업), any theme but
// AR (its bumper). The rear one grows from the rear drawing to kCloseRearPic (1.7 x, 151 rows) as the front does and keeps its
// lamps (tail, brake, the turn signal) close: it backs away only for reverse. The car in the drive mode's colour (comfort pale
// blue, sport red, eco teal; its lamps keep theirs), easing into a new mode's in about half a second, its light on the floor too.
alignas(8) bool g_closeOn = false;
alignas(8) bool g_closeRear = false;  // the rear close-up (the car picture 뒷모습 + 클로즈업)
alignas(8) Rgb g_closeTint = { 205, 230, 255 };
alignas(8) Rgb g_swOld = { 238, 242, 248 };  // v3.38: the colour sweep: the old colour outside its edge, on while g_swOn
alignas(8) u32 g_swT = 0;
alignas(8) int g_swX = 0;  // v3.44: the new colour's reach from the middle (px), both ways
alignas(8) bool g_swOn = false;
// v3.44 (the driver: "the colour change on a drive mode change more premium"): the new colour opens out from the car's middle to both
// sides (1.4 s, eased in and out), its edge a soft 48 px blend with a fine glint of light along it, while the car's halo swells and
// settles; the old colour stays outside the edge. sx: the pixel's column, R: the reach, v: the line's brightness
inline Rgb sweepMix(int sx, Rgb nw, Rgb old, int R, u32 v) {
  nw = flowAt(nw, sx), old = flowAt(old, sx);
  int d = sx - W / 2;
  d = d < 0 ? -d : d;
  int f = R - d;
  Rgb t = nw;
  if (f <= -24)
    t = old;
  else if (f < 24) {
    u32 k = (u32)(f + 24) * 16 / 3;  // 0 .. 256 over the 48 px
    t = { (u8)((old.r * (256 - k) + nw.r * k) >> 8), (u8)((old.g * (256 - k) + nw.g * k) >> 8), (u8)((old.b * (256 - k) + nw.b * k) >> 8) };
  }
  Rgb m = metalTint(t, v);
  int af = f < 0 ? -f : f;
  if (af < 10) {
    u32 w = (u32)(10 - af) * 14;  // up to 140 of 256 towards white
    m = { (u8)(m.r + ((255 - m.r) * w >> 8)), (u8)(m.g + ((255 - m.g) * w >> 8)), (u8)(m.b + ((255 - m.b) * w >> 8)) };
  }
  return m;
}
void pictureSweep(const Pic &pc, int x0, int y0, Rgb nw, Rgb old, int R) {
  for (u32 y = 0; y < pc.h; y++)
    for (u32 x = 0; x < pc.w; x++) {
      u32 i = picIdx(pc, x, y);
      if (!i)
        continue;
      const u8 *c = pc.pal + i * 4;  // b, g, r
      if (isLamp(c)) {
        blend(x0 + (int)x, y0 + (int)y, lampCol(c), 16);
        continue;
      }
      u32 v = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
      blend(x0 + (int)x, y0 + (int)y, sweepMix(x0 + (int)x, nw, old, R, v), 16);
    }
}
inline int sweepReach(u32 el) {  // eased 0 .. 1400 ms -> -24 .. the half width + 48
  u32 t = el * 256 / 1400;
  t = t > 256 ? 256 : t;
  u32 e = t * t * (768 - 2 * t) >> 16;
  return -24 + (int)(e * (u32)(W / 2 + 72) >> 8);
}
extern u32 g_smoothUntil;
ModeLook modeLook();
Rgb closeTint(u32 now) {  // the drive mode's colour, eased
  // v3.37 (the driver): comfort white, eco blue, sport red
  // v3.38 (the driver: "sport and eco in richer colours, the same tones"): sport a deep ruby red, eco a sapphire blue, drawn as metal
  // (g_metal: the bright lines go towards white, a sheen)
  alignas(8) static const Rgb kCT[3] = { { 238, 242, 248 }, { 236, 96, 112 }, { 120, 198, 255 } };  // v3.44: sport kSportRed; v3.47: softer; eco sky blue (kSkyBlue, the driver: "sky blue, not blue")
  Rgb t = modeAdaptive() ? kAdapt : kCT[modeKind(g_driveMode)];
  Rgb &c = g_closeTint;
  // v3.38 (the driver: "the colour should change elegantly"): a new mode's colour sweeps across the car from the left in 1.2 s, a
  // soft band of light at its edge (pictureScaled's metal: g_sw*), instead of the whole car fading at once
  alignas(8) static bool init = false;
  alignas(8) static bool known = false;
  if (!init || (!known && g_driveMode >= 0)) {  // v3.80: and at once when the mode first becomes known (no sweep from white)
    init = true;
    known = g_driveMode >= 0;
    c = t;
  }
  if (c.r != t.r || c.g != t.g || c.b != t.b) {
    g_swOld = c, g_swT = now ? now : 1;
    c = t;
  }
  u32 el = g_swT ? now - g_swT : 99999u;
  g_swOn = el < 1400;
  if (g_swOn) {
    g_swX = sweepReach(el);
    g_fastUntil = g_smoothUntil = now + 200;
  }
  g_tint = c;  // v3.38: the turn round, backing away and the rear in the same colour (tinted, g_tintOn in the close-up theme)
  return c;
}
// v3.37 (the driver: "once it has come and stopped, the headlights"): when the front close-up arrives, its headlights flash twice
// (lit 0 .. 180 and 380 .. 560 ms) with a bloom round each lamp and a streak of light across, then the glow fades out by 1.6 s
alignas(8) u32 g_closeFlashT = 0;
alignas(8) bool g_metal = false;  // v3.38: pictureScaled's tint as metal (the close-up car)
// v3.55 (the driver: "the headlights' effect, classier"): a flash with a shape in time and in space. In time: each pulse comes on in
// 60 ms (eased), holds 120 ms and dies away over 300 ms (squared), two pulses 500 ms apart, then a faint afterglow to 1.6 s (was: on /
// off in steps). In space: each lamp an LED's light, wider than tall as the G30's lamps: a cool blue haze, a white-blue glow, a white
// core, and one fine anamorphic streak across both lamps (thinning to its ends), all by the flash's strength
u32 flashPulse(int t) {
  if (t < 0 || t >= 480)
    return 0;
  if (t < 60) {
    u32 r = (u32)(60 - t) * 256 / 60;
    return 256 - (r * r >> 8);
  }
  if (t < 180)
    return 256;
  u32 r = (u32)(480 - t) * 256 / 300;
  return r * r >> 8;
}
u32 flashEnv(u32 ft) {
  if (ft >= 1600)
    return 0;
  u32 a = flashPulse((int)ft - 100), b = flashPulse((int)ft - 600);
  u32 p = a > b ? a : b;
  u32 g = ft < 100 ? 0 : (1600 - ft) * 256 / 1500;
  g = (g * g >> 8) * 60 >> 8;  // the afterglow, up to 60
  return p > g ? p : g;
}
void lampEllipse(int cx, int cy, int rx, int ry, Rgb c, u32 a256, int yMax, bool soft = false) {
  if (rx < 1 || ry < 1 || !a256)
    return;
  u32 ix = hud::udiv(1u << 16, (u32)(rx * rx)), iy = hud::udiv(1u << 16, (u32)(ry * ry));
  for (int y = cy - ry; y <= cy + ry && y < yMax; y++)
    for (int x = cx - rx; x <= cx + rx; x++) {
      u32 d = ((u32)((x - cx) * (x - cx)) * ix + (u32)((y - cy) * (y - cy)) * iy) >> 8;  // 0 .. 256 at the rim
      if (d >= 256)
        continue;
      u32 f = 256 - d;
      blend256(x, y, c, a256 * (soft ? f : f * f >> 8) >> 8);  // soft: falling off straight (a wide haze)
    }
}
// v3.55: the lamps' own LED lines lit: inside each lamp's ellipse the drawing's lines turn white-blue and brighter by e (the unlit
// picture is drawn: its lamp contours, not the lit picture's filled blobs and drawn rays)
void lampLines(int cx, int lx, int ly, int rx, int ry, u32 e, int yMax, bool one = false, int red = 0) {  // one: only the lamp at cx (v3.56); red 1 red, 2 light sky blue (v3.61: green)
  if (!e || rx < 1 || ry < 1)
    return;
  u32 ix = hud::udiv(1u << 16, (u32)(rx * rx)), iy = hud::udiv(1u << 16, (u32)(ry * ry));
  for (int sd = -1; sd <= 1; sd += one ? 4 : 2) {
    int x0 = cx + sd * lx;
    for (int y = ly - ry; y <= ly + ry && y < yMax; y++) {
      if (y < 0)
        continue;
      for (int x = x0 - rx; x <= x0 + rx; x++) {
        if (x < 7 || x > 269)
          continue;
        u32 d = ((u32)((x - x0) * (x - x0)) * ix + (u32)((y - ly) * (y - ly)) * iy) >> 8;
        if (d >= 256)
          continue;
        u8 *p = g_hud + (y * W + x) * 4;
        u32 l = p[0] > p[1] ? p[0] : p[1];
        l = l > p[2] ? l : p[2];
        if (l < 40)
          continue;
        u32 v = l * 3 >> 1;
        v = v > 255 ? 255 : v;
        u32 k = e * (256 - (d >> 1)) >> 8;  // a little less towards the ellipse's rim
        u32 cb = red == 1 ? v * 60 >> 8 : v, cg = red == 1 ? v * 50 >> 8 : red == 2 ? v * 208 >> 8 : v * 232 >> 8,
            cr = red == 1 ? v : red == 2 ? v * 104 >> 8 : v * 205 >> 8;  // v3.60: red at a warning; under its limit light sky blue (v3.61: green)
        p[0] = (u8)((p[0] * (256 - k) + cb * k) >> 8);                // b
        p[1] = (u8)((p[1] * (256 - k) + cg * k) >> 8);                // g
        p[2] = (u8)((p[2] * (256 - k) + cr * k) >> 8);                // r
      }
    }
  }
}
// both lamps at (cx -+ lx, ly), sized by s (x256: 256 the close-up's size), strength e (0 .. 256)
// v3.81: a light mask (the G30's own pictures, nexthudart.h FxMask) drawn as light, dw x dh px round (cx, cy), strength a256
void blend256(int x, int y, Rgb c, u32 a);  // below, with the layer
void fxDraw(const FxMask &m, int cx, int cy, int dw, int dh, Rgb c, u32 a256, int yMax = H) {
  if (dw < 2 || dh < 2 || !a256)
    return;
  u32 sx = hud::udiv(m.w << 16, (u32)dw), sy = hud::udiv(m.h << 16, (u32)dh);
  int x0 = cx - dw / 2, y0 = cy - dh / 2;
  for (int dy = 0; dy < dh; dy++) {
    int y = y0 + dy;
    if (y < 0 || y >= H || y > yMax)
      continue;
    const unsigned char *row = m.px + ((u32)dy * sy >> 16) * m.w;
    for (int dx = 0; dx < dw; dx++) {
      int x = x0 + dx;
      if (x < 0 || x >= W)
        continue;
      u32 v = row[(u32)dx * sx >> 16];
      if (v)
        blend256(x, y, c, v * a256 >> 8);
    }
  }
}
void headFlash(int cx, int lx, int ly, int s, u32 e, int yMax, bool floor = true) {
  if (!e)
    return;
  alignas(8) const Rgb haze = { 90, 150, 255 }, led = { 205, 232, 255 }, white = { 255, 255, 255 };
  lampLines(cx, lx, ly, 26 * s >> 8, 11 * s >> 8, e, yMax);
  for (int sd = -1; sd <= 1; sd += 2) {
    int x = cx + sd * lx;
    lampEllipse(x, ly, 40 * s >> 8, 15 * s >> 8, haze, e * 120 >> 8, yMax, true);
    lampEllipse(x, ly, 18 * s >> 8, 7 * s >> 8, led, e * 120 >> 8, yMax, true);
    lampEllipse(x + sd * (8 * s >> 8), ly, (5 * s >> 8) + 1, (2 * s >> 8) + 1, white, e * 230 >> 8, yMax);  // the hot spot, outboard
  }
  // v3.61 (the driver: "a white line at the start"): no streak across the lamps (it read as a line over the picture)
  // v3.81 (the driver chose B and C): the G30's own lens flare on each lamp, and its welcome light carpet on the floor under the car,
  // both with the flash
  alignas(8) const Rgb flare = { 200, 225, 255 }, carpet = { 175, 220, 255 };
  int fw = s * 100 >> 8;
  for (int sd = -1; sd <= 1; sd += 2)
    fxDraw(kFxFlare, cx + sd * lx, ly, fw, fw, flare, e * 210 >> 8);
  if (!floor)  // test8 (the driver): the close-up has no floor in sight: the light carpet read as white lines behind the text
    return;
  int cyc = ly + (s * 73 >> 8) - 2;
  cyc = cyc > 84 ? 84 : cyc;  // above the line of text under the car (row 92), also in the close-up
  int cw = s * 392 >> 8;
  cw = cw > 250 ? 250 : cw;
  fxDraw(kFxCarpet, cx, cyc, cw, (s * 27 >> 8) + 2, carpet, e * 190 >> 8);
}
// v3.56: the headlights on: the LED lines lit and a faint haze, by g_headE (no streak, no hot spot: those are the flash's)
// dimL / dimR (of 256): v3.56 a side's LED dimmed while its turn signal is lit (as the car's own daytime lights do), so the signal reads
void headSteady(int cx, int lx, int ly, int s, u32 e, int yMax, u32 dimL = 256, u32 dimR = 256) {
  int red = g_lampWarn ? (g_lampGreen ? 2 : 1) : 0;  // v3.60: at a speed camera's warning the headlights red (v3.61: green under the limit), blinking, lit even by day
  if (red)
    e = g_lampRed;
  if (!e)
    return;
  alignas(8) const Rgb haze0 = { 90, 150, 255 }, led0 = { 205, 232, 255 }, hazeR = { 255, 40, 40 }, ledR = { 255, 80, 80 }, hazeG = { 60, 170, 255 },
                       ledG = { 130, 215, 255 };
  const Rgb &haze = red == 1 ? hazeR : red == 2 ? hazeG : haze0, &led = red == 1 ? ledR : red == 2 ? ledG : led0;
  for (int sd = -1; sd <= 1; sd += 2) {
    u32 es = e * (sd < 0 ? dimL : dimR) >> 8;
    lampLines(cx + sd * lx, 0, ly, 26 * s >> 8, 11 * s >> 8, es * 220 >> 8, yMax, true, red);
    lampEllipse(cx + sd * lx, ly, 34 * s >> 8, 13 * s >> 8, haze, es * 55 >> 8, yMax, true);
    lampEllipse(cx + sd * lx, ly, 14 * s >> 8, 5 * s >> 8, led, es * 60 >> 8, yMax, true);
  }
}
// v3.56: the front car (unlit picture already drawn at x0, y0, w x h) with its lamps: the headlights and the turn signal (sig picture
// of the same size: its turn lamps over, swept out from the middle)
// v3.62 (the driver: "the rear, clean"): a lamp drawn as a clean shape: its pixels into the layer, then a bright rim (the shape's edge),
// a faint glass inside and a soft glow outside, in its colour at strength e (below, with the layer)
#include "nexthudcar.h"  // v1.8: the real car
void lampLayer(const Pic &pc, int x0, int y0, u32 kinds, int scx, int sr, const Pic *mask);
void layerLamp(Rgb c, u32 e, u32 minPx = 24);
void layerBegin();
alignas(8) const Rgb kLampAmber = { 255, 150, 24 }, kLampRed = { 255, 34, 40 };
void frontLamps(const Pic *sigPic, int x0, int y0, int w, int h, int yMax) {
  int cx = x0 + (w >> 1);
  int sg = sigPic == &kCarSigL140 ? 1 : sigPic == &kCarSigR140 ? 2 : sigPic == &kCarHaz140 ? 3 : 0;
  u32 dim = g_lampWarn ? 256 - (g_blinkE >= 256 ? 256u : g_blinkE) : 256 - (g_blinkE * 200 >> 8);  // v3.68: a warning's red off there
  headSteady(cx, w * 86 >> 8, y0 + h - (h * 124 >> 8), w * 256 / 238, g_headE, yMax, sg & 1 ? dim : 256u, sg & 2 ? dim : 256u);
  if (sigPic && g_blinkE) {  // v3.62: amber, a clean shape
    lampLayer(*sigPic, x0, y0, 2u, cx, (w >> 1) + 2, &kCarOff140);  // v1.1 beta (the driver: "not sequential"): all at once
    layerLamp(kLampAmber, g_blinkE);
  }
}
const Pic *sigPic140(int sig) {
  return sig == 1 ? &kCarSigL140 : sig == 2 ? &kCarSigR140 : sig == 3 ? &kCarHaz140 : 0;
}
// v3.56: the rear car: the tail lights with the headlights (as before), the brake eased over them with a halo, the turn signal swept
void rearLamps(int sig, int x0, int y0) {
  int w = (int)kRearPic[0][0]->w;
  // v3.64 (the driver: "the brake lights came on while driving"): the warning's red no longer on the tail lights (it blinked them
  // red during a speed warning, as the brake): the headlights alone show the warning
  u32 be = g_brakeE;
  // v3.62 (the driver: "the rear, clean"): over the unlit rear car (drawRear) the lamps as clean shapes: the tail lights at 55 % with
  // the headlights, the brake (and the warning) up to full; the turn signal amber, swept out
  u32 tail = g_headE * 140 >> 8;
  u32 red = be > tail ? be : tail;
  if (red) {
    lampLayer(be ? *kRearPic[2][0] : *kRearPic[1][0], x0, y0, 4u, 0, -1, 0);
    layerLamp(kLampRed, red);
  }
  if (sig >= 1 && sig <= 3 && g_blinkE) {
    lampLayer(*kRearPic[0][sig], x0, y0, 2u, x0 + (w >> 1), (w >> 1) + 2, 0);  // v1.1 beta: all at once, as the car
    layerLamp(kLampAmber, g_blinkE);
  }
}
// v1.1 beta (the driver: the close-up's lines changed as it came near, and blurred on the way): its way in drawn at 15 sizes, each
// inked at its own size (nexthudart.h kCloseZ, runs of black and literal pixels): the one nearest the width wanted, unpacked into one
// buffer (kept while the same), drawn scaled the last few pixels
alignas(8) u8 g_zPx[(238 * 152 + 1) / 2];
alignas(8) Pic g_zPic;
alignas(8) int g_zIdx = -1;
const Pic &closeUnpack(int i) {
  if (g_zIdx != i) {
    const PicZ &z = kCloseZ[i];
    u32 n = z.w * z.h, o = 0;
    for (u32 b = 0; b < (n + 1) / 2 && b < sizeof g_zPx; b++)
      g_zPx[b] = 0;
    for (u32 t = 0; t < z.n && o < n;) {
      u32 c = z.rle[t++];
      if (c < 128)
        o += c + 1;
      else {
        u32 L = c - 127;
        for (u32 q = 0; q < L && o < n; q++, o++) {
          u32 v = (z.rle[t + (q >> 1)] >> ((q & 1) * 4)) & 15;
          if (v && (o >> 1) < sizeof g_zPx)
            g_zPx[o >> 1] |= (u8)(o & 1 ? v << 4 : v);
        }
        t += (L + 1) >> 1;
      }
    }
    g_zPic = { z.w, z.h, z.pal, g_zPx };
    g_zIdx = i;
  }
  return g_zPic;
}
const Pic &closeStep(int dw) {
  int best = -1, bd = dw - (int)kCarOff140.w;
  bd = bd < 0 ? -bd : bd;
  int de = (int)kClosePic[0][0]->w - dw;
  de = de < 0 ? -de : de;
  for (int i = 0; i < kCloseZN; i++) {
    int d = (int)kCloseZ[i].w - dw;
    d = d < 0 ? -d : d;
    if (d < bd)
      bd = d, best = i;
  }
  if (de <= bd)
    return *kClosePic[0][0];
  return best < 0 ? kCarOff140 : closeUnpack(best);
}
void drawClose(int k, u32 now) {  // v1.8: near from the start (the driver), its roof in sight; the headlights flash twice as it comes
  (void)k;
  const int sig = g_turnNow && g_blinkLit ? g_turnNow & 3 : 0;
  g_closeUp = 10;
  const u32 ft = g_closeFlashT && !g_closeRear ? now - g_closeFlashT : 99999u;
  if (ft < 1600)
    g_fastUntil = g_smoothUntil = now + 200;
  if (g_closeRear)
    realRear(1, sig, g_carDx);
  else
    realFront(1, sig, flashEnv(ft), g_carDx);
}
void closeCar(u32 now) {
  if (g_closeK < 256 && !g_closeRear)
    g_closeFlashT = now ? now : 1;
  g_closeK = 256;
  g_closeT = now;
  drawClose(g_closeK, now);
}
void sportPanel(u32 now);               // v3.21: below

bool warnOn();                          // v1.5: below
bool warnLine(int x, int w, int y);
// test7: how far right the front car stands: only while the gear column is beside it (not over the sport panel)
bool gaugesOn(const Info &in) { return (in.gauges || modeKind(g_driveMode) == 1) && !warnOn(); }
int carShift(const Info &in) {
  bool col = in.gearLine == 3 && !in.side && !g_dvOn && !gaugesOn(in);
  return col ? (g_closeOn ? 24 : 12) : 0;
}
void wideDraw(const State &st, bool route, bool gear, bool gauges, u32 now);
bool wideNow(bool gauges);
extern bool g_wide;
void luxGear(int x, int right);  // nexthudwide.h
void dvIdle(const State &st, const Info &in, u32 now);  // v1.8: nexthuddrive.h
void dvRoute(const State &st, u32 now, bool known, int turn, int dm, int n, const bool *take, bool gauge);
// v1.7.7 (issue #23: "the car's own HUD turns from blue to red with the lights on"; measured on a driver's photo): in comfort with the
// lights on our blues become the car's red orange, white, yellow, green and red stay. The M colours are their own: as they are
alignas(8) bool g_nightOpt = true;  // nexthud_night: 1 automatic, 0 off
// v2.0.2 (the driver: "it is day, why the night's colours": the headlights on till 08:24, the car itself at day since 08:16): the car's own day and
// night, as it tells CarPlay (nexthud.car "night"); the headlights only until it has
alignas(8) int g_carNight = -1;
bool nightNow() { return g_carNight >= 0 ? g_carNight != 0 : g_lights; }
bool nightOn() { return g_nightOpt && nightNow() && modeKind(g_driveMode) == 0 && !modeAdaptive(); }
// v1.8-test37: view: the drive view: only its letters (the gear, the distance), not the road, the cars and the signs: brown roads, brown
// green boards, and our lane as red as at a warning
alignas(8) u32 g_banSeen = 0;  // v2.0.2-test38: the drive mode's name is there
extern int g_wdA[2];
alignas(8) int g_wdTop[2] = { 37, 37 };  // test49: the wide view's fields begin under the top line's own second row (a camera's distance, large figures)
alignas(8) int g_topX = 66;  // test49: how far right the top line's own letters and arrows go
// test53: the average's own places in the drive view: it was red orange from the middle of its words on only
alignas(8) int g_avgX = 208, g_avgX2 = W;  // where its line, and what is left under it, begin
void nightTone(u32 now, bool view) {
  alignas(8) static int e = 0;
  alignas(8) static u32 last = 0;
  const u32 dt = now - last > 1000u ? 1000u : now - last;
  last = now;
  // v2.1: the M line's too (the driver); a route in the M colours keeps them
  const bool on = nightOn() && (!g_mbLight || g_mHz) && !g_routeM;
  const int was = e;
  e += on ? (int)(dt * 2 / 5) : -(int)(dt * 2 / 5);
  e = e < 0 ? 0 : e > 256 ? 256 : e;
  if (e != was)
    g_fastUntil = now + 200;
  if (!e)
    return;
  for (int i = 0; i < W * H * 4; i += 4) {
    if (view) {
      if (i >= W * (g_wdA[1] ? 132 : 68) * 4)
        break;
      const int y = i / (W * 4), x = i / 4 - y * W;
      if (y < 32 ? x >= g_topX && x < g_avgX : !(y < 52 && x >= g_avgX2) && !(g_wdA[1] && x >= 212) && (x >= 43 || y >= 68 || (g_wdA[0] && y >= 42)))  // test38: the wide view's words too, not its map
        continue;
    }
    u8 *p = g_hud + i;
    const int b = p[0], g = p[1], rr = p[2];
    if (view && b - rr < 50)
      continue;
    int k = b - rr, k2 = 2 * b - g - rr;
    k = k2 < k ? k2 : k;
    if (k <= 6)
      continue;
    k -= 6;
    // k / b, x 256, half as strong again: a light blue is half way there
    int t = (int)hud::udiv((u32)k * 400u, (u32)b);
    t = t > 256 ? 256 : t;
    const int gt = 178 - (t * 70 >> 8), bt = 128 - (t * 70 >> 8);  // a pale blue (the lamps) amber, a full one red orange
    t = (t < 128 ? t * 2 : 256) * e >> 8;
    p[2] = (u8)(rr + ((b - rr) * t >> 8));
    p[1] = (u8)(g + (((b * gt >> 8) - g) * t >> 8));
    p[0] = (u8)(b + (((b * bt >> 8) - b) * t >> 8));
  }
}
void screenIdle(const State &st, const Info &in, u32 now) {
  g_closeUp = 0;
  // v1.3 beta: beside the gear column (x 18 .. 42 with its plate) the front car moves right: 12 px (its mirror clear of the column),
  // the close-up 24 px (its left side no longer under the plate)
  g_carDx = carShift(in);
  const int lx = kLeft + (g_carDx ? g_carDx * 2 + 13 : 0), lw = 2 * (W / 2 + g_carDx - lx);  // test7 (the driver): the lines in the middle under the moved car
  if (g_dvOn) {  // v1.8
    dvIdle(st, in, now);
    wideDraw(st, false, true, gaugesOn(in), now);
    return;
  }
  if (g_mtv) {  // v1.1 beta: M TrackView: the rev band and the gear
    mtvIdle(st, in, now);  // v1.2 beta: and the info lines under it
    return;
  }
  if (g_mbLight) {
    mbeamIdle(st, now);
    g_carSignal = false;  // the M light: the chevrons at the edges, its stripes stay the engine speed
  } else if (g_closeOn) {  // v3.36: the close-up theme: the front close, and the rear close while turned round for the signal
    g_closeRear = g_rotRear;
    closeCar(now);
    g_carSignal = true;
  } else if (in.side) {
    // v2.3: mirrored, facing left as the greeting's car that drove in from the right. The drive-in is a smooth blocking animation
    // (until v1.7.2) at connect / on a menu change, so here the resting car is enough
    const Pic &pc = *kSide[in.wheel & 3];
    pictureA(pc, (W - (int)pc.w) / 2, kCarBottom - 78, true, 16);  // its wheels on row 90
  } else if (in.rear || g_rotRear) {
    // v3.5: the rear car (chosen, or the front car turned round for the turn signal): its turn signal on the side it really is, the
    // tail lights with the headlights, the brake lights with the brake
    drawRear(g_turnNow && g_blinkLit ? g_turnNow : 0);
    g_carSignal = true;
  } else {
    // v3.2: the turn signal on the car itself (the driver's drawings: left, right, hazard), lit / not every 350 ms; with the headlights
    // on, the lit car with the amber over it
    floorGlow(kCarBottom - 1, 90, modeKind(g_driveMode) == 1 ? kSportRedDeep : modeKind(g_driveMode) == 2 ? kSkyBlue : modeAdaptive() ? kAdapt : kCyan, 90);  // v3.13 carpet: a soft cyan floor light (v3.44: red in sport)
    // v3.44: the car red in sport, sky blue in eco pro (v3.47), else its own colour
    realFront(0, g_turnNow && g_blinkLit ? g_turnNow & 3 : 0, 0, g_carDx);
    g_carSignal = true;  // the car shows the turn signal: no arrows at the edges
  }
  // v3.44 (the driver: "in sport, the rpm and the torque in every theme"): the sport panel in the info lines' place
  if (gaugesOn(in)) {  // v1.5: under a warning the lines (the warning's text in them)
    sportPanel(now);
    return;
  }
  // v1.7: the top line under the car (rows 92..121), the bottom line under it (rows 121..148, clear of the car's red speed line)
  // v2.9: the gear row (P R N D) owns the top or bottom line when the menu puts it there (nexthud_gear_line)
  if (in.gearLine == 3)
    drawGearCol(in.side ? 2 : 22, 6, 21);  // v3.3: left of the front car (x 68 ..), over the side view's tail
  if (warnLine(g_carDx ? lx : in.gearLine == 3 ? 44 : 20, g_carDx ? lw : in.gearLine == 3 ? 189 : 237, kInfoY - g_closeUp)) {  // v1.5: the warning in the top line's place
  } else if (in.gearLine == 1)
    drawGearRow(kLeft, kRight - kLeft, kInfoY - g_closeUp);  // v3.26: the close-up's lines rise with the car
  else {
    u32 n = lineItems(st, in, 1, nullptr, nullptr);
    drawItems(n, in.mode[0], g_carDx ? lx : kLeft, g_carDx ? lw : kRight - kLeft, kInfoY - g_closeUp, 0, lineKey(st, in, 1), now);
  }
  if (in.gearLine == 2)
    drawGearRow(kSongL, kSongR - kSongL, kSongY - g_closeUp);
  else {
    u32 n = lineItems(st, in, 2, nullptr, nullptr);
    drawItems(n, in.mode[1], g_carDx ? lx : kSongL, g_carDx ? lw : kSongR - kSongL, kSongY - g_closeUp, 0, lineKey(st, in, 2), now);
  }
}

// v1.0: the place whose boundary holds the point (1e-5 degree in); -1 none. Even-odd crossings, no division. v2.0.3 (issue #35: "only the gu"): the
// eup, myeon and dong
int geoFind(int lat5, int lon5) {
  const int x = lon5 / 10, y = lat5 / 10;  // to 1e-4 degree
  for (u32 r = 0; r < kGeoRings; r++) {
    const GeoRing &g = kGeoRing[r];
    const int px = x - g.x0, py = y - g.y0;
    if (px < 0 || px > g.w || py < 0 || py > g.h)
      continue;
    const signed char *p = kGeoStep + g.off;
    int xj = g.sx, yj = g.sy;
    bool in = false;
    for (u32 i = 1; i <= g.n; i++) {
      const bool last = i == g.n;
      const int xi = last ? g.sx : xj + p[0], yi = last ? g.sy : yj + p[1];
      p += last ? 0 : 2;
      if ((yi > py) != (yj > py)) {
        const long long lhs = (long long)(px - xi) * (yj - yi), rhs = (long long)(xj - xi) * (py - yi);
        if (yj > yi ? lhs < rhs : lhs > rhs)
          in = !in;
      }
      xj = xi, yj = yi;
    }
    if (in)
      return g.region;
  }
  return -1;
}
alignas(8) char g_geoName[80] = "";  // "대구 북구 산격1동"
const char *geoName(int r) {
  if (r < 0)
    return nullptr;
  alignas(8) static int was = -1;
  if (r != was)
    snprintf(g_geoName, sizeof g_geoName, "%s %s", kGeoText + kGeoDong[r].head, kGeoText + kGeoDong[r].name), was = r;
  return g_geoName;
}

// ---- v2.1: the speed warning shown, and the cameras ahead ------------------------------------------------------------------------
// The warning shown (screenRoute's top line and arrow, screenWarning): the car's own warning box (read from the KOMBI link, red as
// until v2.0), or a camera ahead: its limit and how far (amber; red, blinking, over the limit)
struct Warn {
  bool on, red;
  bool bump;  // v2.0.3-test64 (issue #44): a speed bump, not a speed
  bool slip;  // v2.0.3-test66: a slippery stretch ("미끄럼지역"), not a speed
  bool over;  // v1.5: the car itself says "speeding" ("과속주의", no number: see warnPick)
  bool avg;  // test9: the average speed in a section check
  bool car;  // v1.7.5: the car's own warning (its distance g_warnDist)
  int lim;   // a camera's limit (0: the car's warning, its number read from its text)
  int left;  // v2.0.2-test51: metres left of the section check (0: not known)
  char text[96];
  char shortT[48];  // v1.1 beta: the same in fewer letters ("80km/h 단속", "30km/h 보호"), where the line is narrow
};
alignas(8) Warn g_w;
// a point on the road in 1e-5 degree, from (lat, lon) towards (lat2, lon2): metres ahead along the course c (whole degrees) and across
// (no division by a variable: 1e-5 degree of latitude = 1.111 m; of longitude that times cos(latitude))
void aheadOf(int lat, int lon, int c, int lat2, int lon2, int &fwd, int &side) {
  int cosl = hud::isin(90 - lat / 100000);  // x1024
  int dy = (lat2 - lat) * 1111 / 1000, dx = ((lon2 - lon) * 1111 / 1000) * cosl >> 10;
  int sn = hud::isin(c), cs = hud::icos(c);
  fwd = (dx * sn + dy * cs) >> 10;
  side = (dx * cs - dy * sn) >> 10;
}
// the police's camera ahead of the car: within 500 m along the course, at most 30 m + a quarter of the way to one side (a road that
// bends; not the opposite carriageway's turn-off or a parallel road far off); the nearest. -1 none. A binary search on the latitude
int camAhead(int lat, int lon, int c, int &dist) {
  u32 lo = 0, hi = kCamN;
  int from = lat - 540;  // 600 m
  while (lo < hi) {
    u32 m = (lo + hi) >> 1;
    if (kCamLat[m] < from)
      lo = m + 1;
    else
      hi = m;
  }
  int best = -1, bd = 0;
  for (u32 i = lo; i < kCamN && kCamLat[i] <= lat + 540; i++) {
    int d = kCamLon[i] - lon;
    if (d < -700 || d > 700)
      continue;
    int f, sd;
    aheadOf(lat, lon, c, kCamLat[i], kCamLon[i], f, sd);
    if (sd < 0)
      sd = -sd;
    if (f > 0 && f <= 500 && sd <= 30 + f / 4 && (best < 0 || f < bd)) {
      best = (int)i;
      bd = f;
    }
  }
  dist = bd;
  return best;
}
// v2.1: where the car's warnings came (with "keep where the car's warnings come"): a point, its limit and the course there, in
// <cfg>/nexthud_learned, a line each ("lat lon limit course"); kept when no point of the same course is within 100 m
struct Learned {
  int lat, lon;
  short lim, crs;
};
alignas(8) Learned g_lp[1024];
alignas(8) u32 g_lpN;
alignas(8) bool g_lpRead;
void learnedLoad() {
  g_lpRead = true;
  alignas(8) static char b[32768];
  alignas(8) static char p[128];
  snprintf(p, sizeof p, "%s/nexthud_learned", kCfgDirs[0]);
  int n = readFile(p, b, sizeof b);
  if (n <= 0) {
    snprintf(p, sizeof p, "%s/nexthud_learned", kCfgDirs[1]);
    n = readFile(p, b, sizeof b);
  }
  for (int i = 0; i < n && g_lpN < 1024;) {
    int v[4], k = 0;
    v[0] = v[1] = v[2] = v[3] = 0;  // not = { 0 }: no memclr call (not in every head unit's libc)
    bool neg = false, any = false;
    for (; i < n && b[i] != '\n'; i++) {
      char ch = b[i];
      if (ch == '-')
        neg = true;
      else if (ch >= '0' && ch <= '9') {
        v[k] = v[k] * 10 + (ch - '0');
        any = true;
      } else if (ch == ' ' && any && k < 3) {
        if (neg)
          v[k] = -v[k];
        k++;
        neg = any = false;
      }
    }
    i++;
    if (neg)
      v[k] = -v[k];
    if (k == 3 && v[0] && v[1] && v[2] >= 20 && v[2] <= 120) {
      g_lp[g_lpN].lat = v[0];
      g_lp[g_lpN].lon = v[1];
      g_lp[g_lpN].lim = (short)v[2];
      g_lp[g_lpN].crs = (short)v[3];
      g_lpN++;
    }
  }
}
int crsDiff(int a, int b) {
  int d = a - b;
  while (d < -180)
    d += 360;
  while (d > 180)
    d -= 360;
  return d < 0 ? -d : d;
}
// the car's warning has just come: its limit from its text ("30 km/h구간", "60km/h"), the point kept
void learnAdd(const State &st) {
  if (!st.lat || !st.lon || st.course < 0 || g_lpN >= 1024)
    return;
  int lim = 0;
  for (const char *p = st.warnS; *p; p++)
    if (startsWith(p, "km/h")) {
      const char *b = p;
      while (b > st.warnS && b[-1] == ' ')
        b--;
      const char *a = b;
      while (a > st.warnS && a[-1] >= '0' && a[-1] <= '9' && b - a < 3)
        a--;
      for (const char *q = a; q < b; q++)
        lim = lim * 10 + (*q - '0');
      break;
    }
  if (lim < 20 || lim > 120)
    return;
  for (u32 i = 0; i < g_lpN; i++) {
    int f, sd;
    aheadOf(st.lat, st.lon, st.course, g_lp[i].lat, g_lp[i].lon, f, sd);
    if (f > -100 && f < 100 && sd > -100 && sd < 100 && crsDiff(g_lp[i].crs, st.course) < 45)
      return;
  }
  g_lp[g_lpN].lat = st.lat;
  g_lp[g_lpN].lon = st.lon;
  g_lp[g_lpN].lim = (short)lim;
  g_lp[g_lpN].crs = (short)st.course;
  g_lpN++;
  alignas(8) static char p[128], line[64];
  snprintf(p, sizeof p, "%s/nexthud_learned", kCfgDirs[0]);
  snprintf(line, sizeof line, "%d %d %d %d\n", st.lat, st.lon, lim, st.course);
  int fd = open(p, 0x109 /* O_WRONLY | O_CREAT | O_APPEND */, 0666);
  if (fd >= 0) {
    unsigned long n = 0;
    while (line[n])
      n++;
    write(fd, line, n);
    close(fd);
  }
  alignas(8) static char b[128];
  snprintf(b, sizeof b, "nexthud: the car's warning kept: %d km/h at %d %d, course %d (%u kept)", lim, st.lat, st.lon, st.course, g_lpN);
  logLine(b);
}
// a kept point just ahead (within 120 m, the same course): its limit, else 0
int learnedAhead(const State &st) {
  for (u32 i = 0; i < g_lpN; i++) {
    int f, sd;
    aheadOf(st.lat, st.lon, st.course, g_lp[i].lat, g_lp[i].lon, f, sd);
    if (f >= 0 && f <= 120 && sd > -40 && sd < 40 && crsDiff(g_lp[i].crs, st.course) < 45)
      return g_lp[i].lim;
  }
  return 0;
}
// v2.1: the cameras' warning now (speedSrc 1 or 2): a kept point passed lasts 25 s; the police's camera ahead until it is passed; a
// section check from its start camera until its end camera (or 40 minutes). Off without a course (standing still: the last one stays)
struct Own {
  bool on, section;
  int lim, dist, cam, secLim;
  u32 tLearn, tSec;
  int learnLim;
  int secEnd, secMin;  // v1.1 beta: the section's end camera (-1 none found) and the least distance to it so far (m)
};
alignas(8) Own g_own;
// v1.1 beta (a user: "the section warning stays when I don't pass both cameras"): a section is paired with its end camera when it
// starts: the nearest end camera (flag 2) ahead within 30 km. It ends at that camera as before, or once the car is 1 km farther from
// it than it has been (another road), or after 15 minutes when no end camera was found (40 minutes otherwise, as before)
int roughDist(int lat, int lon, int c, int i, int *fwdOut = 0) {
  int f, sd;
  aheadOf(lat, lon, c, kCamLat[i], kCamLon[i], f, sd);
  if (fwdOut)
    *fwdOut = f;
  int a = f < 0 ? -f : f, b = sd < 0 ? -sd : sd;
  return a > b ? a + (b >> 1) : b + (a >> 1);
}
int sectionEnd(int lat, int lon, int c) {
  int best = -1, bd = 30001;
  for (u32 i = 0; i < kCamN; i++) {
    if (!(kCamFl[i] & 2))
      continue;
    int dl = kCamLat[i] - lat;
    if (dl < -27000 || dl > 27000)  // ~30 km of latitude
      continue;
    int dn = kCamLon[i] - lon;
    if (dn < -36000 || dn > 36000)
      continue;
    int f, d = roughDist(lat, lon, c, (int)i, &f);
    if (f > -200 && d < bd) {
      bd = d;
      best = (int)i;
    }
  }
  return best;
}
void ownUpdate(const State &st, const Info &in, u32 now) {
  Own &o = g_own;
  alignas(8) static bool init;
  if (!init) {
    init = true;
    o.cam = -1;
  }
  bool fix = st.speed >= 0 && (st.lat || st.lon);
  if (fix && st.course >= 0) {
    if (in.learn) {
      int l = learnedAhead(st);
      if (l) {
        o.learnLim = l;
        o.tLearn = now;
      }
    }
    int d = 0, c = camAhead(st.lat, st.lon, st.course, d);
    if (o.cam >= 0 && c != o.cam) {  // the camera we had is behind now: a section starts or ends there
      if (kCamFl[o.cam] & 1) {
        o.section = true;
        o.secLim = kCamLim[o.cam];
        o.tSec = now;
        o.secEnd = sectionEnd(st.lat, st.lon, st.course);
        o.secMin = 1 << 30;
      } else if (kCamFl[o.cam] & 2)
        o.section = false;
    }
    o.cam = c;
    o.dist = d;
    if (o.section && o.secEnd >= 0) {
      int de = roughDist(st.lat, st.lon, st.course, o.secEnd);
      o.secMin = de < o.secMin ? de : o.secMin;
      if (de > o.secMin + 1000) {
        o.section = false;
        logLine("nexthud: section check ended: 1 km farther from its end camera (another road)");
      }
    }
  } else if (!fix)
    o.cam = -1;
  if (o.section && now - o.tSec > (o.secEnd >= 0 ? 2400000u : 900000u))
    o.section = false;
  bool learned = o.learnLim && now - o.tLearn < 25000;
  if (!learned)
    o.learnLim = 0;
  o.on = learned || o.cam >= 0 || o.section;
  o.lim = learned ? o.learnLim : o.cam >= 0 ? kCamLim[o.cam] : o.secLim;
}
// the warning to show, from the car's and the cameras' as the menu says
// v3.43: a warning's limit from its text ("30 km/h구간", " 80km/h"): the number before "km/h"; 0 none
int warnLimOf(const char *s) {
  for (const char *p = s; *p; p++)
    if (startsWith(p, "km/h") || startsWith(p, "mph")) {  // v2.0.2: a US car's own
      const char *b = p;
      while (b > s && b[-1] == ' ')
        b--;
      const char *a = b;
      while (a > s && a[-1] >= '0' && a[-1] <= '9' && b - a < 3)
        a--;
      int v = 0;
      for (const char *q = a; q < b; q++)
        v = v * 10 + (*q - '0');
      if (*p == 'm')
        v = (v * 1609 + 500) / 1000;
      return v >= 10 && v <= 130 ? v : 0;
    }
  return 0;
}
// v1.1 beta (a user: the warning was cut off on the right beside a long turn distance): every warning in one form, the limit first:
// "80km/h 구간" (a section check), "80km/h · 250m" (a camera ahead), "30km/h 보호구역" (a school zone), "80km/h 단속" (else); the
// car's own text the same way when its limit can be read from it. shortT: the narrow form ("80km/h 단속", "30km/h 보호")
bool hasWord(const char *s, const char *w) {
  for (; *s; s++)
    if (startsWith(s, w))
      return true;
  return false;
}
void warnForms(int lim, int kind, int dist) {  // kind 0 a camera, 1 a section, 2 a school zone, 3 neither (no distance)
  if (kind == 1)
    snprintf(g_w.text, sizeof g_w.text, tr("%s 구간"), speedText(lim).s);
  else if (kind == 2)
    snprintf(g_w.text, sizeof g_w.text, tr("%s 보호구역"), speedText(lim).s);
  else if (kind == 0 && dist > 0)
    snprintf(g_w.text, sizeof g_w.text, "%s · %s", speedText(lim).s, distText(dist).s);
  else
    snprintf(g_w.text, sizeof g_w.text, tr("%s 단속"), speedText(lim).s);
  snprintf(g_w.shortT, sizeof g_w.shortT, kind == 2 ? tr("%s 보호") : tr("%s 단속"), speedText(lim).s);
}
// test9 (the driver: "the average speed in a section check"): from a section's start camera passed (its pair in kSec, the car's course
// towards its end) the way and the time by the car's own speed, until its end camera is passed; the average = way / time. It ends too
// when the end is farther than what is left of its length (another road), or past its length (an end not seen, as in a tunnel).
struct Sec {
  int i, cand, candF;  // the section now (-1 none); a start ahead, and how far it was (m)
  int dMin, atMin;     // test12: the least distance to its end so far (m), and how far the car had come then
  u32 tStill;          // standing since (0: moving)
  u32 t0, ms, mm;      // the last step; the time (ms) and the way (mm, u32: to 4000 km)
  int left;            // v2.0.2-test51 (the driver): what is left of it, mm
};
alignas(8) Sec g_sec = { -1, -1, 0, 0, 0, 0, 0, 0, 0, 0 };
int rootOf(u32 v) {  // the square root, whole (no libm, no division)
  u32 r = 0;
  for (u32 b = 1u << 15; b; b >>= 1)
    if ((r | b) * (r | b) <= v)
      r |= b;
  return (int)r;
}
int secAvg() {  // km/h, rounded; -1 none
  const Sec &s = g_sec;
  if (s.i < 0 || s.ms < 1000)
    return -1;
  return (int)hud::udiv(s.mm / 10 * 36 + s.ms / 20 * 10, s.ms / 10 * 10);
}
void secStep(const State &st, u32 now) {
  extern int g_carSpeed;
  Sec &s = g_sec;
  u32 dt = s.t0 ? now - s.t0 : 0;
  s.t0 = now ? now : 1;
  int v10 = g_carSpeed >= 0 ? g_carSpeed * 10 : st.speed;  // km/h x10
  bool fix = (st.lat || st.lon) && st.course >= 0;
  if (s.i >= 0) {
    const int *k = kSec[s.i];
    if (v10 < 0 || dt > 10000 || s.ms > 3600000u) {
      s.i = -1;
      logLine("nexthud: section check: average dropped (no speed, or over an hour)");
      return;
    }
    s.ms += dt;
    const int stepMm = (int)((u32)v10 * dt / 36);
    s.mm += (u32)stepMm;  // km/h x10 x ms / 36 = mm
    s.left = s.left > stepMm ? s.left - stepMm : 0;
    int gone = (int)(s.mm / 1000), f = 0, sd = 0;
    bool done = gone > k[5] + k[5] / 7 + 300;
    if (v10 >= 30)
      s.tStill = 0;
    else if (!s.tStill)
      s.tStill = now ? now : 1;
    done = done || g_gear == 'P' || (s.tStill && now - s.tStill > 120000u);  // test12: parked, or 2 minutes standing
    if (fix && (st.lat || st.lon)) {
      aheadOf(st.lat, st.lon, st.course, k[2], k[3], f, sd);
      // test12: the true distance (max + 3/8 min was up to 7 % off by the car's heading: 700 m at 10 km, as if it had gone back)
      int a = f < 0 ? -f : f, b = sd < 0 ? -sd : sd;
      a = a > 46000 ? 46000 : a, b = b > 46000 ? 46000 : b;
      int d = rootOf((u32)a * (u32)a + (u32)b * (u32)b);
      int left = k[5] - gone;
      if (d < s.dMin)
        s.dMin = d, s.atMin = gone;
      // v2.0.2-test51: what is left. The list's length is good to 1 km only (112 of the 261), so it counts at the start; the more of the section is
      // driven, the more the way to its end by the GPS does. Told by degrees: at most half as fast again or half as slow as the car goes
      const u32 w0 = left > 0 ? hud::udiv((u32)gone * 256u, (u32)k[5]) : 256u, w = w0 * w0 >> 8;
      int want = (int)(((u32)(left > 0 ? left : 0) * (256u - w) + (u32)(d + d / 32) * w) >> 8);
      want = want < d ? d : want;
      const int off = want * 1000 - s.left, most = stepMm / 2;
      s.left += off > most ? most : off < -most ? -most : off;
      done = done || (k[7] && gone - s.atMin > k[7]);  // test12: its end no nearer over that way: the car left the road
      done = done || (gone > k[5] / 3 && f <= 0 && d < 400) || d > (left > 0 ? left : 0) * 11 / 10 + k[5] / 10 + 600;
    }
    if (done) {
      alignas(8) char m[120];
      snprintf(m, sizeof m, "nexthud: section check ended: %d km/h over %d m of %d m in %u s", secAvg(), gone, k[5], s.ms / 1000);
      logLine(m);
      s.i = -1;
    }
  }
  if (!fix)
    return;
  int best = -1, bf = 0;
  for (u32 i = 0; i < kSecN; i++) {
    const int *k = kSec[i];
    int dl = k[0] - st.lat, dn = k[1] - st.lon;
    if (dl < -500 || dl > 500 || dn < -650 || dn > 650 || crsDiff(k[6], st.course) > 80)
      continue;
    int f, sd;
    aheadOf(st.lat, st.lon, st.course, k[0], k[1], f, sd);
    sd = sd < 0 ? -sd : sd;
    if ((int)i == s.cand && f <= 0) {  // it was ahead: passed now
      if (f > -150 && sd <= 45 && ((int)i != s.i || s.mm > 300000u)) {
        s.i = (int)i, s.ms = 0, s.dMin = 1 << 30, s.atMin = 0, s.tStill = 0;
        s.mm = (u32)-f * 1000;
        s.left = (k[5] + f) * 1000;
        s.ms = v10 > 50 ? hud::udiv((u32)-f * 36000u, (u32)v10) : 0;  // the way since the camera, at the speed now
        alignas(8) char m[96];
        snprintf(m, sizeof m, "nexthud: section check started: %d km/h, %d m", k[4], k[5]);
        logLine(m);
      }
      s.cand = -1;
      continue;
    }
    if (f > 0 && f <= 400 && sd <= 25 + f / 4 && (best < 0 || f < bf))
      best = (int)i, bf = f;
  }
  if (best >= 0)
    s.cand = best, s.candF = bf;
}
void warnPick(const State &st, const Info &in) {
  g_w.on = g_w.red = g_w.over = g_w.avg = g_w.car = g_w.bump = g_w.slip = false;
  g_w.lim = g_w.left = 0;
  g_w.text[0] = 0;
  g_w.shortT[0] = 0;
  bool car = st.warn && in.speedSrc != 1;
  int av = secAvg();
  if (av >= 0) {  // test9: in a section check its average; another limit warned of by the car or a camera meanwhile goes first
    int lim = kSec[g_sec.i][4], other = car ? warnLimOf(st.warnS) : in.speedSrc && g_own.on && g_own.cam >= 0 ? g_own.lim : 0;
    if (!other || other == lim) {
      g_w.on = g_w.avg = true;
      g_w.lim = lim;
      g_w.left = g_sec.left / 1000;
      g_w.red = g_w.over = av > lim;  // test12 (the driver: "red though the average is under 80"): by the average alone, not the speed now
      snprintf(g_w.text, sizeof g_w.text, tr("평균 %s"), speedText(av).s);
      snprintf(g_w.shortT, sizeof g_w.shortT, tr("평균 %d"), speedNum(av));
      return;
    }
  }
  if (car) {
    // v3.43 (the driver: "not red unless I'm speeding"; "red for a long time after the camera": a 30 km/h zone's warning lasts the
    // zone): red (blinking) only over the limit in its text; else amber and steady
    g_w.on = g_w.car = true;
    g_w.lim = warnLimOf(st.warnS);
    g_w.red = g_w.lim > 0 && st.speed >= 0 && st.speed > g_w.lim * 10;
    // v2.0.3-test64 (issue #44): "과속방지턱": it has "과속" in it and was shown as "과속주의", red, with a camera
    g_w.bump = hasWord(st.warnS, "방지턱");
    if (g_w.bump) {
      g_w.lim = 0, g_w.red = false;
      snprintf(g_w.text, sizeof g_w.text, "%s", tr("과속방지턱"));
      snprintf(g_w.shortT, sizeof g_w.shortT, "%s", tr("방지턱"));
    } else if ((g_w.slip = hasWord(st.warnS, "미끄럼"))) {  // v2.0.3-test66 (the 2027-01-01 drive)
      g_w.lim = 0, g_w.red = false;
      snprintf(g_w.text, sizeof g_w.text, "%s", tr("미끄럼지역"));
      snprintf(g_w.shortT, sizeof g_w.shortT, "%s", tr("미끄럼"));
    } else if (g_w.lim > 0) {
      bool zone = hasWord(st.warnS, "보호") || hasWord(st.warnS, "어린이") || hasWord(st.warnS, "스쿨");
      int kind = zone ? 2 : hasWord(st.warnS, "구간") ? 1 : 3;
      warnForms(g_w.lim, kind, 0);
    } else {
      // v1.5 (the 2026-12-22 16:42 drive: "과속주의" at 62 km/h before a 30 km/h zone, "30 km/h구간" within a second of falling under 30):
      // the BMW navigation writes "과속주의" in the limit's place while the car is over it: red (v1.4 beta had it "limit not known")
      g_w.over = hasWord(st.warnS, "과속주의") || hasWord(st.warnS, "과속 주의");  // test64: only when it says so; other words as they are
      g_w.red = g_w.over;
      snprintf(g_w.text, sizeof g_w.text, "%s", g_w.over ? tr("과속주의") : st.warnS);
      snprintf(g_w.shortT, sizeof g_w.shortT, "%s", g_w.over ? tr("과속주의") : st.warnS);
    }
    return;
  }
  if (in.speedSrc == 0 || !g_own.on)
    return;
  g_w.on = true;
  g_w.lim = g_own.lim;
  g_w.red = st.speed >= 0 && st.speed > g_own.lim * 10;  // km/h x10 over the limit
  bool zone = g_own.cam >= 0 && (kCamFl[g_own.cam] & 4);
  if (g_own.cam >= 0 && !(g_own.learnLim))
    warnForms(g_own.lim, zone ? 2 : 0, g_own.dist);
  else if (g_own.section && !g_own.learnLim)
    warnForms(g_own.lim, 1, 0);
  else
    warnForms(g_own.lim, 3, 0);
}
// v1.5: the car's warning distance as long as it is fresh: the BMW navigation tells it every 50 m; after 130 m without news it is not
// shown (a zone's warning stays on for minutes past its start). -1 none
alignas(8) int g_warnDist = -1;
void warnDistStep(const State &st, u32 now) {
  extern int g_carSpeed;
  alignas(8) static int last = -1;
  alignas(8) static u32 mm = 0, t0 = 0;
  u32 dt = t0 ? now - t0 : 0;
  t0 = now ? now : 1;
  if (!st.warn || st.warnD < 0) {
    last = g_warnDist = -1;
    mm = 0;
    return;
  }
  if (st.warnD != last)
    last = st.warnD, mm = 0;
  int v = g_carSpeed >= 0 ? g_carSpeed : st.speed > 0 ? st.speed / 10 : 0;  // km/h; 278 mm a second for each
  if (dt < 2000 && mm < 1000000)
    mm += (u32)v * dt * 278 / 1000;
  g_warnDist = mm < 130000 ? last : -1;
}
// v1.5 (the driver: "no speed warning on the HUD"; of the pictures he saw): without a route the warning in the date's line while it
// lasts: "과속주의 450m", "30km/h 구간 100m", red over the limit, else amber; the first form that fits. false: no warning
bool warnOn() { return g_w.on; }
#include "nexthudcam.h"
// v2.0.3-test64 (issue #44): the sign for a speed bump: the camera's plate with a hump in it
// v2.0.3-test66: and for a slippery stretch: a car from behind and its two winding tracks
bool signCut(int k, int px, int py) {  // 1/8 px, px from the middle: true = cut out of the plate
  const int ax = px < 0 ? -px : px;
  if (!k)
    return (py < 104 && (px * px) * 4 + (104 - py) * (104 - py) * 9 < 48 * 48 * 4) || (py >= 112 && py < 124 && ax < 60);
  if (py >= 24 && py < 46)
    return ax < 24 + (py - 24) / 2 && !(py >= 31 && py < 43 && ax < 18 + (py - 31) / 2);  // the cabin and its window
  if (py >= 46 && py < 70)
    return ax < 44;
  if (py >= 70 && py < 80)
    return ax >= 24 && ax < 42;
  if (py < 88 || py >= 140)
    return false;
  int q = (py - 88) % 52, off = q < 13 ? q : q < 39 ? 26 - q : q - 52;  // one wave
  off += px < 0 ? 28 : -28;
  const int d = px + off;
  return d > -8 && d < 8;
}
const CamPic &camSign() {
  alignas(8) static unsigned char px2[2][400];
  alignas(8) static const CamPic pic[2] = { { 20, 20, px2[0] }, { 20, 20, px2[1] } };
  alignas(8) static bool made[2];
  if (!g_w.bump && !g_w.slip)
    return kCam;
  const int k = g_w.bump ? 0 : 1;
  if (!made[k]) {
    made[k] = true;
    for (int y = 0; y < 20; y++)
      for (int x = 0; x < 20; x++) {
        int t = 0;  // 4 x 4 points a pixel, 1/8 px
        for (int j = 0; j < 4; j++)
          for (int i = 0; i < 4; i++)
            t += !signCut(k, x * 8 + i * 2 + 1 - 80, y * 8 + j * 2 + 1);
        const u32 edge = y < 2 || y > 17 || x < 2 || x > 17 ? kCamPx[y * 20 + x] : 255;  // the plate's round corners
        px2[k][y * 20 + x] = (unsigned char)(edge * (u32)t >> 4);
      }
  }
  return pic[k];
}
// v1.7.7 (issue #24): the speed camera's sign before the warning; over the limit both blink red until the car is slow enough
void camPic(const CamPic &p, int x0, int y0) {  // yellow as the car's own, over the limit too (the words turn red and blink)
  alignas(8) const Rgb c = { 255, 212, 0 };
  for (int y = 0; y < p.h; y++)
    for (int x = 0; x < p.w; x++) {
      const u32 a = p.px[y * p.w + x];
      if (a)
        blend256(x0 + x, y0 + y, c, a + (a >> 7));
    }
}
Rgb warnTone(u32 now) {  // amber; over the limit red, dim every other 0.35 s
  alignas(8) const Rgb hot = { 255, 58, 48 }, dim = { 112, 26, 22 };
  if (!g_w.red)
    return g_w.avg ? kCyan : kAmber;
  g_fastUntil = now + 200;
  return now % 700u < 420u ? hot : dim;
}
const int kCamGap = 25;  // the small sign and its gap before a line's text
// v2.0.2-test51 (the driver: "what is left of the section check too, in every theme and route style; a sign will do"): a bar that empties (test52, of four the
// driver chose it; it was a flag) and the distance to the section's end: 12.4 km, 850 m (in 50 m)
alignas(8) int g_secBar = 38;  // its length: 38, 22 where there is little room, 0 the distance alone
UnitText secLeft() {
  UnitText t;
  const int m = g_w.left;
  if (g_us)
    return distText(m);
  if (m >= 975)
    snprintf(t.s, sizeof t.s, "%d.%dkm", (m + 50) / 1000, (m + 50) / 100 % 10);
  else
    snprintf(t.s, sizeof t.s, "%dm", (m + 49) / 50 * 50);
  return t;
}
int secGap() { return g_secBar ? g_secBar + 6 : 0; }
bool secOn() { return g_w.on && g_w.avg && g_w.left > 0; }
int secMarkW() { return secOn() ? secGap() + textWidth(kSmall, secLeft().s) : 0; }  // at the letters' size now
void luxBar0(int x, int mid, Rgb c) {  // y: the text's; mid: the row its figures are around
  const int k = g_sec.i >= 0 ? (int)hud::udiv((u32)(g_sec.left / 1000) * 256u, (u32)kSec[g_sec.i][5]) : 256;  // what is left of it, of 256
  // test53 (the driver: "the bar finer"): a hairline rail with round ends, what is left a light that grows towards its head, the head a bright
  // point with a soft halo; 1/16 px, no steps
  const int x0 = 24, x1 = (g_secBar - 2) * 16 - 8, hx = x0 + ((x1 - x0) * k >> 8);
  const Rgb hot = { (u8)(c.r + (255 - c.r) * 3 / 4), (u8)(c.g + (255 - c.g) * 3 / 4), (u8)(c.b + (255 - c.b) * 3 / 4) };
  for (int j = -7; j <= 7; j++)
    for (int i = -4; g_secBar && i < g_secBar + 5; i++) {
      const int px = i * 16 + 8, py = j * 16;
      auto cap = [&](int a, int b, int r) {  // how much of the pixel a line from a to b, half as wide as r, covers, of 256
        const int dx = px < a ? a - px : px > b ? px - b : 0, d = r + 8 - rootOf((u32)(dx * dx + py * py));
        return d <= 0 ? 0 : d >= 16 ? 256 : d * 16;
      };
      const int rail = cap(x0, x1, 14), lit = cap(x0, hx, 24), dot = cap(hx, hx, 44);
      const int dh = rootOf((u32)((px - hx) * (px - hx) + py * py)), halo = dh < 112 ? (112 - dh) * (112 - dh) / 96 : 0;
      const int xx = x + i;
      if (xx < 0 || xx >= W)
        continue;
      if (rail)
        blend256(xx, mid + j, c, (u32)(rail * 72 >> 8));
      if (halo)
        blend256(xx, mid + j, c, (u32)halo);
      if (lit) {
        const int g = 110 + ((px < x0 ? 0 : px > hx ? 256 : (int)hud::udiv((u32)(px - x0) * 256u, (u32)(hx - x0 + 1))) * 146 >> 8);
        blend256(xx, mid + j, c, (u32)(lit * g >> 8));
      }
      if (dot)
        blend256(xx, mid + j, hot, (u32)dot);
    }
}
void secMark(int x, int y, int mid, Rgb c) {  // y: the text's; mid: the row its figures are around
  luxBar0(x, mid, c);
  text(kSmall, x + secGap(), y, secLeft().s, c);
}
void luxWarnLine(u32 now);  // nexthudwide.h
void luxWarn(int xr, u32 now);
const char *avgForm(int w) {  // the average's words for w px with the mark after them: the long ones, else the short
  return textWidth(kSmall, g_w.text) + 10 + secMarkW() <= w ? g_w.text : g_w.shortT;
}
bool warnLine(int x, int w, int y) {
  const int gap = kCamGap;
  g_avgX = 208, g_avgX2 = W;
  if (!g_w.on || !g_w.text[0])
    return false;
  rowBox(x, w, y);
  if (g_dvOn && !g_warnBig) {
    luxWarnLine(nowMs());
    return true;
  }
  if (secOn()) {
    for (int q = 0; q < 3; q++) {
      g_secBar = q == 0 ? 38 : q == 1 ? 22 : 0;
      g_tz = g_warnBig ? 20 : 16;
      while (g_tz > 14 && textWidth(kSmall, avgForm(w - gap)) + 10 + secMarkW() > w - gap)
        g_tz--;
      if (textWidth(kSmall, avgForm(w - gap)) + 10 + secMarkW() <= w - gap)
        break;
    }
    const char *t = avgForm(w - gap);
    const int tw = textWidth(kSmall, t), all = gap + tw + 10 + secMarkW(), ty = g_tz > 16 ? tzY(y, g_tz) - (y >= 100 ? 3 : 0) : tzY(y, g_tz);
    if (all <= w) {
      const Rgb c = warnTone(nowMs());
      const int x0 = x + (w - all) / 2;
      camPic(camSign(), x0, y + 6);
      text(kSmall, x0 + gap, ty, t, c);
      secMark(x0 + gap + tw + 10, ty, y + 16, c);
      g_avgX = x0 + gap - 2, g_avgX2 = W;
      g_tz = 16;
      return true;
    }
    g_tz = 16;
  }
  alignas(8) char f[4][96];
  int n = 0, d = g_w.avg ? 0 : g_warnDist;
  if (g_w.avg)
    snprintf(f[n++], sizeof f[0], g_en ? "Avg speed %s" : "평균 속도 %s", g_w.text + (g_en ? 4 : 7));  // past "평균 "
  if (d > 0) {
    snprintf(f[n++], sizeof f[0], "%s %s", g_w.text, distText(d).s);
    if (g_w.lim > 0)
      snprintf(f[n++], sizeof f[0], "%s %s", speedText(g_w.lim).s, distText(d).s);
  }
  snprintf(f[n++], sizeof f[0], "%s", g_w.text);
  snprintf(f[n++], sizeof f[0], "%s", g_w.shortT);
  int k = 0;
  g_tz = g_warnBig ? 20 : 16;  // v1.7.8 (issue #24): the warning's own size (nexthud_warn_size)
  while (k + 1 < n && textWidth(kSmall, f[k]) > w - gap)
    k++;
  while (g_tz > 16 && textWidth(kSmall, f[k]) > w - gap)
    g_tz--;
  if (g_w.lim > 0 && !g_w.avg && textWidth(kSmall, f[k]) > w - gap) {  // v1.7.8: no room even so (the gear column and both blind spots): the limit alone, whole
    snprintf(f[k], sizeof f[0], "%s", speedText(g_w.lim).s);
    g_tz = g_warnBig ? 20 : 16;
    while (g_tz > 13 && textWidth(kSmall, f[k]) > w - gap)
      g_tz--;
  }
  const Rgb c = warnTone(nowMs());
  int tw = textWidth(kSmall, f[k]);
  tw = tw > w - gap ? w - gap : tw;
  const int x0 = x + (w - tw - gap) / 2;
  camPic(camSign(), x0, y + 6);
  textFit(kSmall, x0 + gap, g_tz > 16 ? tzY(y, g_tz) - (y >= 100 ? 3 : 0) : tzY(y, g_tz), f[k], c, w - gap);
  g_tz = 16;
  return true;
}
// the warning's text for a line cw px wide: the long form when it fits, else the short one
const char *warnText(int cw) {
  // v1.7.5 (the driver: "the distance too, during a route"): the car's warning with how far it is: "80km/h 400m", "과속주의 400m"
  alignas(8) static char d[64];
  if (g_w.car && !g_w.avg && g_warnDist > 0) {
    if (g_w.lim > 0)
      snprintf(d, sizeof d, "%s %s", speedText(g_w.lim).s, distText(g_warnDist).s);
    else
      snprintf(d, sizeof d, "%s %s", g_w.shortT, distText(g_warnDist).s);
    if (textWidth(kSmall, d) <= cw)
      return d;
  }
  return g_w.shortT[0] && textWidth(kSmall, g_w.text) > cw ? g_w.shortT : g_w.text;
}

// ---- the road as seen from the seat ------------------------------------------------------------------------------------------------
// A ground point: u across (x256: -256..256 = the road's edges), z ahead (x64: 64 = the bottom row of the road). On screen, in 1/8 px:
// y = kHorizon + (kRoadBottom - kHorizon) / z, x = kRoadX + u * kRoadHalf / z. 1 / z from a table (no division by a variable).
// v1.0 AR: laid flat: the horizon low (under the distance), the road wide at the bottom (past the picture's sides, as through the
// windscreen) and shallow: 66 rows for 130 px of half-width (it was 98 rows for 92). The road's middle moves away from the turn's
// side (g_roadX) so that the arrow's head stays in the picture
const int kRoadHalf = 240, kHorizon = 40;
const int kFloatRoadTop = 95;  // v1.5.1 (the driver: "not so far up: clear of the darts at their largest"): 95 (was 84), under the darts' light
const int kFloatDartEnd = 91;  // v1.5.1: the darts' limit as it was (84 + 7)
// v1.1 beta: the floating style's road starts here (the darts above it)
// v1.5: the road's half-width at its bottom row: 240 (wider than the picture), 170 with the lane marks (every lane on the road)
alignas(8) int g_roadHalf = kRoadHalf;
// v1.3: the road's bottom row: 148, or 118 while the song has its line under the route ("song on its own line")
alignas(8) int g_roadBottom = kSafeBottom;
// v1.4: the arrow's colour: cyan, or red in its blink under the car's speed warning during a route
alignas(8) Rgb g_arrowCol = { 79, 214, 234 };  // v1.0 AR: the road fills the picture under the distance (82 rows, past both sides)
alignas(8) static int g_roadX = 138;
alignas(8) int g_inv[513];  // 65536 / z64, z64 32..512
void invInit() {
  for (int z = 32; z <= 512; z++) {
    int q = 0, r = 0;
    for (int b = 16; b >= 0; b--) {  // 65536 / z by shift and subtract
      r = r << 1 | ((65536 >> b) & 1);
      if (r >= z) {
        r -= z;
        q |= 1 << b;
      }
    }
    g_inv[z] = q;
  }
}
// iso: z in the same unit as u (z64 * 4), so that directions and widths on the ground are round
alignas(8) int g_wayTilt = 0;  // v1.8-test13: of 256: the basic guidance's junction on the map, seen from higher up
P8 gp(int u, int ziso) {
  int z64 = ziso >> 2;
  z64 = z64 < 32 ? 32 : z64 > 512 ? 512 : z64;
  int inv = g_inv[z64];
  if (g_wayTilt && z64 < 512 && ziso >= 128)
    inv -= (inv - g_inv[z64 + 1]) * (ziso & 3) >> 2;  // no steps along a bend's edge
  P8 p;
  p.x = g_roadX * 8 + (int)(((long long)u * g_roadHalf * 8 * 64 * inv) >> 24);  // u / 256 * half * 8 * 64 / z64
  p.y = kHorizon * 8 + (int)(((long long)(g_roadBottom - kHorizon) * 8 * 64 * inv) >> 16);
  if (g_wayTilt) {
    int i = (ziso + 400) >> 2;
    i = i < 138 ? 138 : i > 512 ? 512 : i;
    const int f = 164 * g_inv[i] - (i < 512 && ziso >= 152 ? 164 * (g_inv[i] - g_inv[i + 1]) * (ziso & 3) >> 2 : 0);  // 656 / (z + 400), x 65536
    const int uu = u < -3000 ? -3000 : u > 3000 ? 3000 : u, y = 65536 - (65536 - f) * 5 / 2;
    const int tx = g_roadX * 8 + (uu * (f >> 7) * g_roadHalf >> 14), ty = kHorizon * 8 + ((g_roadBottom - kHorizon) * (y >> 3) >> 10);
    p.x += (tx - p.x) * g_wayTilt >> 8, p.y += (ty - p.y) * g_wayTilt >> 8;
  }
  return p;
}
// v3.4: a drawing layer: shapes drawn while it is on only mark their cover (0..16, the most of any shape) in g_layer; layerEnd puts
// the whole layer on the picture at once in one colour, its strength eased smoothly (1/256 steps) from the near rows to the far
// ones. So the path is one smooth shape: no seams where its pieces meet, no bands where it fades.
alignas(8) static u8 g_layer[kHudW * kHudH];
alignas(8) static bool g_layerOn = false;
void blend256(int x, int y, Rgb c, u32 a) {
  if (x < 7 || y < 0 || x > 269 || y > 148 || !a || x < g_clipL || x >= g_clipR)  // v3.23: the HUD's sight only
    return;
  if (a > 256)
    a = 256;
  u8 *p = g_hud + (y * W + x) * 4;
  p[0] = (u8)((p[0] * (256 - a) + c.b * a) >> 8);
  p[1] = (u8)((p[1] * (256 - a) + c.g * a) >> 8);
  p[2] = (u8)((p[2] * (256 - a) + c.r * a) >> 8);
}
void layerBegin() {
  memset(g_layer, 0, sizeof g_layer);
  g_layerOn = true;
}
// aNear / aFar: the strength (of 256) at the road's bottom row and at the horizon, straight in between
void layerEnd(Rgb c, int aNear, int aFar);
// a convex polygon at alpha16 (16 = solid)
void fillConvexA(const P8 *p, u32 k, Rgb c, u32 alpha16) {
  // the same as fillConvex with the cover scaled (kept apart: fillConvex is also the old drawings')
  if (k < 3)
    return;
  int x0 = p[0].x, x1 = p[0].x, y0 = p[0].y, y1 = p[0].y;
  for (u32 i = 1; i < k; i++) {
    x0 = p[i].x < x0 ? p[i].x : x0;
    x1 = p[i].x > x1 ? p[i].x : x1;
    y0 = p[i].y < y0 ? p[i].y : y0;
    y1 = p[i].y > y1 ? p[i].y : y1;
  }
  int area = 0;
  for (u32 i = 0; i < k; i++) {
    const P8 &a = p[i], &b = p[i + 1 < k ? i + 1 : 0];
    area += a.x * b.y - b.x * a.y;
  }
  if (!area)
    return;
  int sgn = area > 0 ? 1 : -1;
  int px0 = x0 >> 3, px1 = (x1 >> 3) + 1, py0 = y0 >> 3, py1 = (y1 >> 3) + 1;
  px0 = px0 < 0 ? 0 : px0;
  py0 = py0 < 0 ? 0 : py0;
  px1 = px1 > W ? W : px1;
  py1 = py1 > g_roadBottom + 1 ? g_roadBottom + 1 : py1;  // never under the road's bottom (v1.3: the song line under it)  // never under the safe area
  if (k > 32 || px0 >= px1 || py0 >= py1 || !alpha16)
    return;
  // each edge's side value at a pixel's corner, stepped by adding; lo / hi: its least and most over the pixel's 16 points (1, 3, 5, 7
  // eighths each way), so a pixel wholly out or in needs no point looked at
  alignas(8) int dx[32], dy[32], row[32], lo[32], hi[32], e[32];
  for (u32 i = 0; i < k; i++) {
    const P8 &a = p[i], &b = p[i + 1 < k ? i + 1 : 0];
    dx[i] = -sgn * (b.y - a.y), dy[i] = sgn * (b.x - a.x);  // the change for 1/8 px right, down
    row[i] = dy[i] * (py0 * 8 - a.y) + dx[i] * (px0 * 8 - a.x);
    lo[i] = (dx[i] < 0 ? 7 : 1) * dx[i] + (dy[i] < 0 ? 7 : 1) * dy[i];
    hi[i] = (dx[i] < 0 ? 1 : 7) * dx[i] + (dy[i] < 0 ? 1 : 7) * dy[i];
  }
  for (int py = py0; py < py1; py++) {
    for (u32 i = 0; i < k; i++)
      e[i] = row[i], row[i] += dy[i] * 8;
    bool was = false;
    for (int px = px0; px < px1; px++) {
      bool out = false;
      u32 part[32], np = 0;
      for (u32 i = 0; i < k; i++) {
        if (e[i] + hi[i] < 0)
          out = true;
        else if (e[i] + lo[i] < 0)
          part[np++] = i;
      }
      u32 cover = 16;
      if (out) {
        if (was)
          break;  // convex: past its right side
        cover = 0;
      } else if (np) {
        cover = 0;
        for (int sy = 1; sy < 8; sy += 2)
          for (int sx = 1; sx < 8; sx += 2) {
            bool in = true;
            for (u32 q = 0; q < np && in; q++)
              in = e[part[q]] + dx[part[q]] * sx + dy[part[q]] * sy >= 0;
            cover += in;
          }
      }
      for (u32 i = 0; i < k; i++)
        e[i] += dx[i] * 8;
      if (!cover)
        continue;
      was = true;
      u32 v = cover * alpha16 >> 4;
      if (g_layerOn) {  // v3.4: into the layer, the most cover wins (overlapping pieces never add up into stripes)
        if (v > g_layer[py * W + px])
          g_layer[py * W + px] = (u8)v;
      } else
        blend(px, py, c, v);
    }
  }
}
void layerEnd(Rgb c, int aNear, int aFar) {
  g_layerOn = false;
  int y0 = kHorizon, y1 = g_roadBottom, span = y1 - y0 < 1 ? 1 : y1 - y0;
  for (int y = 0; y < H; y++) {
    // v3.9: hud::udiv is unsigned: a strength falling towards the near rows (aNear < aFar) is worked out from the near end
    int a = y <= y0 ? aFar : y >= y1 ? aNear
          : aNear >= aFar ? aFar + (int)hud::udiv((u32)((aNear - aFar) * (y - y0) + span / 2), (u32)span)
                          : aNear + (int)hud::udiv((u32)((aFar - aNear) * (y1 - y) + span / 2), (u32)span);
    if (a <= 0)
      continue;
    const u8 *row = g_layer + y * W;
    for (int x = 0; x < W; x++)
      if (row[x])
        blend256(x, y, c, (u32)(row[x] * a) >> 4);
  }
}
// v3.54: the layer as glass: its inside at 45 %, a 1 px rim (a covered pixel beside an uncovered one) bright, with a soft glow outside
void layerGlass(Rgb c) {
  g_layerOn = false;
  alignas(8) const Rgb white = { 255, 255, 255 };
  for (int y = 1; y + 1 < H; y++) {
    const u8 *row = g_layer + y * W;
    for (int x = 1; x + 1 < W; x++) {
      u32 v = row[x];
      u32 nb = row[x - 1] < row[x + 1] ? row[x - 1] : row[x + 1];
      u32 nv = row[x - W] < row[x + W] ? row[x - W] : row[x + W];
      nb = nb < nv ? nb : nv;
      if (!v) {
        u32 mx = row[x - 1] | row[x + 1] | row[x - W] | row[x + W];
        if (mx)
          blend256(x, y, c, 40);  // the glow just outside
        continue;
      }
      if (nb < v) {  // the rim
        blend256(x, y, c, v * 15);
        blend256(x, y, white, v * 4);
      } else
        blend256(x, y, c, v * 7);  // 16 -> 112: the glass
    }
  }
}
// v3.62: see frontLamps
void lampLayer(const Pic &pc, int x0, int y0, u32 kinds, int scx, int sr, const Pic *mask) {
  layerBegin();
  for (u32 y = 0; y < pc.h; y++)
    for (u32 x = 0; x < pc.w; x++) {
      u32 i = picIdx(pc, x, y);
      if (!i)
        continue;
      const u8 *c = pc.pal + i * 4;
      if (!(lampKind(c) & kinds) || !onCar(mask, x, y))
        continue;
      int px = x0 + (int)x, py = y0 + (int)y;
      if (px < 0 || py < 0 || px >= W || py >= H || (sr >= 0 && (px - scx > sr || scx - px > sr)))
        continue;
      g_layer[py * W + px] = 16;
    }
}
// v3.62: the drawings' rays round the lamps are small strokes apart from the lamp: pieces of under 24 pixels left out of the layer
alignas(8) static u16 g_fillStack[kHudW * kHudH];
void layerDropSmall(u32 minPx) {
  alignas(8) static u16 piece[kHudW * kHudH];
  for (int i = 0; i < W * H; i++) {
    if (g_layer[i] == 0 || g_layer[i] > 16)
      continue;
    // flood the piece (8 neighbours), marking it 32 + its value, collecting it
    u32 sp = 0, np = 0;
    g_fillStack[sp++] = (u16)i;
    g_layer[i] = (u8)(g_layer[i] + 32);
    while (sp) {
      int q = g_fillStack[--sp];
      piece[np++] = (u16)q;
      int qx = q % W, qy = q / W;  // W and H are constants: no division call
      for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
          int xx = qx + dx, yy = qy + dy;
          if ((!dx && !dy) || xx < 0 || yy < 0 || xx >= W || yy >= H)
            continue;
          int r = yy * W + xx;
          if (g_layer[r] && g_layer[r] <= 16) {
            g_layer[r] = (u8)(g_layer[r] + 32);
            g_fillStack[sp++] = (u16)r;
          }
        }
    }
    if (np < minPx)
      for (u32 k = 0; k < np; k++)
        g_layer[piece[k]] = 0;
  }
  for (int i = 0; i < W * H; i++)
    if (g_layer[i] > 32)
      g_layer[i] = (u8)(g_layer[i] - 32);
}
void layerLamp(Rgb c, u32 e, u32 minPx) {
  g_layerOn = false;
  if (!e)
    return;
  layerDropSmall(minPx);
  alignas(8) const Rgb white = { 255, 255, 255 };
  for (int y = 2; y + 2 < H; y++) {
    const u8 *row = g_layer + y * W;
    for (int x = 2; x + 2 < W; x++) {
      u32 v = row[x];
      if (!v) {  // the glow outside: 1 px stronger, 2 px fainter
        u32 n1 = row[x - 1] | row[x + 1] | row[x - W] | row[x + W];
        u32 n2 = row[x - 2] | row[x + 2] | row[x - 2 * W] | row[x + 2 * W] | row[x - W - 1] | row[x - W + 1] | row[x + W - 1] | row[x + W + 1];
        if (n1)
          blend256(x, y, c, e * 70 >> 8);
        else if (n2)
          blend256(x, y, c, e * 26 >> 8);
        continue;
      }
      u32 nb = row[x - 1] < row[x + 1] ? row[x - 1] : row[x + 1];
      u32 nv = row[x - W] < row[x + W] ? row[x - W] : row[x + W];
      nb = nb < nv ? nb : nv;
      if (nb < v) {  // the rim: the colour full, a touch of white
        blend256(x, y, c, e * v * 16 >> 8);
        blend256(x, y, white, e * v * 3 >> 8);
      } else
        blend256(x, y, c, e * v * 6 >> 8);  // the glass: ~38 %
    }
  }
}
void gQuad(int ua, int za, int ub, int zb, int uc, int zc, int ud, int zd, Rgb c, u32 a16) {
  P8 q[4] = { gp(ua, za), gp(ub, zb), gp(uc, zc), gp(ud, zd) };
  fillConvexA(q, 4, c, a16);
}
void gStrokeA(int u, int z, int deg, int len, int hw, Rgb c, u32 a16) {
  int su = hud::isin(deg), cz = hud::icos(deg);
  int nu = cz * hw >> 10, nz = -su * hw >> 10;
  int eu = u + (su * len >> 10), ez = z + (cz * len >> 10);
  gQuad(u + nu, z + nz, eu + nu, ez + nz, eu - nu, ez - nz, u - nu, z - nz, c, a16);
}
alignas(8) const int kInvN[9] = { 0, 4096, 2048, 1365, 1024, 819, 683, 585, 512 };  // 4096 / n

// the road: its edges and the lane lines, the lanes to take tinted, from the bottom to the far end
// v1.5: zCross > 0 = a turn at a junction there: our road's lanes end at the junction, the crossing road goes off to both sides
// (its edges and a dashed middle), and our road beyond the junction only as dim edges (a crossroad, not lanes to follow)
// v3.3: a line on the ground, grey
void roadLine(int ua, int za, int ub, int zb, int hw, u32 a16) {
  // v1.7.1 (the driver: "I would like it fainter far off"): in steps, less with the distance
  alignas(8) static const short kZ[6] = { 380, 480, 620, 820, 1200, 4000 };
  alignas(8) static const u8 kA[6] = { 16, 13, 10, 7, 5, 3 };
  for (int k = 0, z = za; k < 6 && z < zb; k++) {
    if (z >= kZ[k])
      continue;
    int e = kZ[k] < zb ? kZ[k] : zb;
    gQuad(ua - hw, z, ub + hw, z, ub + hw, e, ua - hw, e, kRoad, a16 * kA[k] >> 4);
    z = e;
  }
}
alignas(8) int g_yelEnd = 2000;  // where the centre line opens for a U-turn
alignas(8) bool g_cardRoad = false;  // test7: the cards' small road: the centre line yellow and double on the left, no line at the right edge
void yellowLine(int u, int za, int zb) {
  alignas(8) const Rgb yel = { 250, 200, 60 };
  for (int k = -1; k <= 1; k += 2)
    gQuad(u + k * 10 - 6, za, u + k * 10 + 6, za, u + k * 10 + 6, zb, u + k * 10 - 6, zb, yel, 16);
}
// v1.7.3-test4 (the driver: "too wide between the way and the lane's lines: bring them beside it"): how far out the road's edges are (iso,
// of 256): the carpet alone (no lanes known) has them close at its sides
alignas(8) int g_edgeU = 256;
void drawRoad(int n, const bool *take, int zEnd, int zCross = 0, bool stop = false) {
  n = n < 1 ? 3 : n > 8 ? 8 : n;
  const int ch = 130;  // the crossing road's half-width (iso)
  int zLines = zCross ? zCross - ch : stop ? zEnd : 2000;  // v1.5 stop: the arrival, the road beyond it dim
  int zTint = zCross && zEnd > zLines ? zLines : zEnd;
  for (int i = 0; i < n; i++)
    if (take[i]) {
      int a = -256 + (i * 512 * kInvN[n] >> 12), b = -256 + ((i + 1) * 512 * kInvN[n] >> 12);
      gQuad(a, 256, b, 256, b, zTint, a, zTint, g_arrowCol, 3);
    }
  for (int i = 0; i <= n; i++) {
    int u = -256 + (i * 512 * kInvN[n] >> 12);
    bool edge = i == 0 || i == n;
    if (edge)
      u = i ? g_edgeU : -g_edgeU;
    if (edge && g_cardRoad) {
      if (i == 0)
        yellowLine(u, 256, zLines < g_yelEnd ? zLines : g_yelEnd);
    } else if (edge) {
      roadLine(u, 256, u, zLines, g_edgeU < 256 ? 2 : 7, 16);  // beside the way: thin (the driver: "why so thick")
      if (zCross)  // our road on past the junction, dim
        roadLine(u, zCross + ch, u, 2000, g_edgeU < 256 ? 2 : 5, 6);
      else if (stop)
        roadLine(u, zEnd, u, 2000, 5, 6);
    } else
      for (int zz = 256; zz < zLines; zz += 220) {  // dashed, longer ahead
        int ze = zz + 110 < zLines ? zz + 110 : zLines;
        roadLine(u, zz, u, ze, 5, 16);
      }
  }
  if (zCross) {  // the crossing road, out to both sides beyond the picture
    for (int k = -1; k <= 1; k += 2) {
      int z = zCross + k * ch;
      gQuad(-1000, z - 5, -g_edgeU, z - 5, -g_edgeU, z + 5, -1000, z + 5, kRoad, 8);  // +-1000: past the sides
      gQuad(g_edgeU, z - 5, 1000, z - 5, 1000, z + 5, g_edgeU, z + 5, kRoad, 8);
    }
    for (int uu = -1000; uu < 1000; uu += 220)  // its middle, dashed
      if (uu + 110 < -g_edgeU || uu > g_edgeU)
        gQuad(uu, zCross - 4, uu + 110, zCross - 4, uu + 110, zCross + 4, uu, zCross + 4, kRoad, 6);
  }
}

// the arrow on the ground: up its lane to the turn, round, out, and its head. v1.0 AR: the shaft dim, chevrons on it marching on
// towards the head (a quarter of their spacing every 250 ms, frame = now / 250), the head bright
struct Seg {
  int u, z, deg, len;
};
alignas(8) static Seg g_seg[80];
alignas(8) static u8 g_segW[80];  // each piece's strength (of 16)
const int kWayN = 48;  // v1.8-test13: the way's own shape from the map (nexthudway.h): its places on the ground x 16
alignas(8) bool g_wayOn = false;
alignas(8) int g_wayN = 0, g_wayKind = 0, g_wu[kWayN], g_wz[kWayN];
alignas(8) u8 g_wg[kWayN];
int wyDeg(int du, int dz);
int dvLen(int x, int z);
bool wayDraw(const State &st, u32 now, bool known, int turn, int dm, int zTurn);
alignas(8) static u32 g_nseg;
void segAdd(int &u, int &z, int deg, int len) {
  if (g_nseg < 24)
    g_seg[g_nseg++] = { u, z, deg, len };
  u += hud::isin(deg) * len >> 10;
  z += hud::icos(deg) * len >> 10;
}
// v1.8-test13 (the driver: "the arrow at the end away, square and fading out"): no head: the way in pieces, each weaker from its middle on
void segFade(int from100) {  // from100: where it begins, of the whole
  alignas(8) static Seg s[80];
  const u32 n = g_nseg;
  int all = 0;
  for (u32 i = 0; i < n; i++)
    s[i] = g_seg[i], all += s[i].len;
  const int half = all * from100 / 100, step = all / 20 + 1, inv = (int)hud::udiv(1024u << 8, (u32)(all * (97 - from100) / 100 + 1));
  int at = 0;
  g_nseg = 0;
  for (u32 i = 0; i < n; i++) {
    int u = s[i].u, z = s[i].z, left = s[i].len;
    while (left > 0 && g_nseg < 80) {
      int take = at < half ? (left < half - at ? left : half - at) : left < step + 4 ? left : step;
      int t = at < half ? 0 : (at + (take >> 1) - half) * inv >> 8;
      t = t > 1024 ? 1024 : t;
      const u8 w = (u8)((1024 - ((t * t >> 10) * (3072 - 2 * t) >> 10)) >> 6);
      if (g_nseg && g_segW[g_nseg - 1] == w && g_seg[g_nseg - 1].deg == s[i].deg && g_seg[g_nseg - 1].len < 120)
        g_seg[g_nseg - 1].len += take;  // on the same way
      else
        g_segW[g_nseg] = w, g_seg[g_nseg++] = { u, z, s[i].deg, take };
      u += hud::isin(s[i].deg) * take >> 10, z += hud::icos(s[i].deg) * take >> 10;
      at += take, left -= take;
    }
  }
}
// a chevron at (u, z) pointing deg: two arms, L long, W out to each side, t thick (iso units)
void chevron(int u, int z, int deg, int L, int Wd, int t, Rgb c, u32 a16 = 16) {
  int fu = hud::isin(deg), fz = hud::icos(deg), nu = fz, nz = -fu;  // x1024
  int tu = u + (fu * L >> 11), tz = z + (fz * L >> 11);              // the tip, L / 2 ahead
  int bu = u - (fu * L >> 11), bz = z - (fz * L >> 11);              // the back's middle
  int lu = bu - (nu * Wd >> 10), lz = bz - (nz * Wd >> 10), ru = bu + (nu * Wd >> 10), rz = bz + (nz * Wd >> 10);
  int du = fu * t >> 10, dz = fz * t >> 10;
  gQuad(lu, lz, tu, tz, tu - du, tz - dz, lu - du, lz - dz, c, a16);
  gQuad(tu, tz, ru, rz, ru - du, rz - dz, tu - du, tz - dz, c, a16);
}
void edge8(P8 a, P8 b, int w8, Rgb c, u32 a16);  // below
alignas(8) int g_leftIn = 14;  // test6: how far in from the left a bend's head stays (36: beside the gear column)
alignas(8) int g_uDs = 11;
alignas(8) int g_straightOut = 900;  // test7: the U-turn's width (a 10 degree piece), how far straight on runs
// the M colours along the carpet, left to right (the basic guidance, "only its colours": the driver); a speeding warning's red blink as before
alignas(8) static const Rgb kRouteM[3] = { { 0, 182, 255 }, { 48, 72, 255 }, { 255, 22, 34 } };
void drawArrow(int u0, int zTurn, int turn, bool uturn, int hw, u32 now, int zStart = 270) {
  const bool mc = g_routeM && !(g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g);
  const int hl10 = turn ? 17 : 24, ha10 = turn ? 11 : 14;  // the head: below
  const bool bare = g_routeArrow == 0 && !g_cardRoad && !uturn;  // v1.8-test13: the basic and the M light guidance: no head
  int u = u0, z = zStart, deg = 0;
  g_nseg = 0;
  if (g_wayOn)
    for (int k = 0; k + 1 < g_wayN; k++) {
      const int du = g_wu[k + 1] - g_wu[k], dz = g_wz[k + 1] - g_wz[k];
      g_seg[g_nseg++] = { g_wu[k] >> 4, g_wz[k] >> 4, wyDeg(du, dz), (dvLen(du, dz) >> 4) + 1 };
    }
  else {
  segAdd(u, z, 0, zTurn - z);
  if (uturn)
    turn = turn < 0 ? -180 : 180;
  int steps = (turn < 0 ? -turn : turn) / 10, dir = turn < 0 ? -10 : 10, ds = uturn ? g_uDs : 15;  // v3.7: a tight bend (31: a wide sweep)
  for (int k = 0; k < steps; k++) {  // the bend: short pieces, each 10 degrees further round
    int du = hud::isin(deg + dir / 2) * ds >> 10, dz = hud::icos(deg + dir / 2) * ds >> 10;
    if (g_nseg < 24)
      g_seg[g_nseg++] = { u, z, deg + dir / 2, ds };
    u += du;
    z += dz;
    deg += dir;
  }
  int am = turn < 0 ? -turn : turn;
  int out = uturn ? 110 : !turn ? g_straightOut : bare ? (am > 90 ? 150 : 210) : am > 90 ? 45 : g_cardRoad && am < 60 ? 230 : 80;  // straight on: a long shaft; v3.7 a turn's exit short (a sharp one shorter)
  // v3.54 (the driver: "anything that jars"): a turn's head smaller (it lay long and flat along the horizon, out to the edge): 1.7 hw
  // long, 1.1 hw either side (straight on 2.4 and 1.4 as before), its tip 14 px in from the sides
  if (turn) {  // v1.5: shorter out, so that the head's tip stays on the picture (it went off the side on a near turn)
    int su = hud::isin(deg), cz = hud::icos(deg);
    for (; out > 0; out -= 10) {
      int L = bare ? out : out + hw * hl10 / 10;
      P8 t = gp(u + (su * L >> 10), z + (cz * L >> 10));
      if (t.x >= g_leftIn * 8 && t.x <= (W - 14) * 8)
        break;
    }
  }
  segAdd(u, z, deg, out);
  }
  if (bare)
    segFade(turn && !g_wayOn ? 68 : 50);  // a plain bend shown whole
  else
    for (u32 i = 0; i < g_nseg; i++)
      g_segW[i] = 16;
  // the path, as one smooth layer (v3.4): the carpet fading into the distance, bright edges
  if (mc)  // three stripes side by side, together as wide as the one
    for (int j = 0; j < 3; j++) {
      layerBegin();
      for (u32 i = 0; i < g_nseg; i++) {
        const Seg &g = g_seg[i];
        int len = g.len + (i + 1 < g_nseg ? hw / 4 : 0), o = (j - 1) * hw * 2 / 3;
        gStrokeA(g.u + (hud::icos(g.deg) * o >> 10), g.z - (hud::isin(g.deg) * o >> 10), g.deg, len, hw / 3 + 1, kRouteM[j], g_segW[i]);
      }
      layerEnd(kRouteM[j], 232, 32);
    }
  for (int pass = mc ? 1 : 0; pass < 3; pass++) {
    if (mc) {  // the edges: the left one light blue, the right one red
      for (int k = -1; k <= 1; k += 2) {
        layerBegin();
        for (u32 i = 0; i < g_nseg; i++) {
          const Seg &g = g_seg[i];
          int len = g.len + (i + 1 < g_nseg ? hw / 4 : 0), ew = 2 + (pass == 1 ? hw >> 2 : hw * 26 >> 8);
          gStrokeA(g.u + k * (hud::icos(g.deg) * hw >> 10), g.z - k * (hud::isin(g.deg) * hw >> 10), g.deg, len, ew, kRouteM[k + 1], g_segW[i]);
        }
        layerEnd(kRouteM[k + 1], pass == 1 ? 60 : 250, pass == 1 ? 10 : 64);
      }
      continue;
    }
    layerBegin();
    for (u32 i = 0; i < g_nseg; i++) {
      const Seg &g = g_seg[i];
      int len = g.len + (i + 1 < g_nseg ? hw / 4 : 0);
      if (pass == 0) {
        gStrokeA(g.u, g.z, g.deg, len, hw, g_arrowCol, g_segW[i]);
        continue;
      }
      int su = hud::isin(g.deg), cz = hud::icos(g.deg);
      int eu = cz * hw >> 10, ez = -su * hw >> 10;  // to an edge
      // the edge's half-width as multiplications (hw / 3, / 9, / 4, / 10): a divisor picked by the pass becomes a division by a
      // variable at -Os (an __aeabi_idiv import the car's libc lacks)
      int ew = 2 + (pass == 1 ? hw >> 2 : hw * 26 >> 8);
      for (int k = -1; k <= 1; k += 2)
        gStrokeA(g.u + k * eu, g.z + k * ez, g.deg, len, ew, g_arrowCol, g_segW[i]);
    }
    layerEnd(g_arrowCol, pass == 0 ? 176 : pass == 1 ? 60 : 250, pass == 0 ? 20 : pass == 1 ? 10 : 64);  // the carpet, its soft and its bright edges
  }
  // the chevrons, every 3 hw along the shaft, moving on a quarter of that every frame. v3.7: on the straight shaft only (before
  // the bend; a straight road: all of it), under the head (they lay over the bend and the head)
  {
    // v3.41 (the driver: "the flowing arrows should go round the bend to the end"): along the whole way, the bend and the exit too,
    // turning with it, fading out just before the head (was: the straight shaft only)
    int total = 0;
    for (u32 i = 0; i < g_nseg; i++)
      total += g_seg[i].len;
    int sp = hw * 3, L = hw * 10 / 10, Wd = hw * 7 / 10, t = hw * 4 / 10;
    // v3.38 (the driver: "the basic route's arrows should flow, premium"): flowing on smoothly (one place every 1.2 s, every frame),
    // each fading in at the start and out before the head, over a soft glow of its own; a band of light runs along the carpet
    int phase = (int)(now % 1200u) * sp / 1200;
    u32 invSp = hud::udiv(16u << 8, (u32)(sp > 0 ? sp : 1));  // 16 / sp, x256
    g_fastUntil = now + 300;
    for (int pass = 0; pass < 2; pass++) {
      layerBegin();
      for (int at = phase + L / 2; at < total - L / 2; at += sp) {
        int rest = at;
        u32 i = 0;
        while (i + 1 < g_nseg && rest >= g_seg[i].len)
          rest -= g_seg[i++].len;
        const Seg &g = g_seg[i];
        int cu = g.u + (hud::isin(g.deg) * rest >> 10), cz2 = g.z + (hud::icos(g.deg) * rest >> 10);
        int in = at - L / 2, out = total - L / 2 - at;  // from the start, to the end
        u32 a16 = 16;
        if (in < sp)
          a16 = (u32)in * invSp >> 8;
        if (out < sp) {
          u32 b = (u32)out * invSp >> 8;
          a16 = b < a16 ? b : a16;
        }
        a16 = a16 > 16 ? 16 : a16;
        a16 = a16 * g_segW[i] >> 4;
        if (pass == 0)
          chevron(cu, cz2, g.deg, L + hw / 3, Wd + hw / 5, t * 2, g_arrowCol, a16);  // the glow
        else
          chevron(cu, cz2, g.deg, L, Wd, t, g_arrowCol, a16);
      }
      layerEnd(pass ? kWhite : g_arrowCol, pass ? 235 : 110, pass ? 70 : 30);
    }
    {  // the band of light along the carpet, once every 2 s
      int all = 0;
      for (u32 i = 0; i < g_nseg; i++)
        all += g_seg[i].len;
      int at = (int)(now % 2000u) * (all + hw * 4) / 2000 - hw * 2;
      if (at > 0 && at < all) {
        int rest = at;
        u32 i = 0;
        while (i + 1 < g_nseg && rest >= g_seg[i].len)
          rest -= g_seg[i++].len;
        const Seg &g = g_seg[i];
        int cu = g.u + (hud::isin(g.deg) * rest >> 10), cz2 = g.z + (hud::icos(g.deg) * rest >> 10);
        layerBegin();
        gStrokeA(cu, cz2, g.deg, hw / 2, hw, kWhite, g_segW[i]);
        layerEnd(kWhite, 90, 30);
      }
    }
  }
  if (bare)
    return;
  // the head: v3.7 2.8 hw across, 2.4 hw long (3.6 x 3.2: too large on a near turn), bright
  int su = hud::isin(deg), cz = hud::icos(deg);
  int nu = cz * hw * ha10 / 10 >> 10, nz = -su * hw * ha10 / 10 >> 10;
  int tu = u + (su * hw * hl10 / 10 >> 10), tz = z + (cz * hw * hl10 / 10 >> 10);
  P8 tri[3] = { gp(u + nu, z + nz), gp(tu, tz), gp(u - nu, z - nz) };
  // v3.44 (the driver: "the triangle at the way's end jars: the same colour, or prettier"): the head as part of the carpet: the same
  // glass (its strength by the row, as the carpet's) and the same bright edges, no white rim or core
  if (mc)  // the head's three parts, from its back edge to its tip
    for (int j = 0; j < 3; j++) {
      auto at = [&](int m) { int q = (m * 2 - 3) * hw * ha10 / 30; return gp(u + (cz * q >> 10), z - (su * q >> 10)); };
      P8 a = at(j), b = at(j + 1), t3[3] = { b, tri[1], a };
      layerBegin();
      fillConvexA(t3, 3, kRouteM[j], 16);
      layerEnd(kRouteM[j], 232, 32);
    }
  else {
    layerBegin();
    fillConvexA(tri, 3, g_arrowCol, 16);
    layerEnd(g_arrowCol, 176, 20);
  }
  if (!mc)
    layerBegin();
  for (int k = 0; k < 3; k++) {
    P8 a = tri[k], b = tri[(k + 1) % 3];
    int dx = b.x - a.x, dy = b.y - a.y, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    int len = adx > ady ? adx + (ady * 3 >> 3) : ady + (adx * 3 >> 3);
    if (len <= 0 || k == 2)  // the back edge left open (it joins the carpet)
      continue;
    int w8 = 9;
    int ox = (int)hud::udiv((u32)(ady * w8), (u32)len), oy = (int)hud::udiv((u32)(adx * w8), (u32)len);
    ox = dy < 0 ? -ox : ox, oy = dx < 0 ? -oy : oy;
    P8 q[4] = { { a.x - ox, a.y + oy }, { b.x - ox, b.y + oy }, { b.x + ox, b.y - oy }, { a.x + ox, a.y - oy } };
    long long ar = 0;
    for (int j = 0; j < 4; j++)
      ar += (long long)q[j].x * q[(j + 1) & 3].y - (long long)q[(j + 1) & 3].x * q[j].y;
    if (ar < 0) {
      P8 t = q[1];
      q[1] = q[3], q[3] = t;
    }
    if (mc)
      layerBegin();
    fillConvexA(q, 4, mc ? kRouteM[k ? 0 : 2] : g_arrowCol, 16);
    if (mc)
      layerEnd(kRouteM[k ? 0 : 2], 250, 64);
  }
  if (!mc)
    layerEnd(g_arrowCol, 250, 64);
}

// how the maneuver turns: degrees (right positive), U-turn; false: not a turn this drawing knows (roundabouts, arrival, ferry)
bool turnOf(const State &st, int &turn, bool &uturn) {
  int a = st.angle < -180 ? -180 : st.angle > 180 ? 180 : st.angle, m = a < 0 ? -a : a;
  bool lht = st.side == 1;
  uturn = false;
  switch (st.type) {
    case 1: case 20: turn = -90; return true;
    case 2: case 21: turn = 90; return true;
    case 47: turn = -135; return true;
    case 48: turn = 135; return true;
    case 49: case 13: case 52: case 22: turn = -45; return true;
    case 50: case 14: case 53: case 23: turn = 45; return true;
    // v1.5.2: straight on whatever the exit angle, as the KOMBI's row (kombi.h direction); only an angle the maneuver's words name counts
    case 51: turn = 0; return true;
    case 3: case 5: case 0:
      turn = 0;
      if (!st.angTxt)
        return true;
      break;
    case 8: turn = (a ? a < 0 : lht) ? -45 : 45; return true;
    case 9: turn = !a ? 0 : a < 0 ? -45 : 45; return true;  // v1.5.2: an on-ramp by its angle (it was always to the left); none: straight on
    case 4: case 18: case 26: return false;  // v1.0: U-turns as the flat picture (laid on the ground they came back over the text)
    default:
      if (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46) || st.type == 10 || st.type == 11 ||
          st.type == 12 || st.type == 27 || (st.type >= 15 && st.type <= 17) || st.type == 24 || st.type == 25)
        return false;
      turn = 0;
  }
  // by the angle (no turn type, future types)
  if (m <= 20)
    turn = 0;
  else if (m <= 65)
    turn = a < 0 ? -45 : 45;
  else if (m <= 125)
    turn = a < 0 ? -90 : 90;
  else if (m <= 165)
    turn = a < 0 ? -135 : 135;
  else
    return false;  // a U-turn by its angle: the flat picture too
  return true;
}

// roundabouts, arrival, ferry: the plugin's own picture (hud::shapeOf), large, over the road
void shapeBox(const State &st, int bx, int by, int bw, Rgb col);
void shapePicture(const State &st) {
  shapeBox(st, 104, kMidTop, 166, g_arrowCol);  // the 240 x 120 box to 166 x 83
}
// v3.7: the maneuver's flat picture (hud::shapeOf, 240 x 120 units) into a box bw px wide at (bx, by)
void shapeBox(const State &st, int bx, int by, int bw, Rgb col) {
  alignas(8) static hud::Shape s;
  s = hud::shapeOf((u32)st.type, st.angle, (u32)st.side);
  for (u32 i = 0; i < s.n; i++) {
    P8 q[hud::kPiecePts];
    u32 k = s.k[i] < hud::kPiecePts ? s.k[i] : hud::kPiecePts;
    for (u32 j = 0; j < k; j++) {
      q[j].x = bx * 8 + s.p[i][j].x * bw * 8 / 240;
      q[j].y = by * 8 + s.p[i][j].y * bw * 8 / 240;
    }
    if (s.t[i] == 1)
      fillConvexA(q, k, kGrey, 16);  // the other roads, under
  }
  // v3.54 (the driver: "anything that jars": the U-turn a flat sticker beside the carpets): the way as glass, a translucent body with a
  // bright rim, as the carpet
  layerBegin();
  for (u32 i = 0; i < s.n; i++) {
    if (s.t[i] == 1)
      continue;
    P8 q[hud::kPiecePts];
    u32 k = s.k[i] < hud::kPiecePts ? s.k[i] : hud::kPiecePts;
    for (u32 j = 0; j < k; j++) {
      q[j].x = bx * 8 + s.p[i][j].x * bw * 8 / 240;
      q[j].y = by * 8 + s.p[i][j].y * bw * 8 / 240;
    }
    fillConvexA(q, k, col, 16);
  }
  layerGlass(col);
}


const char *unitName(int u) {
  alignas(8) static const char *const k[5] = { "km", "mi", "m", "yd", "ft" };
  return u >= 0 && u < 5 ? k[u] : "";
}

// a route: the street on top, the distance big on the left, the road with its lanes and the arrow on the right, what is left below
// v1.5: each lane's directions painted on the road, as the arrows on a real road. Each mark is drawn as one smooth shape: strokes
// with round ends and joins (the distance to each piece of a polyline, squared, against the stroke's half-width squared: no gaps
// where pieces meet) and a head, designed in a lane 40 units wide (x right, y up the road), placed at the lane's bottom and taken
// towards the vanishing point as it goes up the road (narrower and leaning, as paint seen from the seat). The way to take from the
// lane cyan, its other ways white; good / preferred lanes bright, the rest dim.
alignas(8) int g_markTall = 9;  // the lane marks' height, 9 = as drawn; v1.5.1 (the driver: "too tall"): 6 in the floating style
struct MarkMap {
  int bx, by, vx, d, s, invD, ox;  // ox: v1.5.1: the design moved across, quarter units (0: its stem in the lane's middle)
  // 1/8 px: the lane's bottom centre, the vanishing x; d = rows to the horizon (px); s = px per unit x256
  P8 at(int x4, int y4) const {  // a point of the design, in units x4 (quarter units)
    // up the road y units: y * s / 256 px up; across: towards the vanishing point by the height's share of the way to the horizon
    // v3.73: x 0.56 (was 0.375: the redrawn marks' branch and heads ran together; v3.43 had found 0.75 too tall)
    int up8 = y4 * s * g_markTall >> 11;                    // 1/8 px (x4 units * s/256 px * 8 / 4), laid on the road
    int k = (d * 8 - up8) * invD >> 8;              // the remaining share x256 (invD = 65536 / (d*8))
    int x8 = bx + ((x4 + ox) * s >> 7) - vx;              // across, 1/8 px from the vanishing x at the bottom
    P8 p;
    p.x = vx + (x8 * k >> 8);
    p.y = by - up8;
    return p;
  }
  // v1.5.2: a head's point: leaning as the paint does at row yr only (its own rows upright): leaned with an outer lane, a head to the
  // left ended up pointing to the right
  P8 atH(int x4, int y4, int yr) const {
    P8 p = at(x4, yr);
    p.x = (p.x + at(x4, y4).x) >> 1;  // the head leans half as much as its stem (the driver: the turns' marks lean more)
    p.y = by - (y4 * s * g_markTall >> 11);
    return p;
  }
};
// a lane's mark is gathered first (its strokes' points and its heads, each with its colour), then drawn in one pass: each sample
// takes the first piece it falls in (cyan before white), so where pieces overlap nothing is drawn twice (a dim lane's joins stayed
// brighter otherwise)
struct MarkPiece {
  u8 kind, cyan;  // 0 a stroke over pts[a..b), 1 a head over pts[a..a+3)
  u8 a, b;
};
alignas(8) static P8 g_mkPt[64];
alignas(8) static MarkPiece g_mkPc[16];
alignas(8) static u32 g_mkNp, g_mkNc;
void mkStart(bool cyan) {
  if (g_mkNc < 16)
    g_mkPc[g_mkNc] = { 0, (u8)cyan, (u8)g_mkNp, (u8)g_mkNp };
}
void mkPoint(const P8 &p) {
  if (g_mkNp < 64 && g_mkNc < 16) {
    g_mkPt[g_mkNp++] = p;
    g_mkPc[g_mkNc].b = (u8)g_mkNp;
  }
}
void mkEnd() {
  if (g_mkNc < 16)
    g_mkNc++;
}
void mkHead(const MarkMap &m, int ax, int ay, int bx, int by, int cx, int cy, bool cyan) {
  if (g_mkNp + 3 > 64 || g_mkNc >= 16)
    return;
  g_mkPc[g_mkNc++] = { 1, (u8)cyan, (u8)g_mkNp, (u8)(g_mkNp + 3) };
  g_mkPt[g_mkNp++] = m.at(ax, ay);
  g_mkPt[g_mkNp++] = m.at(bx, by);
  g_mkPt[g_mkNp++] = m.at(cx, cy);
}
void mkHeadH(const MarkMap &m, int ax, int ay, int bx, int by, int cx, int cy, int yr, bool cyan) {  // v1.5.2: by atH
  if (g_mkNp + 3 > 64 || g_mkNc >= 16)
    return;
  g_mkPc[g_mkNc++] = { 1, (u8)cyan, (u8)g_mkNp, (u8)(g_mkNp + 3) };
  g_mkPt[g_mkNp++] = m.atH(ax, ay, yr);
  g_mkPt[g_mkNp++] = m.atH(bx, by, yr);
  g_mkPt[g_mkNp++] = m.atH(cx, cy, yr);
}
bool inPiece(const MarkPiece &pc, int x, int y, long long w2) {
  if (pc.kind == 1) {
    const P8 &a = g_mkPt[pc.a], &b = g_mkPt[pc.a + 1], &c = g_mkPt[pc.a + 2];
    long long d1 = (long long)(b.x - a.x) * (y - a.y) - (long long)(b.y - a.y) * (x - a.x);
    long long d2 = (long long)(c.x - b.x) * (y - b.y) - (long long)(c.y - b.y) * (x - b.x);
    long long d3 = (long long)(a.x - c.x) * (y - c.y) - (long long)(a.y - c.y) * (x - c.x);
    return (d1 >= 0 && d2 >= 0 && d3 >= 0) || (d1 <= 0 && d2 <= 0 && d3 <= 0);
  }
  for (u32 i = pc.a; i + 1 < pc.b; i++) {
    long long ax = g_mkPt[i].x, ay = g_mkPt[i].y, dx = g_mkPt[i + 1].x - ax, dy = g_mkPt[i + 1].y - ay;
    long long qx = x - ax, qy = y - ay, dot = qx * dx + qy * dy, len2 = dx * dx + dy * dy;
    if (dot <= 0) {
      if (qx * qx + qy * qy <= w2)
        return true;
    } else if (dot >= len2) {
      long long rx = qx - dx, ry = qy - dy;
      if (rx * rx + ry * ry <= w2)
        return true;
    } else {
      long long cr = qx * dy - qy * dx;
      if (cr * cr <= w2 * len2)
        return true;
    }
  }
  return false;
}
alignas(8) int g_markTop8 = 99999;  // v3.73: the lane marks' highest point this frame (1/8 px), for the floating darts above them
// aw16: the white pieces' share (the ways not to take, beside the way to take); by default as the cyan ones
void mkDraw(int hw, u32 a16, int aw16 = -1) {
  if (!g_mkNp)
    return;
  int x0 = g_mkPt[0].x, x1 = x0, y0 = g_mkPt[0].y, y1 = y0;
  for (u32 i = 1; i < g_mkNp; i++) {
    x0 = g_mkPt[i].x < x0 ? g_mkPt[i].x : x0;
    x1 = g_mkPt[i].x > x1 ? g_mkPt[i].x : x1;
    y0 = g_mkPt[i].y < y0 ? g_mkPt[i].y : y0;
    y1 = g_mkPt[i].y > y1 ? g_mkPt[i].y : y1;
  }
  g_markTop8 = y0 - hw < g_markTop8 ? y0 - hw : g_markTop8;
  int px0 = (x0 - hw) >> 3, px1 = ((x1 + hw) >> 3) + 1, py0 = (y0 - hw) >> 3, py1 = ((y1 + hw) >> 3) + 1;
  px0 = px0 < 0 ? 0 : px0;
  py0 = py0 < 0 ? 0 : py0;
  px1 = px1 > W ? W : px1;
  py1 = py1 > kSafeBottom + 1 ? kSafeBottom + 1 : py1;
  long long w2 = (long long)hw * hw;
  for (int py = py0; py < py1; py++)
    for (int px = px0; px < px1; px++) {
      u32 nw = 0, nc = 0;
      for (int sy = 1; sy < 8; sy += 2)
        for (int sx = 1; sx < 8; sx += 2) {
          int x = px * 8 + sx, y = py * 8 + sy;
          int hit = -1;
          for (int pass = 1; pass >= 0 && hit < 0; pass--)  // cyan pieces first
            for (u32 k = 0; k < g_mkNc && hit < 0; k++)
              if (g_mkPc[k].cyan == pass && inPiece(g_mkPc[k], x, y, w2))
                hit = pass;
          nc += hit == 1;
          nw += hit == 0;
        }
      if (nc)
        blend(px, py, g_routeM ? kRouteM[0] : kCyan, nc * a16 >> 4);
      if (nw)
        blend(px, py, kWhite, nw * (aw16 < 0 ? a16 : (u32)aw16) >> 4);
    }
}
// one way of a lane: -1 left, 1 right, 0 straight, 2 / -2 a U-turn to the right / left. Every way starts at the lane's bottom
// (0, 0), so the stem is part of each, and they meet without a gap. The design in quarter units, the lane 40 units = 160 wide:
// v1.5: all as tall (to 102): straight on up to 70 and its head; a turn up to 60, round a quarter circle to (38, 80) and its head
// sideways; a U-turn up to 60, round a half circle 48 across to 102, down to 28 and its head down to 0
// v3.73 (the driver: "the lane arrows on the road, straight + right looks odd: redraw them all"): as Korean road paint. Units: half a
// lane 20, the marks up to 102. Straight: the stem to 70, its head 66 .. 102 (44 wide). A turn alone: the stem to 50, a round
// corner (radius 16) into a short bar at 66 and the head sideways (tip 48 out). A turn with straight on (combo): a branch off the
// stem at 22, round (radius 12) into a bar at 34 and a smaller head (tip 42 out, 36 tall), clear below the straight head. U-turn: up
// to 56, a half circle 40 across to 96, down to 34 and its head down.
// v1.7 (a driver's photo: "U-turn and left lie on each other"): a U-turn beside another way of its lane (low) leaves the stem low
// down, small, as the road paint has it; the left turn then stands above it (high), and between it and straight on when there are all three
void markWay(const MarkMap &m, int way, bool cyan, bool combo = false, bool withU = false) {
  mkStart(cyan);
  mkPoint(m.at(0, 0));
  if (way == 0 && withU) {  // straight on above a turn and a U-turn: its head small, clear of the turn's
    mkPoint(m.at(0, 90));
    mkEnd();
    mkHead(m, -16, 88, 0, 114, 16, 88, cyan);
  } else if (way == 0) {
    mkPoint(m.at(0, 70));
    mkEnd();
    mkHead(m, -22, 66, 0, 102, 22, 66, cyan);
  } else if (way == 3 || way == -3) {  // v3.73: a diagonal (20 .. 70 degrees): the stem, then on at 45 degrees, its head that way
    int sx = way > 0 ? 1 : -1;
    int y0 = combo ? 26 : 48, e = combo ? 16 : 22;
    mkPoint(m.at(0, y0));
    mkPoint(m.at(sx * e, y0 + e));
    mkEnd();
    int hx = sx * e, hy = y0 + e, t = combo ? 24 : 30, w = combo ? 15 : 19;  // the head: tip t on along 45 degrees, half width w
    if (g_markTall == 6) {  // v1.5.2: laid flat a head at 45 degrees was a lump: its corner to the way, a level and an upright edge
      mkHeadH(m, hx + sx * 16, hy + 26, hx - sx * 16, hy + 26, hx + sx * 16, hy - 46, hy, cyan);
      return;
    }
    mkHeadH(m, hx - sx * w * 7 / 10, hy + w * 7 / 10, hx + sx * t * 7 / 10, hy + t * 7 / 10, hx + sx * w * 7 / 10, hy - w * 7 / 10, hy, cyan);
  } else if ((way == 2 || way == -2) && withU) {
    int sx = way > 0 ? 1 : -1;
    mkPoint(m.at(0, 20));
    for (int t = 15; t <= 165; t += 15)
      mkPoint(m.at(sx * (16 - (hud::icos(t) * 16 >> 10)), 20 + (hud::isin(t) * 24 >> 10)));
    mkPoint(m.at(sx * 32, 20));
    mkEnd();
    if (g_markTall == 6)
      mkHeadH(m, sx * 32 - 15, 26, sx * 32, -14, sx * 32 + 15, 26, 18, cyan);
    else
      mkHeadH(m, sx * 32 - 14, 20, sx * 32, -4, sx * 32 + 14, 20, 20, cyan);
  } else if ((way == 1 || way == -1) && withU) {
    int sx = way, yb = combo ? 64 : 82, r = combo ? 10 : 14, h = combo ? 14 : 19;
    mkPoint(m.at(0, yb - r));
    for (int t = 15; t <= 90; t += 15)
      mkPoint(m.at(sx * (r - (hud::icos(t) * r >> 10)), yb - r + (hud::isin(t) * r >> 10)));
    mkPoint(m.at(sx * 24, yb));
    mkEnd();
    h = g_markTall == 6 ? h * 3 / 2 : h;
    mkHeadH(m, sx * 24, yb + h, sx * 44, yb, sx * 24, yb - h, yb, cyan);
  } else if (way == 1 || way == -1) {
    int sx = way;
    int y0 = combo ? 22 : 50, r = combo ? 12 : 16;
    if (g_markTall == 6 && !combo) {  // v1.5.2 (floating): the paint there is 2.7 times as wide as tall: a short, tall head (it was a lump)
      const int up = 8;  // a longer stem, its lean in sight
      mkPoint(m.at(0, 42 + up));
      mkPoint(m.at(sx * 5, 56 + up));
      mkPoint(m.at(sx * 12, 61 + up));
      mkPoint(m.at(sx * 26, 61 + up));
      mkEnd();
      mkHeadH(m, sx * 24, 61 + up + 40, sx * 48, 61 + up, sx * 24, 61 + up - 40, 61 + up, cyan);
      return;
    }
    mkPoint(m.at(0, y0));
    for (int t = 15; t <= 90; t += 15)
      mkPoint(m.at(sx * (r - (hud::icos(t) * r >> 10)), y0 + (hud::isin(t) * r >> 10)));
    int yb = y0 + r, xb = combo ? 24 : 28;
    mkPoint(m.at(sx * xb, yb));
    mkEnd();
    if (combo && g_markTall == 6)
      mkHeadH(m, sx * xb, yb + 24, sx * 42, yb, sx * xb, yb - 24, yb, cyan);
    else if (combo)
      mkHeadH(m, sx * xb, yb + 18, sx * 42, yb, sx * xb, yb - 18, yb, cyan);
    else
      mkHeadH(m, sx * xb, yb + 22, sx * 48, yb, sx * xb, yb - 22, yb, cyan);
  } else {
    int sx = way > 0 ? 1 : -1;
    mkPoint(m.at(0, 56));
    for (int t = 15; t <= 165; t += 15) {
      int ux = 20 - (hud::icos(t) * 20 >> 10), uy = 56 + (hud::isin(t) * 40 >> 10);
      mkPoint(m.at(sx * ux, uy));
    }
    mkPoint(m.at(sx * 40, 56));
    mkPoint(m.at(sx * 40, 34));
    mkEnd();
    if (g_markTall == 6)
      mkHeadH(m, sx * 40 - 18, 44, sx * 40, 2, sx * 40 + 18, 44, 34, cyan);
    else
      mkHeadH(m, sx * 40 - 18, 34, sx * 40, 8, sx * 40 + 18, 34, 34, cyan);
  }
}
// an angle's way as markWay draws it
int wayOf(int a) {
  int am = a < 0 ? -a : a;
  return am < 20 ? 0 : am >= 150 ? (a > 0 && a < 180 ? 2 : -2) : am <= 70 ? (a < 0 ? -3 : 3) : (a < 0 ? -1 : 1);
}
// v1.5.2: every way of a lane, the way to take first (out[0] when hl is known). TMAP names the way to take in the highlight angle ONLY
// and the lane's other ways in the angles ("2/0/-90": straight on to take, also left): until v1.5.1 only the angles were drawn, so a
// straight + left lane to go straight on in showed a bright left arrow alone, the one way not to take.
// Every way as the navigation gives it (the driver: "do not judge, use what TMAP or Naver Map sends"): none left out, none guessed.
u32 laneWays(const Lane &ln, int *out, bool *named = nullptr) {
  u32 n = 0;
  bool hl = ln.hl != 1000;
  if (hl)
    out[n++] = ln.hl;
  for (u32 k = 0; k < ln.na && k < 4; k++) {
    int a = ln.ang[k];
    bool dup = false;
    for (u32 q = 0; q < n && !dup; q++)
      dup = wayOf(out[q]) == wayOf(a);
    if (!dup)
      out[n++] = a;
  }
  if (named)
    *named = hl;
  return n;
}
// zm: where on the road the marks are painted (iso z): a little before the turn, so that they come nearer and grow as the car does
// skip: a lane whose mark is left out (the arrow is drawn up it instead), -1 none
void drawLaneMarks(const State &st, int n, int zm, u32 skipMask = 0) {  // v3.43: skipMask: the lanes the arrows run up
  int lw = 512 * kInvN[n] >> 12;  // a lane's width (iso)
  const int z0 = zm;
  for (int i = 0; i < n; i++) {
    const Lane &ln = st.lanes[i];
    alignas(8) int ways[8];
    bool named = false;
    u32 nw = laneWays(ln, ways, &named);  // v1.5.2: the way to take (ways[0]) always among them
    if (!nw || (skipMask >> i & 1))
      continue;
    int u = -256 + ((2 * i + 1) * 256 * kInvN[n] >> 12);
    P8 b = gp(u, z0), r = gp(u + lw / 2, z0);
    MarkMap m;
    m.bx = b.x;
    m.by = b.y;
    // v3.73 (the driver's look at the redrawn marks: the outer lanes' arrows lay over sideways): each mark upright, narrowing to its
    // own middle (was leaning to the road's vanishing point: an outer lane's straight arrow read as a diagonal)
    m.vx = g_roadX * 8;  // test7 (the driver: "the carpet's lane arrows lean with the lanes too, as the floating ones")
    m.d = (b.y >> 3) - kHorizon;
    m.d = m.d < 8 ? 8 : m.d;
    m.invD = hud::udiv(65536, m.d * 8);
    int halfPx8 = r.x - b.x;  // half the lane, 1/8 px
    m.s = halfPx8 * 32 / 20;  // px per unit x256 (half a lane = 20 units)
    // v3.79 (the driver's photo: "these ugly floor arrows: the floor arrows matter!"): at the bottom (nearest) they grew to 21 px
    // with 2-unit paint and blurred into blobs on the HUD: one size, 22 px tall (s 420), the paint 1.5 units (finer, crisper heads)
    m.s = m.s < 420 ? 420 : m.s > 420 ? 420 : m.s;  // one size in every lane count (22 px tall)
    m.ox = 0;
    // v1.5.1 (the driver: "lean them with the lanes, not over the lines"): each mark along its own lane (to the vanishing point), its
    // whole width (not its stem) in the lane's middle, smaller if it must be; test7: the carpet's too
    int lo = -4, hi = 4;
    int uSide = 0;  // v1.7: a U-turn that shares the lane: its side
    for (u32 k = 0; k < nw && nw > 1; k++)
      if (wayOf(ways[k]) == 2 || wayOf(ways[k]) == -2)
        uSide = wayOf(ways[k]);
    for (u32 k = 0; k < nw; k++) {
      int a = ways[k], am = a < 0 ? -a : a;
      bool rt = am >= 150 ? a > 0 && a < 180 : a > 0;
      int e = am < 20 ? 22 : am >= 150 ? (uSide ? 46 : 58) : 48;
      if (am < 20 || rt)
        hi = e > hi ? e : hi;
      if (am < 20 || !rt)
        lo = -e < lo ? -e : lo;
    }
    m.ox = -(lo + hi) / 2;
    int need = ((hi - lo) / 2 * 420 >> 7) + 12, room = halfPx8 * 3 >> 2;  // 1/8 px; 3/4: the lane at the mark's top, off the lines
    if (need > room)
      m.s = (int)hud::udiv(420u * (u32)room, (u32)need);
    if (uSide && g_markTall != 6) {  // two ways small on one stem: as large as the lane lets them be (25 px tall)
      int big = (int)hud::udiv(420u * (u32)room, (u32)(need > 0 ? need : 1));
      m.s = big > 470 ? 470 : big;
      need = (hi - lo) / 2 * m.s >> 7;
    }
    // THE DRIVER'S RULE (2026-12-25): every lane mark ALWAYS leans along its lane, new ones too; never set one more upright.
    if (g_markTall != 6) {  // test7: the carpet's wide road: at most 57 degrees (v1.7.6: was 50, less than the lane itself over a route's gauge), in sight
      int most = m.d * 8 * 400 >> 8, off = m.bx - m.vx, half = need < room ? need : room;
      int l8 = (g_leftIn < 36 ? 10 : 34) * 8 + half, r8 = (W - 12) * 8 - half;
      int bx = m.bx < l8 ? l8 : m.bx > r8 ? r8 : m.bx;
      m.vx += bx - m.bx, m.bx = bx;
      m.vx = off > most ? m.bx - most : off < -most ? m.bx + most : m.vx;
    }
    int hw = m.s * 12 >> 8;  // the paint's half-width: 1.5 units (1/8 px)
    if (g_markTall == 6)
      hw = hw * 3 >> 2;  // v1.5.2: finer, so that the bend and the head stay apart
    hw = hw < 9 ? 9 : hw;
    g_mkNp = g_mkNc = 0;
    bool hasStraight = false;  // v3.73: a turn beside straight on is a branch off the stem
    for (u32 k = 0; k < nw; k++)
      hasStraight = hasStraight || wayOf(ways[k]) == 0;
    for (u32 k = 0; k < nw; k++) {
      int way = wayOf(ways[k]);
      markWay(m, way, named && k == 0, hasStraight && way != 0 && way != 2 && way != -2, uSide && (way * uSide > 0 || (way == 0 && nw > 2)));
    }
    if (ln.status >= 2)
      mkDraw(g_markTall == 6 ? hw * 2 : hw * 3, 2, named ? 0 : -1);  // v3.79: a soft glow round the lanes to take
    mkDraw(hw, ln.status >= 2 ? 16 : ln.status >= 1 ? 12 : 6, named ? 5 : -1);  // v1.5: as paint on the road; v3.35: the lanes to take bright, the rest dim
  }
}

// v3.7: the arrival: a chequered finish line across the road at the end (white squares, the dark ones the road), and a location pin
// standing on it, floating a little (up and down every 250 ms); it fades in over 0.8 s when it comes (it popped up). Nearer than
// 30 m the pin's ring glows in and out. The pin on the side the destination is (types 24 / 25).
int shownM(const State &st);  // below
// v3.13: the arrival in every theme as a jewel-like pin: a soft halo, a fine white rim, the body in the theme's colour with a light
// highlight up left, a glowing white core instead of a hole, its light on the ground; rings spreading on the ground round its foot
// (every 125 ms a step), the finish line glowing and fading out to the sides; near (50 m) "도착" in a dark pill over it
alignas(8) static const short kCos16[16] = { 1024, 946, 724, 392, 0, -392, -724, -946, -1024, -946, -724, -392, 0, 392, 724, 946 };
void disc8(int cx8, int cy8, int rx8, int ry8, Rgb c, u32 a16) {  // an ellipse, 1/8 px
  P8 q[16];
  for (int k = 0; k < 16; k++) {
    q[k].x = cx8 + (kCos16[k] * rx8 >> 10);
    q[k].y = cy8 + (kCos16[(k + 4) & 15] * ry8 >> 10);
  }
  fillConvexA(q, 16, c, a16);
}
Rgb mixW(Rgb c, int k) {  // towards white, k / 256
  Rgb o = { (u8)(c.r + ((255 - c.r) * k >> 8)), (u8)(c.g + ((255 - c.g) * k >> 8)), (u8)(c.b + ((255 - c.b) * k >> 8)) };
  return o;
}
void pinLux(int bx, int by, int r, Rgb col, u32 a, bool glow) {  // the tip at (bx, by), the head's radius r (px)
  int cy = by - (r * 17 >> 3);
  alignas(8) const Rgb white = { 255, 255, 255 };
  if (glow) {
    disc8(bx * 8, cy * 8, (r + 7) * 8, (r + 7) * 8, col, a * 2 >> 4);
    disc8(bx * 8, cy * 8, (r + 4) * 8, (r + 4) * 8, col, a * 3 >> 4);
  }
  // the rim: the shape 1 px larger in white, then the body over it
  disc8(bx * 8, cy * 8, r * 8 + 9, r * 8 + 9, white, a * 12 >> 4);
  P8 tipR[3] = { { bx * 8 - r * 6 - 9, cy * 8 + r * 5 }, { bx * 8, by * 8 + 10 }, { bx * 8 + r * 6 + 9, cy * 8 + r * 5 } };
  fillConvexA(tipR, 3, white, a * 12 >> 4);
  disc8(bx * 8, cy * 8, r * 8, r * 8, col, a);
  P8 tip[3] = { { bx * 8 - r * 6, cy * 8 + r * 5 }, { bx * 8, by * 8 }, { bx * 8 + r * 6, cy * 8 + r * 5 } };
  fillConvexA(tip, 3, col, a);
  disc8(bx * 8 - r * 3, cy * 8 - r * 3, r * 4, r * 3, mixW(col, 150), a * 7 >> 4);  // the highlight up left
  disc8(bx * 8, cy * 8, r * 4, r * 4, mixW(col, 120), a * 10 >> 4);              // the core: a glow, then white
  disc8(bx * 8, cy * 8, r * 3, r * 3, white, a);
}

// v3.52 (the driver: "다음 회전 rather than 다음 안내?"): far, a turn or U-turn named as such; anything else (straight on, an exit, a
// toll gate) stays "다음 안내"
const char *nextLabel(const State &st) {
  int t = 0;
  bool u = false;
  bool k = turnOf(st, t, u);
  return (k && (t != 0 || u)) || st.type == 4 || st.type == 18 || st.type == 26 ? tr("다음 회전") : tr("다음 안내");
}
alignas(8) u32 g_nextBig = 0;  // v1.7.1 (issue #12): the next turn's arrow and distance: 0 normal, 1 x 1.5, 2 x 2 (nexthud_next_size); v1.7.3: the street and the rest with it (guideTz)
// v1.9: farther, a turn is shown as straight on (v3.38, the driver: within 300 m only); v1.7.1 (issue #12): 300, 500, 1000 m or
// always (nexthud_turn_from)
// v1.7.3-test3 (the driver: "300 m to 500 m, and the letters grew", "the size chosen does not show at once"): inside the distance the turn's
// arrow starts from, the figure was always the largest, whatever was chosen. Now one step up in the last 300 m, wherever the arrow
// starts, from the size chosen: 0 small, 1 middle, 2 large
int distSize(int m) { return (m <= 300 ? 1 : 0) + (g_nextBig ? 1 : 0); }
alignas(8) int g_farTurnM = 300;
// v3.3: the distance in metres as the HUD shows it: the iPhone's text ("1.5" km, "800" m) with its unit; the number when no text.
// The 2026-12-17 drive: turns shown more than 1 km ahead (the number 0 while the text said km). Integer only.
int metersOf(const char *distS, int num, int units);
int leadM(int m) { return m > 300 || m < 0 ? m : m > 11 ? m - 11 : 0; }  // v2.0.2-test62: 3 m more; test60 (the driver: "tell the turn a little earlier"): the drive view's last 300 m
int shownM(const State &st) { return metersOf(st.distS, st.dist, st.units); }
int metersOf(const char *distS, int num, int units) {  // v3.43: shownM for any distance text (the route's rest too)
  int whole = 0, frac = 0, fd = 0;
  bool any = false, dot = false;
  for (const char *p = distS; *p; p++) {
    if (*p >= '0' && *p <= '9') {
      any = true;
      if (!dot)
        whole = whole * 10 + (*p - '0');
      else if (fd < 2) {
        frac = frac * 10 + (*p - '0');
        fd++;
      }
    } else if (*p == ',' && any && !dot && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9')
      continue;  // v1.5.2: "1,200": a thousands comma (it was read as 1)
    else if ((*p == '.' || *p == ',') && any)
      dot = true;
    else if (any && *p != ' ')
      break;
  }
  if (!any)
    return num;
  int f1000 = fd == 0 ? 0 : fd == 1 ? frac * 100 : frac * 10;  // the fraction in thousandths
  int m;
  if (units == 0)
    m = whole * 1000 + f1000;  // km
  else if (units == 1)
    m = whole * 1609 + f1000 * 1609 / 1000;  // mi
  else if (units == 3)
    m = whole * 914 / 1000;  // yd
  else if (units == 4)
    m = whole * 305 / 1000;  // ft
  else
    m = whole;  // m
  return m;
}
int remShownM(const State &st) { return st.remS[0] ? metersOf(st.remS, st.rem, st.remU) : -1; }  // v3.43: what is left of the route, m; -1 none
// v2.0.2 (issue #36): US units on the HUD and an iPhone that gives km and m: its distances changed as they come in; ft and mi stay as they are
void usRoute(State &st) {
  if (!g_us)
    return;
  if (st.units == 0 || st.units == 2) {
    st.units = usDist(shownM(st), st.distS, sizeof st.distS);
    st.dist = toInt(st.distS);
  }
  if (st.remS[0] && (st.remU == 0 || st.remU == 2)) {
    st.remU = usDist(remShownM(st), st.remS, sizeof st.remS);
    st.rem = toInt(st.remS);
  }
}
void boxFill(int x0, int y0, int x1, int y1, Rgb c, u32 a) {
  for (int y = y0; y <= y1; y++) {
    int in = y - y0 < 3 ? 3 - (y - y0) : y1 - y < 3 ? 3 - (y1 - y) : 0;  // the corners cut round
    in = in == 3 ? 2 : in == 2 ? 1 : in == 1 ? 0 : 0;
    for (int x = x0 + in; x <= x1 - in; x++)
      blend(x, y, c, a);
  }
}
void routeTexts(const State &st, char *num, u32 nn, char *rem, u32 rn, char *street, u32 sn) {
  u32 k = 0;
  for (const char *p = st.distS; *p && k + 1 < nn; p++)
    if ((*p >= '0' && *p <= '9') || *p == '.' || *p == ',')
      num[k++] = *p;
  num[k] = 0;
  if (!k)
    snprintf(num, nn, "%d", st.dist);
  rem[0] = 0;
  if (st.remS[0])
    snprintf(rem, rn, tr("남은 거리 %s%s"), st.remS, unitName(st.remU));
  if (st.exitNo[0])
    snprintf(street, sn, tr("출구 %s %s"), st.exitNo, st.road);
  else
    snprintf(street, sn, "%s", st.road);
}
// v3.10: the cards theme's route screen as a map card (the driver's example): on top the song (else the date and the time) and the
// street; in the middle, right, a small road in perspective (its lanes, the centre line yellow) with the way to take on it in cyan and
// a box at its end (the exit, the finish), the distance under it; left the maneuver in words and what is left; at the bottom an orange
// line across and the speed under it, large
void hLine8(int ax, int ay, int bx, int by, int h8, Rgb c, u32 a16) {  // a line as a quad, its thickness vertical (lines lying flat)
  P8 q[4] = { { ax * 8, ay * 8 - h8 }, { bx * 8, by * 8 - h8 }, { bx * 8, by * 8 + h8 }, { ax * 8, ay * 8 + h8 } };
  fillConvexA(q, 4, c, a16);
}
void vLine8(int ax, int ay, int bx, int by, int w8, Rgb c, u32 a16) {  // standing lines: the thickness across
  P8 q[4] = { { ax * 8 - w8, ay * 8 }, { ax * 8 + w8, ay * 8 }, { bx * 8 + w8, by * 8 }, { bx * 8 - w8, by * 8 } };
  fillConvexA(q, 4, c, a16);
}
const char *maneuverName(const State &st, int turn, bool known, bool uturn);
// the maneuver ahead by its own name, from the type the navigation gives (nothing guessed): its exits and lane keeps told apart
const char *nextName(const State &st) {
  switch (st.type) {
    case 22: return tr("왼쪽 출구");
    case 23: return tr("오른쪽 출구");
    case 8: return tr("출구");
    case 9: return tr("진입로");
    case 13: return tr("왼쪽 유지");
    case 14: return tr("오른쪽 유지");
    case 15: case 16: case 17: return tr("페리");
  }
  int t = 0;
  bool u = false, k = turnOf(st, t, u);
  return maneuverName(st, t, k, u);
}
// the maneuver's flat arrow fitted into a box (its own bounds, not the 240 x 120 field), solid; returns its width
int nextArrow(const State &st, int bx, int by, int bw, int bh, Rgb col) {
  alignas(8) static hud::Shape s;
  s = hud::shapeOf((u32)st.type, st.angle, (u32)st.side);
  int x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999;
  for (u32 i = 0; i < s.n; i++)
    for (u32 j = 0; j < s.k[i] && j < hud::kPiecePts; j++) {
      int x = s.p[i][j].x, y = s.p[i][j].y;
      x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
    }
  if (!s.n || x1 <= x0 || y1 <= y0)
    return 0;
  int sx = (int)hud::udiv((u32)bw * 2048, (u32)(x1 - x0)), sy = (int)hud::udiv((u32)bh * 2048, (u32)(y1 - y0)), k = sx < sy ? sx : sy;  // 1/8 px in 1/256
  int w = (x1 - x0) * k >> 11, ox = bx * 8, oy = by * 8 + (bh * 8 - ((y1 - y0) * k >> 8)) / 2;
  for (int pass = 0; pass < 2; pass++) {  // the other roads grey under, then the way
    layerBegin();
    for (u32 i = 0; i < s.n; i++) {
      if ((s.t[i] == 1) != (pass == 0))
        continue;
      P8 q[hud::kPiecePts];
      u32 n = s.k[i] < hud::kPiecePts ? s.k[i] : hud::kPiecePts;
      for (u32 j = 0; j < n; j++)
        q[j] = { ox + ((s.p[i][j].x - x0) * k >> 8), oy + ((s.p[i][j].y - y0) * k >> 8) };
      fillConvexA(q, n, col, 16);
    }
    layerEnd(pass ? col : kGrey, 256, 256);
  }
  return w;
}
const char *maneuverName(const State &st, int turn, bool known, bool uturn) {
  if (st.type == 24)
    return tr("왼쪽 도착");  // test7: the side the navigation gives
  if (st.type == 25)
    return tr("오른쪽 도착");
  if (st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27)
    return tr("목적지");
  if (st.type == 4 || st.type == 18 || st.type == 26 || uturn)
    return tr("유턴");
  if (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46))
    return tr("회전교차로");
  if (!known)
    return st.exitNo[0] ? tr("출구") : tr("안내");
  if (turn <= -120) return tr("왼쪽 급회전");
  if (turn <= -60) return tr("좌회전");
  if (turn < 0) return tr("왼쪽 방향");
  if (turn >= 120) return tr("오른쪽 급회전");
  if (turn >= 60) return tr("우회전");
  if (turn > 0) return tr("오른쪽 방향");
  return tr("직진");
}
const int kMcL = 146;  // the small road's window: from here to the right edge
struct ModeLook;
ModeLook arrowLook();  // v3.23: below, with the chevrons
void chevronLux(int cx, int cy, int s8, int dir, const ModeLook &ml, u32 a, bool lit);
extern u32 g_fastUntil;
extern int g_chevF[2];
void laneStrip(int n, const bool *take, int zTo);
void screenCards(const State &st, const Info &in, u32 now) {
  alignas(8) static char num[32], rem[48], street[160];
  routeTexts(st, num, sizeof num, rem, sizeof rem, street, sizeof street);
  bool red = g_w.on && g_w.red && ((now / 300) & 1);
  g_arrowCol = red ? kRed : kCyan;
  alignas(8) const Rgb warm = { 255, 236, 200 }, yel = { 250, 200, 60 };
  // the top: the song, else the date and the time; the street (the warning in its place)
  alignas(8) char d[40], tm[16], top[200];
  dateTime(d, sizeof d, tm, sizeof tm);
  const bool topDate = !(st.song[0] && g_songVisible);
  if (!topDate)
    snprintf(top, sizeof top, "♪ %s", st.song);
  else
    snprintf(top, sizeof top, "%s  %s", d, tm);
  // the turn: far ones (over 1 km) straight on, as on the other themes
  int turn = 0;
  bool uturn = false;
  bool known = turnOf(st, turn, uturn);
  const char *name = maneuverName(st, turn, known, uturn);
  bool arriveType = st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27;
  bool uType = st.type == 4 || st.type == 18 || st.type == 26;
  int dm = shownM(st);
  if (dm > g_farTurnM && !arriveType) {
    known = true;
    turn = 0;
    uType = false;
  }
  // the lanes (the iPhone's own for this junction only, as v3.5), else two
  int nl = st.laneOwn != 2 ? st.nl : 0;  // v3.43 (the driver: "the lanes sooner"): held ones of this junction too
  int n = nl > 0 ? (nl > 8 ? 8 : nl) : 1;  // v1.5.2: all eight; none from the iPhone: one way up the middle, no made-up lanes
  // test7 (the driver: "the cards' way does not follow its lane", "no sense of distance"): the small road by the same ground
  // projection as the carpet's (it was a drawing of its own: a road straight up, a bend of one size, the lanes gone at a turn): the
  // lanes, the way in its lane, the turn nearer and larger as the car comes to it, all in a window of its own on the right
  bool junction = known && turn && !uType;
  {  // the street (the warning in its place); v3.37: a turn's way rises into its row: then on the left
    bool junctionT = junction || uType || arriveType || !known;
    g_tz = g_w.on && g_w.text[0] && g_warnBig ? 20 : 16;
    const char *t2 = g_w.on && g_w.text[0] ? warnText(junctionT ? kMcL - 26 : 200) : street;
    while (g_tz > 16 && textWidth(kSmall, t2) > (junctionT ? kMcL - 26 : 236))  // v1.7.8: whole
      g_tz--, t2 = warnText(junctionT ? kMcL - 26 : 200);
    bool sec = secOn();
    if (sec) {  // v2.0.2-test51: what is left of the section check after its average
      const int cw = junctionT ? kMcL - 38 : 180;
      g_secBar = 22;
      while (g_tz > 12 && textWidth(kSmall, avgForm(cw)) + 10 + secMarkW() > cw)
        g_tz--;
      t2 = avgForm(cw);
      sec = textWidth(kSmall, t2) + 10 + secMarkW() <= cw;
    }
    Rgb c2 = g_w.on && g_w.text[0] ? (g_w.red ? kRed : g_w.avg ? kCyan : kAmber) : warm;
    if (t2[0]) {
      if (t2 == street)
        g_tz = guideTz();
      if (junctionT)
        textFit(kSmall, 20, tzY(24, g_tz) - (g_tz > 16 ? 2 : 0), t2, c2, kMcL - 26);
      else
        textFit(kSmall, 20, tzY(24, g_tz) - (g_tz > 16 ? 2 : 0), t2, c2, 236);  // test7: on the left as at a turn (it jumped between the middle and the left)
      if (sec)
        secMark(20 + textWidth(kSmall, t2) + 10, tzY(24, g_tz) - (g_tz > 16 ? 2 : 0), 40, c2);
      g_tz = 16;
    }
  }
  // the song after the street: the street's faded ends (a long one scrolling) wiped its foot
  g_tz = g_infoBig ? 20 : 16;
  while (topDate && g_tz > 12 && textWidth(kSmall, top) > 176)  // v1.7.7: the date and the time whole
    g_tz--;
  textCentre(kSmall, W / 2, tzY(0, g_tz) - (g_tz > 16 ? 1 : 0), top, warm, 176);  // test7: the turn signal's arrows at both ends (x 17 .. 44)
  g_tz = 16;
  bool taken[8] = { false };
  u32 mask = 0;
  for (int pass = 2; pass >= 1 && !mask && nl > 0; pass--)
    for (int i = 0; i < n; i++)
      if ((int)st.lanes[i].status == pass)
        taken[i] = true, mask |= 1u << i;
  int d3 = dm < 0 ? 0 : dm > 300 ? 300 : dm, at = turn < 0 ? -turn : turn;
  bool pic = !known && !arriveType && !uType;  // roundabouts and the rest: their own picture
  bool lht = st.side == 1;
  int zT = 430 + d3;  // the junction: near (430: its lanes still seen) .. far (730 from 300 m on)
  if (at >= 120)
    zT += 40;  // a sharp bend comes back towards us, a U-turn all the way
  if (uType)
    zT = 460 + d3;
  g_roadBottom = 99;
  g_roadHalf = n >= 5 ? 60 : 56;
  g_roadX = uType ? (lht ? 186 : 222) : turn > 0 && junction ? 200 : turn < 0 && junction ? 212 : 206;
  g_markTall = 6;
  g_cardRoad = true;
  int cl = g_clipL, cr = g_clipR;
  g_clipL = kMcL - 2, g_clipR = W - 10;
  alignas(8) static u8 keepTop[36 * kHudW * 4];
  if (pic && nl > 0)  // the picture above, the lanes under it (as the carpet's and the floating style's)
    memcpy(keepTop, g_hud + kHorizon * W * 4, sizeof keepTop);
  if (!pic || nl > 0)
    g_yelEnd = uType ? zT - 60 : 2000, drawRoad(n, taken, junction || uType ? zT : 1280, junction ? zT : 0), g_yelEnd = 2000;
  if (pic) {
    if (nl > 0) {
      memcpy(g_hud + kHorizon * W * 4, keepTop, sizeof keepTop);
      drawLaneMarks(st, n, 278);
      shapeBox(st, g_roadX - 36, 38, 72, g_arrowCol);
    } else
      shapeBox(st, 150, 42, 110, g_arrowCol);
  } else {
    int first = -1, last = -1;
    for (int i = 0; i < n; i++)
      if (taken[i])
        first = first < 0 ? i : first, last = i;
    int lw = 512 * kInvN[n] >> 12, hw = nl > 0 ? lw * 30 / 100 : 58;
    hw = hw > 58 ? 58 : hw < 24 ? 24 : hw;
    int li = first < 0 ? n >> 1 : turn > 0 ? last : turn < 0 || uType ? first : (first + last) >> 1;
    if (uType && lht && last >= 0)
      li = last;
    int u0 = nl > 0 ? -256 + ((2 * li + 1) * 256 * kInvN[n] >> 12) : uType ? (lht ? 128 : -128) : 0;
    bool several = (mask & (mask - 1)) != 0;
    g_leftIn = kMcL + 6;
    if (arriveType) {  // the way up to the pin, which comes nearer with the distance, on the destination's side of the road
      int zP = 480 + d3 * 2;
      g_straightOut = 10;
      drawArrow(u0, zP - 120, 0, false, hw, now);
      g_straightOut = 900;
      if (nl > 0)
        drawLaneMarks(st, n, 278, first < 0 ? 1u << li : mask);
      P8 pp = gp(st.type == 24 ? -330 : st.type == 25 ? 330 : u0, zP);
      pinLux(pp.x >> 3, pp.y >> 3, 6 + (300 - d3) * 4 / 300, kCyan, 16, true);
    } else {
      if (uType) {  // round over the centre line to the other side
        int reach = lht ? 256 - u0 + 150 : u0 + 256 + 150;
        g_uDs = reach * 10 / 115;  // 18 pieces: 11.46 times one across
        g_uDs = g_uDs < 9 ? 9 : g_uDs;
        drawArrow(u0, zT, lht ? 180 : -180, true, hw > 38 ? 38 : hw, now);
        g_uDs = 11;
      } else if (!turn && several) {
        for (int i = 0; i < n; i++)
          if (taken[i])
            drawArrow(-256 + ((2 * i + 1) * 256 * kInvN[n] >> 12), zT, 0, false, hw * 8 / 10, now);
      } else {
        if (several)
          laneStrip(n, taken, zT);
        drawArrow(u0, zT, junction ? turn : 0, false, hw, now);
      }
      if (nl > 0)
        drawLaneMarks(st, n, 278, several ? mask : 1u << li);
    }
  }
  if (st.exitNo[0] && !arriveType) {  // the exit's number where the picture leaves room; else left out (the street line has it)
    int bw = textWidth(kSmall, st.exitNo) + 8, bh = 20, bx = W - 20 - bw;
    for (int k = 0; k < 2; k++) {
      int by = k ? 76 : 44;
      bool hit = false;
      for (int y = by - 2; y < by + bh + 2 && !hit; y++)
        for (int x = bx - 2; x < bx + bw + 2 && !hit; x++) {
          const u8 *p = g_hud + (y * W + x) * 4;
          hit = p[0] > 40 || p[1] > 40 || p[2] > 40;
        }
      if (hit)
        continue;
      boxFill(bx, by, bx + bw, by + bh, warm, 16);
      text(kSmall, bx + 4, by - 5, st.exitNo, kDark);
      break;
    }
  }
  g_clipL = cl, g_clipR = cr;
  g_cardRoad = false;
  g_markTall = 9;
  // left: the maneuver in words (cyan), the distance to it when far, what is left (amber)
  int lx = 20;  // v3.60: 20 (was 12: the turn signal's bar there); test5: with the gear column chosen too (no column here: the longest name was cut)
  g_tz = guideTz();
  textFit(kSmall, lx, tzY(47, g_tz), name, g_arrowCol, kMcL - 10 - lx);
  g_tz = 16;  // what is left: no room for larger ones ("5.2km 남음" would scroll)
  if (st.remS[0]) {
    alignas(8) char r2[48];
    snprintf(r2, sizeof r2, tr("%s%s 남음"), st.remS, unitName(st.remU));
    textFit(kSmall, lx, 70, r2, kAmber, kMcL - 10 - lx);
  }
  // the orange line across, rising under the road; the gear under it left, the distance right
  alignas(8) const Rgb orange = { 255, 110, 40 };
  for (int glow = 1; glow >= 0; glow--) {
    int h = glow ? 14 : 6;
    u32 a = glow ? 4 : 16;
    hLine8(10, 110, 70, 110, h, orange, a);  // v3.23: from x 10; v3.35: 6 rows up (the gear and the distance under it were cut off)
    hLine8(70, 110, 104, 100, h, orange, a);
    hLine8(104, 100, 246, 100, h, orange, a);
    hLine8(246, 100, 254, 104, h, orange, a);
  }
  // v3.20: no speed here (the car's own HUD shows it under ours): the gear alone, bottom left
  if (in.gearR && g_gear != '-') {  // v3.57: the column choice too (the column ran over the street and the rest on the left)
    alignas(8) char g[4] = { gearLetter(), g_gear >= '1' && g_gear <= '8' ? g_gear : 0, 0, 0 };
    text(kSmall, 14, 112, g, kCyan);  // v3.35: 8 rows up
  }
  int dx = 256 - 40;  // where the turn signal's right arrow ends (left of the distance)
  if (dm > g_farTurnM && !arriveType && g_nextBig) {
    const bool mid = g_nextBig == 1;
    int w = textWidth(mid ? kMid : kBig, num), uw = textWidth(kSmall, unitName(st.units));
    dx = 256 - w - uw - 2;
    text(mid ? kMid : kBig, dx, mid ? 95 : 90, num, kWhite);
    text(kSmall, dx + w + 2, mid ? 105 : 106, unitName(st.units), kWhite);
    dx -= mid ? 44 : 52;
    const int rb = g_roadBottom;
    g_roadBottom = kSafeBottom;  // the layer reaches the road's bottom only
    nextArrow(st, dx, mid ? 104 : 105, mid ? 38 : 46, mid ? 29 : 32, kCyan);
    g_roadBottom = rb;
  } else if (dm > g_farTurnM && !arriveType) {  // v3.43 (the driver: "is it the rest or the next junction?"): far, small and named
    alignas(8) char nx[48];
    snprintf(nx, sizeof nx, "%s%s", num, unitName(st.units));
    int nw = textWidth(kSmall, nx);
    const int rb = g_roadBottom;
    g_roadBottom = kSafeBottom;
    // v1.7.3 (the driver: "the arrow, not the words 다음 회전"): as on the other themes; its name only where there is no arrow
    if (nextArrow(st, 256 - nw - 33, 105, 26, 23, kCyan))
      nw += 33, text(kSmall, 256 - nw + 33, 102, nx, kWhite);
    else {
      snprintf(nx, sizeof nx, "%s %s%s", nextLabel(st), num, unitName(st.units));  // v3.52
      nw = textWidth(kSmall, nx);
      text(kSmall, 256 - nw, 102, nx, kWhite);
    }
    g_roadBottom = rb;
    dx = 256 - nw;
  } else {
    const int z = distSize(arriveType ? 0 : dm);
    const Font &nf = z == 2 ? kBig : z ? kMid : kSmall;
    int w = textWidth(nf, num), uw = textWidth(kSmall, unitName(st.units));
    dx = 256 - w - uw - 2;  // right (the speed and the gear left need the room); v3.35: ends at x 256 (its unit was cut off)
    text(nf, dx, z == 2 ? 90 : z ? 95 : 102, num, kWhite);  // v3.35: 7 rows up (its foot was cut off)
    text(kSmall, dx + w + (z ? 2 : 0), z == 2 ? 106 : z ? 105 : 102, unitName(st.units), kWhite);
  }
  // v3.35 (the driver: "the guidance and the turn signal overlap"): in the cards theme the turn signal's arrows sit in the bottom band,
  // between the gear and the distance, clear of the maneuver's words and the map card (the screen's own side arrows are left out)
  // test7: the turn signal: <<< >>> at the ends of the song's row (run)
}
// v3.11: a row of upright chevrons pointing into the turn, standing at the far side of the junction (zTurn + 70), from the road's
// left of the middle to past its edge on the turn's side: 5 (a right angle), 4 (sharp), 3 (slight, a little higher each). They grow
// as the turn comes nearer (the road's projection), fade in from 300 to 220 m and out under 20 m; a brighter one runs along them every
// 500 ms. White cores, the glow in the drive mode's colour.
// v3.12: the chevron as in the driver's example: a sharp arrowhead with a notched back, a translucent body in the mode's deep colour,
// a fine bright rim all round and a soft halo; the lit one fuller and whiter. Points in 1/8 px.
// v3.12: the chevron as in the driver's example: a sharp arrowhead with a notched back, a translucent body in the mode's deep colour,
// a fine bright rim all round and a soft halo; the lit one fuller and whiter. Points in 1/8 px. dir 1 right, -1 left, 2 up (straight on)
alignas(8) int g_chevF[2] = { 0, -1024 };  // v3.23: dir 3: the forward way (x1024), along the cards theme's path
alignas(8) int g_chevLean = 0;  // v3.48: the upright darts' lean (sideways px x1024 per px up), 0 upright
inline P8 chevPt(int cx, int cy, int dir, int al, int ac) {  // al along the arrow (towards its tip), ac across it
  P8 p;
  if (dir == 3) {  // forward (fx, fy), across (-fy, fx)
    p.x = cx + (al * g_chevF[0] >> 10) - (ac * g_chevF[1] >> 10);
    p.y = cy + (al * g_chevF[1] >> 10) + (ac * g_chevF[0] >> 10);
  } else if (dir == 2) {  // v3.48: leaning with g_chevLean (x1024 per px up: a shear, its wings staying level as on the road)
    p.x = cx + ac + (al * g_chevLean >> 10);
    p.y = cy - al;
  } else {
    p.x = cx + dir * al;
    p.y = cy + ac;
  }
  return p;
}
void fillQuadW(P8 *q, Rgb c, u32 a16) {  // one winding for fillConvexA whatever the order
  long long ar = 0;
  for (int k = 0; k < 4; k++)
    ar += (long long)q[k].x * q[(k + 1) & 3].y - (long long)q[(k + 1) & 3].x * q[k].y;
  if (ar < 0) {
    P8 t = q[1];
    q[1] = q[3];
    q[3] = t;
  }
  fillConvexA(q, 4, c, a16);
}
void chevQuads(int cx, int cy, int s8, int dir, int grow, Rgb c, u32 a16) {  // the shape, grown by grow (1/8 px) all round
  int hs = (s8 >> 1) + grow, vs = (s8 * 154 >> 8) + grow, t = (s8 * 84 >> 8) + grow * 2;
  // each arm a parallelogram: the back end (t wide along) to the tip and the notch (t behind the tip)
  P8 up[4] = { chevPt(cx, cy, dir, -hs, -vs), chevPt(cx, cy, dir, -hs + t, -vs), chevPt(cx, cy, dir, hs, 0), chevPt(cx, cy, dir, hs - t, 0) };
  P8 dn[4] = { chevPt(cx, cy, dir, hs - t, 0), chevPt(cx, cy, dir, hs, 0), chevPt(cx, cy, dir, -hs + t, vs), chevPt(cx, cy, dir, -hs, vs) };
  fillQuadW(up, c, a16);
  fillQuadW(dn, c, a16);
}
void edge8(P8 a, P8 b, int w8, Rgb c, u32 a16) {  // a thin line any way, w8 its half width (1/8 px)
  int dx = b.x - a.x, dy = b.y - a.y, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
  int len = adx > ady ? adx + (ady * 3 >> 3) : ady + (adx * 3 >> 3);  // near enough (+-4 %)
  if (len <= 0)
    return;
  int ox = (int)hud::udiv((u32)(ady * w8), (u32)len), oy = (int)hud::udiv((u32)(adx * w8), (u32)len);
  ox = dy < 0 ? -ox : ox;  // the normal (-dy, dx), scaled to w8
  oy = dx < 0 ? -oy : oy;
  P8 q[4] = { { a.x - ox, a.y + oy }, { b.x - ox, b.y + oy }, { b.x + ox, b.y - oy }, { a.x + ox, a.y - oy } };
  fillQuadW(q, c, a16);
}
void chevronLux(int cx, int cy, int s8, int dir, const ModeLook &ml, u32 a, bool lit) {
  alignas(8) const Rgb rim = { 236, 246, 255 };
  // the halo: three rings, wide and faint to near and less faint
  chevQuads(cx, cy, s8, dir, 40, ml.glow, a * 2 >> 4);
  chevQuads(cx, cy, s8, dir, 24, ml.glow, a * 3 >> 4);
  chevQuads(cx, cy, s8, dir, 10, ml.glow, a * (lit ? 6u : 4u) >> 4);
  // the body: translucent deep colour, a lighter core towards the tip
  chevQuads(cx, cy, s8, dir, 0, ml.b, a * (lit ? 9u : 6u) >> 4);
  P8 c2 = chevPt(cx, cy, dir, s8 >> 3, 0);
  chevQuads(c2.x, c2.y, s8 * 3 >> 2, dir, 0, lit ? rim : ml.a, a * (lit ? 8u : 3u) >> 4);
  // the rim, 1.2 px, all round
  int hs = s8 >> 1, vs = s8 * 154 >> 8, t = s8 * 84 >> 8;
  P8 T = chevPt(cx, cy, dir, hs, 0), N = chevPt(cx, cy, dir, hs - t, 0);
  P8 A = chevPt(cx, cy, dir, -hs, -vs), B = chevPt(cx, cy, dir, -hs + t, -vs);
  P8 D = chevPt(cx, cy, dir, -hs, vs), C = chevPt(cx, cy, dir, -hs + t, vs);
  u32 ra = lit ? a : a * 13 >> 4;
  Rgb rc = lit ? rim : ml.a;
  edge8(B, T, 5, rc, ra);  // the outer edges to the tip
  edge8(C, T, 5, rc, ra);
  edge8(A, N, 5, rc, ra);  // the inner edges to the notch
  edge8(D, N, 5, rc, ra);
  edge8(A, B, 5, rc, ra);  // the two back ends
  edge8(D, C, 5, rc, ra);
}
// v3.12: straight on (and a turn still farther than 300 m): upright chevrons pointing up, one behind the other down the middle of the
// road, smaller and higher as they go; the bright one runs away from the car every 500 ms
// v3.20 (the driver: "dynamic, the size changing", as an AR navigation's guidance): the chevrons flow. Each one is born small and
// faint, glides along into the turn (or away up the road) growing to full size and brightness, and fades as the next comes: a
// steady stream, one cycle every 1.2 s, redrawn every 80 ms while they show (g_fastUntil).
alignas(8) u32 g_fastUntil = 0;
// v3.23: the chevrons' colours: cyan, red while a red warning blinks
ModeLook arrowLook() {
  alignas(8) const Rgb rA = { 255, 190, 180 }, rB = { 255, 70, 60 }, rG = { 255, 40, 30 };
  if (g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g && g_arrowCol.b == kRed.b)
    return { rA, rB, rG, "" };
  alignas(8) const Rgb cA = { 210, 245, 255 }, cG = { 30, 150, 200 };
  return { cA, kCyan, cG, "" };
}
// v3.24 (the driver: "in AR the arrows need a floating movement"): in the AR theme the chevrons hover over the road: lifted about
// 3 px off their light on the ground and bobbing up and down 2 .. 3 px (by their size) once every 1.6 s, each a little after the one
// before (a ripple along the stream); their light below shrinks and dims as they rise. The other themes: on the ground as before.
inline void chevFloat(int s8, int p, u32 now, int &lift8, int &shadow) {
  // v3.34 (the driver: "it looks like a wave, not floating"): all of them together, slowly (2 s), 2 px up and down (each its own
  // phase read as a ripple along the row)
  (void)p;
  int sv = hud::isin((int)(now % 2000u) * 360 / 2000);  // -1024 .. 1024
  lift8 = (s8 >> 3) + (sv * 16 >> 10);
  shadow = 224 - (sv * 32 >> 10);  // 192 .. 256 of 256
}
void chevronTall(int cx, int cy, int h8, int dir, const ModeLook &ml, u32 a, bool lit, int sweep = -1, int lenQ = 164);  // below
// v3.34 (the driver: "straight on, the near arrow bigger and the same shape as the turn's"): straight on as the turn's glass darts,
// pointing up the road, one behind the other: the near one ~50 px wide (was 26), smaller up the road, born near and gliding away
// (1.2 s a place), the second lit with the band of light; all floating together over their light on the ground; the near one never
// below row 114 (the bottom line under it).
// v3.35 (the driver: "draw the lane information well and use it", the basic theme): the lanes to take glow as a strip up the road
// from the car to the junction (a faint fill, brighter edges), so the way to go reads before the turn's darts come
void laneStrip(int n, const bool *take, int zTo) {
  int lw = 512 * kInvN[n] >> 12;
  ModeLook ml = arrowLook();
  for (int i = 0; i < n; i++) {
    if (!take[i])
      continue;
    int ua = -256 + i * lw, ub = ua + lw;
    gQuad(ua + 6, 270, ub - 6, 270, ub - 6, zTo, ua + 6, zTo, ml.glow, 3);
    gQuad(ua + 4, 270, ua + 14, 270, ua + 14, zTo, ua + 4, zTo, ml.b, 7);
    gQuad(ub - 14, 270, ub - 4, 270, ub - 4, zTo, ub - 14, zTo, ml.b, 7);
  }
}
int g_straightU = 0;  // v3.35: the straight darts' lane (road units, 0 the middle)
int g_laneHalfU = 0;  // v3.50: half the width of the lanes the darts go up (road units; 0 no lanes: no limit)
void straightChevrons(u32 now, int scale = 256) {  // v3.43: scale (x256): smaller when there are several lanes to take
  ModeLook ml = arrowLook();
  g_fastUntil = now + 400;
  // v3.44 (the driver chose B of the drafts: v3.43's stream looked "creepy", four overlapping, eight with two lanes): three a lane,
  // far apart (none over another), one place every 1.5 s, 30 px half-width near .. 12 far, fading in near and out far
  u32 ph = now % 1500u * 256u / 1500u;  // 0 .. 255 through a cycle
  P8 base = gp(g_straightU, 260);       // the lane to take (else the road's middle) near the car
  // v3.48 (the driver: "the floating arrows tilted to match the road: they look apart from it"): each points up its lane, towards
  // the vanishing point (g_roadX, kHorizon), as the lane's own lines lean (dir 3 along g_chevF)
  int vx = g_roadX * 8 - base.x, vy = kHorizon * 8 - base.y;  // vy < 0
  int avx = vx < 0 ? -vx : vx, avy = vy < 0 ? -vy : vy;
  int vlen = avx > avy ? avx + (avy * 3 >> 3) : avy + (avx * 3 >> 3);
  vlen = vlen < 8 ? 8 : vlen;
  (void)vlen;
  int lean = (int)hud::udiv((u32)(avx << 10), (u32)(avy > 8 ? avy : 8));  // sideways per px up, x1024
  lean = (vx < 0 ? -lean : lean) >> 1;  // half the lane's own lean: matching the road without lying flat
  bool upright = g_markTop8 < 99999;  // v3.78: over the upright lane marks the darts upright too, straight above their lane's mark
  if (upright)
    lean = 0;
  // v3.78 (the driver's photo: "the lanes and the floating ones still overlap", straight on): with lane marks the stream starts
  // above them (6 px clear), its near row raised and its darts smaller to match (were from row 112, through the marks)
  int nearY = 112, nearH = 30;
  if (g_markTop8 < 99999) {
    int lim = (g_markTop8 >> 3) - 6;
    if (lim < nearY) {
      nearH = 30 - (nearY - lim) * 18 / 50;  // as the row it starts on
      nearY = lim < 70 ? 70 : lim;
      nearH = nearH < 14 ? 14 : nearH;
    }
  }
  for (int k = 2; k >= 0; k--) {  // far first: the near ones over them
    int p = k * 256 + (int)ph;  // its place along the stream, x256: 0 just born near, 768 gone far off
    int gy = nearY * 8 - (p * (nearY - 62) * 8 / 768);   // its ground row: nearY (112 without marks) .. 62 (far), evenly apart
    int h8 = nearH * 8 - (p * (nearH - 12) * 8 / 768);   // half its width: nearH (30) .. 12 far
    h8 = h8 * scale >> 8;
    // v3.50 (the driver: "the arrows' lean"): no wider than its lane at its row (the lane narrows towards the horizon as the darts lean
    // with it; a side lane's darts stood out over the next lane, two lanes' streams overlapped)
    if (g_laneHalfU > 0) {
      int sp = base.y - kHorizon * 8, ab = gy - kHorizon * 8;
      int lw8 = gp(g_straightU + g_laneHalfU, 260).x - base.x;  // half the lane's width near (1/8 px)
      lw8 = lw8 < 0 ? -lw8 : lw8;
      int cap = (int)((long long)lw8 * (ab > 0 ? ab : 0) * (int)hud::udiv(65536, (u32)(sp > 8 ? sp : 8)) >> 16) * 7 >> 3;
      cap = cap < 40 ? 40 : cap;
      h8 = h8 > cap ? cap : h8;
    }
    // up the lane towards the vanishing point (g_roadX, kHorizon), by how far up the ground row is (base.y .. the horizon)
    int span = base.y - kHorizon * 8, up = base.y - gy;
    up = up < 0 ? 0 : up;
    int cx = upright ? base.x : base.x + (int)((long long)(g_roadX * 8 - base.x) * up * (int)hud::udiv(65536, (u32)(span > 8 ? span : 8)) >> 16);
    u32 a = p < 128 ? (u32)(p * 16 >> 7) : p > 640 ? (u32)((768 - p) * 16 / 128) : 16u;  // fading in near, out far
    if (!a)
      continue;
    bool lit = p >= 256 && p < 512;
    int hs = h8 * 110 >> 8;  // half its length up the road: flatter than the turn's (no overlap with the next)
    int lift8, sh;
    chevFloat(h8 * 2, p, now, lift8, sh);
    disc8(cx, gy, (h8 * 9 >> 3) * sh >> 8, (h8 >> 2) * sh >> 8, ml.glow, (a * (lit ? 6u : 3u) >> 4) * (u32)sh >> 8);  // its light on the ground
    int sweep = lit ? (p - 256) * (hs * 2) >> 8 : -1;
    g_chevLean = lean;
    chevronTall(cx + ((hs + 4) * lean >> 10), gy - hs - lift8 - 4, h8, 2, ml, a, lit, sweep, 110);
    g_chevLean = 0;
  }
}
// v3.28 (the driver's photo: a row of tall "<" across the view, pale blue-white with a glow): the turn within 300 m as a row of tall
// chevrons floating over the road, the same size side by side (no perspective), growing as the turn comes nearer (28 px tall at
// 300 m, 46 at the turn). They flow towards the turn's side, one place every second: each is born faint at the far end, grows a
// little and brightens as it goes, the one in front lit white, and fades out past the last place. Each bobs up and down on its own
// (chevFloat, a ripple along the row) over its soft light on the ground, which shrinks and dims as it rises. Faded in from 300 to
// 220 m and out under 20 m as before. Colours by the theme (arrowLook).
// v3.29 (the driver: "the ends are pointed there, flat here"): the photo's arrow is a dart, not a bent bar: a sharp tip, two sharp
// back points, the back cut in deeply to a notch about a third of the way from the tip; a bright fine rim all round over a translucent
// pale body and a soft halo. Its points: T the tip, A / D the back points, N the notch (1/8 px; dir as chevPt).
// the dart filled in one pass (its two triangles' union, 4 x 4 samples a pixel): drawn as two triangles, their shared edge (tip to
// notch) was blended twice and showed as a line down the middle
inline bool inTri(int px, int py, P8 a, P8 b, P8 c) {
  long long d1 = (long long)(b.x - a.x) * (py - a.y) - (long long)(b.y - a.y) * (px - a.x);
  long long d2 = (long long)(c.x - b.x) * (py - b.y) - (long long)(c.y - b.y) * (px - b.x);
  long long d3 = (long long)(a.x - c.x) * (py - c.y) - (long long)(a.y - c.y) * (px - c.x);
  return (d1 >= 0 && d2 >= 0 && d3 >= 0) || (d1 <= 0 && d2 <= 0 && d3 <= 0);
}
// samples: 4 (4 x 4 a pixel, the body) or 1 (the pixel's middle: the faint halos, where it does not show; 16 x cheaper)
// grad: the body's glass: the strength rises from 0.3 at the back to full at the tip and the colour from c to c2; a band of light
// (sweep, along the dart in 1/8 px from the tip; < 0: none) crosses the lit one. squash: the height x squash / 256 (the reflection)
struct DartLook {
  Rgb c, c2;
  u32 a16;
  int samples, grad, sweep, squash;
};
void dartFill(int cx, int cy, int hs, int vs, int nal, int dir, int grow, const DartLook &lk) {
  int vq = (vs + grow) * lk.squash >> 8;
  P8 T = chevPt(cx, cy, dir, hs + grow * 3 / 2, 0), N = chevPt(cx, cy, dir, nal - grow, 0);
  P8 A = chevPt(cx, cy, dir, -hs - (grow >> 1), -vq), D = chevPt(cx, cy, dir, -hs - (grow >> 1), vq);
  int x0 = T.x < A.x ? T.x : A.x, x1 = T.x > A.x ? T.x : A.x, y0 = A.y < D.y ? A.y : D.y, y1 = A.y > D.y ? A.y : D.y;
  x0 = D.x < x0 ? D.x : x0, x1 = D.x > x1 ? D.x : x1, y0 = T.y < y0 ? T.y : y0, y1 = T.y > y1 ? T.y : y1;  // v3.36: any way (dir 3)
  x0 = (x0 >> 3) - 1, x1 = (x1 >> 3) + 1, y0 = (y0 >> 3) - 1, y1 = (y1 >> 3) + 1;
  x0 = x0 < 7 ? 7 : x0, x1 = x1 > 269 ? 269 : x1, y0 = y0 < 0 ? 0 : y0, y1 = y1 > 148 ? 148 : y1;
  int len = 2 * hs + grow * 2;
  u32 inv = hud::udiv(1u << 16, (u32)(len > 8 ? len : 8));  // 2^16 / its length: no division by a variable in the loop
  int st = lk.samples == 1 ? 8 : 2, s0 = lk.samples == 1 ? 4 : 1;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      u32 n = 0;
      for (int sy = s0; sy < 8; sy += st)
        for (int sx = s0; sx < 8; sx += st) {
          int qx = x * 8 + sx, qy = y * 8 + sy;
          n += inTri(qx, qy, T, A, N) || inTri(qx, qy, T, N, D) ? 1u : 0u;
        }
      if (!n)
        continue;
      u32 cov = lk.samples == 1 ? 16u : n;  // of 16
      if (!lk.grad) {
        blend(x, y, lk.c, cov * lk.a16 >> 4);
        continue;
      }
      // the place along the dart: 0 at the back, 256 at the tip
      int al = dir == 3 ? ((x * 8 + 4 - cx) * g_chevF[0] + (y * 8 + 4 - cy) * g_chevF[1]) >> 10 : dir == 2 ? cy - (y * 8 + 4) : dir * (x * 8 + 4 - cx);  // v3.36: dir 3
      int f = (int)((u32)(al + hs + grow / 2 < 0 ? 0 : al + hs + grow / 2) * inv >> 8);
      f = f > 256 ? 256 : f;
      u32 a = (u32)(77 + (f * 179 >> 8));  // 0.3 .. 1 (of 256)
      Rgb c = { (u8)(lk.c.r + ((lk.c2.r - lk.c.r) * f >> 8)), (u8)(lk.c.g + ((lk.c2.g - lk.c.g) * f >> 8)), (u8)(lk.c.b + ((lk.c2.b - lk.c.b) * f >> 8)) };
      if (lk.sweep >= 0) {  // the band of light across the lit one, 6 px wide, soft
        int dd = (hs - al) - lk.sweep;
        dd = dd < 0 ? -dd : dd;
        if (dd < 48) {
          u32 b = (u32)(48 - dd) * 5;  // up to 240 of 256 to white
          c = { (u8)(c.r + ((255 - c.r) * b >> 8)), (u8)(c.g + ((255 - c.g) * b >> 8)), (u8)(c.b + ((255 - c.b) * b >> 8)) };
          a = a + ((256 - a) * b >> 8);
        }
      }
      blend256(x, y, c, cov * lk.a16 * a >> 8);  // (of 16) x (of 16) x (of 256) -> of 256
    }
}
// v3.30 (the driver: "more premium"): the dart as glass: a soft five-ring halo, the body a gradient from deep and faint at the back to
// pale and full at the tip, a bright white rim with a coloured outer line, a fine inner bevel line, a specular glint along the upper
// outer edge, and on the lit (front) one a band of light sweeping from tip to back. Its reflection on the ground (squashed, faint)
// with a small light, both fading as it rises (shadow: 256 on the ground).
void chevronTall(int cx, int cy, int h8, int dir, const ModeLook &ml, u32 a, bool lit, int sweep, int lenQ) {  // h8: half its height; lenQ: its length / 256
  alignas(8) const Rgb white = { 246, 250, 255 };
  int hs = h8 * lenQ >> 8, vs = h8;     // half width 0.64 of the half height (the photo's 80 x 125); straight on: flatter
  int nal = -(hs * 66 >> 8);            // the notch 0.37 of the width from the tip
  alignas(8) static const int kRing[5] = { 64, 44, 28, 16, 8 };
  alignas(8) static const u32 kRingA[5] = { 1, 2, 2, 3, 4 };
  for (int i = 0; i < 5; i++) {
    DartLook h = { ml.glow, ml.glow, a * kRingA[i] * (lit ? 3u : 2u) >> 5, 1, 0, -1, 256 };
    dartFill(cx, cy, hs, vs, nal, dir, kRing[i], h);
  }
  DartLook body = { ml.b, lit ? white : ml.a, a * (lit ? 11u : 8u) >> 4, 4, 1, lit ? sweep : -1, 256 };
  dartFill(cx, cy, hs, vs, nal, dir, 0, body);
  P8 T = chevPt(cx, cy, dir, hs, 0), N = chevPt(cx, cy, dir, nal, 0);
  P8 A = chevPt(cx, cy, dir, -hs, -vs), D = chevPt(cx, cy, dir, -hs, vs);
  // the rim: a coloured outer line, a white one on it, joints round
  edge8(T, A, 9, ml.a, a * 9 >> 4), edge8(T, D, 9, ml.a, a * 9 >> 4), edge8(A, N, 9, ml.a, a * 9 >> 4), edge8(D, N, 9, ml.a, a * 9 >> 4);
  u32 ra = lit ? a : a * 13 >> 4;
  edge8(T, A, 5, white, ra), edge8(T, D, 5, white, ra), edge8(A, N, 5, white, ra), edge8(D, N, 5, white, ra);
  disc8(T.x, T.y, 5, 5, white, ra), disc8(N.x, N.y, 5, 5, white, ra);
  // the inner bevel: a fine faint line 2 px inside
  int g = -16;
  P8 Ti = chevPt(cx, cy, dir, hs + g * 3 / 2, 0), Ni = chevPt(cx, cy, dir, nal - g, 0);
  P8 Ai = chevPt(cx, cy, dir, -hs - (g >> 1) + 10, -vs - g), Di = chevPt(cx, cy, dir, -hs - (g >> 1) + 10, vs + g);
  u32 ba = a * (lit ? 6u : 4u) >> 4;
  edge8(Ti, Ai, 3, white, ba), edge8(Ti, Di, 3, white, ba), edge8(Ai, Ni, 3, white, ba), edge8(Di, Ni, 3, white, ba);
  // the glint: the upper outer edge's middle, brighter and finer
  P8 g0 = { T.x + ((A.x - T.x) * 3 >> 3), T.y + ((A.y - T.y) * 3 >> 3) }, g1 = { T.x + ((A.x - T.x) * 6 >> 3), T.y + ((A.y - T.y) * 6 >> 3) };
  edge8(g0, g1, 4, white, a);
}
void standChevrons(int turn, int zTurn, int dm, u32 now) {
  (void)zTurn;
  // v3.73 (the driver: "the floating arrows still odd: no bending, just the turn's way, bigger as it comes"): three darts in a row
  // pointing the turn's way (30 .. 150 degrees from straight on), over the road's middle, no path, no bend; their size by the
  // distance (half height 9 px at 300 m .. 22 px at the turn); a light runs through them in the turn's way (0.8 s)
  int dmc = dm > 300 ? 300 : dm < 0 ? 0 : dm;
  u32 a = dmc > 260 && g_farTurnM <= 300 ? 8u + (u32)((300 - dmc) * 205 >> 10) : 16u;  // v1.5.2: kept until the turn is made (they went off in the last 8 m and all through the held turn)
  if (!a)
    return;
  g_fastUntil = now + 400;
  int dir = turn > 0 ? 1 : -1;
  int ang = turn < 0 ? -turn : turn;
  // v3.76 (the driver: "the floating arrows' direction is odd"): at most 90 degrees (a sharp turn pointed down and back, as if
  // reversing): a sharp turn points straight to its side, a slight one up to it at its angle (30 .. 90)
  ang = ang < 30 ? 30 : ang > 90 ? 90 : ang;
  int sa = hud::isin(ang), ca = hud::icos(ang);
  int fx = dir * sa, fy = -ca;                                    // the turn's way (x1024)
  // v3.76 (the driver: "more floating, the size change more visible"): 5 px at 300 m .. 26 px at the turn, growing faster near it
  // (eased: the last 100 m bring half the growth), the row coming down the road as it nears (row 50 far .. 76 near)
  int nq = 300 - dmc;                                             // 0 far .. 300 at the turn
  int ease = nq * nq / 300;                                       // 0 .. 300, slow far, fast near
  int h8 = (5 * 8) + ease * 27 * 8 / 300;                          // half height, 1/8 px (v3.79: up to 32 px at the turn)
  // v3.80 (the driver: "for left / right more arrows, not longer ones"): a turn of 60 degrees and more as five darts (three for a
  // slight one), the usual shape; the row within the HUD's width (4 gaps and a dart: 8.8 half heights, at most 26 px: 229 px)
  const int lenQ = 164;
  int nD = ang >= 60 ? 5 : 3;
  if (nD == 5 && h8 > 26 * 8)
    h8 = 26 * 8;
  int gap8 = h8 * 12 >> 3;  // centre to centre; v1.1 beta (the driver: "a little narrower"): 12 / 8 (was 15 / 8), the row 0.8 as wide
  ModeLook ml = arrowLook();
  int cx8 = (W / 2) * 8, cy8 = (50 + ease * 26 / 300) * 8;        // the row's middle
  bool diag = ang < 60;  // v1.5.2: a slight turn's darts one after the other along their own way (side by side they ran together)
  if (diag)
    h8 = h8 > 11 * 8 ? 11 * 8 : h8 < 7 * 8 ? 7 * 8 : h8;
  {  // v3.74: the row fitted between the distance's line (row 40) and the lane marks (4 px clear), smaller if it must be
    int lim8 = g_markTop8 < 99999 ? g_markTop8 - 4 * 8 - 6 * 8 : (kSafeBottom - 6) * 8;  // 6 px for the light under it
    int fyA = fy < 0 ? -fy : fy;
    (void)fyA;
    if (diag)
      gap8 = h8 * 12 >> 3;
    int ext = diag ? h8 + (gap8 * fyA >> 10) : h8 * 266 >> 8;     // half the row's height (the lit one larger): the row is level
    int room = lim8 - 43 * 8;  // v1.5.2: 43 (was 40: the largest darts touched the distance's figures)
    if (room < 8 * 8)
      room = 8 * 8;
    if (2 * ext > room) {
      h8 = (int)hud::udiv((u32)h8 * (u32)room, (u32)(2 * ext));
      gap8 = h8 * 12 >> 3;
      ext = diag ? h8 + (gap8 * fyA >> 10) : h8 * 266 >> 8;
    }
    if (cy8 + ext > lim8)
      cy8 = lim8 - ext;
    if (cy8 - ext < 43 * 8)
      cy8 = 43 * 8 + ext;
  }
  int ph = (int)(now % 1200u);  // the light: dart 0, 1, 2 .. in turn (each 200 ms), then a pause; one constant (two picked by nD became a division call)
  disc8(cx8, cy8 + h8 + 6 * 8, gap8 * (nD == 5 ? 3 : 2), h8 >> 2, ml.glow, a * 2 >> 4);  // their light on the ground
  for (int k = 0; k < nD; k++) {
    // v3.74: the row level (side by side towards the turn's side), each dart pointing the turn's way (a diagonal row ran into the
    // lane marks and had to shrink); v3.76: each floats up and down 3 px (1.6 s, a little after the one before: a slow wave)
    int bobDeg = (int)((now + (u32)k * 220) % 1600u) * 360 / 1600;
    int bob8 = hud::isin(bobDeg) * 3 * 8 >> 10;
    int kd = k - (nD >> 1);
    int x8 = diag ? cx8 + (kd * gap8 * fx >> 10) : cx8 + dir * kd * gap8, y8 = diag ? cy8 + (kd * gap8 * fy >> 10) : cy8 - 3 * 8 + bob8;
    bool lit = ph >= k * 200 && ph < k * 200 + 200;
    // v3.80 (the driver: "fade out at the left and right, classy and natural"): strongest in the middle, fading to both ends
    int dk = k - (nD >> 1);
    dk = dk < 0 ? -dk : dk;
    u32 ak = a * (u32)(dk == 0 ? 16 : dk == 1 ? (nD == 5 ? 11 : 9) : 5) >> 4;
    ak = ak > 16 ? 16 : ak;
    int sweep = lit ? (ph - k * 200) * (h8 * 3 >> 1) / 200 : -1;
    g_chevF[0] = fx, g_chevF[1] = fy;
    chevronTall(x8, y8, lit ? h8 * 266 >> 8 : h8, 3, ml, ak, lit, sweep, lenQ);
  }
}
const int kArrSideM = 300;  // v3.38: the side arrival's car from 300 m (was 150: it hardly moved)
const Pic &rearPic(int sig);  // below, with the rear car
void pictureScaled(const Pic &pc, int cx, int bottom, int dw, int tintMode, Rgb tint, bool mirror = false) {  // dw px wide, area-averaged
  if (dw < 4)
    return;
  int dh = (int)hud::udiv(pc.h * (u32)dw, pc.w);
  u32 step = hud::udiv(pc.w << 16, (u32)dw);  // source px per destination px, x65536
  int x0 = cx - dw / 2, y0 = bottom - dh;
  for (int dy = 0; dy < dh; dy++) {
    u32 sy0 = (u32)dy * step >> 16, sy1 = (u32)(dy + 1) * step >> 16;
    sy1 = sy1 <= sy0 ? sy0 + 1 : sy1 > pc.h ? pc.h : sy1;
    for (int dx = 0; dx < dw; dx++) {
      u32 sx0 = (u32)dx * step >> 16, sx1 = (u32)(dx + 1) * step >> 16;
      sx1 = sx1 <= sx0 ? sx0 + 1 : sx1 > pc.w ? pc.w : sx1;
      u32 r = 0, g = 0, b = 0, cov = 0, all = 0, lamp = 0;
      for (u32 y = sy0; y < sy1; y++)
        for (u32 x = sx0; x < sx1; x++) {
          all++;
          u32 i = picIdx(pc, x, y);
          if (!i)
            continue;
          const u8 *c = pc.pal + i * 4;  // b, g, r
          if (g_lampOnly && (!(lampKind(c) & g_lampOnly) || !onCar(g_lampMask, x, y)))
            continue;  // v3.56
          cov++;
          if (isLamp(c)) {  // a lamp keeps its colour (v3.37: lampCol)
            lamp++;
            Rgb lc = lampCol(c);
            r += lc.r, g += lc.g, b += lc.b;
          } else if (tintMode) {
            u32 v = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
            if (g_metal) {  // v3.38: metal (the close-up car): its deep colour, the brightest lines with a light sheen
              int sxp = mirror ? x0 + dw - 1 - dx : x0 + dx;
              Rgb m = g_swOn ? sweepMix(sxp, tint, g_swOld, g_swX, v) : metalTint(flowAt(tint, sxp), v);  // v3.44: from the middle out
              r += m.r, g += m.g, b += m.b;
              continue;
            }
            const Rgb tc = flowAt(tint, mirror ? x0 + dw - 1 - dx : x0 + dx);
            r += tc.r * v >> 8, g += tc.g * v >> 8, b += tc.b * v >> 8;
          } else
            r += c[2], g += c[1], b += c[0];
        }
      if (!cov)
        continue;
      Rgb o = { (u8)hud::udiv(r, cov), (u8)hud::udiv(g, cov), (u8)hud::udiv(b, cov) };
      u32 a = hud::udiv(cov * 16 + all / 2, all);
      if (lamp)  // thin lamp lines shrunk: keep them bright
        a = a < 12 ? 12 : a;
      if (g_lampOnly && g_layerOn) {  // v3.62: into the layer (layerLamp draws the shape)
        int px = mirror ? x0 + dw - 1 - dx : x0 + dx, py = y0 + dy;
        if (px >= 0 && py >= 0 && px < W && py < H && a > g_layer[py * W + px])
          g_layer[py * W + px] = (u8)a;
        continue;
      }
      if (g_lampOnly) {  // v3.56: the lamps alone, eased, with a little halo
        int px = mirror ? x0 + dw - 1 - dx : x0 + dx, py = y0 + dy;
        u32 a256 = (a * 16) * g_lampA >> 8;
        bool tn = (g_lampOnly & 2) != 0;  // v3.60: the turn signal: halo only over dark, its pixel cleared first (no orange)
        for (int hy = -1; hy <= 1; hy++)
          for (int hx = -2; hx <= 2; hx++) {
            if (!hx && !hy)
              continue;
            int qx = px + hx, qy = py + hy;
            if (tn && qx >= 0 && qy >= 0 && qx < W && qy < H) {
              const u8 *q = g_hud + (qy * W + qx) * 4;
              if (q[2] > 60 || q[1] > 60 || q[0] > 60)
                continue;
            }
            blend256(qx, qy, o, a256 * 18 >> 8);
          }
        if (tn && px >= 0 && py >= 0 && px < W && py < H) {
          u8 *q = g_hud + (py * W + px) * 4;
          q[0] = q[1] = q[2] = 0;
        }
        blend256(px, py, o, a256);
        continue;
      }
      blend(mirror ? x0 + dw - 1 - dx : x0 + dx, y0 + dy, o, a);
    }
  }
}
// v3.15 (the driver): the arrival from the side. A ground line across, the destination's pin on it at the destination's side (the
// right, or the left; straight ahead: the right), the car seen from the side driving towards it as the distance shrinks (150 m and
// more: at the far edge, 0 m: just before the pin, never over it), its wheels turning with the distance; the tag under the pin
void ringFlat(int cx, int cy, int rx, int ry, Rgb c, u32 a) {  // an ellipse's outline, px
  for (int k = 0; k < 16; k++) {
    int k2 = (k + 1) & 15;
    P8 p = { cx * 8 + (kCos16[k] * rx * 8 >> 10), cy * 8 + (kCos16[(k + 4) & 15] * ry * 8 >> 10) };
    P8 q = { cx * 8 + (kCos16[k2] * rx * 8 >> 10), cy * 8 + (kCos16[(k2 + 4) & 15] * ry * 8 >> 10) };
    edge8(p, q, 5, c, a);
  }
}
alignas(8) int g_arrX = 0;          // test5: the left gear column's room: the arrival's left pin and words clear of it
alignas(8) bool g_arrOn = false;  // test5: the arrival on the screen now: the turn signal over it, clear of its ground and words
void arriveSide(const State &st, int dm, u32 now) {
  g_arrOn = true;
  alignas(8) static u32 tFirst = 0, tLast = 0;
  if (!tLast || now - tLast > 3000)
    tFirst = now;
  tLast = now;
  u32 a = now - tFirst >= 600 ? 16u : 2u + (now - tFirst) * 14u / 600u;
  const int G = 96;  // the ground's row
  bool left = st.type == 24;  // the destination on the left: the pin left, the car from the right facing left
  Rgb col = kCyan, ring = col;
  alignas(8) const Rgb white = { 255, 255, 255 };
  // the ground: a bright line with a soft glow over and under it, fading at both ends
  for (int x = 10; x < W - 10; x++) {  // v3.23: x 10 .. 266
    int e = x < 46 ? x - 10 : x > W - 50 ? W - 11 - x : 36;
    u32 m = (u32)(e * 7);  // 0 .. 252
    blend256(x, G, col, m);
    blend256(x, G + 1, col, m >> 1);
    for (int k = 1; k <= 4; k++) {
      blend256(x, G - k, col, m * (u32)(5 - k) >> 5);
      blend256(x, G + 1 + k, col, m * (u32)(5 - k) >> 5);
    }
  }
  // the pin at the destination's side, its light and rings on the ground
  int px = left ? 62 + g_arrX : W - 63;  // test5: 22 px in: the turn signals at both sides clear of the pin  // v3.23: its rings (29 px) inside x 10 .. 266
  int st8 = (int)((now / 125) & 7);
  for (int k = 0; k < 2; k++) {
    int s2 = (st8 + k * 4) & 7;
    ringFlat(px, G, 8 + s2 * 3, 2 + (s2 >> 1), ring, a * (u32)(9 - s2) >> 4);
  }
  disc8(px * 8, G * 8, 22 * 8, 3 * 8, col, a * 5 >> 4);
  alignas(8) static const u8 kBob[4] = { 0, 1, 2, 1 };
  pinLux(px, G - 2 - kBob[(now / 250) & 3], 11, col, a, true);
  // the car: from the far edge to just before the pin (its nose 20 px short of the pin's middle)
  // v3.38 (the driver: "near the destination the car should be seen moving"): the distance carried on by the car's speed between the
  // iPhone's figures (they come in steps), the car's place eased towards it every frame, its wheels by the distance
  alignas(8) static int dEstMm = -1, dmSeen = -1, xShown = -1;
  alignas(8) static u32 tEst = 0;
  u32 dte = tEst && now - tEst < 1000 ? now - tEst : 0;
  tEst = now;
  if (dm != dmSeen || dEstMm < 0) {
    dmSeen = dm;
    dEstMm = (dm < 0 ? 0 : dm) * 1000;
  } else if (st.speed > 0)
    dEstMm -= (int)((u32)st.speed * dte / 36);  // km/h x10 over ms: mm
  int floorMm = ((dm < 0 ? 0 : dm) - 25) * 1000;  // never more than 25 m ahead of the figure
  dEstMm = dEstMm < floorMm ? floorMm : dEstMm < 0 ? 0 : dEstMm;
  int dmm = dEstMm > kArrSideM * 1000 ? kArrSideM * 1000 : dEstMm;
  int d = dmm / 1000;
  int t = (kArrSideM * 1000 - dmm) / (kArrSideM * 1000 / 256);
  const int dw = 116;
  int dh = 81 * dw / 233;
  int xs = 10 + dw / 2, xe = px - 20 - dw / 2;  // facing right: from the left (v3.23: from x 10)
  if (left)
    xs = W - 11 - dw / 2, xe = px + 20 + dw / 2;
  int cxT = xs + ((xe - xs) * t >> 8);
  if (xShown < 0 || now - tLast > 3000 || tFirst == now)
    xShown = cxT * 16;
  xShown += (cxT * 16 - xShown) >> 2;  // a quarter of the way a frame
  int cx = xShown >> 4;
  if (cx != cxT)
    g_fastUntil = now + 300;
  disc8(cx * 8, G * 8, dw * 4, 3 * 8, col, 3);  // its light on the ground
  // v3.73 (the driver: "the wheels roll backwards"): the step by the distance driven (it was by the distance left: backwards)
  realSide((int)((u32)((kArrSideM * 1000 - dmm) / 400) & 3), cx, G + 1, left);  // v3.38: a wheel step every 0.4 m
  (void)d;
  (void)dh;
  // the tag under the pin
  if (dm <= 50) {
    const char *lab = st.type == 24 ? tr("왼쪽 도착") : st.type == 25 ? tr("오른쪽 도착") : tr("도착");
    int lw = textWidth(kSmall, lab) + 14;
    int lx = px - lw / 2;
    lx = lx < 4 + g_arrX ? 4 + g_arrX : lx + lw > W - 4 ? W - 4 - lw : lx;
    text(kSmall, lx + 7, G + 3, lab, white);  // v3.38 (the driver): no box round it
    (void)col;
  }
}
// v1.1 beta (the driver: "the route's remaining distance and the junction's get mixed up: the remaining one as a bar at the bottom"):
// what is left of the route as a thin bar filling as the car drives (its whole: the most left seen on this route, raised on a
// reroute), a light head where the car is, the destination a fine ring with a red dot at its end, the distance small beside it
alignas(8) int g_remTot = 0;  // m; 0: no route
// how much of a pixel (0 .. 16, a 4 x 4 grid) lies within r8 (1/8 px) of the point (cx8, cy8)
u32 diskCover(int x, int y, int cx8, int cy8, int r8) {
  u32 n = 0;
  int rr = r8 * r8;
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 4; i++) {
      int dx = x * 8 + 1 + i * 2 - cx8, dy = y * 8 + 1 + j * 2 - cy8;
      n += dx * dx + dy * dy <= rr ? 1u : 0u;
    }
  return n;
}
void diskBlend(int cx8, int cy8, int rOut8, int rIn8, Rgb c, u32 a256) {
  int r = (rOut8 >> 3) + 1;
  for (int y = (cy8 >> 3) - r; y <= (cy8 >> 3) + r; y++)
    for (int x = (cx8 >> 3) - r; x <= (cx8 >> 3) + r; x++) {
      u32 cv = diskCover(x, y, cx8, cy8, rOut8);
      if (rIn8 > 0)
        cv -= diskCover(x, y, cx8, cy8, rIn8);
      if (cv)
        blend256(x, y, c, a256 * cv >> 4);
    }
}
void drawRemBar(int remM, const char *num, const char *unit, int y) {
  if (remM > g_remTot)
    g_remTot = remM;
  int tot = g_remTot < 1 ? 1 : g_remTot;
  int done = tot - remM;
  done = done < 0 ? 0 : done;
  u32 f = (u32)hud::udiv((u32)done * 1024u, (u32)tot);  // 0 .. 1024 driven
  int nw = textWidth(kTiny, num), uw = textWidth(kTiny, unit);
  const int x0 = g_blSides && g_blKind == kBlRoute ? 70 : 60;  // v1.7.3: clear of the blind spot's picture
  int x1 = (g_blSides && g_blKind == kBlRoute ? 208 : 262) - nw - 1 - uw - 13;  // the bar's end; then the destination's ring (5 px on), the distance (8 px after it)
  int len = x1 - x0;
  if (len < 40)
    return;
  int xf8 = x0 * 8 + (int)((u32)(len * 8) * f >> 10);  // the head (1/8 px)
  const Rgb kTrack = { 120, 128, 145 };
  int fl = (xf8 >> 3) - x0;
  // the track: a hairline coming in over its first sixth, a tick at each quarter
  for (int x = x0; x < x1; x++) {
    int t6 = (x - x0) * 6;
    u32 a = t6 >= len ? 120u : (u32)hud::udiv((u32)t6 * 120u, (u32)len);
    blend256(x, y, kTrack, a);
  }
  for (int q = 1; q < 4; q++) {
    int xq = x0 + (len * q >> 2);
    for (int k = -2; k <= 2; k++)
      blend256(xq, y + k, kTrack, 55);
  }
  // driven: deep blue at the start to light blue and white at the head, a soft glow round it
  for (int x = x0; x < (xf8 >> 3); x++) {
    u32 t = fl > 0 ? (u32)hud::udiv((u32)(x - x0) * 256u, (u32)fl) : 256u;  // 0 .. 256 along the driven part
    Rgb c = { (u8)(40 + (130 * t >> 8)), (u8)(72 + (148 * t >> 8)), (u8)(205 + (50 * t >> 8)) };
    u32 a = 38u + t * 4u;
    a = a > 256 ? 256 : a;
    alignas(8) static const u8 kGlow[5] = { 49, 46, 36, 23, 13 };  // a 2 px line blurred (2.5 px), its strength x0.6
    for (int k = -4; k <= 4; k++)
      blend256(x, y + k, c, a * kGlow[k < 0 ? -k : k] >> 8);
    blend256(x, y - 1, c, a >> 1);
    blend256(x, y, c, a);
    blend256(x, y + 1, c, a >> 1);
  }
  // the head: a halo, a fine ring, a white core
  int cy8 = y * 8 + 4;
  diskBlend(xf8, cy8, 40, 0, Rgb{ 110, 185, 255 }, 70);
  diskBlend(xf8, cy8, 28, 20, Rgb{ 200, 230, 255 }, 256);
  diskBlend(xf8, cy8, 11, 0, Rgb{ 255, 255, 255 }, 256);
  // the destination: a fine ring, a red dot
  int ex8 = (x1 + 5) * 8 + 4;
  diskBlend(ex8, cy8, 27, 21, Rgb{ 220, 225, 235 }, 230);
  diskBlend(ex8, cy8, 13, 0, Rgb{ 232, 40, 28 }, 256);
  int tx = x1 + 13;
  tx += text(kTiny, tx, y - 12, num, Rgb{ 175, 180, 190 });
  text(kTiny, tx + 1, y - 12, unit, Rgb{ 120, 126, 138 });
}
// v1.5.2: the lanes of a junction before the turn: how far it is, beside the road's top left (the lanes stay as TMAP shows them)
void dvTurnArrow(int cx, int cy, int s, int a, Rgb c);
alignas(8) int g_topM = 0;
int dvLeftM();  // metres to the route's junction on the map (-1 not known)
extern int g_pullM, g_carSpeed;
int dvTop(const State &st, const char *num, bool near, bool next);
void dvEta(const State &st, bool gauges, u32 now);
int dvLeftN() {  // the same to where the turn begins: 15 m before the junction's middle
  const int m = dvLeftM();
  return m < 0 ? -1 : m > 15 ? m - 15 : 0;
}
// v2.0.2-test48 (the driver: "earlier, the distance nearer"; the drive of 2026-12-30, two turns against the wheel): the navigation's metres go to the
// junction's middle and come half a second late: "62 m" where the turn began in 40. Now to where it begins: 15 m and 0.6 s of the way less; from 500 m on
// up to 1 km ever less of that
void pullNear(State &st) {
  g_pullM = 0;
  const bool ft = st.units == 4;
  if (!st.have || (st.units != 2 && !ft))
    return;
  const int m = shownM(st), v = g_carSpeed > 0 ? g_carSpeed : 0;
  if (m <= 0 || m >= 1000)
    return;
  int p = 15 + v / 6;
  p = m > 500 ? p * (1000 - m) / 500 : p;
  p = p > m ? m : p;
  g_pullM = p;
  int d = toInt(st.distS[0] ? st.distS : "0");
  const bool tens = d % 10 == 0;
  d -= ft ? p * 328 / 100 : p;
  d = d < 0 ? 0 : tens ? (d + 5) / 10 * 10 : d;
  st.dist = d;
  snprintf(st.distS, sizeof st.distS, "%d", d);
}
void screenRoute1(const State &st, const Info &in, u32 now);
void screenRoute(const State &st, const Info &in, u32 now) {
  alignas(8) static State s;
  s = st;
  pullNear(s);
  screenRoute1(s, in, now);
}
void screenRoute1(const State &st, const Info &in, u32 now) {
  g_arrOn = false;
  if (g_routeArrow == 2) {  // v3.37: by the route style
    g_blKind = kBlLight;  // no room for the picture
    screenCards(st, in, now);
    return;
  }
  // v1.0 (larger after the first drive): the distance in 40 px figures top left; top right one 20 px line, in turn every 4 s: the
  // street (with the exit) and the chosen info (the song, the time ..., what is left of the route); the road and the arrow under row 40
  alignas(8) static char num[32];
  u32 k = 0;
  for (const char *p = st.distS; *p && k + 1 < sizeof num; p++)
    if ((*p >= '0' && *p <= '9') || *p == '.' || *p == ',')
      num[k++] = *p;
  num[k] = 0;
  if (!k)
    snprintf(num, sizeof num, "%d", st.dist);
  const int kRL = 12, kRR = W - 12;  // v1.1: 10 px in from each side (the HUD cut the edges off)
  // v3.43 (the driver): near the end (60 m left of the route) the arrival, with what is left (the iPhone kept the last turn as the
  // maneuver to 12 m and the route ended before its arrival came); far (over 300 m) the next guidance's distance small and named
  bool arrT = st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27;
  int remM = remShownM(st);
  bool nearEnd = remM >= 0 && remM <= 60;
  if (nearEnd && !arrT) {  // v1.5.2: a turn still to be made before the destination: it first, the arrival after it
    int t9 = 0, m9 = shownM(st);
    bool u9 = false, k9 = turnOf(st, t9, u9), real = !k9 ? st.type != 11 : t9 != 0 || u9;
    if (real && m9 >= 0 && m9 + 15 <= remM)  // as long as the navigation gives that turn
      nearEnd = false;
  }
  bool farNext = !nearEnd && !arrT && shownM(st) > g_farTurnM;
  int unitsShown = st.units;
  if (nearEnd)
    if (g_us)
      unitsShown = usDist(remM, num, sizeof num);
    else
    snprintf(num, sizeof num, "%d", remM), unitsShown = 2;
  int w = 0, uw = 0;
  g_topX = 66;
  g_avgX = 208, g_avgX2 = W;
  g_wdTop[0] = g_nextBig ? 46 : 37, g_wdTop[1] = 37;
  if (g_routeArrow == 3 && !nearEnd && !arrT && !g_nextBig) {  // v2.0.2-test49 (issue #40): the drive view: with the maneuver after this one
    if (st.units == 2) {
      const int m = dvLeftN(), sh = leadM(shownM(st));
      snprintf(num, sizeof num, "%d", g_topM = m >= 0 && m < sh && sh - m <= 60 ? (m + 5) / 10 * 10 : sh);
    } else
      g_topM = 0;
    w = dvTop(st, num, !farNext, !g_w.on && in.gearR != 1);
  } else if (farNext) {
    alignas(8) char nx[48];
    if (g_routeArrow == 3 && st.units == 2) {  // v2.0-test20: by the map from afar too: it went from 310 to 290, the card said another
      const int m = dvLeftN(), sh = shownM(st);
      g_topM = m >= 0 && m < sh && sh - m <= 60 ? (m + 5) / 10 * 10 : sh;
      snprintf(num, sizeof num, "%d", g_topM);
    }
    const Rgb ac = g_routeM ? kRouteM[0] : kCyan;
    // far: the maneuver's own arrow and the distance (the driver: the shape says it, no words); its name only where there is no arrow
    int fa = 0;
    bool fu = false;
    const bool fine = g_routeArrow == 3 && turnOf(st, fa, fu) && !fu && (fa >= 20 || fa <= -20);
    if (fine)
      dvTurnArrow(kRL + 13, 17, 29, fa, ac);
    int ax = fine ? 26 : g_nextBig == 2 ? nextArrow(st, kRL, 2, 46, 36, ac) : g_nextBig ? nextArrow(st, kRL, 4, 38, 31, ac) : nextArrow(st, kRL, 7, 26, 23, ac);
    if (ax && g_nextBig == 1) {
      ax += 8;
      w = ax + text(kMid, kRL + ax, -3, num, kWhite);
      uw = text(kSmall, kRL + w + 1, 7, unitName(st.units), kWhite);
      nx[0] = 0;
    } else if (ax && g_nextBig) {
      ax += 8;
      w = ax + text(kBig, kRL + ax, -6, num, kWhite);
      uw = text(kSmall, kRL + w + 1, 10, unitName(st.units), kWhite);
      nx[0] = 0;
    } else if (ax) {
      ax += 7;
      snprintf(nx, sizeof nx, "%s%s", num, unitName(st.units));
    } else
      snprintf(nx, sizeof nx, "%s %s%s", nextName(st), num, unitName(st.units));
    if (nx[0])
      w = ax + text(kSmall, kRL + ax, 4, nx, kWhite);
  } else {
    const int z = distSize(nearEnd || arrT ? 0 : shownM(st));
    int ax = 0;
    if (g_routeArrow == 3 && !nearEnd && !arrT) {
      // v2.0-test14 (the driver: "the guidance earlier"): from 300 m on the turn's arrow was gone from the top and the turn on the road is to be made out
      // only from about 100 m on: the arrow stays until the turn is made. And the metres by the map once it has the junction: the iPhone's are a second late
      int ta = 0;
      bool tu = false;
      const Rgb tc = g_routeM ? kRouteM[0] : kCyan;
      if (turnOf(st, ta, tu) && !tu && (ta >= 20 || ta <= -20))
        dvTurnArrow(kRL + 15, 19, 33, ta, tc), ax = 30;
      else
        ax = nextArrow(st, kRL, z == 2 ? 3 : 4, z == 2 ? 38 : 34, z == 2 ? 32 : 28, tc);
      ax += ax ? 8 : 0;
      const int m = dvLeftN(), sh = shownM(st);
      if (m >= 0 && unitsShown == 2 && m < sh && sh - m <= 60)
        snprintf(num, sizeof num, "%d", (m + 5) / 10 * 10);
      g_topM = m >= 0 && unitsShown == 2 && m < sh && sh - m <= 60 ? (m + 5) / 10 * 10 : unitsShown == 2 ? sh : 0;  // the card shows the same
    }
    w = ax + text(z == 2 ? kBig : z ? kMid : kSmall, kRL + ax, z == 2 ? -6 : z ? -3 : 4, num, kWhite);
    uw = text(kSmall, kRL + w + (z ? 1 : 0), z == 2 ? 10 : z ? 7 : 4, unitName(unitsShown), kWhite);
  }
  int rx = kRL + w + uw + 12;  // the right line: from after the distance to the right edge
  rx = rx < 110 ? 110 : rx;
  int cw = kRR - rx;
  alignas(8) static char rem[48], street[160];
  rem[0] = 0;  // v1.1 beta: what is left of the route a bar at the bottom (drawRemBar), no longer a text in the lines
  if (st.exitNo[0])
    snprintf(street, sizeof street, tr("출구 %s %s"), st.exitNo, st.road);
  else
    snprintf(street, sizeof street, "%s", st.road);
  // v1.4: the car's speed warning during a route: the route stays, the arrow blinks red (every 300 ms) and the warning's text
  // takes the top line, red
  // v2.1: the warning shown (g_w: the car's, red; or a camera ahead from the police's list, amber, red over its limit)
  g_arrowCol = g_w.on && g_w.red && ((now / 300) & 1) ? kRed : g_routeM ? kRouteM[0] : kCyan;
  if (g_routeArrow == 3 && !nearEnd && !arrT && !g_warnBig && g_w.on && g_w.text[0])  // v2.0.3: the drive view's own
    luxWarn(kRR, now);
  else if (g_w.on && g_w.text[0]) {
    cw += g_w.avg ? 8 : 0;  // test9: 4 px from the distance's line are enough: its km/h too
    g_tz = g_warnBig ? 20 : 16;
    const char *wt = warnText(cw);  // v1.1 beta: the short form where the long one does not fit
    const Rgb wc = warnTone(now);
    alignas(8) char a[32], b2[16];
    b2[0] = 0;
    if (g_w.lim > 0 && !g_w.avg) {  // v1.7.7 (issue #24): the camera's sign and the limit, how far it is under them
      snprintf(a, sizeof a, "%s", speedText(g_w.lim).s);
      wt = a;
      if (g_w.car && g_warnDist > 0)
        snprintf(b2, sizeof b2, "%s", distText(g_warnDist).s);
    } else if (g_w.car && (g_w.over || g_w.bump || g_w.slip)) {
      wt = g_w.shortT;
      if (g_warnDist > 0)
        snprintf(b2, sizeof b2, "%s", distText(g_warnDist).s);
    } else if (g_secBar = 38, secOn())  // v2.0.2-test51: what is left of the section check
      snprintf(b2, sizeof b2, "%s", secLeft().s);
    int lw = textWidth(kSmall, wt);
    while (g_tz > 16 && lw + kCamGap > cw)
      g_tz--, lw = textWidth(kSmall, wt);
    const int low = g_routeArrow == 3 && !g_nextBig && !nearEnd && !arrT && !b2[0] ? 4 : 0;  // test49: alone: on the line of the distance
    if (lw + kCamGap <= cw)
      camPic(camSign(), kRR - lw - kCamGap, 10 + low);
    lw = lw > cw ? cw : lw;
    textFit(kSmall, kRR - lw, (g_tz > 16 ? tzY(4, g_tz) - 1 : 4) + low, wt, wc, cw);
    if (b2[0])
      g_wdTop[1] = g_warnBig ? 54 : 50;
    // v1.7.8: the distance beside the right turn signal, not under it
    const int in2 = g_routeArrow != 3 && (g_warnBig || g_turnNow == 2 || g_turnNow == 3) ? 34 : 0;
    if (g_w.avg)
      g_avgX = kRR - lw - 2;
    if (b2[0] && secOn())
      g_avgX2 = kRR - in2 - secMarkW() - 6, secMark(kRR - in2 - secMarkW(), g_tz > 16 ? 23 : 25, 42, wc);
    else if (b2[0])
      text(kSmall, kRR - in2 - textWidth(kSmall, b2), g_tz > 16 ? 23 : 25, b2, wc);
    g_tz = 16;
  } else if (in.gearR == 1) {  // v3.3: the gear row in the top line's place
    drawGearRow(rx, cw, 4);
  } else if (g_routeArrow == 3) {  // v1.8-test15: the drive view: the street alone
    int lw = textWidth(kSmall, street);
    lw = lw > cw ? cw : lw;
    const bool line1 = !g_nextBig && !nearEnd && !arrT;  // test49: with the maneuver after this one: smaller, on its line
    g_tz = line1 ? 14 : 16;
    lw = textWidth(kSmall, street), lw = lw > cw ? cw : lw;
    if (line1) {
      g_tz = 13, lw = textWidth(kSmall, street), lw = lw > cw ? cw : lw;
      textFit(kSmall, kRR - lw, 12, street, Rgb{ 214, 221, 232 }, cw);
    } else
      textFit(kSmall, kRR - lw, 4, street, kWhite, cw);
    g_tz = 16;
  } else {  // v2.1: the route's own top items (the street, what is left, the seven), in turn or joined as set
    u32 n = routeItems(st, in, 1, street, rem);
    drawItems(n, in.rmode[0], rx, cw, 4, 1, strHash(lineKey(st, in, 1), street), now);
  }
  // v1.7: the bottom line's items under the route (rows 121..148; v1.3: the song), the road ending at row 118
  // v1.9: with the lane marks too (until v1.8 the bottom line waited while they were there: the song went at every junction)
  g_roadBottom = kSafeBottom;
  g_roadHalf = kRoadHalf;
  g_markTall = 9;
  // v3.5: only the lanes the iPhone shows now for the turn's own junction (not a held set, not another junction's on the way: the
  // driver found the lanes on the HUD often not the road's)
  int nlShow = st.laneOwn != 2 ? st.nl : 0;  // v3.43 (the driver: "the lanes sooner"): held ones of this junction too
  if (nlShow > 0)
    g_roadHalf = nlShow >= 5 ? 112 : nlShow >= 4 ? 128 : 150;  // v1.5: the lane marks: the whole road on screen (v3.23: narrower: the outer lanes' marks and the edges inside x 10 .. 266)
  bool bottomUsed = false;
  int turn = 0;
  bool uturn = false;
  bool known = turnOf(st, turn, uturn);
  // v1.7.4: the route's gauge; the arrival's own picture needs its place
  const u32 rg = nearEnd || (!known && (st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27)) ? 0 : g_rg;
  void sportStrip(u32 now, int y);
  void sportRoute(u32 now);
  void sportStripMtv(u32 now);
  const bool dvw = g_routeArrow == 3;  // v1.8: the drive view: the bottom line's items under the street
  if (dvw) {  // v1.8-test15 (the driver): the whole HUD for the road, no song or date
  } else if (rg == kRgMtv) {
    sportStripMtv(now);
    g_roadBottom = 96;
    bottomUsed = true;
  } else if (rg == kRgSport) {
    sportRoute(now);
    g_roadBottom = 98;
    bottomUsed = true;
  } else if (in.gearR == 2) {  // v3.3: the gear row in the bottom line's place
    drawGearRow(kSongL, kSongR - kSongL, kSongY);
    g_roadBottom = 118;
    bottomUsed = true;
  } else {
    u32 n = routeItems(st, in, 2, street, rem);  // v2.1: the route's own bottom items
    if (n) {
      drawItems(n, in.rmode[1], kSongL, kSongR - kSongL, kSongY, 0, lineKey(st, in, 2), now);
      g_roadBottom = 118;
      bottomUsed = true;
    }
  }
  // v1.9: a turn more than 1 km ahead is shown as the road straight on (the arrow, no junction); it turns within 1 km. Not the
  // arrival (its flag at the end of the road)
  bool arriveType = st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27;
  if (shownM(st) > g_farTurnM && !arriveType) {  // v3.3: by the distance shown (the iPhone's text), not only the number
    if (!dvw || uturn || !known || shownM(st) > 1050)  // v2.0-test16: the drive view's map shows it up to 1 km ahead
      turn = 0;
    known = true;
    uturn = false;
  }
  // the lanes: the preferred ones to take, else the good ones. v1.5: none from the iPhone (TMAP sends them near a junction only):
  // the road's edges alone and the arrow in the middle, no made-up lanes (until v1.4: three lanes, the middle one)
  bool laneInfo = nlShow > 0;
  int n = laneInfo ? (nlShow > 8 ? 8 : nlShow) : 1;
  bool take[8] = { false };
  bool any = false;
  for (int pass = 2; pass >= 1 && !any && laneInfo; pass--)
    for (int i = 0; i < n; i++)
      if ((int)st.lanes[i].status == pass) {
        take[i] = true;
        any = true;
      }
  // the turn comes nearer with the distance: z 2.4 from 300 m on (farther, the turn would be too small to read), z 1.5 at 0 m
  int dm = shownM(st);  // v3.7: the distance shown (the number alone was 0 at times: the turn came to the bottom far off)
  int d = dm < 0 ? 0 : dm > 300 ? 300 : dm;
  int zTurn = 340 + d * 220 / 300;  // v3.3: 330 .. 490 (v1.0: 400 .. 580: the driver, 2026-12-17: the arrow stood too high on the road)
  g_leftIn = in.gearR == 3 ? 36 : 14;
  if (turn >= 120 || turn <= -120)
    zTurn += d >= 100 ? 0 : (100 - d) * 90 / 100;  // test6: a sharp bend comes back towards us and grew out of the picture near the turn: a little further off
  g_roadX = turn > 0 ? 98 : turn < 0 ? 178 : 138;
  if (laneInfo)
    g_roadX = turn > 0 ? 122 : turn < 0 ? 154 : 138;  // v1.5: the lanes all on screen (v3.23: shifted from the turn: its head in sight)
  if (in.gearR == 3 && turn < 0)
    g_roadX += laneInfo ? 10 : 16;  // test5: a left bend clear of the gear column (its head went under it)
  if (in.gearR == 3 && laneInfo && n >= 5 && turn > 0)
    g_roadX += 12;  // test7: many lanes: the first ones' marks clear of the gear column
  if (in.gearR == 3 && laneInfo && !turn && take[0])
    g_roadX += 30;  // test6: straight on in the first lane: clear of the gear column too
  if (turn >= 120 || turn <= -120)
    g_roadX += turn < 0 ? 20 : in.gearR == 3 ? 0 : -20;  // test5: a sharp bend's head in sight (it ran out at the edge near the turn)
  if (laneInfo && n >= 5 && (turn >= 120 || turn <= -120))
    g_roadHalf = g_roadHalf > 84 ? 84 : g_roadHalf;  // test7: moved for a sharp bend, the outermost lanes still in sight
  // v1.5: the lane marks painted 200 before the turn (clear of the arrow): far at z 380..400 (their smallest, still readable),
  // nearer they come down the road and grow, at the bottom (z 278) from about 130 m, as large as they get
  int zm = (known ? zTurn : 580) - 200;
  zm = zm < 278 ? 278 : zm > 400 ? 400 : zm;
  bool arrive = !known && arriveType;
  if (dvw && !arrive && !nearEnd) {
    extern int g_leadBy;
    g_leadBy = dm - leadM(dm);
    dvRoute(st, now, known, turn, leadM(dm), laneInfo ? n : 0, take, rg >= kRgSport);
    const bool gear = in.gearR == 2 || in.gearR == 3;
    wideDraw(st, true, gear, rg >= kRgSport, now);
    dvEta(st, rg >= kRgSport, now);
    if (gear && rg < kRgSport && !wideNow(false))
      luxGear(14, 0);
    return;
  }
  if (g_blSides && g_blKind == kBlRoute && !bottomUsed)
    g_roadBottom = 118, bottomUsed = true;  // v1.7.3: the blind spot's picture in the bottom corners
  // v1.1 beta: the remaining distance's bar (where 남은 거리 is set to show), not near the end (the arrival takes over): under the
  // road at row 137, or between the road and the bottom line's items at row 119 (the road then ends at row 112)
  const bool remBar = in.rline[kRtRem] && remM > 60 && !arrive && rg != kRgSport && rg != kRgMtv;
  if (rg == kRgBar)
    bottomUsed = true;
  if (remBar) {
    g_roadBottom = bottomUsed ? 112 : 118;
    drawRemBar(remM, st.remS, unitName(st.remU), bottomUsed ? 119 : 137);
  }
  if (rg == kRgBar)  // over the remaining distance's bar
    sportStrip(now, remBar ? 104 : 113), g_roadBottom = remBar ? 98 : 107;
  g_arrX = in.gearR == 3 ? 26 : 0;
  if (arrive || nearEnd) {  // v3.15: the arrival seen from the side (no road in perspective); v3.43: near the end too
    g_blKind = kBlLight;
    arriveSide(st, nearEnd ? remM : dm, now);
    return;
  }
  // v1.5.1 (the driver: "why so wide, as if to fill the screen?"): the floating style's road slim, in the middle: ~45 px a lane at its
  // bottom row (it was 300 .. 480 px across for the whole road), the sides free for the turn signal
  bool picLanes = !known && laneInfo;  // v1.5.2: a U-turn's or roundabout's picture above the lanes, no longer over their marks
  if ((known && !uturn && g_routeArrow == 1) || picLanes) {
    alignas(8) static const u8 kHalf[9] = { 40, 40, 48, 67, 84, 96, 102, 108, 112 };
    g_roadHalf = kHalf[laneInfo ? n : 0];
    g_roadX = 138;
    // v1.5.2: with the lines under the road its rows are fewer: narrower by the same share, so the lanes keep their lean (the turn
    // marks lay over until a left one read as a right one)
    int full = kSafeBottom - kHorizon, have = g_roadBottom - kHorizon;
    if (have < full) {
      int keep = 256 - ((full - have) * 256 / full);
      g_roadHalf = g_roadHalf * (128 + (keep >> 1)) >> 8;
    }
    if (in.gearR == 3) {  // clear of the gear column and the left turn signal beside it
      g_roadHalf = g_roadHalf > 82 ? 82 : g_roadHalf;
      g_roadX = 158;
    } else if (have < full && g_roadHalf > 92)
      g_roadHalf = 92;  // clear of the turn signals at both sides
    g_markTall = 6;
  }
  if (g_blSides && g_blKind == kBlRoute && g_roadBottom > 117)
    g_roadBottom = 117;  // v1.7.6: a row between the junction's near line and the blind spot's picture
  // v1.7.6 (the driver: "the lanes too wide; the marks do not lean as the road does"): the basic and the M light's road narrower, and
  // narrower still by its rows where a gauge or a line stands under it (its lanes lay at 61 degrees there, their marks at 50 at most)
  if (g_routeArrow == 0 && !picLanes) {
    alignas(8) static const u8 kLaneHalf[9] = { 0, 70, 92, 118, 116, 108, 108, 108, 108 };
    if (laneInfo)
      g_roadHalf = kLaneHalf[n];
    const int full = kSafeBottom - kHorizon, have = g_roadBottom - kHorizon;
    if (have < full)
      g_roadHalf = g_roadHalf * (96 + ((int)hud::udiv((u32)(have * 256), (u32)full) * 5 >> 3)) >> 8;
  }
  // v3.68 (the driver: "the floating arrows and the route picture overlap: keep the floating ones; the lanes by colour only, not
  // painted"): in the floating style no road and no junction under the darts
  if (g_routeArrow == 0 && !laneInfo && wayDraw(st, now, known, turn, dm, zTurn))  // v1.8-test13: the real road's shape
    return;
  if (!(known && !uturn && g_routeArrow == 1) && !picLanes) {
    g_edgeU = !known || uturn ? 256 : !laneInfo ? 86 : n == 1 ? 112 : 256;
    drawRoad(n, take, known || arrive ? zTurn : 1280, known && turn && !uturn ? zTurn : 0, arrive);  // v1.5: a turn: the junction
    g_edgeU = 256;
  } else {
    // v1.1 beta (the driver: "show the lanes under the floating ones", then "the lanes and the arrows must not overlap"): the lanes
    // and edges, no junction, only below kFloatRoadTop (coming out of the dark over 8 rows); the darts kept above it
    alignas(8) static u8 keep[(kFloatRoadTop + 8 - kHorizon) * kHudW * 4];
    u8 *top = g_hud + kHorizon * W * 4;
    memcpy(keep, top, sizeof keep);
    drawRoad(n, take, 1280);
    for (int y = kHorizon; y < kFloatRoadTop + 8; y++) {
      u32 a = y < kFloatRoadTop ? 0u : (u32)(y - kFloatRoadTop + 1) * 32u;  // the road's share: 0, then 32 .. 256
      u8 *p = g_hud + y * W * 4, *o = keep + (y - kHorizon) * W * 4;
      for (int i = 0; i < W * 4; i++)
        p[i] = (u8)((o[i] * (256 - a) + p[i] * a) >> 8);
    }
  }
  if (!known) {
    if (laneInfo) {
      drawLaneMarks(st, n, 278);
      if (rg >= kRgSport)  // v1.7.4: the road shorter over a gauge: smaller, clear of the lanes' marks
        shapeBox(st, g_roadX - 36, 36, 72, g_arrowCol);
      else
        shapeBox(st, g_roadX - 50, 42, 100, g_arrowCol);
    } else if (rg == kRgSport || rg == kRgMtv)  // v1.7.4: over the gauges
      shapeBox(st, 118, kMidTop, 142, g_arrowCol);
    else
      shapePicture(st);
    return;
  }
  // v3.11 the drive theme: from 300 m the turn as upright chevrons across the far side of the junction (no carpet bend)
  // v3.37 (the driver's photo: "the basic theme's arrow was that"): the basic and the close-up theme the carpet on the road again
  // (below); the floating darts for the floating style
  if (!uturn && g_routeArrow == 1) {  // v3.37: by the route style  // v3.12: straight on too, as upright chevrons up the road (v3.23: every theme, not AR alone)
    g_markTop8 = kFloatDartEnd * 8;  // v3.74: the darts kept above the marks; v1.1 beta: and above the road (3 px clear)
    zm = 278;            // the marks at their nearest place, at the bottom (they rose with the distance into the darts' row)
    g_straightU = 0;
    g_laneHalfU = 0;
    if (laneInfo) {
      bool tk[8] = { false };
      bool anyTk = false;
      for (int i = 0; i < n; i++)
        tk[i] = take[i], anyTk = anyTk || take[i];
      if (anyTk) {
        // v3.68: no glowing strip over the lanes to take (their marks in colour only)
        int first = -1, last = -1;
        for (int i = 0; i < n; i++)
          if (tk[i])
            first = first < 0 ? i : first, last = i;
        g_straightU = -256 + ((first + last + 1) * 256 * kInvN[n] >> 12);  // their middle
        // v1.5.1: no lane limit for the darts here: they stand upright over the slim road, the other lanes not drawn at their rows
      }
      drawLaneMarks(st, n, zm);
      // v3.43 (the driver: "several lanes to take: the guidance in each"): straight on, a stream up every lane to take
      if (anyTk && !(turn && dm <= g_farTurnM)) {
        int cnt = 0;
        for (int i = 0; i < n; i++)
          cnt += tk[i] ? 1 : 0;
        if (cnt > 1) {
          int sc = cnt >= 3 ? 120 : 150;  // narrower: each inside its lane (v1.5.1: the slim road)
          int fit = (int)hud::udiv((u32)(g_roadHalf * 10), (u32)n);  // test5: on a road of 7, 8 lanes they ran into each other
          sc = sc > fit ? fit : sc;
          for (int i = 0; i < n; i++)
            if (tk[i]) {
              g_straightU = -256 + ((2 * i + 1) * 256 * kInvN[n] >> 12);
              straightChevrons(now, sc);
            }
          return;
        }
      }
    }
    if (turn && dm <= g_farTurnM)
      standChevrons(turn, zTurn, dm, now);
    else
      straightChevrons(now);
    return;
  }
  int u0 = 0, hw = 56, li = -1;  // no lane information: the middle (v3.7: 56, was 76: the carpet filled the road's bottom)
  if (laneInfo) {
    if (!any)
      take[n >> 1] = true;
    // the arrow starts in the lane to take nearest the turn's side
    int first = -1, last = -1;
    for (int i = 0; i < n; i++)
      if (take[i]) {
        first = first < 0 ? i : first;
        last = i;
      }
    li = turn > 0 ? last : turn < 0 ? first : (first + last) >> 1;
    u0 = -256 + ((2 * li + 1) * 256 * kInvN[n] >> 12);
    hw = (512 * kInvN[n] >> 12) * 45 / 100;  // 0.45 of a lane (v1.0: larger after the first drive)
    hw = hw < 56 ? 56 : hw > 110 ? 110 : hw;
    int widest = (512 * kInvN[n] >> 12) * 64 / 100;  // test7: 7, 8 lanes: inside its own lane (it lay over the next one's mark)
    hw = hw > widest ? widest : hw;
  }
  // v1.5: with the lane marks the arrow runs up its own lane from the bottom, as without them, and that lane's mark is left out
  // (the arrow is the way to take there; a draft started the arrow past the marks, and the two did not meet); the other lanes' marks
  if (laneInfo) {
    // v3.43 (the driver: "several lanes to take: the guidance in each"): a carpet up every lane to take, turning side by side
    u32 mask = 0;
    for (int i = 0; i < n; i++)
      if (take[i])
        mask |= 1u << i;
    drawLaneMarks(st, n, zm, !uturn && (mask & (mask - 1)) ? mask : 1u << li);  // test7: the marks, the distance to them, then the way
    if (!uturn && !turn && (mask & (mask - 1))) {  // v3.48: straight on only (several bends side by side overlapped, the driver)
      for (int i = 0; i < n; i++)
        if (mask >> i & 1)
          drawArrow(-256 + ((2 * i + 1) * 256 * kInvN[n] >> 12), zTurn, turn, uturn, hw * 6 / 10, now);
    } else if (!uturn && (mask & (mask - 1))) {  // v3.48: a turn from several lanes: the other lanes to take glow, one bend
      laneStrip(n, take, zTurn);
      drawArrow(u0, zTurn, turn, uturn, hw * 7 / 10, now);
    } else {
      drawArrow(u0, zTurn, turn, uturn, hw * 7 / 10, now);
    }
  } else
    drawArrow(u0, zTurn, turn, uturn, hw, now);
}

#include "nexthudcds.h"  // v2.5: the read-only look at the car data service

const int kIntroEnd = W / 2;
void introCar(int i, int cx, int phase, u32 a16) {
  const Pic &pc = *kIntroPic[i];
  int x = cx - (int)pc.w / 2, y = kCarBottom + 1 - (int)pc.h;  // standing on row 90, as the front car
  pictureA(pc, x, y, false, a16);
  for (int k = 0; k < kIntroWheelN[i]; k++)
    pictureA(*kIntroWheel[i][k * 4 + phase], x + kIntroWX[i][k], y + kIntroWY[i][k], false, a16);
}
// v3.5: the side view on to the rear: 0 .. 7 = 100 .. 170 degrees (rear_sheet.png), the same way
void rearTurnCar(int i, int cx, int phase, u32 a16) {
  const Pic &pc = g_lights ? *kRTLitPic[i] : *kRTPic[i];  // v1.1 beta: the tail lights lit with the headlights
  int x = cx - (int)pc.w / 2, y = kCarBottom + 1 - (int)pc.h;
  pictureA(pc, x, y, false, a16);
  for (int k = 0; k < kRTWheelN[i]; k++)
    pictureA(*kRTWheel[i][k * 4 + phase], x + kRTWX[i][k], y + kRTWY[i][k], false, a16);
}
// v3.5: the rear car in its lamps: the brake lights (brake), else the tail lights (headlights on), the turn signal lit (1 left,
// 2 right, 3 both, 0 none)
const Pic &rearPic(int sig) {
  return *kRearPic[g_brake ? 2 : g_lights ? 1 : 0][sig < 0 || sig > 3 ? 0 : sig];
}
void drawRear(int sig, u32 a16) { realRear(0, sig & 3, g_carDx, a16 * 16); }
// v3.5: one step of the front car's turn to its rear (0 the front .. 18 the rear): 1 .. 8 the greeting's 10 .. 80 degrees, 9 the
// side view, 10 .. 17 the rear sheet's 100 .. 170 degrees; all standing on row 90, in the middle
// v1.1 beta (the driver: "the rear wheels must not turn"; "no change of size"): the first half from rot_sheet6.png (the wheels straight),
// the second from rear_sheet2.png (105 .. 165), the rear car its 180-degree cell; all 89 px high
// v1.8: the real car's turn: 26 pictures, 50 ms each (0 the front .. 25 the rear)
const int kRotN = 26;
void rotFrame(int k, u32 a16 = 16) { rpDraw(*(g_closeOn ? kCTurnC : kCTurn)[k < 0 ? 0 : k > 25 ? 25 : k], g_carDx, 0, a16 * 16); }

// the car's warning: the car with its headlights blinking, the number from the warning's text
// v2.1: the text, a camera's limit (0: the car's warning, its number read from its text) and red (blinking) or not (a camera ahead
// under its limit: the car still, the sign and the text amber)
// v3.3: ownLim: the limit there from the police's cameras or a kept warning (0 none), speed10: the car's speed (km/h x10, -1 none):
// for a warning whose text has no number ("과속주의": the 2026-12-17 arrival showed the car and no figure)
void screenWarning(const char *warnS, int lim, bool blink, u32 now, int ownLim = 0, int speed10 = -1) {
  // v1.4: the car blinks red with its headlights on (every 300 ms: red and lit, then its own white lines), to be seen at a glance
  bool red = blink && ((now / 300) & 1);
  if (red)
    pictureTint(kCarOff140, 8, kCarY, kRed);
  else
    picture(kCarOff140, 8, kCarY);
  {  // v3.56: its headlights lit with the red (the LED lines), the turn signal swept over
    u32 he = g_headE;
    g_headE = red ? 256u : he;
    frontLamps(g_turnNow && g_blinkLit ? sigPic140(g_turnNow) : 0, 8, kCarY, (int)kCarOff140.w, (int)kCarOff140.h, 91);
    g_headE = he;
  }
  if (g_turnNow && g_blinkLit)  // v3.3: the turn signal on this car too (the arrows at the edge ran over it)
    g_carSignal = true;
  const char *kmh = 0;
  for (const char *p = warnS; *p; p++)
    if (startsWith(p, speedUnit())) {
      kmh = p;
      break;
    }
  alignas(8) static char num[8];
  num[0] = 0;
  if (kmh) {
    const char *b = kmh;
    while (b > warnS && b[-1] == ' ')
      b--;
    const char *a = b;
    while (a > warnS && a[-1] >= '0' && a[-1] <= '9' && b - a < 3)
      a--;
    u32 k = 0;
    for (const char *p = a; p < b && k + 1 < sizeof num; p++)
      num[k++] = *p;
    num[k] = 0;
  }
  bool section = false;
  for (const char *p = warnS; *p; p++)
    if (startsWith(p, "구간"))
      section = true;
  if (lim > 0) {  // v2.1: a camera: its limit's sign always
    snprintf(num, sizeof num, "%d", speedNum(lim));
    section = true;
  }
  bool cur = false;
  if (!num[0] && ownLim > 0) {  // v3.3: no number in the car's text: the limit there, if known
    snprintf(num, sizeof num, "%d", speedNum(ownLim));
    section = true;
  } else if (!num[0] && speed10 >= 0) {  // v3.3: else the car's own speed now
    snprintf(num, sizeof num, "%d", speedNum((speed10 + 5) / 10));
    cur = true;
  }
  const int cx = 210, cy = 50, R = 42;  // v3.7: 8 px clear of the top (the HUD cut the sign's top off at cy 46, R 46)
  if (num[0] && section) {  // the limit sign: a red ring, the number
    for (int y = -R; y <= R; y++)
      for (int x = -R; x <= R; x++) {
        int r2 = x * x + y * y;
        if (r2 <= R * R)
          blend(cx + x, cy + y, r2 >= (R - 9) * (R - 9) ? kRed : kWhite, 16);
      }
    int w = textWidth(kBig, num);
    text(kBig, cx - w / 2, cy - 30, num, kDark);
  } else if (num[0]) {  // the section's average speed (v3.3: or the speed now, red)
    textCentre(kSmall, cx, 2, cur ? tr("현재 속도") : tr("평균"), cur ? kRed : kWhite, 120);
    int w = textWidth(kBig, num);
    text(kBig, cx - w / 2, 26, num, cur ? kRed : kWhite);
    textCentre(kSmall, cx, 72, speedUnit(), kWhite, 120);
  }
  if (!num[0] || section || cur)
    textCentre(kSmall, W / 2, kInfoY, warnS, lim > 0 && blink ? kRed : kAmber, kRight - kLeft);
}


// v1.3: the USB log's signal test (boot.sh, with a folder TEST in NEXTHUD_LOG): it writes what to do now to /dev/shmem/nexthud.test
// ("3/9|왼쪽 깜빡이를 켜세요"), and removes it at the end; while it is there, it takes the whole picture
bool readTest(char *d, u32 cap) {
  int fd = open("/dev/shmem/nexthud.test", 0, 0);
  if (fd < 0)
    return false;
  long n = read(fd, d, cap - 1);
  close(fd);
  if (n <= 0)
    return false;
  d[n] = 0;
  for (long i = 0; i < n; i++)
    if (d[i] == '\n' || d[i] == '\r')
      d[i] = 0;
  return d[0] != 0;
}
// v3.28: the USB install's steps on the HUD (update.sh, boot.sh helper: /dev/shmem/nexthud.note "title|message", removed after
// a few seconds by its writer and at boot): the driver sees the press taken, the patch found, or why it stopped
bool readNote(char *d, u32 cap) {
  int fd = open("/dev/shmem/nexthud.note", 0, 0);
  if (fd < 0)
    return false;
  long n = read(fd, d, cap - 1);
  close(fd);
  if (n <= 0)
    return false;
  d[n] = 0;
  for (long i = 0; i < n; i++)
    if (d[i] == '\n' || d[i] == '\r')
      d[i] = 0;
  return d[0] != 0;
}
void screenNote(char *note) {
  char *msg = note;
  for (char *p = note; *p; p++)
    if (*p == '|') {
      *p = 0;
      msg = p + 1;
      break;
    }
  alignas(8) static char t1[160], t2[200];
  trNote(msg == note ? "USB 설치" : note, t1, sizeof t1);
  trNote(msg, t2, sizeof t2);
  textCentre(kSmall, W / 2, 30, t1, kCyan, kRight - kLeft);
  textCentre(kSmall, W / 2, 66, t2, kWhite, kRight - kLeft);
}
// v3.28: the update helper again when an install request waits (the menu's "Install from USB"): after a wake from standby the helper
// loop could be gone, and only the KOMBI worker (running with the iPhone's route guidance) or the USB logger's beat (a stick put in
// again) started it: the driver had to take the stick out and put it back. NEXTHUD runs whenever the HUD is ours: a request still
// there after 4 s (a live helper takes it within 2 s) starts "boot.sh helper" (it keeps the request and does it). At most once in
// 15 s. spawn() found by dlsym (no new import); every buffer handed to it 8-byte aligned (info15/16: SIGBUS on a misaligned one).
typedef int (*SpawnFn)(const char *, int, const int *, const void *, char *const *, char *const *);
alignas(8) static SpawnFn g_spawn = nullptr;
alignas(8) static int g_spawnMap[3] = { -1, -1, -1 };
alignas(8) static unsigned long long g_spawnInherit[64];  // all zero: defaults; spawn() reads it as a struct
alignas(8) static char g_spA0[] = "ksh";
alignas(8) static char g_spA1[] = "-c";
alignas(8) static char g_spA2[] = "B=/var/opt/hmi/data/rw/Plugins/CarPlayMenu/boot.sh; [ -f $B ] || B=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu/boot.sh; "
                                  "[ -f $B ] && exec /bin/ksh $B helper";
alignas(8) static char *g_spArgv[] = { g_spA0, g_spA1, g_spA2, 0 };
alignas(8) static char g_spE0[] = "PATH=/bin:/usr/bin:/sbin:/usr/sbin:/proc/boot";
alignas(8) static char *const g_spEnvp[] = { g_spE0, 0 };
alignas(8) static const char g_spKsh[] = "/bin/ksh";
void helperKick(u32 now) {
#ifdef NEXTHUD_SIM
  (void)now;
  return;
#endif
  alignas(8) static u32 tLook, tSeen, tKick;
  if (tLook && now - tLook < 1000)
    return;
  tLook = now ? now : 1;
  int fd = open("/dev/shmem/carplaymenu-update.req", 0, 0);
  if (fd < 0) {
    tSeen = 0;
    return;
  }
  close(fd);
  if (!tSeen) {
    tSeen = now ? now : 1;
    return;
  }
  if (now - tSeen < 4000 || (tKick && now - tKick < 15000))
    return;
  tKick = now ? now : 1;
  if (!g_spawn) {
    void *h = dlopen("libc.so.3", 2);
    g_spawn = h ? (SpawnFn)dlsym(h, "spawn") : nullptr;
  }
  int pid = g_spawn ? g_spawn(g_spKsh, 3, g_spawnMap, g_spawnInherit, g_spArgv, g_spEnvp) : -1;
  logLine(pid == -1 ? "nexthud: install request waits 4 s: the update helper could not be started"
                    : "nexthud: install request waited 4 s (no helper): the update helper started (boot.sh helper)");
}
// v3.50 (the driver: "a gear test button, for when I can"): the gear lever test (menu Update and tools, CarPlayMenu logs the values):
// 5 s to get ready, nine steps of 15 s, 5 s done; as the signal test's screen ("n/9|what to do")
const char *g_testHead = "신호 시험";
const u32 kGtTotal = 115000;  // v3.72: 5 s, seven steps of 15 s, 5 s "done" (was nine: 145 s)
bool gearTest(char *d, u32 cap, u32 now) {
  // v3.72 (the driver: "only M and S: the rest is known"): D S D M M+ M- D (the 2026-12-19 14:14 test: P 3, N 1, D 5; S changed
  // nothing; M at a standstill 5 or 6 by + / -)
  alignas(8) static const char *const kStep[7] = { "D 로 바꾸세요", "S 로 바꾸세요", "D 로 바꾸세요", "M 으로 바꾸세요", "M 에서 + 한 번",
                                                    "M 에서 - 한 번", "D 로 바꾸세요" };
  alignas(8) static int last = -2;
  alignas(8) static u32 tAsked = 0, tSaved = 0, startWas = 0;
  u32 el = now - g_gtStart;
  if (g_gtStart && g_gtStart != startWas) {  // v3.69: a new test: the logs' copy not asked yet
    startWas = g_gtStart;
    tAsked = tSaved = 0;
    unlink("/dev/shmem/nexthud.logsaved");
  }
  // v3.69 (the 2026-12-19 test: the logs on the stick stopped at step 4, a minute old): at the end (CarPlayMenu's summary written at
  // 145 s) NEXTHUD asks the USB logger for a copy at once (nexthud.logwant) and shows "saving" until it is done (nexthud.logsaved),
  // then "USB 빼도 됩니다" 6 s; at most 100 s more
  if (g_gtStart && (int)el >= 0 && el >= kGtTotal + 1000 && el < kGtTotal + 300000) {
    alignas(8) static bool noLogger = false;
    if (!tAsked) {
      tAsked = now ? now : 1;
      alignas(8) char ld[8];
      // v3.71: the USB logger writes nexthud.logdir while it logs to a stick; none: no copy will come ("USB 로그 없음" 6 s)
      noLogger = readFile("/dev/shmem/nexthud.logdir", ld, sizeof ld) <= 0;
      if (!noLogger)
        writeFile("/dev/shmem/nexthud.logwant", "gear test\n");
      logLine(noLogger ? "nexthud: gear test: no USB logger (no nexthud.logdir): no copy" : "nexthud: gear test: the logs' copy asked for (nexthud.logwant)");
    }
    if (noLogger) {
      if (now - tAsked < 6000) {
        snprintf(d, cap, "끝|USB 로그 없음 (NEXTHUD_LOG 폴더)");
        g_testHead = "기어 변속 시험";
        return true;
      }
    } else
    {
    alignas(8) char sv[8];
    if (!tSaved && readFile("/dev/shmem/nexthud.logsaved", sv, sizeof sv) > 0) {
      tSaved = now ? now : 1;
      logLine("nexthud: gear test: the logs are on the stick");
    }
    bool show = tSaved ? now - tSaved < 6000 : now - tAsked < 100000;
    if (show) {
      snprintf(d, cap, tSaved ? "끝|저장됨 · USB 빼도 됩니다" : "끝|로그 저장 중 · USB 빼지 마세요");
      g_testHead = "기어 변속 시험";
      return true;
    }
    }
  }
  if (!g_gtStart || el >= kGtTotal) {
    if (last != -2 && g_gtStart) {
      logLine("nexthud: gear test: done");
      last = -2;
    }
    return false;
  }
  int k = el < 5000 ? -1 : el >= 110000 ? 7 : (int)((el - 5000) / 15000);
  u32 left = k < 0 ? 5 - el / 1000 : k < 7 ? 15 - (el - 5000 - (u32)k * 15000) / 1000 : 0;
  if (k == -1)
    snprintf(d, cap, "준비|곧 시작합니다 %u", left);
  else if (k < 7)
    snprintf(d, cap, "%d/7|%s  %u", k + 1, kStep[k], left);
  else
    snprintf(d, cap, "끝|잠시 후 로그 저장");
  g_testHead = "기어 변속 시험";
  if (k != last) {
    last = k;
    alignas(8) char m[120];
    snprintf(m, sizeof m, "nexthud: gear test: t=%u step %d %s (gear value %d)", now / 1000, k + 1, k >= 0 && k < 7 ? kStep[k] : "-", g_carGear);
    logLine(m);
  }
  return true;
}
void screenTest(char *step, u32 now) {
  char *msg = step;
  for (char *p = step; *p; p++)
    if (*p == '|') {
      *p = 0;
      msg = p + 1;
      break;
    }
  alignas(8) static char head[48];
  snprintf(head, sizeof head, "%s %s", g_testHead, msg == step ? "" : step);
  textCentre(kSmall, W / 2, 8, head, kCyan, kRight - kLeft);
  bool on = (now / 500) & 1;
  textCentre(kSmall, W / 2, 56, msg, on ? kWhite : kAmber, kRight - kLeft);
  textCentre(kSmall, W / 2, 104, "브레이크를 밟고 정차한 채로", kGrey, kRight - kLeft);
}

// v3.52 (the driver: "smoother animation"): the moving arrows' frames by what the drawing costs on this head unit: every 40 ms (25 a
// second) while a frame takes under 12 ms on average, 60 ms under 20 ms, else 80 ms as before (CarPlay's audio shares this process:
// never more than about half the time drawing). The average (x16) and the minute's longest logged once a minute.
alignas(8) u32 g_drawAvg16 = 20 * 16, g_drawMax = 0, g_drawN = 0, g_drawLog = 0;
alignas(8) bool g_heavy = false;  // v1.5: a route in the cards' or the floating arrows' style is on show: 80 ms as it was, though
                                  // drawing them is quicker now (the saved time stays free for the head unit)
alignas(8) bool g_mid = false;  // v1.8: the map rolls straight on: 60 ms when drawing is quick, else 80
u32 fastGap() {
  if (g_heavy)
    return 80u;
  if (g_mid)
    return g_drawAvg16 < 14 * 16 ? 60u : 80u;
  return g_drawAvg16 < 12 * 16 ? 40u : g_drawAvg16 < 20 * 16 ? 60u : 80u;
}
// v2.0.2-test57 (the driver: "is the load looked at as well?"): once a minute, beside the drawing's line: how busy each of the head unit's two
// processors was (the kernel's idle threads, 1 and 2 of process 1, tell their time: ClockId, by dlsym: no new import), what of it was ours, and
// the drawing by what was on show
alignas(8) int g_lodKind = 0;  // this picture: 0 another theme, 1 drive view, 2 wide, 3 its gauges; +4 with the aurora
alignas(8) u32 g_lodN[8], g_lodMs[8];
u32 cpuMs(int pid, int tid) {  // the processor time so far, ms; 0 not known here
  typedef int (*IdFn)(int, int);
  alignas(8) static IdFn id = nullptr;
  alignas(8) static bool asked = false;
  if (!asked)
    asked = true, id = (IdFn)dlsym(dlopen("libc.so.3", 2), "ClockId");
  alignas(8) Ts t = { 0, 0 };
  const int c = id ? id(pid, tid) : -1;
  if (c == -1 || !g_clock || g_clock(c, &t))
    return 0;
  return (u32)t.sec * 1000u + (u32)t.nsec / 1000000u;
}
void loadLine(u32 now) {
  alignas(8) static u32 at = 0, was[3];
  alignas(8) u32 is[3] = { cpuMs(1, 1), cpuMs(1, 2), cpuMs(0, 0) };
  alignas(8) char m[240];
  int n = snprintf(m, sizeof m, "nexthud: LOAD");
  const u32 el = now - at;
  if (at && el >= 1000 && el < 4000000u && is[0] && is[1]) {
    alignas(8) int pc[3];
    for (int i = 0; i < 3; i++)
      pc[i] = (int)hud::udiv((is[i] - was[i]) * 10u, hud::udiv(el, 100u));  // of 1000
    for (int i = 0; i < 2; i++)
      pc[i] = pc[i] > 1000 ? 0 : 1000 - pc[i];
    n += snprintf(m + n, sizeof m - (u32)n, " cpu1 %d%% cpu2 %d%% (%u s), ours %d.%d%% of one;", pc[0] / 10, pc[1] / 10, el / 1000u, pc[2] / 10, pc[2] % 10);
  } else {
    n += snprintf(m + n, sizeof m - (u32)n, is[0] && is[1] ? " cpu from now on;" : " cpu not told here;");
  }
  static const char *const kName[8] = { "other", "drive", "wide", "gauges", "other+aurora", "drive+aurora", "wide+aurora", "gauges+aurora" };
  for (int i = 0; i < 8; i++)
    if (g_lodN[i]) {
      const u32 a = hud::udiv(g_lodMs[i] * 10u, g_lodN[i]);
      if (n < (int)sizeof m - 40)
        n += snprintf(m + n, sizeof m - (u32)n, " %s %u x %u.%u ms", kName[i], g_lodN[i], a / 10u, a % 10u);
      g_lodN[i] = g_lodMs[i] = 0;
    }
  logLine(m);
  at = now;
  for (int i = 0; i < 3; i++)
    was[i] = is[i];
}
void drawTimed(u32 ms, u32 now) {
  ms = ms > 500 ? 500 : ms;
  g_drawAvg16 = g_drawAvg16 - (g_drawAvg16 >> 4) + ms;  // the average of the last 16 or so, x16
  g_drawMax = ms > g_drawMax ? ms : g_drawMax;
  g_drawN++;
  g_lodN[g_lodKind & 7]++, g_lodMs[g_lodKind & 7] += ms;
  if (!g_drawLog)
    g_drawLog = now, loadLine(now);
  if (now - g_drawLog >= 60000) {
    alignas(8) char m[120];
    snprintf(m, sizeof m, "nexthud: drawing: %u frames, average %u.%u ms, longest %u ms, streams every %u ms", g_drawN, g_drawAvg16 >> 4,
             (g_drawAvg16 & 15) * 10 >> 4, g_drawMax, fastGap());
    logLine(m);
    loadLine(now);
    g_drawLog = now, g_drawMax = 0, g_drawN = 0;
  }
}
// v3.56: the lamps' strengths this frame (see g_headE)
void lampEnvelopes(int turn, u32 now) {
  alignas(8) static u32 last = 0;
  u32 dt = last ? now - last : 0;
  last = now;
  dt = dt > 200 ? 200 : dt;
  // the turn signal: 700 ms a cycle (as before 350 lit, 350 dark): on in 50 ms (eased), swept out over 150 ms, out over 150 ms
  // v3.71 (the driver: "the sequence only after two blinks"): the cycle from the signal's start (it was the clock's: the first blink
  // began somewhere in its middle, lit at once, no sequence)
  alignas(8) static u32 tOn = 0;
  alignas(8) static int turnWas = 0;
  if (turn >= 1 && turnWas < 1)
    tOn = now;
  turnWas = turn;
  u32 t = (now - tOn) % 700u;
  u32 e = 0;
  // v3.61 (the driver: "the turn signal still goes white from orange"): no fade: a dim white shows warm on the HUD (orange), so
  // the lamp is full white or off; the sequence (the sweep) stays
  if (turn >= 1 && t < 350)
    e = 256;
  g_blinkE = e;
  g_blinkT = turn >= 1 ? t : 0;
  g_blinkSweep = turn >= 1 && t < 150 ? 96 + t * 160 / 150 : 256;
  g_blinkLit = e > 0;
  g_lampWake = turn >= 1 ? now + (t < 350 ? 350 - t : 700 - t) : 0;  // v3.71: the loop wakes then
  // the headlights 400 ms up and down; the brake 80 ms on, 250 ms off
  u32 hu = dt * 256 / 400, bu = dt * 256 / 80, bd = dt * 256 / 250;
  g_headE = g_lights ? (g_headE + hu > 256 ? 256 : g_headE + hu) : (g_headE > hu ? g_headE - hu : 0);
  g_brakeE = g_brake ? (g_brakeE + bu > 256 ? 256 : g_brakeE + bu) : (g_brakeE > bd ? g_brakeE - bd : 0);
  if ((turn >= 1 && t < 360) || (g_headE && g_headE < 256 && g_lights) || (g_headE && !g_lights) || (g_brakeE && g_brakeE < 256 && g_brake) ||
      (g_brakeE && !g_brake))
    g_fastUntil = now + 100;  // smooth frames while a lamp changes
}
u32 hash() {
  u32 h = 2166136261u;
  for (u32 i = 0; i < sizeof g_hud; i += 4)
    h = (h ^ (g_hud[i] | g_hud[i + 1] << 8 | g_hud[i + 2] << 16)) * 16777619u;
  return h;
}

// ---- the session ------------------------------------------------------------------------------------------------------------------
struct ScreenApi {
  int (*screen_create_context)(void **, int);
  int (*screen_destroy_context)(void *);
  int (*screen_get_context_property_iv)(void *, int, int *);
  int (*screen_get_context_property_pv)(void *, int, void **);
  int (*screen_get_display_property_iv)(void *, int, int *);
  int (*screen_create_window)(void **, void *);
  int (*screen_destroy_window)(void *);
  int (*screen_create_window_buffers)(void *, int);
  int (*screen_set_window_property_iv)(void *, int, const int *);
  int (*screen_set_window_property_pv)(void *, int, void **);
  int (*screen_set_window_property_cv)(void *, int, int, const char *);
  int (*screen_get_window_property_iv)(void *, int, int *);
  int (*screen_get_window_property_pv)(void *, int, void **);
  int (*screen_get_buffer_property_iv)(void *, int, int *);
  int (*screen_get_buffer_property_pv)(void *, int, void **);
  int (*screen_post_window)(void *, void *, int, const int *, int);
  int (*screen_flush_context)(void *, int);
  bool load() {
    void *h = dlopen("libscreen.so.1", 2);
    if (!h)
      h = dlopen("libscreen.so", 2);
    if (!h) {
      logLine("nexthud: no libscreen.so.1");
      return false;
    }
    struct Sym {
      const char *name;
      void **to;
    };
    const Sym syms[] = {
      { "screen_create_context", (void **)&screen_create_context },
      { "screen_destroy_context", (void **)&screen_destroy_context },
      { "screen_get_context_property_iv", (void **)&screen_get_context_property_iv },
      { "screen_get_context_property_pv", (void **)&screen_get_context_property_pv },
      { "screen_get_display_property_iv", (void **)&screen_get_display_property_iv },
      { "screen_create_window", (void **)&screen_create_window },
      { "screen_destroy_window", (void **)&screen_destroy_window },
      { "screen_create_window_buffers", (void **)&screen_create_window_buffers },
      { "screen_set_window_property_iv", (void **)&screen_set_window_property_iv },
      { "screen_set_window_property_pv", (void **)&screen_set_window_property_pv },
      { "screen_set_window_property_cv", (void **)&screen_set_window_property_cv },
      { "screen_get_window_property_iv", (void **)&screen_get_window_property_iv },
      { "screen_get_window_property_pv", (void **)&screen_get_window_property_pv },
      { "screen_get_buffer_property_iv", (void **)&screen_get_buffer_property_iv },
      { "screen_get_buffer_property_pv", (void **)&screen_get_buffer_property_pv },
      { "screen_post_window", (void **)&screen_post_window },
      { "screen_flush_context", (void **)&screen_flush_context },
    };
    for (unsigned i = 0; i < sizeof syms / sizeof syms[0]; i++) {
      *syms[i].to = dlsym(h, syms[i].name);
      if (!*syms[i].to) {
        alignas(8) char b[96];
        snprintf(b, sizeof b, "nexthud: libscreen has no %s", syms[i].name);
        logLine(b);
        return false;
      }
    }
    return true;
  }
};

alignas(8) ScreenApi g_api;
alignas(8) ScreenOutput<ScreenApi> g_out;
alignas(8) Session g_ss;
bool g_apiOk;

alignas(8) const char kAlive[] = "/dev/shmem/nexthud.alive";
// v3.6: NEXTHUD gave the HUD away on purpose (기존 경로 안내 at a route): the KOMBI worker takes over at once. Any other close (a
// refused open at the start, every boot) leaves it the 10 s it waited before v3.2: v3.2 .. v3.5 let it in at once there too, and the
// driver saw a green line on the HUD at the start from v3.2 on.
alignas(8) const char kRelease[] = "/dev/shmem/nexthud.release";
void releaseMark(bool on) {
  if (!on) {
    unlink(kRelease);
    return;
  }
  int fd = open(kRelease, 0x101, 0666);  // O_WRONLY | O_CREAT
  if (fd < 0)
    return;
  write(fd, "1\n", 2);
  close(fd);
}
// v1.1: always 12 bytes, written over the old ones (no truncation first): the KOMBI worker never reads an empty file
void alive(u32 now) {
  alignas(8) char b[16];
  snprintf(b, sizeof b, "%-11u\n", now ? now : 1);
  int fd = open(kAlive, 0x101, 0666);  // O_WRONLY | O_CREAT, no O_TRUNC
  if (fd < 0)
    return;
  write(fd, b, 12);
  close(fd);
}

// the captured route start again on our guidance instance: maneuver 0's description (our picture) back after the car's warning
// v1.8-test20: our picture over the BMW navigation's box without the route start's moment of blank: only what that box took for itself
// (maneuver 0 with our picture, the list of the maneuvers, the position), as the route start gives it last
// v2.0.2 (issue #37: a right turn's arrow in place of our picture for a minute before a section check): that is the captured route start's own
// arrow (frame 29), seen when maneuver 0 has no picture. The BMW navigation writes its words alone (then our picture is still in its place) or the
// whole of maneuver 0 (17 times in 45 s, 2026-12-27 11:11): then its picture too (frame 27: our resource; 25: its view), as the route start gives them
bool coverRoute(bool whole);
#include "nexthudlane.h"  // v2.0.4: the lanes under the car's line
bool coverRoute(bool whole) {
#ifdef NEXTHUD_SIM
  (void)whole;
  return true;
#endif
  alignas(8) static const u8 kF[8] = { 4, 25, 26, 27, 28, 29, 93, 96 };
  alignas(8) static u8 b[512];
  for (u32 i = 0; i < sizeof kF; i++) {
    if (!whole && (kF[i] == 25 || kF[i] == 27))
      continue;
    u32 n = 0;
    u16 m;
    alive(nowMs());
    if (!graphFrame(kF[i], g_ss.handle, b, n, m) || (kF[i] == 29 && !lrowRefs(b, n)) || !g_ss.call(m, b, n))
      return false;
  }
  return true;
}
bool replayRoute() {
#ifdef NEXTHUD_SIM  // the browser simulator (tools/sim): no cluster; the route start's moment of blank shown there
  sim_route_start();
  return true;
#endif
  lrowGone();
  alignas(8) static u8 b[512];
  for (u32 i = 0; i < T::phase_b_count; i++) {
    u32 n = 0;
    u16 m;
    alive(nowMs());  // v1.0: each call may wait up to 2 s for the cluster
    if (!graphFrame(i, g_ss.handle, b, n, m) || !g_ss.call(m, b, n))
      return false;
  }
  return true;
}

void closeAll(bool cancel) {
  lrowGone();
#ifdef NEXTHUD_SIM
  (void)cancel;
  unlink(kAlive);
  return;
#endif
  if (cancel)
    g_ss.stop();
  else {  // a BMW route owns the guidance now: no cancel of ours, only our ends closed
    if (g_ss.gFd >= 0)
      close(g_ss.gFd);
    if (g_ss.udpFd >= 0 && g_ss.localPort)
      g_ss.sd(0);
    if (g_ss.udpFd >= 0)
      close(g_ss.udpFd);
    if (g_ss.sinkFd >= 0)
      close(g_ss.sinkFd);
    g_ss.gFd = g_ss.udpFd = g_ss.sinkFd = -1;
  }
  g_out.close();
  unlink(kAlive);
}

// v1.5 (2026-12-22: the HUD did not open after off and on in the menu, and the restart took the log with the reason): each refused
// opening as one line in <settings>/nexthud_fail.log (kept through a restart; the USB log copies it): the time and what was logged
// while it was tried. The first 12 of a boot; past 6 KB its older half goes
void failNote(u32 fails) {
  alignas(8) static u32 notes = 0;
  if (++notes > 12)
    return;
  alignas(8) static char p[128], old[8192], line[520];
  alignas(8) char d[24], tm[16];
  dateTime(d, sizeof d, tm, sizeof tm, true);
  snprintf(p, sizeof p, "%s/nexthud_fail.log", kCfgDirs[0]);
  snprintf(line, sizeof line, "%s %s, %u s up, try %u:%s\n", d, tm, nowMs() / 1000u, fails, g_why[0] ? g_why : " (no reason logged)");
  int n = readFile(p, old, sizeof old);
  const char *keep = 0;
  if (n > 6144) {
    keep = old + n - 3072;
    while (*keep && *keep != '\n')
      keep++;
    if (*keep)
      keep++;
  }
  int fd = open(p, keep ? 0x301 : 0x109, 0666);  // O_WRONLY | O_CREAT | O_TRUNC, or O_APPEND
  if (fd < 0)
    return;
  for (int k = 0; k < 2; k++) {
    const char *t = k ? line : keep;
    unsigned long m = 0;
    while (t && t[m])
      m++;
    if (m)
      write(fd, t, m);
  }
  close(fd);
}

bool openAll(u32 now) {
  releaseMark(false);  // v3.6: no longer given away
  alive(now);     // the KOMBI worker steps aside first (its tick is 500 ms)
  sleepMs(700);
#ifdef NEXTHUD_SIM
  logLine("nexthud: newDisplaySink: HUD 277x160 (selection 0) [simulator]");
  return true;
#endif
  if (!g_apiOk)
    g_apiOk = g_api.load();
  if (!g_apiOk) {
    logLine("nexthud: no Screen library");
    return false;
  }
  g_out.init(&g_api, sleepMs);
  if (!g_out.inspect()) {
    logLine("nexthud: Screen refused");
    g_out.close();
    return false;
  }
  Config c;
  c.g30();
  g_ss.init(c);
  alive(nowMs());
  if (!g_ss.connectSink()) {
    logLine("nexthud: no DisplaySink from the cluster");
    closeAll(false);
    return false;
  }
  alignas(8) char b[96];
  snprintf(b, sizeof b, "nexthud: newDisplaySink: %s (selection %u)", g_ss.sink == kHudSink ? "HUD 277x160" : "instrument display 620x313",
           g_ss.sel);
  logLine(b);
  if (g_ss.sink != kHudSink) {
    logLine("nexthud: the cluster chose the instrument display, not the HUD: closed");
    closeAll(true);
    return false;
  }
  g_out.profile = kMetaHudMap;
  alive(nowMs());
  if (!g_ss.startGuidance() || !g_out.create()) {
    logLine("nexthud: guidance or the window refused");
    closeAll(true);
    return false;
  }
  return true;
}

// G30-3.10: what the cluster sends between our calls, read away whole, whatever its size. Until G30-3.9 the sink connection's
// messages were read 64 bytes at most (pip.h pump): a longer one "ended" the session (taken for the drop the driver saw when a song
// changed), and nothing read the guidance connection between calls, so its events piled up. newDisplaySink is still answered; a
// change of selection is logged. false = the connection is gone.
// v2.0.3 (a user's logs of 2026-12-31: the HUD gone, the map app fine; off and on in the menu brought it back): the head unit and the instruments had
// lost each other for 2 .. 3 s and the car's own guidance had begun anew with them (00:20:41, 09:41:32); our connections stayed, all we sent was taken,
// nothing was seen. The instruments tell it with another newDisplaySink: the HUD is then closed and opened again (the main loop), as by the menu
alignas(8) u32 g_sinkNew = 0;
bool drain(int fd, bool sink) {
#ifdef NEXTHUD_SIM
  (void)fd, (void)sink;
  return true;
#endif
  for (int rounds = 0; rounds < 16; rounds++) {
    alignas(8) u8 h[16];
    long r = g_ss.s.recv_(fd, h, 16, kMsgPeek | kMsgDontwait);
    if (r == 0)
      return false;
    if (r < 16)
      return true;  // nothing whole yet
    u32 len = get32(h + 4);
    if (len < 8 || len > 1000000)
      return false;
    u32 total = len + 8, first = total < 2048 ? total : 2048;
    alignas(8) static u8 m[2048], junk[512];
    if (!g_ss.recvAll(fd, m, first))
      return false;
    for (u32 left = total - first; left;) {  // the rest of a long one: read and dropped
      u32 k = left > sizeof junk ? (u32)sizeof junk : left;
      if (!g_ss.recvAll(fd, junk, k))
        return false;
      left -= k;
    }
    if (!sink || g_ss.cookie(m, total))
      continue;
    u32 se = 0;
    Sink k2 = total <= 2048 ? parseSink(m, total, 0, 0, &se) : kNoSink;
    if (k2 == kNoSink)
      continue;
    if (k2 != g_ss.sink || se != g_ss.sel) {
      alignas(8) char b[96];
      snprintf(b, sizeof b, "nexthud: newDisplaySink again: %s (selection %u)", k2 == kHudSink ? "HUD" : "instrument display", se);
      logLine(b);
    }
    if (k2 == kHudSink)
      g_sinkNew = nowMs() | 1;
    g_ss.sink = k2;
    g_ss.sel = se;
    alignas(8) u8 p[18];
    completion(p, se);
    if (!g_ss.sendAll(fd, p, 18))
      return false;
  }
  return true;
}

void closeWhy(const char *why, const State &st) {
  alignas(8) char b[240];
  snprintf(b, sizeof b, "nexthud: closed: %s (route %d, warning %d, song \"%.60s\")", why, st.have, st.warn, st.song);
  logLine(b);
}




// v3.5: the front car turns to its rear (to 18) or back to the front (to 0): 30 ms a step, the end pictures faded in over two
void playRot(u32 &seq, int from, int to) {
  const int step = to > from ? 1 : -1;
  for (int k = from; k != to; k += step) {
    const u32 t0 = nowMs();
    clear();
    rotFrame(k + step);
    if (!g_out.presentRaw(g_hud, ++seq))
      return;
    const u32 took = nowMs() - t0;
    drawTimed(took, t0);
    alive(nowMs());
    sleepMs(took < 45 ? 50 - took : 5);
  }
}

// v3.21: the Sport screen, under the car (rows 88 .. 146, the lines' place; every text measured so nothing is cut):
// left the gear (D small, its number large), in the middle the torque large with "Nm", under them the rpm as a bar across (green to
// amber to red from 5000, the redline 6500, a tick every 1000) with the number at its right ("2450 rpm"). Values not received: "-".
// v3.34 (the driver: "the torque gone at times"; "torque and rpm in the same place"; "the rpm bar more dynamic"): the torque was
// hidden when negative (the engine braking: the car sends -40 and so on); only -1 (none received) shows "-" now. The torque and the
// rpm side by side as two equal big numbers (Nm left, rpm right) over the bar. The bar: 24 lit segments with a glow, the rpm eased
// (it follows in ~0.2 s, never jumps), green to amber to red, the highest of the last second held as a bright segment, and from
// 6000 rpm the whole bar flashes as a shift light. Redrawn every 80 ms while it shows.
alignas(8) int g_rpmShown = 0, g_rpmPeak = 0;
alignas(8) u32 g_rpmPeakT = 0;
// v3.45 (the driver: "the torque and the rpm, cooler"): two ring gauges and the rpm large between them. Left the torque: a 270-degree
// ring (open at the bottom) of 30 segments filling with the torque (0 .. 500 Nm) in the drive mode's colours, its value and "Nm"
// inside; right the rpm: the same ring (0 .. 7000), green to amber (4800) to red (6000), the last second's peak held bright, the gear
// inside; in the middle the rpm in large figures, "rpm" under it, all flashing as a shift light from 6000. Rows 92 .. 147, under
// the car. Segment by segment as quads (1/8 px), a soft glow ring round the lit ones.
inline int rr2(int v) { v = rpmEq(v); return v > 7000 ? 7000 : v < 0 ? 0 : v; }
void ringSeg(int cx, int cy, int ri, int ro, int a, int b, Rgb c, u32 a16) {  // a .. b degrees (screen: 0 right, 90 down)
  int c1 = hud::icos(a), s1 = hud::isin(a), c2 = hud::icos(b), s2 = hud::isin(b);
  P8 q[4] = { { cx * 8 + (c1 * ri * 8 >> 10), cy * 8 + (s1 * ri * 8 >> 10) }, { cx * 8 + (c1 * ro * 8 >> 10), cy * 8 + (s1 * ro * 8 >> 10) },
              { cx * 8 + (c2 * ro * 8 >> 10), cy * 8 + (s2 * ro * 8 >> 10) }, { cx * 8 + (c2 * ri * 8 >> 10), cy * 8 + (s2 * ri * 8 >> 10) } };
  fillQuadW(q, c, a16);
}
extern bool g_sgCol;  // v1.7.4: below: the ring in one colour, by the engine speed
Rgb sgColour(int rpm);
void ringGauge(int cx, int cy, int r, int fill16, int peakSeg, bool rpmColours, bool flash, const ModeLook &ml) {
  // fill16: the lit share in 1/16 segments of 30; rpmColours: green / amber / red by the segment, else the mode's colours
  alignas(8) const Rgb grey = { 70, 76, 86 }, amber = { 255, 190, 40 }, red = { 255, 50, 50 }, green = { 70, 225, 130 };
  const int N = 30;
  for (int i = 0; i < N; i++) {
    int a = 135 + i * 9, b = a + 7;  // 9 degrees a segment, a 2-degree gap
    int f = fill16 - i * 16;
    u32 a16 = f <= 0 ? 0u : f >= 16 ? 16u : (u32)f;
    Rgb c;
    if (rpmColours)
      c = g_sgCol ? sgColour(rpmEq(g_rpmShown)) : i >= 26 ? red : i >= 21 ? amber : green;  // 6000 / 4800 of 7000
    else {
      u32 k = (u32)i * 256 / N;
      c = { (u8)((ml.b.r * (256 - k) + ml.a.r * k) >> 8), (u8)((ml.b.g * (256 - k) + ml.a.g * k) >> 8), (u8)((ml.b.b * (256 - k) + ml.a.b * k) >> 8) };
    }
    if (flash && a16)
      c = kWhite;
    bool pk = i == peakSeg && a16 == 0;
    ringSeg(cx, cy, r - 4, r, a, b, grey, 5);  // the track
    if (a16 || pk) {
      ringSeg(cx, cy, r - 4, r, a, b, c, pk ? 11u : a16);
      ringSeg(cx, cy, r, r + 3, a, b, c, (pk ? 11u : a16) >> 2);  // the glow outside
      ringSeg(cx, cy, r - 7, r - 4, a, b, c, (pk ? 11u : a16) >> 3);
    }
  }
}
#include "nexthudmsport.h"  // the M light theme's own
alignas(8) bool g_sgCol = false;
// the gauge's one colour now, by the engine speed: sky, green, yellow, orange, red (M light: its sky, indigo, red)
Rgb sgColour(int rpm) {
  alignas(8) static const short kR[5] = { 1000, 1600, 2400, 3300, 4300 };
  alignas(8) static const Rgb kC[5] = { { 70, 190, 255 }, { 70, 230, 130 }, { 255, 225, 60 }, { 255, 140, 30 }, { 255, 45, 40 } };
  alignas(8) static const short kRM[5] = { 1400, 1600, 2900, 3100, 5000 };
  alignas(8) static const Rgb kCM[5] = { { 0, 182, 255 }, { 48, 100, 255 }, { 60, 84, 255 }, { 255, 22, 34 }, { 255, 22, 34 } };
  const short *kr = g_routeM ? kRM : kR;
  const Rgb *kc = g_routeM ? kCM : kC;
  if (rpm <= kr[0]) return kc[0];
  for (int i = 0; i < 4; i++)
    if (rpm < kr[i + 1]) {
      const int k = (int)hud::udiv((u32)(rpm - kr[i]) * 256u, (u32)(kr[i + 1] - kr[i]));
      return { (u8)((kc[i].r * (256 - k) + kc[i + 1].r * k) >> 8), (u8)((kc[i].g * (256 - k) + kc[i + 1].g * k) >> 8), (u8)((kc[i].b * (256 - k) + kc[i + 1].b * k) >> 8) };
    }
  return kc[4];
}
// a place's own colour on the bar (steps, petrol's engine speed: a diesel's goes through rpmEq, so its zones come at 3/4)
Rgb sgZone(int rpm) {
  if (g_routeM)
    return rpm < 1500 ? kRouteM[0] : rpm < 3000 ? kRouteM[1] : kRouteM[2];
  alignas(8) static const Rgb kC[5] = { { 70, 190, 255 }, { 70, 230, 130 }, { 255, 225, 60 }, { 255, 140, 30 }, { 255, 45, 40 } };
  return kC[rpm < 1000 ? 0 : rpm < 1800 ? 1 : rpm < 2700 ? 2 : rpm < 4000 ? 3 : 4];
}
// a route's sport gauge: one row under the road: the gear, the engine speed's bar, its number
void sportStrip(u32 now, int y0) {
  extern int g_rpm;
  const ModeLook ml = modeLook();
  alignas(8) const Rgb grey = { 70, 76, 86 }, amber = { 255, 190, 40 }, red = { 255, 50, 50 }, green = { 70, 225, 130 };
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  g_rpmShown += (target - g_rpmShown) * 96 >> 8;
  if (target - g_rpmShown < 30 && g_rpmShown - target < 30)
    g_rpmShown = target;
  if (g_rpmShown != target)
    g_fastUntil = now + 400;
  if (g_rpmShown >= g_rpmPeak || now - g_rpmPeakT > 1000)
    g_rpmPeak = g_rpmShown, g_rpmPeakT = now;
  const bool shift = rpmEq(g_rpmShown) >= 5500, flash = shift && ((now / 100) & 1);
  int bx = 24, bw = W - 48;
  rowBox(bx, bw, kSongY);
  const int n = bw < 180 ? 24 : 36, y1 = y0 + (y0 < 110 ? 7 : 8);
  const int fill = rr2(g_rpmShown) * n * 16 / 6000, pk = rr2(g_rpmPeak) * n / 6000;
  for (int i = 0; i < n; i++) {
    const int a = bx * 8 + (int)hud::udiv((u32)(bw * 8 * i), (u32)n), b = a + (int)hud::udiv((u32)(bw * 8), (u32)n) - 12;  // udiv: the head unit has no __aeabi_idiv
    const int f = fill - i * 16;
    const u32 a16 = f <= 0 ? 0u : f >= 16 ? 16u : (u32)f;
    Rgb c = sgZone(hud::udiv((u32)(i * 6000 + 3000), (u32)n));
    c = flash ? kWhite : c;
    P8 q[4] = { { a + 16, y0 * 8 }, { b + 16, y0 * 8 }, { b, y1 * 8 }, { a, y1 * 8 } };
    fillQuadW(q, grey, 7);
    if (a16 || (i == pk && i))
      fillQuadW(q, c, a16 ? a16 : 11u);
  }
}
// the route's own size of the sport gauges: 0.8 of the usual, rows 100 .. 147
void sportRoute(u32 now) {
  extern int g_rpm, g_torque;
  extern bool g_torqueOk;
  ModeLook ml = modeLook();
  alignas(8) const Rgb grey = { 140, 146, 156 }, red = { 255, 60, 60 };
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  g_rpmShown += (target - g_rpmShown) * 96 >> 8;
  if (target - g_rpmShown < 30 && g_rpmShown - target < 30)
    g_rpmShown = target;
  if (g_rpmShown != target)
    g_fastUntil = now + 400;
  if (g_rpmShown >= g_rpmPeak || now - g_rpmPeakT > 1000)
    g_rpmPeak = g_rpmShown, g_rpmPeakT = now;
  const bool shift = rpmEq(g_rpmShown) >= 5500, flash = shift && ((now / 100) & 1);
  const Rgb now1 = sgColour(rpmEq(g_rpmShown));
  const int ly = 124, lx = 46, rx = W - 46, r = 23, off = g_blKind == kBlSgA ? g_blSides : 0;
  alignas(8) char b[8];
  if (g_torqueOk && !(off & 1)) {
    const int tq = g_torque < 0 ? 0 : g_torque > 500 ? 500 : g_torque;
    ringGauge(lx, ly, r, tq * 30 * 16 / 500, -1, false, false, ml);
    snprintf(b, sizeof b, "%d", tqShown(g_torque > 9999 ? 9999 : g_torque < -999 ? -999 : g_torque));
    g_tz = g_torque > 99 || g_torque < -9 ? 11 : 13;  // three figures inside the ring, clear of it
    textCentre(kSmall, lx, ly - (g_tz == 11 ? 11 : 13), b, kWhite, 46);
    g_tz = 9;
    textCentre(kSmall, lx, ly + 9, tqUnit(), grey, 46);
    g_tz = 16;
  }
  if (!(off & 2)) {
    const int pk = rpmEq(g_rpmPeak) >= 7000 ? 29 : rpmEq(g_rpmPeak) * 30 / 7000;
    g_sgCol = true;
    ringGauge(rx, ly, r, rr2(g_rpmShown) * 30 * 16 / 7000, pk, true, flash, ml);
    g_sgCol = false;
    if (g_gear != '-') {
      alignas(8) char gs[4] = { gearLetter(), g_gear >= '1' && g_gear <= '8' ? g_gear : 0, 0, 0 };
      g_tz = 14;
      textCentre(kSmall, rx, ly - 14, gs, now1, 46);
      g_tz = 16;
    }
  }
  if (g_rpm >= 0)
    snprintf(b, sizeof b, "%d", g_rpmShown);
  else
    snprintf(b, sizeof b, "-");
  g_tz = 13;
  textCentre(g_rpm >= 0 ? kMid : kSmall, W / 2, 97, b, shift ? (flash ? kWhite : red) : now1, 110);
  g_tz = 11;
  textCentre(kSmall, W / 2, 120, "rpm", shift ? red : grey, 60);
  g_tz = 16;
  const int half = 38, lit = rr2(g_rpmShown) * half / 7000;
  for (int x = W / 2 - half; x <= W / 2 + half; x++) {
    int d = x - W / 2;
    d = d < 0 ? -d : d;
    blend(x, 143, d <= lit ? (shift ? red : now1) : grey, d <= lit ? 14u : 3u);
    if (d <= lit)
      blend(x, 142, now1, 4), blend(x, 144, now1, 4);
  }
}
void sportPanel(u32 now) {
  extern int g_rpm, g_torque;
  extern bool g_torqueOk;
  ModeLook ml = modeLook();
  alignas(8) const Rgb grey = { 140, 146, 156 }, red = { 255, 60, 60 };
  // the rpm eased: a third of the way each 80 ms frame (multiply-shift), the peak held 1 s
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  g_rpmShown += (target - g_rpmShown) * 96 >> 8;
  if (target - g_rpmShown < 30 && g_rpmShown - target < 30)
    g_rpmShown = target;
  if (modeKind(g_driveMode) == 1 || g_rpmShown != target)  // the other modes: quick frames only while the engine speed moves
    g_fastUntil = now + 400;
  if (g_rpmShown >= g_rpmPeak || now - g_rpmPeakT > 1000)
    g_rpmPeak = g_rpmShown, g_rpmPeakT = now;
  if (g_mbLight) {
    msPanel();
    return;
  }
  bool shift = rpmEq(g_rpmShown) >= 6000, flash = shift && ((now / 100) & 1);
  const int ly = 120, lx = 42, rx = W - 42, r = 27;
  // the torque ring (v3.54: none without the torque: an empty grey ring and a "-")
  if (g_torqueOk) {
    int tq = g_torqueOk ? (g_torque < 0 ? 0 : g_torque > 500 ? 500 : g_torque) : 0;
    ringGauge(lx, ly, r, tq * 30 * 16 / 500, -1, false, false, ml);
    alignas(8) char ts[8];
    if (g_torqueOk)
      snprintf(ts, sizeof ts, "%d", tqShown(g_torque > 9999 ? 9999 : g_torque < -999 ? -999 : g_torque));
    else
      snprintf(ts, sizeof ts, "-");
    g_tz = ts[0] && ts[1] && ts[2] ? 12 : 16;  // v1.7.4: three figures ran into the ring
    textCentre(kSmall, lx, g_tz == 12 ? ly - 21 : ly - 27, ts, kWhite, 46);
    g_tz = g_us ? 11 : 16;
    textCentre(kSmall, lx, ly - (g_us ? 6 : 9), tqUnit(), grey, 46);
    g_tz = 16;
  }
  // the rpm ring, the gear in it
  {
    int rr = rr2(g_rpmShown);
    int pk = rpmEq(g_rpmPeak) >= 7000 ? 29 : rpmEq(g_rpmPeak) * 30 / 7000;
    ringGauge(rx, ly, r, rr * 30 * 16 / 7000, pk, true, flash, ml);
    if (g_gear != '-') {
      bool dn = g_gear >= '1' && g_gear <= '8';
      alignas(8) char gs[4] = { gearLetter(), dn ? g_gear : 0, 0, 0 };
      textCentre(kSmall, rx, ly - 20, gs, ml.b, 46);
    }
  }
  // the rpm large in the middle
  {
    alignas(8) char rs[8];
    if (g_rpm >= 0)
      snprintf(rs, sizeof rs, "%d", g_rpmShown);
    else
      snprintf(rs, sizeof rs, "-");
    textCentre(g_rpm >= 0 ? kMid : kSmall, W / 2, 88, rs, shift ? (flash ? kWhite : red) : kWhite, 110);  // v3.45: kMid (0.7 of kBig)
    textCentre(kSmall, W / 2, 113, "rpm", shift ? red : grey, 60);
    // a thin line under it, lit as far as the rpm, the shift light at its ends
    int half = 46, lit = rr2(g_rpmShown) * half / 7000;
    for (int x = W / 2 - half; x <= W / 2 + half; x++) {
      int d = x - W / 2;
      d = d < 0 ? -d : d;
      bool on = d <= lit;
      blend(x, 145, on ? (shift ? red : ml.b) : grey, on ? 14u : 3u);
      if (on)
        blend(x, 144, shift ? red : ml.b, 4), blend(x, 146, shift ? red : ml.b, 4);
    }
  }
}

// v3.18: the reverse view (every theme). In reverse (the CDS gear R) the car seen from above, its front up, in the middle; the parking
// sensors' six zones in front and six behind as arcs round its bumpers, nearer and redder as an object comes closer (green from 90,
// amber from 45, red under 45, blinking under 30; no object: a faint grey arc); the nearest distance large at the left with its
// place, R at the top right. The sensors' values are taken as cm, 250 and over as no object (the first drive's log tells).
// v1.0 beta (the driver: "the drive mode change more dynamic, effects on the letters, lighting", his own pictures): the mode's name
// as his picture (nexthudart.h BanPic: SPORT red neon, COMFORT thin white, ECO PRO blue with COMFORT's haze behind it) over the
// screen, 2.6 s, its middle at row 54. The car's lines behind the letters fainter (the picture's dim mask, soft and wide: no box);
// the picture added as light (screen). SPORT shoots in from the left with a motion trail (0.3 s), a light sweeps across it (0.38 ..
// 1 s), it speeds off to the right fading (from 2.2 s). COMFORT / ECO PRO alike: rising softly from below (0.4 s), a slow light sweep
// (0.5 .. 1.2 s), fading away (from 2.1 s).
alignas(8) static const unsigned char kSweepK[24] = { 153, 152, 149, 144, 137, 129, 119, 109, 98, 87, 76, 66,
                                                       56, 47, 39, 32, 25, 20, 16, 12, 9, 7, 5, 3 };
const int kNoSweep = -100000;
#include "nexthudmode.h"  // v1.7.6: ADAPTIVE, COMFORT+
// tone: v1.7.6: a grey picture (one byte a pixel) in this colour (kAdapt: flowing), 0 a coloured one
void banDraw(const BanPic &b, int x0, int y0, u32 a16, int band, bool dim, const Rgb *tone = 0) {
  if (!a16)
    return;
  for (int dy = 0; dy < (int)b.h; dy++) {
    int y = y0 + dy;
    if (y < 0 || y > 148)
      continue;
    const unsigned char *srow = b.rgb + (u32)dy * b.w * (tone ? 1 : 3), *drow = b.dim + (u32)dy * b.w;
    int sk = (dy * 5) >> 4;
    for (int dx = 0; dx < (int)b.w; dx++) {
      int x = x0 + dx;
      if (x < 7 || x > 269 || x < g_clipL || x >= g_clipR)
        continue;
      u8 *q = g_hud + (y * W + x) * 4;
      if (dim) {
        u32 dm = (u32)drow[dx] * a16 * a16 >> 8;  // squared: fading in / out the letters lead (no dark letter shapes on the car)
        if (dm)
          q[0] = (u8)(q[0] * (256 - dm) >> 8), q[1] = (u8)(q[1] * (256 - dm) >> 8), q[2] = (u8)(q[2] * (256 - dm) >> 8);
      }
      u32 r, g, bl;
      if (tone) {
        const u32 v = srow[dx];
        const Rgb t = flowAt(*tone, x);
        r = t.r * v >> 8, g = t.g * v >> 8, bl = t.b * v >> 8;
      } else
        r = srow[dx * 3], g = srow[dx * 3 + 1], bl = srow[dx * 3 + 2];
      if (!(r | g | bl))
        continue;
      if (band != kNoSweep) {  // the light sweep: a soft slant band pushing the lit parts towards white
        int d = dx - band + sk;
        d = d < 0 ? -d : d;
        if (d < 24) {
          u32 v = r > g ? (r > bl ? r : bl) : (g > bl ? g : bl);
          u32 k = (u32)kSweepK[d] * v >> 8;
          r += (255 - r) * k >> 8, g += (255 - g) * k >> 8, bl += (255 - bl) * k >> 8;
        }
      }
      r = r * a16 >> 4, g = g * a16 >> 4, bl = bl * a16 >> 4;
      q[2] = (u8)(255 - ((255 - q[2]) * (256 - r) >> 8));
      q[1] = (u8)(255 - ((255 - q[1]) * (256 - g) >> 8));
      q[0] = (u8)(255 - ((255 - q[0]) * (256 - bl) >> 8));
    }
  }
}
void modeBanner(u32 el, int kind, const ModeLook &ml) {
  (void)ml;
  g_banSeen = nowMs();
  if (kind == 1) {  // SPORT
    const BanPic &b = g_driveMode == 2 ? kBanSportP : kBanSport;  // v1.7.6: SPORT+ by its own name
    u32 a = 16;
    int off = 0;
    if (el > 2200)
      a = (2600 - el) * 16 / 400;
    if (el < 300) {
      int t = 300 - (int)el;
      off = -(t * t / 900);  // -100 .. 0, eased out
    } else if (el > 2200) {
      int t = (int)el - 2200;
      off = t * t / 2000;  // speeding off to the right
    }
    int x = (W - (int)b.w) / 2 + off, y = 54 - (int)b.h / 2;
    if (el < 360)  // the motion trail behind it
      for (int k = 3; k >= 1; k--)
        banDraw(b, x - k * 12, y, a * (u32)(4 - k) >> 3, kNoSweep, false);
    else if (el > 2200)
      for (int k = 3; k >= 1; k--)
        banDraw(b, x + k * 12, y, a * (u32)(4 - k) >> 3, kNoSweep, false);
    int band = kNoSweep;
    if (el >= 380 && el < 1000)
      band = -30 + (int)(el - 380) * ((int)b.w + 60) / 620;
    banDraw(b, x, y, a, band, true);
  } else {  // COMFORT / ECO PRO
    alignas(8) static const Rgb kCool = { 226, 238, 255 };
    const Rgb *tone = modeAdaptive() ? &kAdapt : g_driveMode == 5 ? &kCool : 0;  // v1.7.6: their own names (both showed COMFORT)
    const BanPic &b = kind == 2 ? kBanEco : modeAdaptive() ? kBanAdaptive : g_driveMode == 5 ? kBanComfortP : kBanComfort;
    u32 a = 16;
    int rise = 0;
    if (el < 400) {
      a = el * 16 / 400;
      rise = (int)(400 - el) * 10 / 400;
    } else if (el > 2100)
      a = (2600 - el) * 16 / 500;
    int x = (W - (int)b.w) / 2 + (g_carDx ? 21 : 0), y = 54 - (int)b.h / 2 + rise;  // v1.7.1: beside the gear column its letters clear of it
    int band = kNoSweep;
    if (el >= 500 && el < 1200)
      band = -30 + (int)(el - 500) * ((int)b.w + 60) / 700;
    banDraw(b, x, y, a, band, true, tone);
  }
}
const int kRevCx = 138, kRevCy = 74;
// v1.7.3 (issue #16: "the car as large as it can be"): with nothing near in front, the rear of the car larger (g_revZ / 256, up to 2 x: its
// front runs out of the picture at the top); something within 80 cm in front: the whole car as before
const int kRevZ = 512;
alignas(8) int g_revZ = 256, g_revX = kRevCx, g_revY = kRevCy;
inline bool pdcOk(int v) { return v >= 0 && v < 250; }
void revCar(int k, bool lit, int cx, int cy, u32 a16) {  // v1.8: the real car from above, 104 rows, its middle at (cx, cy)
  (void)k, (void)lit;
  realTop(cx, cy + 52, 104, 0, a16 * 16);
}
// v3.57 (the driver: "the reverse, classier"): each zone with an object a field of light from the bumper out to its arc, brighter
// towards the arc, a bright rim with a white core and a glow outside; its colour going smoothly green -> amber -> red with the distance
// (was: three steps); under 30 cm pulsing softly (was: blinking); a zone with nothing a fine faint line. ri8 / ro8: radii x8
void pdcBand(bool front, int zone, int ri8, int ro8, Rgb c, u32 a16) {
  int by = g_revY + ((front ? -39 : 39) * g_revZ >> 8);
  ri8 = ri8 * g_revZ >> 8, ro8 = ro8 * g_revZ >> 8;
  int a0 = front ? 180 + zone * 30 : 150 - zone * 30;
  for (int d = a0 + 3; d < a0 + 27; d += 2) {
    int d2 = d + (a16 > 12 ? 3 : 2);  // v1.7.7: a full one's pieces lap over (fine dark lines between them when large)
    d2 = d2 > a0 + 27 ? a0 + 27 : d2;
    int c1 = hud::icos(d), s1 = hud::isin(d), c2 = hud::icos(d2), s2 = hud::isin(d2);
    P8 q[4] = { { g_revX * 8 + (c1 * ri8 * 74 >> 16), by * 8 + (s1 * ri8 * 48 >> 16) },
                { g_revX * 8 + (c1 * ro8 * 74 >> 16), by * 8 + (s1 * ro8 * 48 >> 16) },
                { g_revX * 8 + (c2 * ro8 * 74 >> 16), by * 8 + (s2 * ro8 * 48 >> 16) },
                { g_revX * 8 + (c2 * ri8 * 74 >> 16), by * 8 + (s2 * ri8 * 48 >> 16) } };
    fillQuadW(q, c, a16);
  }
}
Rgb pdcCol(int v) {  // green from 120 cm, amber at 60, red under 25: in between mixed
  alignas(8) const Rgb green = { 0, 255, 96 }, amber = { 255, 200, 0 }, red = { 255, 34, 34 };
  Rgb a = green, b = amber;
  u32 t = 0;
  if (v >= 120)
    return green;
  // multiply-shift (/ 60, / 35: picked by a branch the two became one variable division, __aeabi_uidiv)
  if (v >= 60)
    t = (u32)(120 - v) * 256 * 4369 >> 18;
  else if (v >= 25)
    a = amber, b = red, t = (u32)(60 - v) * 256 * 7490 >> 18;
  else
    return red;
  return { (u8)((a.r * (256 - t) + b.r * t) >> 8), (u8)((a.g * (256 - t) + b.g * t) >> 8), (u8)((a.b * (256 - t) + b.b * t) >> 8) };
}
void pdcArc(bool front, int zone, int v, u32 now) {
  // the ellipse round the bumper, 1.15 wide for 0.75 high; zone 0 = the car's outer left .. 5 its outer right (the front up: its
  // left is the screen's left)
  bool ok = pdcOk(v);
  alignas(8) const Rgb grey = { 110, 118, 130 }, white = { 255, 255, 255 };
  if (!ok) {
    pdcBand(front, zone, 42 * 8 - 4, 42 * 8 + 4, grey, 4);
    return;
  }
  int r8 = (20 + (v > 150 ? 150 : v) * 22 / 150) * 8;
  Rgb c = pdcCol(v);
  u32 a = 16;
  if (v < 30) {  // a soft pulse, 0.5 s
    u32 t = now % 500u;
    u32 tri = t < 250 ? t : 500 - t;  // 0 .. 250
    a = 12 + tri * 4 / 250;  // v1.7.3 (issue #16): never as faint as it was (9)
  }
  // the field: four layers from the bumper side (fainter) to the arc
  for (int k = 0; k < 4; k++) {
    int ri = 18 * 8 + (r8 - 18 * 8) * k / 4, ro = r8 - 8;
    if (ro > ri)
      pdcBand(front, zone, ri, ro, c, a * (u32)(1 + k) >> 4);
  }
  // v1.7.3 (issue #16: "the red hardly shows"): the rim twice as broad and in its full colour (a white core made it pale)
  (void)white;
  const int hw = v < 30 ? 26 : 18;  // the nearest ones broader still
  pdcBand(front, zone, r8 - 18, r8 - 18 + 2 * hw, c, a);
}
#include "nexthudmtv.h"  // v1.1 beta: the M TrackView theme
#include "nexthuddrive.h"  // v1.8: the drive view
#include "nexthudmap.h"  // v1.8: the real roads under it
#include "nexthudbuilt.h"  // v1.8-test37: tunnels, bridges, signs
#include "nexthudplace.h"  // v1.8-test19: where in its lane; a tunnel, a car park
#include "nexthudown.h"    // v2.0.3-test69: an address of our own (issue #45)
#include "nexthudcamq.h"  // v1.8-test15: the vehicles around
#include "nexthudpark.h"  // v2.0.1-test30: a car park by what is seen
#include "nexthudwide.h"  // v2.0.2-test38: the wide view
#include "nexthudcrz.h"   // v2.0.3: the cruise control holds the speed
#include "nexthudway.h"  // v1.8-test13: and under the basic and the M light guidance
void sportStripMtv(u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0, was = g_mtvRpm;
  g_mtvRpm += (target - g_mtvRpm) * 96 >> 8;
  if (target - g_mtvRpm < 20 && g_mtvRpm - target < 20)
    g_mtvRpm = target;
  if (g_mtvRpm != was)
    g_fastUntil = now + 200;
  // the band drawn full size apart, then 0.72 of it in the middle of the two bottom rows
  const int kTop = 84, kRows = 64, kX = 45, kY = 101;
  alignas(8) static u8 keep[kRows * kHudW * 4], full[kRows * kHudW * 4];
  u8 *at = g_hud + kTop * W * 4;
  memcpy(keep, at, sizeof keep);
  memset(at, 0, sizeof keep);
  g_mtvLow = true;
  mtvBand(g_mtvRpm, kTop, 256);
  g_mtvLow = false;
  memcpy(full, at, sizeof full);
  memcpy(at, keep, sizeof keep);
  for (int y = 0; y < 46; y++)
    for (int x = 0; x < 187; x++) {
      const int sx = x * 356, sy = y * 356;  // source px x256
      for (int c = 0; c < 3; c++) {
        int v = 0;
        for (int j = 0; j < 3; j++)
          for (int i = 0; i < 3; i++) {
            const int xx = 10 + ((sx + i * 119) >> 8), yy = (sy + j * 119) >> 8;
            v += yy < kRows && xx < W ? full[(yy * W + xx) * 4 + c] : 0;
          }
        v = v * 7282 >> 16;  // / 9
        u8 &o = g_hud[((kY + y) * W + kX + x) * 4 + c];
        o = (u8)(v > o ? v : o);
      }
    }
  mtvDigits(g_mtvRpm, 45, 101, 184, 92, 11 * 16, 256);
  mtvGear(119, kSmall, 220);
}
#include "nexthudmback.h"  // the M light theme
#include "nexthudblind.h"  // v1.7: the door mirrors' lamps as light at the edge
#include "nexthudseason.h"  // Christmas
#include "nexthudintro.h"   // the themes' openings
// v1.7.3 (the driver: "in the lamp's own shape"): is the drawing's pixel (sx, sy) of the car from above in a turn signal? The rear: the
// upright part of its red tail lamp (kTop17's lamp pixels); the front: the headlight's curve round the corner
bool revLampAt(int sx, int sy, int w, int h) {
  if (sx < 0 || sy < 0 || sx >= w || sy >= h)
    return false;
  const int in = sx < w / 2 ? sx : w - 1 - sx;  // from the car's side inwards
  if (sy < 13) {
    if (in > 14 || sy < 2)
      return false;
    const u32 i = picIdx(*kTopPic[0][7], (u32)sx, (u32)sy);
    return i && kTopPic[0][7]->pal[i * 4] >= 100 && in + sy >= 9 && in + sy <= 18;
  }
  if (sy < h - 17 || in > 11)
    return false;
  const Pic &t = *kTopPic[1][7];
  const u32 i = picIdx(t, (u32)sx, (u32)sy);
  return i && isLamp(t.pal + i * 4);
}
// the car from above enlarged, sampled between its pixels (pictureScaled is for smaller ones: its lines came out in steps)
void realRev(int z) { realTop(g_revX, g_revY + (104 * z >> 9), 104 * z >> 8, g_blinkLit ? g_turnNow & 3 : 0); }  // v1.8, z / 256: its size
alignas(8) u32 g_revKeep = 0;
// v1.8-test35 (the driver: "parking, a moment forwards and the drive view comes: strange; the whole car then, how far it is in front and behind;
// going on forwards told apart from to and fro"): in the drive view, once in R: the view from above stays while it goes to and fro. Over: faster
// than 12 km/h, 10 m forwards at a stretch, or 5 m with nothing within 1.5 m in front or behind; P (as before)
alignas(8) bool g_parkHold = false;
void parkStep(bool drive, u32 now) {
  alignas(8) static u32 was = 0;
  alignas(8) static int fwd = 0;  // cm forwards since R
  int dt = was ? (int)(now - was) : 0;
  was = now, dt = dt < 0 || dt > 1000 ? 0 : dt;
  const bool had = g_parkHold;
  const char *why = "";
  if (!drive || g_gear == 'P')
    g_parkHold = false, why = drive ? "parked" : "another view";
  else if (g_gear == 'R')
    g_parkHold = true, fwd = 0;
  else if (g_parkHold) {
    const int v = g_carSpeed > 0 ? g_carSpeed : 0;
    fwd += v * dt / 36;
    int near = 999;
    for (int i = 0; i < 6; i++) {
      if (pdcOk(g_pdcF[i]) && g_pdcF[i] < near)
        near = g_pdcF[i];
      if (pdcOk(g_pdcR[i]) && g_pdcR[i] < near)
        near = g_pdcR[i];
    }
    if (v > 12)
      g_parkHold = false, why = "faster than 12 km/h";
    else if (fwd > 1000)
      g_parkHold = false, why = "10 m forwards";
    else if (fwd > 500 && near > 150)
      g_parkHold = false, why = "5 m forwards, nothing near";
  }
  if (had != g_parkHold) {
    alignas(8) char m[120];
    snprintf(m, sizeof m, "PARK %s%s (gear %c, %d km/h, %d cm forwards)", g_parkHold ? "in R: the view from above kept" : "over: ", g_parkHold ? "" : why, g_gear, g_carSpeed, fwd);
    logLine(m);
  }
}
alignas(8) bool g_fwdView = false;  // v1.7.7: the distance view while driving forward
void screenReverse(u32 now) {
  alignas(8) const Rgb white = { 255, 255, 255 }, grey = { 150, 156, 166 }, floor = { 40, 110, 200 };
  {
    alignas(8) static u32 t0 = 0, frontT = 0;
    if (g_revKeep && (int)(nowMs() - g_revKeep) < 1500)  // the drive view's camera brought the car here already
      frontT = 0;
    else if (now - t0 > 1000)  // the view just opened: the whole car first
      g_revZ = 256, frontT = 0;
    const u32 dt = now - t0 > 100 ? 100 : now - t0;
    t0 = now;
    int rear = 999;
    for (int i = 0; i < 6; i++)
      if (pdcOk(g_pdcR[i]) && g_pdcR[i] < rear)
        rear = g_pdcR[i];
    for (int i = 0; i < 6; i++)  // near in front, or the nearest of all (the figure stands at it): the whole car
      if (pdcOk(g_pdcF[i]) && (g_pdcF[i] <= 80 || g_pdcF[i] <= rear + 10))
        frontT = now + 2000;
    const bool fz = g_fwdView && !g_parkHold && g_gear != 'R';  // v1.7.7: driving forward: the front large
    const int to = fz || (g_gear == 'R' && (int)(frontT - now) <= 0) ? kRevZ : 256, st = (int)dt * 102 / 400 + 1;  // 0.4 s from one to the other
    if (g_revZ != to) {
      g_revZ = g_revZ < to ? (g_revZ + st > to ? to : g_revZ + st) : (g_revZ - st < to ? to : g_revZ - st);
      g_fastUntil = now + 300;
    }
    g_revX = kRevCx + ((g_revZ - 256) * 11 >> 8);  // (the figure on either side clear of the arcs)
    g_revY = fz ? kRevCy + ((g_revZ - 256) * 46 >> 7) : kRevCy - ((g_revZ - 256) * 40 >> 7);
  }
  const int z = g_revZ;
  // v3.57: a cool floor light under the car, and a faint scan running out from the rear bumper every 1.6 s
  lampEllipse(g_revX, g_revY, 40 * z >> 8, 54 * z >> 8, floor, 46, H, true);
  // v3.81 (the driver chose A): the G30's own floor shadow from above, as a soft light in the car's shape round it
  alignas(8) const Rgb shade = { 90, 170, 255 };
  fxDraw(kFxShadow, g_revX, g_revY, 108 * z >> 8, 136 * z >> 8, shade, 110);
  {
    u32 t = now % 1600u;
    if (t < 1100) {
      int r8 = (18 + (int)t * 28 / 1100) * 8;
      u32 a = (1100 - t) * 5 / 1100;
      for (int k = 0; k < 6 && a; k++)
        pdcBand(false, k, r8 - 6, r8 + 6, floor, a);
    }
    g_fastUntil = now + 300;
  }
  realRev(z);
  // v1.7.1 (issue #12): the signal on the car itself, no <<< >>> over it; v1.7.3 (issue #16: "its light covers the distance"): the lamps'
  // own shapes with a glow of 6 px (the driver), and the arcs are drawn after them
  g_carSignal = true;
  int best = 999, bf = 0, bz = 0;
  for (int i = 0; i < 6; i++) {
    pdcArc(true, i, g_pdcF[i], now);
    pdcArc(false, i, g_pdcR[i], now);
    if (pdcOk(g_pdcR[i]) && g_pdcR[i] < best)
      best = g_pdcR[i], bf = 0, bz = i;
    if (pdcOk(g_pdcF[i]) && g_pdcF[i] < best)
      best = g_pdcF[i], bf = 1, bz = i;
  }
  int bv = best;  // the zone's own distance (its arc); the figure is always the nearest one's
  {  // v1.7.1 (issue #12): the zone the figure stands at kept while it is within 10 cm of the nearest: with something about as far in
     // front as behind the figure went up and down with every small change of the sensors
    alignas(8) static int kf = 0, kz = -1;
    if (best < 999 && kz >= 0) {
      const int v = kf ? g_pdcF[kz] : g_pdcR[kz];
      if (pdcOk(v) && v <= best + 10)
        bv = v, bf = kf, bz = kz;
    }
    kf = bf, kz = best < 999 ? bz : -1;
  }
  // R, top right
  int rw = textWidth(kSmall, "R");
  (void)rw;  // v3.81 (the driver: "no box round R in reverse"): the letter alone
  {  // test10: the gear it is in (it said R in D too, with something near)
    alignas(8) char gl[2] = { gearLetter(), 0 };
    if (g_gear != '-')
      textCentre(kSmall, W - 28, 6, gl, white, 30);
  }
  // the figure's row for the back: with the car large beside it, over the arcs (they reach the screen's sides there, and "120cm" was on them)
  const int backY = 100 - ((z - 256) * 64 >> 8);
  auto figure = [&](int best, int bf, int bz, int bv) {
    Rgb c = pdcCol(best);  // v3.57
    // v3.44 (the driver: "not in words: the distance where the object comes near, smaller"): the figure small, just outside the
    // nearest arc, at its middle; that arc drawn again over the others
    pdcArc(bf != 0, bz, bv, now);
    int a = bf ? 180 + bz * 30 + 15 : 150 - bz * 30 + 15;  // the arc's middle
    int by = g_revY + ((bf ? -39 : 39) * z >> 8);
    int r = (20 + (bv > 150 ? 150 : bv) * 22 / 150 + 4) * z >> 8;  // just outside it
    int ca = hud::icos(a), sa = hud::isin(a);
    int lx = g_revX + (ca * r * 74 >> 16), ly = by + (sa * r * 48 >> 16);
    alignas(8) char lab[12];
    snprintf(lab, sizeof lab, "%s", nearText(best).s);
    int lw = textWidth(kSmall, lab);
    // v3.57 (the driver: "nothing overlapping"): the label clear of the car and every arc, at the screen's side the zone is on (zones
    // 0 .. 2 the left, 3 .. 5 the right), level with the arc's middle, a fine leader line from the arc to it
    bool rightSide = bz >= 3;
    int tx = rightSide ? W - 12 - lw : 12;
    // v1.7.1: one row for the front (under the R), one for the back (above row 122, the car's own speed line): it went up and down
    // with the zone and the distance
    // v2.0.2-test59 (the driver: "the distance or its unit is covered"): the front large: its arcs reach that row: beside the car, under them
    const bool low = bf && z > 256;
    int ty = low ? 94 : bf ? 36 : backY;
    {
      int ex = rightSide ? tx - 6 : tx + lw + 6, ey = ty + 15;
      if (z > 256)  // from the figure's foot
        ex = tx + lw / 2, ey = low ? ty + 6 : ty + 32;
      P8 p0 = { lx * 8, ly * 8 }, p1 = { ex * 8, ey * 8 };
      if (z == 256 || bz == 0 || bz == 5)  // (to the inner ones it would cross the others)
        edge8(p0, p1, 4, c, 7);
      disc8(lx * 8, ly * 8, 10, 10, c, 12);
    }
    // v1.1 beta (the driver: "no box round the distance"): the figure alone (v3.57 had a dark glass pill with a rim round it)
    text(kSmall, tx, ty + 2, lab, c);
  };
  if (g_parkHold && g_gear != 'R') {  // v1.8-test35: to and fro: the nearest in front and the nearest behind, each its figure
    alignas(8) static int kz[2] = { -1, -1 };
    bool any = false;
    for (int f = 1; f >= 0; f--) {
      const int *p = f ? g_pdcF : g_pdcR;
      int v = 999, k = -1;
      for (int i = 0; i < 6; i++)
        if (pdcOk(p[i]) && p[i] < v)
          v = p[i], k = i;
      if (k >= 0 && kz[f] >= 0 && pdcOk(p[kz[f]]) && p[kz[f]] <= v + 10)  // it stays at its zone while that is about as near
        k = kz[f];
      kz[f] = k;
      if (k >= 0)
        figure(v, f, k, p[k]), any = true;
    }
    if (!any)
      text(kSmall, 9, backY, g_pdcN ? tr("물체 없음") : tr("센서 대기 중"), grey);
  } else if (best < 999) {
    figure(best, bf, bz, bv);
  } else {
    text(kSmall, 9, backY, g_pdcN ? tr("물체 없음") : tr("센서 대기 중"), grey);  // v3.57: one short line, bottom left, clear of the rings
  }
  if (g_fwdView && !g_parkHold && g_gear != 'R')  // v1.8-test37: the front large: the real car's back runs out softly before the car's own speed line
    for (int y = 122; y < H; y++) {
      const int k = y >= kSafeBottom ? 0 : (kSafeBottom - y) * 256 / 26;
      u8 *q = g_hud + y * W * 4;
      for (int i = 0; i < W * 4; i++)
        if ((i & 3) != 3)
          q[i] = (u8)(q[i] * k >> 8);
    }
}
// v1.7.7: during a route, driving forward: the car's front small, from above, with the near corners' colours and the nearest distance, on the
// side where nothing else is (the turn signal, a car in the blind spot, the gear column, a way to the left)
alignas(8) bool g_fwdMini = false;
alignas(8) int g_fwdSide = 0;  // where it is drawn now: 0 not, 1 left, 2 right
void fwdMini(const State &st, const Info &in, int turn, u32 now) {
  alignas(8) static int a = 0, side = 0, kept = 100;
  alignas(8) static u32 last = 0;
  const u32 dt = now - last > 200u ? 200u : now - last;
  last = now;
  a += g_fwdMini ? (int)dt : -(int)dt;
  a = a < 0 ? 0 : a > 256 ? 256 : a;
  g_fwdSide = 0;
  if (!a) {
    side = 0;
    return;
  }
  g_fastUntil = now + 300;
  const bool toLeft = st.angle < -20 && shownM(st) <= g_farTurnM;
  const int busyL = (turn == 1 ? 2 : 0) + (blindLamp(0, now) ? 2 : 0) + (in.gearR == 3 ? 2 : 0) + (toLeft ? 1 : 0);
  const int busyR = (turn == 2 ? 2 : 0) + (blindLamp(1, now) ? 2 : 0) + (warnOn() ? 1 : 0) + (st.angle > 20 && shownM(st) <= g_farTurnM ? 1 : 0);
  if (!side || (side == 1 && busyL >= 2 && busyR < busyL) || (side == 2 && busyR >= 2 && busyL < busyR))
    side = busyL <= busyR ? 1 : 2;
  g_fwdSide = side;
  int best = 999;
  for (int i = 0; i < 6; i++)
    if (pdcOk(g_pdcF[i]) && g_pdcF[i] < best)
      best = g_pdcF[i];
  kept = best < 999 ? best : kept;
  // drawn at its own size apart, then 0.77 of its front half
  alignas(8) static u8 keep[kHudW * kHudH * 4], pic[kHudW * kHudH * 4];
  memcpy(keep, g_hud, sizeof keep);
  clear();
  const int z0 = g_revZ, x0 = g_revX, y0 = g_revY;
  g_revZ = 256, g_revX = kRevCx, g_revY = kRevCy;
  realRev(256);  // v1.8: the real car, its lamps blinking with the signal (at the hazards no <<< >>> at all then: the driver)
  for (int i = 0; i < 6; i++)
    if (pdcOk(g_pdcF[i])) {
      const int v = g_pdcF[i] > 150 ? 150 : g_pdcF[i], r8 = 160 + (v * 300 >> 8);
      pdcBand(true, i, r8 - 34, r8 + 34, pdcCol(g_pdcF[i]), 16);
    }
  g_revZ = z0, g_revX = x0, g_revY = y0;
  memcpy(pic, g_hud, sizeof pic);
  memcpy(g_hud, keep, sizeof keep);
  const int kW = 82, kH = 48, X = side == 1 ? (in.gearR == 3 ? 28 : 9) : 277 - 9 - kW, Y = side == 2 && warnOn() ? 50 : 36;
  // v2.0.2-test59: the wide view's column at the right (the clock, the song) lay over the distance: gone as long as this is there
  const bool col = g_wide && side == 2;
  const int dH = col ? 108 : kH + 20, dW = col ? W - X : kW;
  for (int y = -2; y < dH; y++)  // what is behind it darker, softly at its sides
    for (int x = 0; x < dW; x++) {
      int e = x < 10 ? x : !col && x > kW - 11 ? kW - 1 - x : 10;
      const int f = y < 8 ? y + 2 : y > dH - 11 ? dH - 1 - y : 10;
      e = f < e ? f : e;
      const int m = 256 - (e * (col ? 25 : 23) * a >> 8) - (col && e == 10 ? 6 * a >> 8 : 0);
      u8 *q = g_hud + ((Y + y) * W + X + x) * 4;
      for (int c = 0; c < 3; c++)
        q[c] = (u8)(q[c] * m >> 8);
    }
  for (int y = 0; y < kH; y++)
    for (int x = 0; x < kW; x++) {
      const int sx = kRevCx * 256 + (x - kW / 2) * 332, sy = 6 * 256 + y * 332;
      const int fade = y > kH - 13 ? (kH - y) * 20 : 256;
      u8 *q = g_hud + ((Y + y) * W + X + x) * 4;
      for (int c = 0; c < 3; c++) {
        int v = 0;
        for (int j = 0; j < 3; j++)
          for (int i = 0; i < 3; i++)
            v += pic[(((sy + j * 111) >> 8) * W + ((sx + i * 111) >> 8)) * 4 + c];
        v = v * 36 >> 8;  // / 9, a quarter brighter
        v = ((v > 255 ? 255 : v) * a >> 8) * (fade > 256 ? 256 : fade) >> 8;
        q[c] = v > q[c] ? (u8)v : q[c];
      }
    }
  alignas(8) char t[12];
  snprintf(t, sizeof t, "%s", nearText(kept).s);
  Rgb c = pdcCol(kept);
  c = { (u8)(c.r * a >> 8), (u8)(c.g * a >> 8), (u8)(c.b * a >> 8) };
  textCentre(kSmall, X + kW / 2, Y + kH - 6, t, c, kW);
}
// the turn up into the reverse view and back. In: from the plain screen's car (front: it turns to its rear first; the AR theme's
// bumper: it fades into the rear) or from whatever showed (a route, the side view): faded; then 8 frames up from the rear to the
// top, 45 ms each, the car's middle moving from the plain screen's (row 46) to the reverse view's. Out: the same backwards.
void revFrameAt(int k, bool lit, u32 a16) {
  revCar(k, lit, kRevCx, 47 + (kRevCy - 47) * k / 7, a16);  // v3.20: from row 47, where the rear car's body stands (110 x 86)
}
void dimHud(u32 k16) {  // the whole picture darker: k16 / 16
  for (int i = 0; i < W * H * 4; i += 4) {
    g_hud[i] = (u8)(g_hud[i] * k16 >> 4);
    g_hud[i + 1] = (u8)(g_hud[i + 1] * k16 >> 4);
    g_hud[i + 2] = (u8)(g_hud[i + 2] * k16 >> 4);
  }
}
bool revStep(u32 &seq, u32 ms) {
  bool ok = g_out.presentRaw(g_hud, ++seq);
  alive(nowMs());
  sleepMs(ms);
  return ok;
}
// v3.25: the close-up car backs away to the plain car's place before a turn (the reverse's, the turn signal's to the rear): 0.3 s
void playCloseBack(u32 &) {}  // v1.8: the close-up stays near: its own pictures of the turn
// v1.8 (the driver): basic and close-up: the real car turns round and up to the view from above (46 pictures, 50 ms each); every other
// theme and a route: the view from above at once, faded in
const Rp &goPic(int k) { return g_closeOn && k < 6 ? *kCGoC[k] : *kCGo[k]; }
bool goStep(u32 &seq, int k) {
  const u32 t0 = nowMs();
  clear();
  rpDraw(goPic(k), g_carDx * (45 - k) >> 5 > g_carDx ? g_carDx : g_carDx * (45 - k) >> 5, 0);
  const u32 took = nowMs() - t0;
  drawTimed(took, t0);
  return revStep(seq, took < 30 ? 40 - took : 10);
}
// the drive view: the camera rises from behind the car to above it and comes down close, one move, the road going out under it
alignas(8) u8 g_dvMix[kHudW * kHudH * 4];
void dvMixIn(const u8 *o, int k) {  // k of 256 of o over the picture
  for (u32 i = 0; i < sizeof g_dvMix; i++)
    g_hud[i] = (u8)((g_hud[i] * (256 - k) + o[i] * k) >> 8);
}
void dvRise(int u, int z) {  // u 0 the driving view .. 1024 the reverse screen's car at size z
  clear();
  const int cam = dvEase(0, 760, u), grow = dvEase(300, 1024, u), road = 256 - dvEase(330, 800, u);
  const int fr = (kGrN - 1) - ((kGrN - 1) * cam >> 8);
  DvRoad r = { fr, road, 256, 32000, dvLaneCol(nowMs()), 0, 0, 0, 0, 0, 0, 0 };
  if (road > 0)
    dvGround(r, nowMs());
  const Rp &p = fr == kGrN - 1 ? kC_E : *kCIn[fr];
  const int g = fr == kGrN - 1 || fr < 4 ? 256 : 256 - (fr - 4) * 37 / 29, ph = p.h * (g < 256 ? g + (fr - 4) * 15 / 29 : 256) >> 8;  // to and from the drive view's size
  const int h1 = 104 * z >> 8, x1 = kRevCx + ((z - 256) * 11 >> 8), b1 = kRevCy - ((z - 256) * 40 >> 7) + (104 * z >> 9);
  const int h = ph + ((h1 - ph) * grow >> 8), b0 = p.y + p.h - (g < 256 ? (fr - 4) * 3 / 29 : 0), b = b0 + ((b1 - b0) * grow >> 8), cx2 = p.x * 2 + p.w, cx = cx2 + ((x1 * 2 - cx2) * grow >> 8);
  const int k = dvEase(620, 800, u);
  if (k < 256) {
    const int w = (int)hud::udiv((u32)(p.w * h), (u32)p.h);
    if (grow == 0 && g == 256)
      dvPic(p, false, 256);
    else
      rpSize(p, 1, (cx - w) >> 1, b - h, w, h, false);
  }
  if (k)
    realTop(cx >> 1, b, h, 0, (u32)k);
}
alignas(8) int g_dvRevK = 256, g_dvRevHz = 240;  // the size and the horizon it had before
bool dvNear(u32 &seq, int from, int to, const u8 *o, bool in) {  // the camera comes near (or goes back) behind the car, o fading out or in
  for (int i = 1; i <= 7; i++) {
    const int e = dvEase(0, 7, i);
    g_dvHz = in ? 240 + ((g_dvRevHz - 240) * e >> 8) : g_dvRevHz + ((240 - g_dvRevHz) * e >> 8);
    dvZoom(from + ((to - from) * e >> 8));
    dvRise(0, kRevZ);
    dvMixIn(o, in ? i * 36 : 256 - i * 36);
    if (!revStep(seq, 40))
      return false;
  }
  return true;
}
void dvRevIn(u32 &seq, const u8 *was) {
  const int n = 30;
  g_dvRevK = g_dvK, g_dvRevHz = g_dvHz;
  if ((g_dvRevK < 250 || g_dvHz != 240) && !dvNear(seq, g_dvRevK, 256, was, false))
    return;
  const bool near = g_dvRevK < 250 || g_dvRevHz != 240;
  g_dvHz = 240;
  dvZoom(256);
  for (int i = 1; i <= n; i++) {
    g_dvDist = (g_dvDist - 14) & 2047;
    dvRise(i * 1024 / n, kRevZ);
    if (i < 7 && !near)
      dvMixIn(was, 256 - i * 36);
    if (!revStep(seq, 40))
      return;
  }
  memcpy(g_dvMix, g_hud, sizeof g_dvMix);
  for (int i = 1; i <= 6; i++) {
    g_revZ = kRevZ, g_revKeep = nowMs() | 1;
    clear();
    screenReverse(nowMs());
    dvMixIn(g_dvMix, 256 - i * 40);
    if (!revStep(seq, 40))
      return;
  }
  g_revKeep = nowMs() | 1;
}
void dvRevOut(u32 &seq, const u8 *to) {
  const int n = 30, z = g_revZ;
  const bool near = g_dvRevK < 250 || g_dvRevHz != 240;
  g_dvHz = 240;
  dvZoom(256);
  g_revKeep = nowMs() | 1;
  clear();
  screenReverse(nowMs());
  g_revKeep = 0;
  memcpy(g_dvMix, g_hud, sizeof g_dvMix);
  for (int i = 1; i <= 5; i++) {
    dvRise(1024, z);
    dvMixIn(g_dvMix, 256 - i * 51);
    if (!revStep(seq, 40))
      return;
  }
  for (int i = n - 1; i >= 0; i--) {
    dvRise(i * 1024 / n, z);
    if (i < 6 && !near)
      dvMixIn(to, 256 - i * 42);
    if (!revStep(seq, 40))
      return;
  }
  if (near)
    dvNear(seq, 256, g_dvRevK, to, true);
}
void playRevIn(u32 &seq, bool frontCar, const u8 *was) {
  bool ok = true;
  if (frontCar)
    for (int k = 1; k < 46 && ok; k++)
      ok = goStep(seq, k);
  else
    for (int k = 1; k <= 5 && ok; k++) {
      memcpy(g_hud, was, sizeof g_hud);
      dimHud((u32)(16 - 3 * k));
      revFrameAt(7, false, (u32)(3 * k));
      ok = revStep(seq, 45);
    }
  logLine(ok ? "nexthud: reverse: the view from above" : "nexthud: reverse: a post refused on the way");
}
void playRevOut(u32 &seq, bool frontCar) {
  bool ok = true;
  if (frontCar)
    for (int k = 44; k >= 0 && ok; k--)
      ok = goStep(seq, k);
  else
    for (int k = 1; k <= 4 && ok; k++) {
      clear();
      revFrameAt(7, false, (u32)(16 - 4 * k));
      ok = revStep(seq, 40);
    }
}


void run() {
  g_log = logLine;
  logLine("nexthud: NEXTHUD loop start (G30-NEXTHUD v1.5 beta)");
  if (!clockInit()) {
    logLine("nexthud: no clock_gettime: not started");
    return;
  }
  invInit();
  unlink(kAlive);
  bool up = false, off = true, prevWarn = false;
  u32 tOpened = 0;
  u32 endSeen = 0;  // v1.7: how many of the car's warnings had ended at our last look
  alignas(8) static Info info;
  for (int it = 0; it < kItN; it++)
    info.line[it] = kItDef[it];
  info.mode[0] = 0;
  info.mode[1] = 1;
  for (int i = 0; i < 9; i++)
    info.rline[i] = kRtDef[i];
  info.rmode[0] = 0;
  info.rmode[1] = 1;
  info.learn = true;
  u32 tLegacy = 0;
  bool rolling = false, introOn = true, introDone = false, dbg = false;
  int replayAnim = 0;  // v2.8: 0 none, 1 side drive-in, 2 front turn-in: set on a car-picture change, played once
  int placeIdx = -1;
  u32 tPlace = 0, tDist = 0, distMm = 0;  // v1.0: the place looked up every 5 s; the distance from the GPS speed
  u32 tSlow = 0, tWheel = 0, wheel = 0;
  int genSeen = -1;
  u32 tCfg = 0, tAlive = 0, tPost = 0, tRenew = 0, nextTry = 0, fails = 0, seq = 0, lastHash = 0, reclaimAt = 0, tStale = 0;
  u32 postFails = 0, tReclaim = 0;
  alignas(8) static char warnSeen[96];
  bool cfgRead = false;
  for (;;) {
    {
      // v3.71 (the driver: "the left's blinking unlike the right's: make it real"): with a signal on, the loop wakes at the lamp's
      // next change (it slept 250 ms between, so on and off came up to 250 ms late, each blink a different length)
      u32 n0 = nowMs();
      u32 gap = (int)(n0 - g_smoothUntil) < 0 ? 40u : (int)(n0 - g_fastUntil) < 0 ? fastGap() : g_flowOn ? 120u : 250u;
      if (g_lampWake && (int)(g_lampWake - n0) > 0 && g_lampWake - n0 < gap)
        gap = g_lampWake - n0 < 10 ? 10u : g_lampWake - n0;
      else if (g_lampWake && (int)(g_lampWake - n0) <= 0 && gap > 10)
        gap = 10;
      if ((prevWarn || reclaimAt) && gap > 150)
        gap = 150;  // test66: the covers under the car's warning on time
      sleepMs(gap);
    }  // v3.52: fastGap  // v3.20: 80 ms while the AR chevrons stream, else 250 (v3.26: 40 while the close-up car moves)
    u32 now = nowMs();
    // v1.1 beta: the menu's poke (a setting changed): read them again now, not at the next 2 s
    alignas(8) static char pokeB[4];
    bool poke = cfgRead && readFile("/dev/shmem/nexthud_cfg_now", pokeB, sizeof pokeB) >= 0;
    if (poke) {
      unlink("/dev/shmem/nexthud_cfg_now");
      logLine("nexthud: a setting changed in the menu: applied at once");
    }
    if (!cfgRead || poke || now - tCfg >= 2000) {
      bool o = cfgHas("nexthud_off");
      alignas(8) static Info in;
      in = info;
      bool changed = !cfgRead || o != off;
      for (int it = 0; it < kItN; it++) {  // v1.7: each item's line
        in.line[it] = (u8)cfgNum(kItFile[it], kItDef[it], 2);
        changed = changed || in.line[it] != info.line[it];
      }
      in.mode[0] = (u8)(cfgNum("nexthud_top_mode", 0, 1));
      in.mode[1] = (u8)(cfgNum("nexthud_bot_mode", 1, 2));
      // v1.7.3-test4 (the driver: "the gear at the bottom covers all the rest: then choose it in the bottom line's own options"): 2 the gear
      // alone on that line; the gear's own menu: off or the column on the left (the column wins: not the gear twice)
      in.gearLine = in.gearR = cfgNum("nexthud_gear_line", 0, 3) == 3 ? 3 : 0;
      if (in.mode[1] == 2)
        in.gearLine = in.gearLine ? 3 : 2, in.mode[1] = 1;
      // v3.36 (the driver: "delete the car picture menu, follow the theme"): the front car in every theme, the close-up
      // in the close-up theme; the side and the rear only in the animations (the greeting, the turn signal's turn, reverse)
      u32 car = 0;
      in.side = false;
      in.rear = false;
      in.turnRear = !cfgHas("nexthud_no_turn_rear");  // v3.5: on by default
      in.wheels = in.side;  // v2.7: the side view always rolls its wheels
      in.gauges = cfgHas("nexthud_gauges");
      g_mtvEng = cfgHas("nexthud_mtv_engine");
      g_wide = cfgHas("nexthud_wide");
      g_lrowWant = cfgHas("nexthud_lane_row");  // test65: off unless ticked
      g_infoBig = cfgNum("nexthud_info_size", 0, 1);
      g_warnBig = cfgNum("nexthud_warn_size", 0, 1);
      g_us = cfgNum("nexthud_units", 0, 1) != 0;            // v2.0.2 (issue #36)
      g_dateUs = cfgNum("nexthud_date_style", 0, 1) != 0;
      g_mapOff = cfgNum("nexthud_map_off", 0, 1) != 0;
      {  // v2.0: the HUD's language: the menu's, else the car's (kept for the next start; not known: Korean)
        extern int g_carLang;
        const u32 want = cfgNum("nexthud_lang", 0, 2);
        const u32 had = cfgNum("nexthud_lang_car", 0, 99);
        if (g_carLang > 0 && (u32)g_carLang != had) {
          alignas(8) char p[96], v[16];
          snprintf(p, sizeof p, "%s/nexthud_lang_car", kCfgDirs[0]);
          snprintf(v, sizeof v, "%d\n", g_carLang);
          writeFile(p, v);
        }
        const u32 lang = g_carLang > 0 ? (u32)g_carLang : had;
        g_en = want == 2 || (want == 0 && lang && lang != 12);
      }
      g_nightOpt = cfgNum("nexthud_night", 1, 1) != 0;
      {
        const u32 bp = cfgNum("nexthud_blind_pic", 1, 2);
        g_blTri = bp == 0, g_blLight = bp == 2;
      }
      g_nameBig = cfgNum("nexthud_name_size", 0, 2);
      g_nameBig = g_nameBig == 2 || (!g_nameBig && cfgNum("nexthud_next_size", 0, 9)) ? 1 : 0;
      g_carCol = cfgHas("nexthud_black_car") ? 1 : 0;
      g_nextBig = cfgNum("nexthud_next_size", 0, 9) ? 1 : 0;  // v1.7.3: two sizes (a kept 2, v1.7.1's "large": the large one)
      {
        alignas(8) static const int kFrom[4] = { 300, 500, 1000, 100000000 };
        g_farTurnM = kFrom[cfgNum("nexthud_turn_from", 0, 3)];
      }
      in.mtvBottom = cfgNum("nexthud_mtv_gauge", 0, 2) != 0;  // v1.3 beta (a kept 2: the bottom one)
      g_mtvBottom = in.mtvBottom;
      in.nearMode = (u8)cfgNum("nexthud_near", 0, 2);  // v1.1 beta  // v2.9: the gear row on 0 off, 1 top, 2 bottom; v3.3: 3 a column left
      in.theme = (u8)cfgNum("nexthud_theme", 0, 12);  // v3.36: 7 the close-up (the basic theme with the car brought close)
      in.mtv = in.theme == 8;  // v1.1 beta: 8 M TrackView (on the basic theme's rules)
      in.mback = in.theme == 10 || in.theme == 12;
      in.hz = in.theme == 12;  // v2.1
      g_mhShape = (int)cfgNum("nexthud_mhz", 0, 2);
      g_mbRange = (int)cfgNum("nexthud_mb_range", 0, 2);
      in.drive = in.theme == 11;  // v1.8
      g_dvMode = (int)cfgNum("nexthud_drive_zoom", 0, 2);
      g_diesel = cfgNum("nexthud_engine", 0, 2) == 2;  // else petrol (the car's own engine.info says "unknown": 15, 2026-12-24)
      g_mbBar = cfgNum("nexthud_mbeam", 0, 3);
      in.close = in.theme == 7;
      if (!in.close)
        in.theme = 0;  // M TrackView, and the themes no longer there (1 .. 6: a kept one is the basic theme)
      if (cfgRead && (in.side != info.side || in.rear != info.rear || in.close != info.close || in.theme != info.theme || in.mtv != info.mtv || in.mback != info.mback || in.hz != info.hz || in.drive != info.drive) &&
          !cfgHas("nexthud_no_intro"))  // v1.1 beta: "show the intro" off: none on a theme change either  // v2.9: the car picture was changed: its entrance again (v3.38: and the theme, in its own look)
        replayAnim = in.side ? 1 : in.rear ? 3 : 2;
      changed = changed || in.gearLine != info.gearLine || in.gearR != info.gearR || in.rg != info.rg || in.gauges != info.gauges;
      for (int i = 0; i < 9; i++) {  // v2.1: the route's own lines
        in.rline[i] = (u8)cfgNum(kRtFile[i], kRtDef[i], 2);
        changed = changed || in.rline[i] != info.rline[i];
      }
      in.rmode[0] = (u8)cfgNum("nexthud_rtop_mode", 0, 1);
      in.rmode[1] = (u8)cfgNum("nexthud_rbot_mode", 1, 1);
      in.rg = (u8)cfgNum("nexthud_route_gauge", 0, 4);
      if (in.rg == kRgGear)
        in.gearR = in.gearR ? 3 : 2;
      else if ((in.rg == kRgSport || in.rg == kRgMtv) && cfgNum("nexthud_route_style", 0, 11) != 7)
        in.gearR = 0;  // the gear is in them
      in.speedSrc = (u8)cfgNum("nexthud_speed_src", 0, 2);
      in.learn = !cfgHas("nexthud_no_learn");
      u32 rs = cfgNum("nexthud_route_style", 0, 11);  // v3.14: route guidance: none or 0 basic, 1 the KOMBI's own arrows
      in.routeHide = rs == 9;  // v1.1 beta: not shown: the usual screen stays during a route
      in.legacyRoute = rs == 1;
      in.routeM = rs == 10;  // the basic guidance in the M colours: its form unchanged
      in.routeArrow = rs == 5 || rs == 10 ? 0 : rs == 6 ? 1 : rs == 7 ? 2 : rs == 11 ? 3 : 255;  // v3.37: 5 basic (carpet), 6 floating, 7 cards; else basic
      in.songOnce = cfgHas("nexthud_song_once");  // v2.9: the flat maneuver arrow instead of the AR road
      introOn = !cfgHas("nexthud_no_intro");
      dbg = cfgHas("hud_debug");  // v2.6: the turn-signal test overlay follows the debug switch
      changed = changed || in.mode[0] != info.mode[0] || in.mode[1] != info.mode[1] || in.side != info.side || in.wheels != info.wheels ||
                in.rmode[0] != info.rmode[0] || in.rmode[1] != info.rmode[1] || in.speedSrc != info.speedSrc || in.learn != info.learn || in.theme != info.theme || in.routeArrow != info.routeArrow || in.routeM != info.routeM ||
                in.mtv != info.mtv || in.hz != info.hz || in.drive != info.drive || in.routeHide != info.routeHide || in.nearMode != info.nearMode;
      if (changed) {
        alignas(8) char b[400];
        snprintf(b, sizeof b, "nexthud: menu: %s; lines (date time song artist place drive distance) %u %u %u %u %u %u %u, modes %u %u, car %u; "
                 "route (street left + the seven) %u %u %u %u %u %u %u %u %u, modes %u %u; speed warning %u, keep %d; gear %u, theme %u",
                 o ? "off" : "on", in.line[0], in.line[1], in.line[2], in.line[3], in.line[4], in.line[5], in.line[6], in.mode[0], in.mode[1],
                 car, in.rline[0], in.rline[1], in.rline[2], in.rline[3], in.rline[4], in.rline[5], in.rline[6], in.rline[7], in.rline[8],
                 in.rmode[0], in.rmode[1], in.speedSrc, in.learn, in.gearLine, in.theme);
        logLine(b);
      }
      if (off && !o) {  // v1.5 (the driver: "off and on in the menu: no HUD until a restart"): on again: opened at once
        fails = 0;
        nextTry = now;
      }
      off = o;
      in.wheel = info.wheel;
      in.placeName = info.placeName;
      in.driveMin = info.driveMin;
      in.distM = info.distM;
      info = in;
      g_mtv = in.mtv;
      g_mbLight = in.mback;
      g_mHz = in.hz;
      g_dvOn = in.drive;
      g_routeM = in.routeM;
      g_routeArrow = in.routeArrow != 255 ? in.routeArrow : 0;  // v3.37
      g_closeOn = in.close;  // v3.34: the close-up by the car picture
      g_gearColOn = in.gearLine == 3;
      g_tintOn = in.close;  // v3.38: the close-up theme: every car picture in the mode's colour
      cfgRead = true;
      if (const int fd = open("/dev/shmem/nexthud.mapnew", 0, 0); fd >= 0) {  // v1.8: another map, or none
        close(fd);
        unlink("/dev/shmem/nexthud.mapnew");
        mpClose();
        logLine("nexthud: map: changed, opened again");
      }
      {  // the drive view with its map but no place from the GPS for 20 s (a garage): told once a start
        alignas(8) static u32 since = 0, told = 0;
        const bool wait = introDone && (g_dvOn || g_routeArrow == 3) && g_mpFd >= 0 && !g_st.lat && !g_st.lon && !g_posLa;
        alignas(8) char t[80];
        if (!wait)
          since = 0;
        else if (!since)
          since = now | 1;
        else if (!told && (int)(now - since) > 20000 && !readNote(t, sizeof t)) {
          told = now | 1;
          writeFile("/dev/shmem/nexthud.note", "지도|GPS 수신 대기 중\n");
        }
        if (told > 1 && (int)(now - told) > 3000) {
          if (readNote(t, sizeof t) && startsWith(t, "지도|GPS"))
            unlink("/dev/shmem/nexthud.note");
          told = 1;
        }
      }
      tCfg = now;
    }
    State &st = g_st;
    alignas(8) static State fresh;
    bool got = readState(fresh);
    if (got)
      warnStale(fresh);
      usRoute(fresh);
    if (got)
      st = fresh;
    if (got) {  // v1.5.2: the route kept as the KOMBI's arrows keep it: Loading / Locating within a route (60 s at most), a maneuver named
                // before its data (3 s); a route that ends or arrives goes at once
      alignas(8) static State last;
      alignas(8) static u32 tLost = 0;
      alignas(8) static bool lostEarly = false;
      if (st.have && st.known) {
        last = st;
        tLost = 0;
      } else if (last.have && !st.bmw) {
        bool load = st.rs == 3 || st.rs == 4, early = st.have && !st.known;
        // v1.7.7 (a driver: "for a moment another picture with purple letters"): any other loss is waited for 2 s before the usual screen
        // comes (in the M light theme its song is violet); not at the destination: "arrived" far from it is a stop on the way: 4 s
        const int left = remShownM(last);
        const bool there = st.rs == 2 && left >= 0 && left <= 300, brief = !load && !early && !there;
        if (!tLost || early != lostEarly)  // each its own time (a reroute: Loading, then a maneuver named before its data)
          tLost = now ? now : 1;
        lostEarly = early;
        if ((load && now - tLost < 60000) || (early && now - tLost < 6000) || (brief && now - tLost < (st.rs == 2 ? 4000u : 2000u))) {
          st.have = st.known = 1;
          st.type = last.type, st.angle = last.angle, st.angTxt = last.angTxt, st.side = last.side;
          if (!st.distS[0] || early || brief)
            st.dist = last.dist, st.units = last.units, memcpy(st.distS, last.distS, sizeof st.distS);
          memcpy(st.road, last.road, sizeof st.road);
          memcpy(st.exitNo, last.exitNo, sizeof st.exitNo);
          if (brief && !st.nl)  // v1.7.7: its lanes too: the picture stays as it was
            st.nl = last.nl, memcpy(st.lanes, last.lanes, sizeof st.lanes), st.laneLive = last.laneLive, st.laneOwn = last.laneOwn, st.laneM = last.laneM;
          if (!st.remS[0])
            st.rem = last.rem, st.remU = last.remU, memcpy(st.remS, last.remS, sizeof st.remS);
        } else
          last.have = 0;
      }
      {  // v1.7.7: every change between the route and the usual screen, and why, for the log
        alignas(8) static int was = -1;
        alignas(8) static u32 logs = 0;
        const int is = st.have && st.known ? 1 : 0;
        if (is != was && was >= 0 && ++logs < 200) {
          alignas(8) char m[140];
          snprintf(m, sizeof m, "nexthud: %s (the iPhone's route state %d, have %d, known %d)", is ? "a route: its screen" : "no route any more: the usual screen", st.rs,
                   fresh.have, fresh.known);
          logLine(m);
        }
        was = is;
      }
      carMedia(st, now);
    }
    carMissing(now);
    if (got && info.routeHide)
      st.have = 0, st.known = 0;  // v1.1 beta: route guidance not shown: the usual screen stays (the car's own warnings still come)
    {  // v3.68 (the driver: "the guidance moves on before I have turned"): TMAP's next maneuver comes at 0 m, at the junction's entry
       // (the 2026-12-19 log: the new maneuvers at 0 m, the turn itself still ahead): a turn passed within 40 m stays on the screen
       // (at 0 m) until the car's course has turned 35 % of it, 28 m are driven, or 5 s of driving (v1.5.2)
      alignas(8) static State prev, held;
      alignas(8) static bool havePrev = false, holding = false;
      alignas(8) static int c0 = -1, need = 0, lim = 35;
      alignas(8) static u32 tStill = 0, tSeen = 0;  // the standing time of the hold, not counted
      alignas(8) static u32 tHold = 0, mm0 = 0;
      // v3.76 (the 2026-12-19 14:43 drive: TMAP's 0 m came after the right turn was made, the course already north; the hold measured
      // from there, saw 21 degrees and kept the passed turn 150 m, 19 s: "after the first right turn no route"): the turn measured from
      // the course on the approach (the last one more than 70 m before the turn, moving), not from where the next maneuver came
      alignas(8) static int cApproach = -1;
      bool rt = st.have && st.known;
      if (got && !holding) {
        bool sameRoad = true;
        for (int i = 0; i < 128 && (st.road[i] || prev.road[i]); i++)
          if (st.road[i] != prev.road[i]) {
            sameRoad = false;
            break;
          }
        // v3.73: or the distance jumping up from near the turn (the next maneuver of the same type and road)
        int pm0 = metersOf(prev.distS, prev.dist, prev.units), nm0 = metersOf(st.distS, st.dist, st.units);
        bool changed = havePrev && rt && prev.have && prev.known &&
                       (st.type != prev.type || st.angle != prev.angle || !sameRoad || (pm0 >= 0 && pm0 <= 50 && nm0 > pm0 + 30));
        if (changed) {
          int pt = 0;
          bool pu = false;
          bool pk = turnOf(prev, pt, pu);
          if (prev.type == 4 || prev.type == 18 || prev.type == 26)  // v1.5.2: a U-turn too
            pk = pu = true;
          if (prev.type == 6 || prev.type == 7 || prev.type == 19 || (prev.type >= 28 && prev.type <= 46))  // test5: a roundabout too
            pk = true, pu = false, pt = 120;  // let go at 42 degrees (over the bend into it), else by the metres and the time below
          int pm = metersOf(prev.distS, prev.dist, prev.units), nm = metersOf(st.distS, st.dist, st.units);
          int a = pu ? 180 : pt < 0 ? -pt : pt;
          if (pk && a >= 30 && pm >= 0 && pm <= 50 && nm > pm) {
            holding = true;
            held = prev;
            tHold = now ? now : 1;
            mm0 = distMm;
            c0 = cApproach >= 0 ? cApproach : st.course >= 0 ? st.course : prev.course;
            need = a * 35 / 100;  // v1.5.2: 35 % (the driver: "hold it, but not too late"; the GPS course follows late, so ~70 % is really made)
            need = need < 18 ? 18 : need;  // over the course's own jitter
            lim = nm / 2 < 28 ? nm / 2 : 28;  // at most 28 m, half the way to a turn close behind
            tStill = 0;
            tSeen = now;
            // v3.76: 70 % of the turn from the approach (v3.73: 80 % from the 0 m point)
            if (c0 >= 0 && st.course >= 0) {  // already turned (TMAP late): no hold
              int d0 = st.course - c0;
              d0 = d0 > 180 ? d0 - 360 : d0 < -180 ? d0 + 360 : d0;
              if ((d0 < 0 ? -d0 : d0) >= need)
                holding = false;
            }
            alignas(8) char m[140];
            snprintf(m, sizeof m, "nexthud: route: the turn (type %d, %d) at %d m: %s (approach course %d, now %d)", prev.type, a, pm,
                     holding ? "held" : "already made, not held", c0, st.course);
            logLine(m);
          }
          cApproach = -1;  // v1.5.2: this turn's approach only (kept, a turn close behind was taken as already made and not held)
        }
        if (!holding) {
          prev = st;
          havePrev = true;
        }
      }
      // after the check above (the new maneuver's frame must not overwrite the approach with its own far distance)
      if (got && !holding && rt && st.course >= 0 && st.speed > 30 && metersOf(st.distS, st.dist, st.units) > 70 &&
          !(havePrev && metersOf(prev.distS, prev.dist, prev.units) <= 50))
        cApproach = st.course;
      if (holding) {
        int turned = -1;
        if (c0 >= 0 && st.course >= 0) {
          int d = st.course - c0;
          d = d > 180 ? d - 360 : d < -180 ? d + 360 : d;
          turned = d < 0 ? -d : d;
        }
        u32 drv = (distMm - mm0) / 1000u;
        // the turn made, else the metres (lim) or 5 s of driving
        if (st.speed >= 0 && st.speed < 20)
          tStill += now - tSeen;
        tSeen = now;
        bool done = !rt || (turned >= 0 && turned >= need) || drv >= (u32)lim || now - tHold - tStill >= 5000 || now - tHold >= 60000;
        if (done) {
          holding = false;
          prev = st;
          havePrev = true;
          alignas(8) char m[120];
          snprintf(m, sizeof m, "nexthud: route: the held turn let go (turned %d, %u m, %u ms)", turned, drv, now - tHold);
          logLine(m);
        } else {
          st.type = held.type, st.angle = held.angle, st.angTxt = held.angTxt, st.laneM = held.laneM > (int)drv + 5 ? (held.laneM - (int)drv + 5) / 10 * 10 : 0, st.dist = 0, st.units = 2;
          st.distS[0] = '0', st.distS[1] = 0;
          memcpy(st.road, held.road, sizeof st.road);
          memcpy(st.exitNo, held.exitNo, sizeof st.exitNo);
          memcpy(st.lanes, held.lanes, sizeof st.lanes);
          st.nl = held.nl, st.laneLive = held.laneLive, st.laneOwn = held.laneOwn;
        }
      }
    }
    {  // v3.14: the song only 5 s after it changes (a pause and the same song again: not shown again)
      u32 key = st.song[0] ? strHash(strHash(0, st.song), st.artist) : 0;
      if (key && key != g_songKey)
        g_songUntil = now + 5000;
      if (key)
        g_songKey = key;
      g_songVisible = !info.songOnce || (g_songUntil && (int)(g_songUntil - now) > 0);
    }
    // v1.4 (the driver: the HUD went off and came back three times, 2026-12-22 08:18:45 .. 08:19:14): a state written between our
    // clock (now, above) and our read has a time a few ms ahead of now: now - st.t went round to 4 billion = "CarPlay gone", closed and
    // opened again 0.9 s later. Signed: a time ahead of ours is fresh (as rgkombi.cpp nhAlive since v1.1)
    int stAge = (int)(now - st.t);
    bool live = st.t && stAge < 5000;  // the KOMBI worker writes at least once a second while CarPlay runs
    {  // v3.43 (the driver: "arrived, but no arrival screen: it ended"): a route that ends within 60 m of its end: "도착" 3 s
      alignas(8) static bool hadRoute = false;
      alignas(8) static int lastRem = -1;
      bool rt = st.have && st.known;
      if (!rt)
        g_remTot = 0;  // v1.1 beta: the remaining bar's whole starts again with the next route
      if (rt) {
        lastRem = remShownM(st);
        if (lastRem >= 0 && lastRem <= 100)
          g_arrSt = st;
      } else if (hadRoute && lastRem >= 0 && lastRem <= 60 && got) {
        g_arrivedUntil = now + 3000;
        if (!g_arrivedUntil)
          g_arrivedUntil = 1;
        logLine("nexthud: the route ended at its destination: the arrival 3 s");
        lastRem = -1;
      }
      if (rt)
        g_arrivedUntil = 0;
      hadRoute = rt;
    }
    // v1.0: the distance driven (the GPS speed, km/h x10, over the time since the last pass: mm += speed10 * ms / 36) and the place
    {
      u32 dt = tDist ? now - tDist : 0;
      tDist = now;
      if (live && st.speed > 0 && dt < 2000)
        distMm += (u32)st.speed * dt / 36;
      // v2.0.2 (issue #35: only once a map app ran on the iPhone): the car's own place before the iPhone's: it comes by itself (nexthudcds.h)
      extern int g_posLa, g_posLo;
      extern u32 g_posT;
      const bool own = g_posT && g_posLa && ((int)(now - g_posT) < 5000 || g_carSpeed <= 3 || !(st.lat || st.lon));
      const int pLa = own ? g_posLa : st.lat, pLo = own ? g_posLo : st.lon;
      if (live && (pLa || pLo) && (!tPlace || now - tPlace >= 5000)) {
        tPlace = now;
        int r = geoFind(pLa, pLo);
        alignas(8) static int next = -1;  // a road along a boundary: only once it is told twice (5 s), not to and fro
        const bool sure = placeIdx < 0 || r == next;
        next = r;
        if (r >= 0 && r != placeIdx && sure) {
          alignas(8) char b[96];
          snprintf(b, sizeof b, "nexthud: place: %s", geoName(r));
          logLine(b);
          placeIdx = r;
        }
      }
    }
    if (live)
      tStale = 0;
    // v3.2: "기존 경로 안내": during a route the HUD is the KOMBI's own (its flat arrow and lane row from librghook-kombi): NEXTHUD
    // closes and its alive file goes, so the KOMBI worker sends the arrows at once; 10 s after the route NEXTHUD takes the HUD back
    if (info.legacyRoute && st.have && st.known)
      tLegacy = now ? now : 1;
    bool legacy = info.legacyRoute && tLegacy && now - tLegacy < 10000;
    // v3.72 (the driver: "at 14:21 the screen went off and came back": the state stopped 5 s, NEXTHUD closed and opened again 1 s
    // later): an open HUD stays through a gap of up to 15 s (no route or warning shown meanwhile: they would be stale); opening
    // still needs a live state
    bool liveOpen = st.t && stAge < 15000;
    {
      alignas(8) static u32 tGap = 0;
      if (up && !live && liveOpen) {
        if (!tGap) {
          tGap = now ? now : 1;
          logLine("nexthud: the state stopped (5 s): the HUD stays open up to 15 s");
        }
        if (stAge >= 8000)  // v1.7.7: 3 s more with the route as it was
          st.have = st.known = 0, st.warn = 0, st.nl = 0;
      } else if (tGap && live) {
        alignas(8) char m[96];
        snprintf(m, sizeof m, "nexthud: the state came back after %u ms", now - tGap + 5000);
        logLine(m);
        tGap = 0;
      } else if (!up)
        tGap = 0;
    }
    // v1.3 beta (the driver's photos: a green, then a white line on the HUD right after an install's restart, before NEXTHUD opened
    // again; the cluster stays on through a head unit restart and kept what our guidance left): restart.sh asks us to close first
    // (/dev/shmem/nexthud.quit): the HUD closed as when switched off (the captured cancel: the cluster drops the picture), the
    // answer /dev/shmem/nexthud.closed, then no opening again (the head unit restarts within seconds)
    alignas(8) static bool quitting = false;
    alignas(8) static u32 tQuit = 0;
    alignas(8) static char qb[4];
    if (quitting && now - tQuit > 60000) {  // no restart came (it failed): the HUD ours again
      quitting = false;
      logLine("nexthud: no restart came within 60 s: opening again");
    }
    if (!quitting && readFile("/dev/shmem/nexthud.quit", qb, sizeof qb) >= 0) {
      quitting = true;
      tQuit = now ? now : 1;
      unlink("/dev/shmem/nexthud.quit");
      if (up) {
        closeWhy("a restart of the head unit (restart.sh): the HUD cleared first", st);
        closeAll(!st.bmw);
        up = false;
      } else
        logLine("nexthud: a restart of the head unit (restart.sh): the HUD was not open");
      int cfd = open("/dev/shmem/nexthud.closed", 0x101, 0666);  // O_WRONLY | O_CREAT
      if (cfd >= 0)
        write(cfd, "1\n", 2), close(cfd);
    }
    bool want = !off && (up ? liveOpen : live) && !st.bmw && !legacy && !quitting;  // v1.5: no end to the tries (until v1.4 six, then none until a restart)
    if (up && !want) {
      {  // v1.4: how old the state was, for the log
        alignas(8) char m[96];
        snprintf(m, sizeof m, "nexthud: closing: the state's time %u, ours %u: %d ms old", st.t, now, stAge);
        logLine(m);
      }
      closeWhy(off ? "off (menu)" : st.bmw ? "a BMW route, no cancel" : legacy ? "a route with the KOMBI's own arrows (기존 경로 안내)" : "CarPlay gone (no state for 15 s)", st);
      closeAll(!st.bmw);
      if (legacy && !off && !st.bmw)
        releaseMark(true);  // v3.6: given away on purpose: the KOMBI's arrows at once
      up = false;
      continue;
    }
    if (!up) {
      if (!want || now < nextTry)
        continue;
      logLine("nexthud: opening");
      g_why[0] = 0, g_whyN = 0, g_whyOn = true;  // v1.5: what is logged from here is the reason, if it fails
      bool opened = openAll(now);
      g_whyOn = false;
      if (!opened) {
        fails++;
        // v1.5: every 10 s while CarPlay runs (until v1.4: 10 s, 30 s, then 5 minutes); after 5 minutes of it every 30 s (each try
        // makes the CarPlay arrows step aside: a car that never gives us the HUD keeps them most of the time)
        nextTry = nowMs() + (fails < 30 ? 10000u : 30000u);
        failNote(fails);
        alignas(8) char b[96];
        snprintf(b, sizeof b, "nexthud: not opened (%u in a row): again in %u s", fails, fails < 30 ? 10u : 30u);
        logLine(b);
        continue;
      }
      logLine("nexthud: open: the HUD is ours");
      up = true;
      tOpened = nowMs(), g_sinkNew = 0;
      unlink("/dev/shmem/nexthud_reopen");
      fails = 0;
      lastHash = 0;
      tPost = tRenew = tAlive = nowMs();
      prevWarn = false;
      endSeen = st.warnE;
      reclaimAt = 0;
      genSeen = st.gen;
      const int season = !introDone && introOn && !st.warn ? seasonNow() : 0;
      if (season == 2)  // v1.7.3 (the driver): the new year 5 s (moving: not at all), then the theme's own opening
        playSeason(seq, 2);
      if (season == 1) {  // v1.7: Christmas in the intro's place, once a boot
        playSeason(seq, 1);
        g_closeK = 0, g_closeT = 0;
        lastHash = 0;
        tPost = nowMs();
      } else if (!introDone && introOn && !st.warn) {  // the intro, once a boot
        // v3.80 (the driver: "in another drive mode the intro is white and changes only when the car comes near: its colour from the
        // start"): the car's values come ~0.3 s after the HUD opens: waited for up to 2 s; still none: the mode of the last drive
        for (int w = 0; w < 20 && g_driveMode < 0; w++) {
          carRead(0);
          if (g_driveMode < 0)
            sleepMs(100);
        }
        if (g_driveMode < 0) {
          alignas(8) char lm[8];
          for (int d = 0; d < 2 && g_driveMode < 0; d++) {
            alignas(8) char pth[96];
            snprintf(pth, sizeof pth, "%s/nexthud_last_mode", kCfgDirs[d]);
            if (readFile(pth, lm, sizeof lm) > 0 && lm[0] >= '0' && lm[0] <= '9')
              g_driveMode = toInt(lm);
          }
        }
        closeTint(nowMs());  // v3.80: the tint set now (the opening ends in the theme's screen)
        alignas(8) char mb[64];
        snprintf(mb, sizeof mb, "nexthud: intro in drive mode %d", g_driveMode);
        logLine(mb);
        info.placeName = geoName(placeIdx);  // for the screen it ends in
        info.driveMin = nowMs() / 60000, info.distM = distMm / 1000;
        g_now = nowMs();
        playIntro(seq, st, info);  // v1.7.3: NEXTHUD, each theme its own (nexthudintro.h)
        lastHash = 0;
        tPost = nowMs();
      }
      // v3.1: the socket look at the CDS (v2.5 .. v3.0) is gone: the values come from CarPlayMenu (nexthud.car)
      introDone = true;
      writeFile("/dev/shmem/nexthud.up", "1\n");  // the opening is over: boot.sh's notes about the map wait for it
      continue;
    }
    // open
    alive(now);  // v1.0: every pass (4 a second), so no wait of ours lets the CarPlay arrows come back
    tAlive = now;
    // v1.0: the CarPlay arrows stepped aside again (they had drawn something while our alive file looked old): our route start
    // v1.3: only when the count went up (mm-ipod started again: it starts at 0 again, and nothing of its was drawn)
    if (genSeen >= 0 && st.gen > genSeen && st.t) {
      genSeen = st.gen;
      if (!replayRoute()) {
        closeWhy("the route start after the CarPlay arrows refused", st);
        closeAll(!g_ss.broken && !st.bmw);
        up = false;
        fails++;
        nextTry = now + 10000;
        continue;
      }
      logLine("nexthud: the CarPlay arrows had drawn: our route start again");
      lastHash = 0;
    }
    genSeen = st.gen;
    {  // v2.0.3: the picture begun anew by the instruments, or switched off and on in the menu faster than we look
      alignas(8) static u32 reopenAt = 0, reopens = 0;
      const bool byMenu = readFile("/dev/shmem/nexthud_reopen", pokeB, sizeof pokeB) >= 0;
      if (byMenu)
        unlink("/dev/shmem/nexthud_reopen");
      if (g_sinkNew && now - tOpened < 5000)
        g_sinkNew = 0;  // our own opening's
      // 2 s for the car to have it all sent; once in 30 s, 20 times a start (another program that asks for the same must not keep us at it)
      const bool anew = g_sinkNew && (int)(now - g_sinkNew) >= 2000 && (!reopenAt || now - reopenAt >= 30000) && reopens < 20;
      if (byMenu || anew) {
        if (!byMenu)
          reopens++, reopenAt = now | 1;
        g_sinkNew = 0;
        closeWhy(byMenu ? "off and on in the menu: opened again" : "the instruments began the picture anew: opened again", st);
        closeAll(!st.bmw);
        up = false;
        nextTry = now + 500;
        continue;
      }
    }
    if (!drain(g_ss.sinkFd, true) || !drain(g_ss.gFd, false)) {
      closeWhy("the cluster ended a connection", st);
      closeAll(!st.bmw);
      up = false;
      fails++;
      nextTry = now + 10000;
      continue;
    }
    if (now - tRenew >= 10000) {
#ifndef NEXTHUD_SIM
      g_ss.renew();
#endif
      tRenew = now;
    }
    {  // v3.5: every change of the lanes during a route to the log, with the time, the place and the distance shown, so a drive's
       // wrong rows can be matched with the road ("lanes 16:52:10 at 36.77612,126.40211, 320 m (type 2, 90): live, own 1: 0/1000/0 ...")
      alignas(8) static char lastSig[240];
      alignas(8) static u32 laneLogs = 0;
      alignas(8) char sig[240];
      int k = snprintf(sig, sizeof sig, "%s, own %u:", st.laneLive ? "live" : "held", st.laneOwn);
      for (int i = 0; i < st.nl && k > 0 && k < (int)sizeof sig - 24; i++) {
        k += snprintf(sig + k, sizeof sig - (u32)k, " %u/%d/", st.lanes[i].status, st.lanes[i].hl);
        for (u32 q = 0; q < st.lanes[i].na && q < 4 && k < (int)sizeof sig - 8; q++)
          k += snprintf(sig + k, sizeof sig - (u32)k, q ? ",%d" : "%d", st.lanes[i].ang[q]);
      }
      bool diff = false;
      for (u32 i = 0; i < sizeof sig && !diff; i++) {
        diff = sig[i] != lastSig[i];
        if (!sig[i])
          break;
      }
      if (diff && st.have && st.nl > 0 && laneLogs < 400) {
        laneLogs++;
        alignas(8) char d[24], tm[16], b[400];
        dateTime(d, sizeof d, tm, sizeof tm, true);
        snprintf(b, sizeof b, "nexthud: lanes %s at %d.%05d,%d.%05d, %d m (type %d, %d): %s%s", tm, st.lat / 100000, st.lat % 100000,
                 st.lon / 100000, st.lon % 100000, shownM(st), st.type, st.angle, sig,
                 st.laneOwn != 2 ? "" : " (not drawn: another junction's)");
        logLine(b);
      }
      for (u32 i = 0; i < sizeof sig; i++) {
        lastSig[i] = sig[i];
        if (!sig[i])
          break;
      }
    }
    bool warn = st.warn != 0;
    const bool endRose = got && st.warnE > endSeen;  // v1.7: a warning ended since our last look
    if (endRose && warn)
      prevWarn = false;  // one ended and another is on already: the new one as any new one
    if (warn && !prevWarn && info.learn)
      learnAdd(st);  // v2.1: where the car's warning came, kept
    if (warn && !prevWarn) {
      alignas(8) char b[160];
      snprintf(b, sizeof b, "nexthud: the car's warning: \"%.100s\": the warning picture", st.warnS);
      logLine(b);
    }
    // G30-3.10 (나): the BMW navigation's warning takes maneuver 0's description, where our picture is (G30-3.9 in the car: the
    // car's warning box, not ours). Our route start again at once when the warning comes or its text changes, at most every 3 s,
    // so the picture (the warning one) is back on top; the log tells how often the two take turns.
    bool newText = warn && (!prevWarn || !startsWith(warnSeen, st.warnS) || !startsWith(st.warnS, warnSeen));
    if (newText) {  // v1.5: the speed at each text, to check what "과속주의" means
      alignas(8) char m[200];
      snprintf(m, sizeof m, "nexthud: warning text \"%.90s\" at %d km/h (GPS %d), %d m", st.warnS, g_carSpeed, st.speed < 0 ? -1 : st.speed / 10, st.warnD);
      logLine(m);
    }
    if (warn) {
      u32 q = 0;
      for (; st.warnS[q] && q + 1 < sizeof warnSeen; q++)
        warnSeen[q] = st.warnS[q];
      warnSeen[q] = 0;
    }
    // v3.5: and again each time the BMW navigation wrote its description anew under the warning (every ~3 s: the 2026-12-17 KOMBI
    // record, its box over our picture for 20 s), at most once a second
    static u32 warnNSeen = 0;
    bool rewrote = warn && st.warnN != warnNSeen;
    warnNSeen = st.warnN;
    alignas(8) static u32 warnFSeen = 0;
    alignas(8) static bool whole = false;  // the whole of maneuver 0 written since our last cover
    if (!warn)
      whole = false;
    else if (st.warnF != warnFSeen)
      whole = true, rewrote = true;
    warnFSeen = st.warnF;
    // v3.48 .. v1.8-test19: only when it came, and at a new text at most every 15 s (each route start blanks the HUD a moment): the box, drawn
    // anew every 1 .. 2 s, stayed over our picture. v1.8-test20 (the driver: "watch, and cover it at once"): after each of its writes (it writes
    // for 90 ms, we hear of it after some 200) our picture goes back over it without that blank (coverRoute); the route start itself when it comes, at a new text
    // 15 s after the last one, when the KOMBI refuses the short way, and once when the box has been left alone for 5 s: what it wrote last
    // never stays
    alignas(8) static u32 covers = 0;
    alignas(8) static bool shortOff = false;
    alignas(8) static int endCover = 0;  // v2.0.3: how often our picture goes over it after the warning
    // v2.0.3-test66 (the 2027-01-01 drive: "the window goes, empty, then comes again"): no route start any more unless the short way is refused: its
    // blank came with every warning. The car's box, written anew every 1 .. 2 s, stayed 0.3 .. 1.2 s over our picture, for we hear of it that late:
    // our picture over it every 300 ms while the warning is on, heard of or not (its words, maneuver and list only), the whole of it (with its picture)
    // when it comes, at a new text and when the car wrote the whole of maneuver 0
    alignas(8) static u32 tCover = 0, nCover = 0, msCover = 0;
    const bool first = warn && !prevWarn;
    bool full = first && shortOff;
    if (warn && (newText || whole) && !full && shortOff)
      full = now - tReclaim >= 15000u;
    if (first)
      nCover = msCover = 0;
    if (warn && shortOff && !full && rewrote)
      full = now - tReclaim >= 1000u;
    if (warn && !full && !shortOff && (newText || rewrote || now - tCover >= 300u)) {
      const u32 c0 = nowMs();
      const bool all = newText || whole;
      if (!coverRoute(all)) {
        shortOff = full = true;
        logLine("nexthud: the short way over the car's box refused: the route start from now on");
      } else {
        const u32 c1 = nowMs() - c0;
        msCover = c1 > msCover ? c1 : msCover;
        nCover++;
        if (all)
          lastHash = 0;  // its picture posted again too
        if (rewrote && ++covers <= 60) {
          alignas(8) char m[120];
          snprintf(m, sizeof m, "nexthud: the car's box written again%s: our picture over it (%u)", whole ? ", the whole of it" : "", covers);
          logLine(m);
        }
        whole = false;
      }
      tCover = now;
    }
    if (full) {
      tReclaim = now, whole = false;
      if (!replayRoute()) {
        closeWhy("the route start under the warning refused", st);
        closeAll(!g_ss.broken && !st.bmw);
        up = false;
        fails++;
        nextTry = now + 10000;
        continue;
      }
      logLine("nexthud: our route start under the car's warning");
      lastHash = 0;
    }
    if (!warn && prevWarn) {
      reclaimAt = now + 300;  // v3.5: at once (it was 3 s: the 2026-12-17 record, our picture back 7 s after the warning)
      // v2.0.3 (the driver: "14:44, the guidance broken off for a moment"): the route start's blank. The car only empties its words and writes maneuver 0 for
      // some 0.8 s more (the record of 14:43:51), as during the warning: our picture over it, twice; the route start only if the short way is refused
      endCover = shortOff ? 0 : 7;  // test66: at once (it was after 300 ms; the car's empty box was seen 1.0 .. 1.5 s), then every 300 ms for some 2 s
      if (endCover)
        reclaimAt = now ? now : 1;
      {
        alignas(8) char m[120];
        snprintf(m, sizeof m, "nexthud: %u covers under that warning, at most %u ms each", nCover, msCover);
        logLine(m);
      }
      logLine(endCover ? "nexthud: the car's warning ended: our picture over it" : "nexthud: the car's warning ended: the route start again");
    }
    {  // v1.7 (the driver: "11:13, no HUD for a minute"; the log: the car's warning came and went within 0.3 s, between two of our
       // looks: it had taken our picture down and nothing put it back until the next warning): the warnings that ended are counted; one
       // we never saw: the route start again, as after any other
      if (endRose && !warn && !prevWarn) {
        reclaimAt = now + 300, endCover = 0;
        logLine("nexthud: a warning of the car came and went unseen: the route start again");
      }
      if (got)
        endSeen = st.warnE;
    }
    prevWarn = warn;
    if (!reclaimAt)
      lrowStep(st, warn, now);
    if (reclaimAt && now >= reclaimAt && !warn) {
      reclaimAt = 0;
      if (endCover) {
        const bool all = endCover == 7 || endCover == 3 || endCover == 1;  // at once, 1.2 s later and last: with its picture
        if (coverRoute(all)) {
          if (all)
            lastHash = 0;
          if (--endCover)
            reclaimAt = (now + 300) | 1;
        } else {
          shortOff = true, endCover = 0, reclaimAt = (now + 300) | 1;
          logLine("nexthud: the short way after the warning refused: the route start");
        }
      } else if (!replayRoute()) {
        closeWhy("the route start after the warning refused", st);
        closeAll(!g_ss.broken && !st.bmw);
        up = false;
        fails++;
        nextTry = now + 30000;
        continue;
      } else
        lastHash = 0;  // posted again at once
    }
    // v1.0: the wheels turn while the car moves (the GPS speed, rgkombi.cpp): from 5 km/h on; still again after 2 s under 3 km/h,
    // and while the speed is unknown. 18 degrees a step (four frames), a step every 600 ms under 20 km/h, 400 ms under 50, then
    // 250 ms (never more than a step: two would look like turning back)
    int sp = st.speed;
    if (sp >= 50)
      rolling = true, tSlow = 0;
    else if (sp < 0)
      rolling = false;
    else if (sp < 30) {
      if (!tSlow)
        tSlow = now;
      if (now - tSlow >= 2000)
        rolling = false;
    } else
      tSlow = 0;
    {
      alignas(8) static bool wasRolling;
      if (rolling != wasRolling && info.side && info.wheels) {
        alignas(8) char b[80];
        snprintf(b, sizeof b, "nexthud: wheels %s (speed %d.%d km/h)", rolling ? "turning" : "still", sp < 0 ? -1 : sp / 10,
                 sp < 0 ? 0 : sp % 10);
        logLine(b);
      }
      wasRolling = rolling;
    }
    u32 step = sp < 200 ? 600 : sp < 500 ? 400 : 250;
    if (rolling && info.wheels && now - tWheel >= step) {
      wheel = (wheel + 1) & 3;
      tWheel = now;
    }
    info.wheel = wheel;
    info.placeName = geoName(placeIdx);
    info.driveMin = now / 60000;  // the head unit's clock since it started (it starts with the car)
    info.distM = distMm / 1000;
    g_now = now;
    if (replayAnim && !st.warn && !(st.have && st.known)) {  // v2.8: the car picture was changed: play its entrance once (idle only)
      playIntro(seq, st, info);  // v1.7.3: the theme chosen in the menu comes with its own opening
      replayAnim = 0;
      lastHash = 0;
      tPost = now;
    }
    g_scrolling = false;
    g_flowOn = false, g_flowMs = now;
    g_roadBottom = kSafeBottom;
    g_roadHalf = kRoadHalf;
    alignas(8) static char testStep[160];
    bool testing = readTest(testStep, sizeof testStep);  // v1.3: the USB log's signal test (boot.sh)
    g_testHead = "신호 시험";
    if (!testing)
      testing = gearTest(testStep, sizeof testStep, now);  // v3.50: the gear lever test (menu)
    alignas(8) static char noteText[200];
    bool noting = !testing && readNote(noteText, sizeof noteText);  // v3.28: the USB install's steps
    helperKick(now);  // v3.28: the update helper for a waiting install request
    u32 tDraw0 = nowMs();  // v3.52: the drawing's time (the streams' frame rate by it)
    clear();
    g_arrowCol = kCyan;
    int turn = cdsTurnState(now);  // v3.0: the car's turn signal (CarPlayMenu -> /dev/shmem/nexthud.car); also sets g_gear, g_lights
    g_turnNow = turn;
    g_lodKind = 0;
    lampEnvelopes(turn, now);  // v3.56: g_blinkLit (lit or fading), g_blinkE, g_blinkSweep, g_headE, g_brakeE
    {  // v3.60: the lamps at a warning (the car's or a camera's); v3.61 (the driver: "blinking, green under the limit, red over"):
       // blinking 0.6 s (0.35 s lit), green under the limit, red over it; v1.4 beta (the driver: "not when the limit is not known"):
       // with no limit in the warning ("과속주의"), or no speed known, the headlights stay as they are
      u32 tt = now % 600u;
      int lim = g_w.lim > 0 ? g_w.lim : 0;
      if (!lim) {  // the number in the car's text ("60 km/h구간")
        const char *q = g_w.text;
        while (*q && (*q < '0' || *q > '9'))
          q++;
        while (*q >= '0' && *q <= '9')
          lim = lim * 10 + (*q++ - '0');
        lim = lim > 200 ? 0 : lim;
      }
      if (!lim && g_own.on)
        lim = g_own.lim;
      g_lampWarn = g_w.on && (!g_w.avg || g_w.red) && (g_w.over || (lim > 0 && st.speed >= 0));  // v1.5: "과속주의" is over the limit: red
      g_lampRed = g_lampWarn && tt < 350 ? 256u : 0u;
      g_lampGreen = g_lampWarn && !g_w.over && st.speed <= lim * 10;
      if (g_w.on && (!g_w.avg || g_w.red))  // test9: the average is minutes long: still while it is under the limit
        g_fastUntil = now + 100;
    }
    g_carSignal = false;
    if (!g_lpRead)
      learnedLoad();  // v2.1: the kept warning points, once
    if (info.speedSrc)
      ownUpdate(st, info, now);  // v2.1: the police's cameras ahead
    warnDistStep(st, now);
    secStep(st, now);
    warnPick(st, info);          // v2.1: the warning to show: the car's or a camera's, as the menu says
    // v3.48 (the driver: "just driving, no speed limit display: it repeats the car's own"): the warning picture only during a route
    bool shown = g_w.on && st.have && st.known, blinkW = shown && g_w.red;
    static bool revOn = false;  // v3.18: the reverse view
    alignas(8) static bool fwdWas = false;  // v1.7.7: it came driving forward
    {
      // v3.37: and slowly (under 8 km/h) with something within 50 (the sensors' units: cm by the reverse view's colours) in
      // front or behind, out again over 80 or 12 km/h. Only when the sensors' values come (never on the 2026-12-18 drives)
      static bool nearOn = false;
      {
        int best = 9999;
        for (int i = 0; i < 6; i++) {
          if (g_pdcF[i] >= 0 && g_pdcF[i] < best)
            best = g_pdcF[i];
          if (g_pdcR[i] >= 0 && g_pdcR[i] < best)
            best = g_pdcR[i];
        }
        // v1.1 beta (a user: bollards beside the car at a traffic light switched to the distance screen): automatic now means no
        // route on show and only the front middle sensors (what is ahead of the bumper, not beside it); "in R only" and "off" never
        // from the sensors
        // v1.7.7 (issue #23: "in a narrow lane, forward too"): automatic, driving at 1 .. 15 km/h: the front middle two within 60 cm or
        // the other four (to the corners) within 100 (the driver's figures: a car ahead in slow traffic not at once); out when neither
        // is within 90 / 130 for 1.5 s, at 20 km/h or after 10 s standing. Standing: as before, the front middle ones within 60 cm
        // and no route (never first the bollards beside the car at a traffic light). With a route the route stays and a small picture
        // comes beside it (fwdMini); the cards' screen has no room: the whole view
        best = 9999;
        {
          extern int g_carSpeed;
          alignas(8) static bool on = false;
          alignas(8) static u32 tMove = 0, tSeen = 0;
          const int v = g_carSpeed >= 0 ? g_carSpeed * 10 : st.speed;
          int side = 999, mid = 999;
          const bool route = st.have && st.known, beside = route && g_routeArrow != 2;
          for (int i = 0; i < 6; i++)
            if (pdcOk(g_pdcF[i]) && !((i == 0 || i == 5) && (route ? g_routeArrow == 3 : g_dvOn))) {  // v2.0.2-test37: the drive view shows itself what is beside us
              int &m = i == 2 || i == 3 ? mid : side;
              m = g_pdcF[i] < m ? g_pdcF[i] : m;
            }
          if (v > 0)
            tMove = now;
          if (mid < 90 || side < 130)
            tSeen = now;
          if (info.nearMode != 0 || testing || g_gear == 'R' || g_gear == 'P')
            on = false;
          else if (!on)
            on = ((mid < 60 || side < 100) && v >= 10 && v < 150) || (!route && mid < 60 && v >= 0 && v < 80);
          else
            on = v < 200 && now - tSeen < 1500u && (now - tMove < 10000u || (!route && mid < 90));
          g_fwdMini = on && beside;
          g_fwdView = on && !beside;
        }
        int sp = st.speed;
        if (!nearOn)
          nearOn = best < 60 && sp >= 0 && sp < 80;  // v3.38: 60 cm in, 90 out (the sensors give cm)
        else
          nearOn = best < 90 && (sp < 0 || sp < 120);
      }
      g_carDx = carShift(info);  // v1.3 beta: the turns and the reverse fades too
      parkStep(!testing && ((st.have && st.known) ? g_routeArrow == 3 : g_dvOn), now);  // v1.8-test35
      bool rev = !testing && (g_gear == 'R' || g_parkHold || (nearOn && g_gear != 'P') || g_fwdView);  // test10: parked (P) with something near: not kept on
      if (rev != revOn) {
        // the plain screen's front car (not the side or the rear view, no route, no warning) turns round first
        bool frontCar = !info.side && !info.rear && !g_mtv && !g_mbLight && !g_dvOn && !(st.have && st.known) && !shown;
        alignas(8) static u8 was[kHudW * kHudH * 4];
        if (rev) {
          clear();  // what the screen shows now, for the fade
          if (st.have && st.known)
            screenRoute(st, info, now);
          else if (!shown)
            screenIdle(st, info, now);
          memcpy(was, g_hud, sizeof was);
          if (g_rotRear)
            frontCar = false;  // already turned round
          if (!(st.have && st.known) && !shown && g_closeOn && g_closeK > 0) {
            playCloseBack(seq);  // v3.25: the close-up backs away first (v3.34: the rear one too)
            memcpy(was, g_hud, sizeof was);  // v3.34: the fade into the rear starts from the car backed away
          }
          if ((st.have && st.known) ? g_routeArrow == 3 : g_dvOn) {
            dvRevIn(seq, was);
            fwdWas = false;
          } else if (g_fwdView && g_gear != 'R') {  // v1.7.7: forward: at once (the view then grows on the front), no turn up
            for (int k = 1; k <= 3; k++) {
              memcpy(g_hud, was, sizeof g_hud);
              dimHud((u32)(16 - 5 * k));
              revStep(seq, 40);
            }
            fwdWas = true;
          } else {
            playRevIn(seq, frontCar && !g_rotRear, was);
            fwdWas = false;
          }
        } else {
          if ((st.have && st.known) ? g_routeArrow == 3 : g_dvOn) {
            alignas(8) static u8 cur[kHudW * kHudH * 4];
            memcpy(cur, g_hud, sizeof cur);
            clear();
            if (st.have && st.known)
              screenRoute(st, info, now);
            else
              screenIdle(st, info, now);
            memcpy(was, g_hud, sizeof was);
            memcpy(g_hud, cur, sizeof cur);
            dvRevOut(seq, was);
          } else if (!fwdWas || g_gear == 'R')
            playRevOut(seq, frontCar);
        }
        revOn = rev;
        g_rotRear = false;
        lastHash = 0;
        tPost = nowMs();
        clear();
        g_carSignal = false;
        tDraw0 = nowMs();  // the move itself is not drawing time (test10: 2.3 s in the average, and 80 ms a picture for a while after)
      }
    }
    {  // v3.5: the front car turns to its rear while the turn signal is on (and 1.5 s after), back after; only on the plain screen
      // v3.61 (the driver: "a light touch, three blinks: stay as it is, the lamps blink there; only a signal kept on turns to the
      // rear"): the comfort blink lasts ~2 s (the log: 1.8 .. 2.5 s): the rear only once the signal has been on 2.8 s; back 0.3 s
      // after it ends (was 1.5 s: "it stays after I turned it off")
      // v3.68 (the driver: "with the signal on the screen keeps going back and forth"): the start when the signal comes on (it was
      // a gap over 600 ms since the last pass: the turn's own animation, 1 .. 2 s, was such a gap: back to the front, 2.8 s later to
      // the rear again, and so on)
      static u32 tTurnLast = 0, tTurnStart = 0;
      static int turnWas = 0;
      if (turn > 0) {
        if (!turnWas || !tTurnStart)
          tTurnStart = now ? now : 1;
        tTurnLast = now ? now : 1;
      }
      turnWas = turn;
      bool plain = !testing && !revOn && !(st.have && st.known) && !shown && !info.side && !info.rear && !g_mtv && !g_mbLight && !g_dvOn;
      // v3.69 (the driver's video: front, rear, front within 3 s): the rear after 4 s on (was 2.8 s: a signal of about 3 s turned
      // just as it ended and came straight back); once there it stays at least 1.5 s
      static u32 tRearAt = 0;
      bool held = tTurnStart && tTurnLast && tTurnLast - tTurnStart >= 4000;
      // v3.68 (the driver: "at a speed warning no turn signal: show it on the front, not the rear"): under a warning the front
      bool want = plain && info.turnRear && held && now - tTurnLast < 300 && !g_w.on;
      if (plain && g_rotRear && !want && !g_w.on && tRearAt && now - tRearAt < 1500)
        want = true;
      if (!plain)
        g_rotRear = false;  // a route or a warning: at once, no turn
      else if (want != g_rotRear) {
        g_closeRear = g_rotRear;  // v3.36: the side now shown backs away first (front or rear), the other grows after the turn
        {  // v3.69: each turn of the view logged (the driver's video: front, rear, front within 3 s)
          alignas(8) char m[120];
          snprintf(m, sizeof m, "nexthud: turn view: %s (signal %d, on %u ms, off %u ms)", want ? "to the rear" : "back to the front", turn,
                   tTurnLast - tTurnStart, now - tTurnLast);
          logLine(m);
        }
        playCloseBack(seq);
        playRot(seq, want ? 0 : kRotN - 1, want ? kRotN - 1 : 0);
        g_rotRear = want;
        tRearAt = want ? nowMs() : 0;  // v3.69: after the turn's animation
        lastHash = 0;
        tPost = nowMs();
        clear();
      }
    }
    g_carDx = 0;  // v1.3 beta: only the idle screen moves the car (screenIdle)
    blindPlace(info, st.have && st.known, testing || revOn || noting, (shown && g_routeArrow != 3) || (g_arrivedUntil && (int)(g_arrivedUntil - now) > 0), now);  // v2.0.1: a speed warning over the drive view: still the drive view (the other themes' picture came over it)
    g_heavy = g_mid = false;
    if (testing)
      screenTest(testStep, now);
    else if (revOn)
      screenReverse(now);  // v3.18: in reverse, over a route and a warning too
    else if (noting)
      screenNote(noteText);  // v3.28: the USB install's step, for a few seconds
    else if (st.have && st.known) {  // v1.4: a route stays a route under the warning (red arrow)
      screenRoute(st, info, now);
      g_heavy = g_routeArrow == 1 || g_routeArrow == 2;  // v1.5
      if (info.gearR == 3 && g_routeArrow != 2 && g_routeArrow != 3)  // v3.57: not on the cards' screen (its gear at the bottom left)
        drawGearCol(12, 41, 18);  // v1.5: 3 up and closer (44, 19): D clear of the song's line
        // v3.3: the gear column at the left edge, under the distance (v3.23: x 12, inside the HUD's sight)
      fwdMini(st, info, turn, now);
    }
    else if (shown)
      screenWarning(g_w.text, g_w.lim, g_w.red, now, info.speedSrc && g_own.on ? g_own.lim : 0, st.speed);
    else if (g_arrivedUntil && (int)(g_arrivedUntil - now) > 0)
      arriveSide(g_arrSt, 0, now);  // v3.43: the route ended at the destination: "도착" for 3 s
    else
      screenIdle(st, info, now);
    {  // v3.79: manual (M) by a gear change at a standstill (see drawGearRow)
      alignas(8) static char gearWas = '-';
      alignas(8) static u32 t1st = 0;
      // v3.82 (the driver: "always D, shown as M"): the car's own speed (the GPS's was 0 in a car park: every shift there counted),
      // standing for 1 s, and an upshift only (D shifts down as it stops; only + in M shifts up standing still)
      alignas(8) static u32 tStill = 0;
      bool zero = g_carSpeed == 0;
      if (!zero)
        tStill = 0;
      else if (!tStill)
        tStill = now ? now : 1;
      bool still = zero && now - tStill >= 1000;
      bool digit = g_gear >= '1' && g_gear <= '8';
      alignas(8) static int tapsWas = -1;
      const bool tap = tapsWas >= 0 && g_leverTaps > tapsWas;
      if (digit || g_lever != 1)  // else kept until the gear is a number again
        tapsWas = g_leverTaps;
      if (g_lever == 0 || g_gear == 'P' || g_gear == 'R' || g_gear == 'N')
        g_manual = false;
      else if (digit && ((g_lever == 1 && tap) || (gearWas >= '1' && gearWas <= '8' && g_gear > gearWas && still))) {
        if (!g_manual)
          logLine(tap ? "nexthud: gear: + / - pressed: manual (M)" : "nexthud: gear: an upshift at a standstill: manual (M)");
        g_manual = true;
      }
      if (g_manual && g_gear == '1' && zero && g_lever != 1) {
        if (!t1st)
          t1st = now ? now : 1;
        else if (now - t1st >= 3000)
          g_manual = false;
      } else
        t1st = 0;
      gearWas = g_gear;
    }
    {  // v3.79 (the driver: "show the drive mode's name a moment when I change it"): SPORT / COMFORT / ECO PRO 2.5 s in the middle,
       // on a dark plate with a rim in the mode's colour, over whatever screen is on (not at the first value, nor in reverse / tests)
      alignas(8) static int modeWas = -1;
      alignas(8) static u32 tMode = 0;
      if (g_driveMode >= 0 && modeWas >= 0 && g_driveMode != modeWas)
        tMode = now ? now : 1;
      if (g_driveMode >= 0 && g_driveMode != modeWas) {  // v3.80: kept for the next start's intro
        alignas(8) char v[8], pth[96];
        snprintf(v, sizeof v, "%d\n", g_driveMode);
        snprintf(pth, sizeof pth, "%s/nexthud_last_mode", kCfgDirs[0]);
        writeFile(pth, v);
      }
      if (g_driveMode >= 0)
        modeWas = g_driveMode;
      ModeLook mlk = modeLook();
      if (tMode && now - tMode < 2600 && mlk.name[0] && !testing && !revOn) {
        u32 el = now - tMode;
        u32 a = el < 200 ? el * 16 / 200 : el > 2100 ? (2500 - el) * 16 / 400 : 16u;
        (void)a;
        modeBanner(el, modeKind(g_driveMode), mlk);
        g_banUntil = tMode + 2600;
        g_fastUntil = now + 40;
      } else if (tMode && now - tMode >= 2600)
        tMode = 0;
    }
    if (g_blinkLit && !g_carSignal) {  // v3.2: arrows at the edges only where no front car shows it (route, warning, side view)
      bool low = st.have && st.known;  // v3.7: during a route low at the sides (at row 46 they ran over the distance and the top line)
      // v3.57 (the driver: "nothing overlapping"): on the cards' route screen the left arrow beside the way's picture (at the edge it
      // ran over the street and the turn's name)
      bool cardsRoute = low && (g_routeArrow == 2 || g_routeArrow == 1);
      // v1.7.1 (the driver: "why so low?"): the floating style's at the other styles' height (was 99, beside the slim road); five lanes
      // and more beside the gear column: low as before (the outer lane's darts stand there)
      const int fby = g_arrOn ? 54 : info.gearR != 3 ? 58 : (st.laneOwn != 2 ? st.nl : 0) >= 5 ? 99 : 55;
      if (cardsRoute && g_routeArrow == 1) {  // v1.5.1 (the driver): the sequential <<< >>> again, beside the slim road, under the darts
        if (turn == 1 || (turn == 3 && !g_fwdSide))
          drawBlink(false, true, info.gearR == 3 ? 26 : 0, fby);
        if (turn == 2 || (turn == 3 && !g_fwdSide))
          drawBlink(true, true, 0, fby);
      } else if (cardsRoute) {  // v3.57: edge bars there (the arrows met the way's picture)
        if (turn == 1 || turn == 3)
          drawBlink(false, true, 0, 15);  // test7 (the driver): <<< >>> in the song's row, at its ends
        if (turn == 2 || turn == 3)
          drawBlink(true, true, 0, 15);
      } else if (g_mtv && !low && !shown) {  // v1.2 beta: M TrackView: small, at the bottom corners (beside the bottom line, off the band)
        if (turn == 1 || turn == 3)
          drawBlink(false, true, 0, info.mtvBottom ? 20 : 134);  // v1.3 beta: the gauge at the bottom: the top corners
        if (turn == 2 || turn == 3)
          drawBlink(true, true, 0, info.mtvBottom ? 20 : 134);
      } else if (g_mbLight && !low && !shown) {  // the M light: as during a route, the three M colours; beside wide-set stripes smaller
        const bool ban = g_banUntil && (int)(now - g_banUntil) < 0;  // the mode's name on: over it, not through it
        const bool small = g_mbBar != 3 || ban;
        const int by = ban ? 20 : 46;
        if (turn == 1 || turn == 3)
          drawBlink(false, small, g_carDx ? 30 : small ? 0 : 12, by, true);
        if (turn == 2 || turn == 3)
          drawBlink(true, small, ban ? -5 : small || g_carDx ? 0 : 12, by, true);
      } else {
        // v1.7.6: over a route's gauge the road is short and its junction high: up, clear of the crossing road's lines
        const bool gauge = info.rg == kRgSport || info.rg == kRgBar || info.rg == kRgMtv;
        // v1.7.8 (a driver's photo): under the large distance (its foot at row 42) never over it: at 47 and 53 their tips ran into the figures
        const bool bigD = low && distSize(shownM(st)) == 2;
        const int by = !low ? 0 : bigD && (gauge || info.gearR == 3) ? 57 : gauge ? 47 : info.gearR == 3 ? 53 : 58;  // v1.7.1: beside the gear column a little up: clear of the road's edge and a left bend's head
        if (turn == 1 || (turn == 3 && !g_fwdSide))
          drawBlink(false, low, low && info.gearR == 3 ? 26 : 0, by, low && g_routeM);  // v3.22: in from the gear column
        if (turn == 2 || (turn == 3 && !g_fwdSide))
          drawBlink(true, low, 0, by, low && g_routeM);
      }
    }
    if (!testing && !revOn && !noting)
      drawBlind(now);
    if (!testing && !noting)
      nightTone(now, !revOn && ((st.have && st.known) ? g_routeArrow == 3 : g_dvOn));
    camAsk(now);  // v1.8-test15
    crzStep(now);
    u32 h = hash();
    if ((int)(now - g_fastUntil) < 0)
      drawTimed(nowMs() - tDraw0, now);  // v3.52: the streams' frames only (the still screens cost next to nothing)
    bool moving = !shown && !(st.have && st.known) && info.side && info.wheels && rolling;  // the side view's wheels turning
    bool marching = !blinkW && st.have && st.known;  // v1.0 AR: the route's chevrons move every 500 ms
    u32 gap = (int)(now - g_smoothUntil) < 0 ? 40u : (int)(now - g_fastUntil) < 0 ? fastGap() : g_flowOn ? 120u : blinkW || moving || g_scrolling || turn >= 1 || revOn ? 250u : marching ? 500u : 400u;  // v3.20: 80 ms for the AR chevrons' stream  // v3.18: the reverse view's sensors every 250 ms  // v1.2: a scrolling line every 250 ms too  // v1.0: the blink and the wheels every 250 ms, the chevrons 500 ms
    if ((h != lastHash && now - tPost >= gap) || now - tPost >= 5000) {
      if (!g_out.presentRaw(g_hud, ++seq)) {
        if (++postFails < 3) {  // G30-3.10: one refused post is not the end: twice more first
          logLine("nexthud: a post was refused: again");
          continue;
        }
        closeWhy("three posts refused in a row", st);
        closeAll(!g_ss.broken && !st.bmw);
        up = false;
        fails++;
        nextTry = now + 10000;
        continue;
      }
      postFails = 0;
      if (h != lastHash && seq < 4)
        logLine("nexthud: picture posted");
      lastHash = h;
      tPost = now;
    }
  }
}

}  // namespace nexthud
