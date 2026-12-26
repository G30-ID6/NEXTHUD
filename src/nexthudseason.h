// v1.7: the season's opening instead of the theme's intro: 20 .. 25 December "Merry Christmas" (a tree of light, snow), every year by the head
// unit's date; no date yet: the theme's intro. 10 s (the driver's choice), by the clock, then the usual screen. "Show the intro" off: none.
// v1.7.3 (the driver): 26 December .. 5 January "Happy New Year" (fireworks) for 5 s, then the theme's own opening. Whole numbers only; the pictures and the ways: tools/season_assets.py.
#pragma once
#include "nexthudseasonart.h"
const u32 kSeaMs = 10000;
// 1 Christmas, 2 the new year, 0 neither, for a month and a day
int seasonOf(u32 m, u32 d) {
  if (m == 12)
    return d >= 20 && d <= 25 ? 1 : d >= 26 ? 2 : 0;
  return m == 1 && d <= 5 ? 2 : 0;
}
int seasonNow() {
  u32 y, m, d;
  civilDate(epochSec() + cfgNum("kombi_clock_utc", 9, 14) * 3600, y, m, d);
  return y >= 2025 && y < 2100 ? seasonOf(m, d) : 0;
}
inline int seaU(int t0, int t1, int t) {  // 0 .. 1024 of the way from t0 to t1
  return t <= t0 ? 0 : t >= t1 ? 1024 : hud::udiv((t - t0) * 1024, t1 - t0);
}
inline int seaE(int u) {  // eased in and out
  return (int)((u32)(u * u >> 4) * (u32)(3072 - 2 * u) >> 16);
}
// a round light at 1/16 px: its size 0 .. 4 (radius 1.0, 1.2, 1.4, 1.6, 2.3 px)
void seaDot(int x16, int y16, Rgb c, int k, int size) {
  alignas(8) static const int kR2[5] = { 256, 369, 502, 655, 1354 };                      // 1/256 px2
  alignas(8) static const int kInv[5] = { 65536, 45466, 33421, 25614, 12391 };            // 2^24 / it
  int cx = x16 >> 4, cy = y16 >> 4;
  for (int y = cy - 2; y <= cy + 3; y++)
    for (int x = cx - 2; x <= cx + 3; x++) {
      int dx = x * 16 - x16, dy = y * 16 - y16, d2 = dx * dx + dy * dy;
      if (d2 < kR2[size])
        lightAdd(x, y, c, k * (256 - (d2 * kInv[size] >> 16)) >> 8);
    }
}
void seaGlow(int cx, int cy, int r, Rgb c, int k) {
  int inv = hud::udiv(65536, r * r);
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++) {
      int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
      if (d2 < r * r) {
        int v = 256 - (d2 * inv >> 8);
        lightAdd(x, y, c, (v * v >> 8) * k >> 8);
      }
    }
}
void seaStar(int cx, int cy, int k) {  // a glint: a small cross
  alignas(8) static const u8 kArm[8] = { 255, 196, 144, 100, 64, 36, 16, 4 };
  const Rgb c = { 255, 235, 190 };
  for (int i = 0; i < 8; i++) {
    int v = kArm[i] * k >> 8;
    lightAdd(cx + i, cy, c, v);
    lightAdd(cx, cy + i, c, v);
    if (i) {
      lightAdd(cx - i, cy, c, v);
      lightAdd(cx, cy - i, c, v);
    }
  }
}
// words, gold (from the top of the screen down) or nearly white (warm), k / 256, written up to column upTo (4096: whole)
void seaWord(const SeaWord &w, bool warm, int k, int upTo) {
  for (int y = 0; y < w.h; y++) {
    int f = (w.y + y) * 256 / 160;
    Rgb c = { (u8)(255 - (19 * f >> 8)), (u8)(240 - (80 * f >> 8)), (u8)(200 - (140 * f >> 8)) };
    if (warm)
      c = { (u8)((c.r * 90 + 255 * 166) >> 8), (u8)((c.g * 90 + 255 * 166) >> 8), (u8)((c.b * 90 + 255 * 166) >> 8) };
    for (int x = 0; x < w.w; x++) {
      int m = w.m[y * w.w + x], g = w.g[y * w.w + x], e = (upTo - (w.x + x)) * 26 + 128;  // the pen's soft edge: 10 px
      if (e <= 0 || (!m && !g))
        continue;
      if (e > 256)
        e = 256;
      e = e * k >> 8;
      lightAdd(w.x + x, w.y + y, { 255, 150, 40 }, g * 97 * e >> 16);
      lightAdd(w.x + x, w.y + y, c, (m + (m >> 7)) * e >> 8);
    }
  }
}
void seaSnow(int t, int k) {
  if (k <= 0)
    return;
  for (int i = 0; i < 60; i++) {
    const short *s = kSeaSnow + i * 5;
    int y = s[1] + (int)((u32)(s[2] * t) / 1000u);
    while (y >= (H + 8) * 16)
      y -= (H + 8) * 16;
    int x = s[0] + (hud::isin(s[3] + (int)((u32)t * 63u / 1000u)) * 80 >> 10);
    seaDot(x, y - 64, { 205, 225, 255 }, (110 + 40 * s[4]) * k >> 8, s[4] ? s[4] : 0);
  }
}
void seaWrite(const SeaWord &w, int t, int t0, int t1, int x0, int x1, int ym) {  // a word written by a glint
  if (t < t0)
    return;
  int p = x0 + ((x1 - x0) * seaE(seaU(t0, t1, t)) >> 10);
  seaWord(w, false, 256, t < t1 ? p : 4096);
  if (t < t1 + 100)
    seaStar(p, ym + (hud::isin(p * 5) * 10 >> 10), 205);
}
void seaChristmas(int t) {
  const Rgb kGreen = { 70, 225, 120 };
  alignas(8) static const Rgb kBalls[3] = { { 255, 70, 60 }, { 255, 200, 90 }, { 90, 180, 255 } };
  seaSnow(t, seaE(seaU(1500, 2300, t)) >> 2);
  int n = 300 * seaU(100, 1500, t) >> 10;
  for (int i = 0; i < n; i++) {
    const short *q = kSeaTree + i * 3;
    int k = q[2], back = n - i;
    if (n < 300 && back < 32)
      k += k * (32 - back) / 20;  // brighter where it is drawn now
    seaDot(q[0], q[1], kGreen, k, 1);
  }
  if (n > 0 && n < 300)
    seaStar(kSeaTree[n * 3] >> 4, kSeaTree[n * 3 + 1] >> 4, 256);
  int v = seaE(seaU(1450, 1900, t));
  if (v) {
    for (int j = 0; j < 5; j++)
      for (int q = 0; q < 9; q++) {
        int a = 72 * j - 90;
        seaDot(62 * 16 + (hud::icos(a) * q * v >> 16), 29 * 16 + (hud::isin(a) * q * v >> 16), { 255, 220, 120 }, 280 - q * 25, 2);
      }
    seaGlow(62, 29, 16, { 255, 180, 70 }, (180 * v >> 10) * (820 + (hud::isin((int)((u32)t * 286u / 1000u)) * 200 >> 10)) >> 10);
  }
  for (int i = 0; i < 13; i++) {
    const short *b = kSeaBall + i * 4;
    int w = seaE(seaU(1600 + b[3] * 80, 1900 + b[3] * 80, t));
    if (!w)
      continue;
    w = w * (614 + (hud::isin((int)((u32)t * 229u / 1000u) + b[3] * 97) * 410 >> 10)) >> 10;
    seaDot(b[0], b[1], kBalls[b[2]], w * 384 >> 10, 4);
    seaGlow(b[0] >> 4, b[1] >> 4, 8, kBalls[b[2]], w * 115 >> 10);
  }
  seaWrite(kSeaMerry, t, 1600, 2200, 130, 222, 64);
  seaWrite(kSeaChristmas, t, 2100, 3100, 118, 266, 104);
}
void seaNewYear(int t) {
  alignas(8) static const Rgb kCol[6] = { { 255, 190, 80 }, { 90, 170, 255 }, { 255, 90, 80 }, { 150, 215, 255 }, { 255, 205, 110 }, { 255, 130, 150 } };
  for (int e = 0; e < 18; e++) {  // the six bursts three times, 3 s apart, the second time mirrored, each time in other colours
    const int round = e < 6 ? 0 : e < 12 ? 1 : 2, i = e - round * 6;
    alignas(8) short b[6];
    for (int j = 0; j < 6; j++)
      b[j] = kSeaBurst[i * 6 + j];
    int a = t - b[0] - round * 3000, col = b[3] + round * 2;
    if (a <= -450 || a >= 1500 || b[0] + round * 3000 > 8900)
      continue;
    b[1] = (short)(round == 1 ? 277 - b[1] : b[1]);
    const Rgb c = kCol[col > 5 ? col - 6 : col];
    if (a > -450 && a < 0)  // on its way up
      for (int j = 0; j < 6; j++) {
        int u = (450 + a) * 1024 / 450 - j * 26;
        seaDot(b[1] * 16, (160 * 16) - ((160 - b[2]) * u >> 6), { 255, 220, 170 }, 205 - j * 34, 1);
      }
    if (a < 0 || a >= 1500)
      continue;
    if (a < 120)
      seaGlow(b[1], b[2], 28, c, 256 - a * 256 / 120);
    for (int s = 0; s < b[5]; s++) {
      const short *q = kSeaSpark + (b[4] + s) * 2;
      for (int j = 0; j < 4; j++) {  // the spark and its tail
        int o = a - j * 50;
        if (o < 0)
          break;
        int far = kSeaOut[o >> 4], fall = (int)((u32)(o * o) / 4808u);  // 13 px in the first second, squared
        seaDot(b[1] * 16 + (q[0] * far >> 10), b[2] * 16 + (q[1] * far >> 10) + fall, c, kSeaDie[a >> 4] * (384 - j * 85) >> 8, 2);
      }
    }
  }
  int k = seaE(seaU(1600, 2400, t)) >> 2;
  if (!k)
    return;
  const SeaWord &w = kSeaNewYear;  // the sparks dimmed behind the words
  for (int y = 0; y < w.h; y++)
    for (int x = 0; x < w.w; x++) {
      int g = w.g[y * w.w + x] * 2;
      if (!g)
        continue;
      u8 *p = g_hud + ((w.y + y) * W + w.x + x) * 4;
      int f = 256 - ((g > 255 ? 255 : g) * k * 3 >> 10);
      p[0] = (u8)(p[0] * f >> 8), p[1] = (u8)(p[1] * f >> 8), p[2] = (u8)(p[2] * f >> 8);
    }
  seaWord(w, true, k, 4096);
}
// ten seconds must not hide what the driver needs: reverse, the car moving, a warning: the opening ends at once
const char *seaStop(u32 now, bool moving = true) {
  alignas(8) static State s;
  extern int g_carSpeed;
  cdsTurnState(now);  // reads the car's values
  if (g_gear == 'R')
    return "reverse";
  if (moving && g_carSpeed > 0)
    return "the car moves";
  if (readState(s) && s.warn)
    return "a warning";
  return 0;
}
void playSeason(u32 &seq, int which) {
  const u32 ms = which == 1 ? kSeaMs : 5000;
  u32 t0 = nowMs(), t = 0, worst = 0, look = 0;
  const char *stop = 0;
  int shown = 0;
  bool ok = true;
  while (ok && t < ms) {
    if (t >= look) {
      look = t + 200;
      if ((stop = seaStop(nowMs())))
        break;
    }
    clear();
    if (which == 1)
      seaChristmas((int)t);
    else
      seaNewYear((int)t);
    if (t > ms - 500) {  // out
      int f = 256 - (seaE(seaU((int)ms - 500, (int)ms - 40, (int)t)) >> 2);
      for (u32 i = 0; i < (u32)(W * H * 4); i += 4) {
        g_hud[i] = (u8)(g_hud[i] * f >> 8);
        g_hud[i + 1] = (u8)(g_hud[i + 1] * f >> 8);
        g_hud[i + 2] = (u8)(g_hud[i + 2] * f >> 8);
      }
    }
    u32 took = nowMs() - t0 - t;
    if (took > worst)
      worst = took;
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    sleepMs(took < 30 ? 40 - took : 10);
    shown++;
    t = nowMs() - t0;
  }
  alignas(8) char b[160];
  snprintf(b, sizeof b, "nexthud: the season's opening (%s): %d frames, drawn in at most %u ms%s%s", which == 1 ? "Christmas" : "New Year", shown, worst,
           !ok ? " (a post refused: stopped)" : stop ? ", ended early: " : "", ok && stop ? stop : "");
  logLine(b);
}
