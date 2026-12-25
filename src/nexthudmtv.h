// v1.1 beta: the M TrackView theme (menu HUD 테마 > M TrackView). Included from nexthud.h (inside namespace nexthud), after the
// drawing helpers it uses (blend, text, banDraw, the lane marks' mk* pieces, mkDraw).
//
// - Idle: the driver's rev band (nexthudart.h kMtvBand: his unlit and lit pictures, each pixel's rpm) lit up to the engine speed with
//   a soft edge, the gear under the band's 8 at the right: D (M in manual, light blue) and the gear number in the large figures.
// - Intro: the three stripes fly in one by one with a little overshoot and a trail, a light sweeps over them, they leave to the
//   right (red first), then the band sweeps 0 -> 8 -> the engine speed.
// - Route: as the route style chosen in the menu (the driver: "M TrackView's guidance the basic one"; its own road went).

alignas(8) const Rgb kMtvLight = { 110, 185, 255 };

// v1.2 beta (the driver: "fade out at both sides, premium"): a line's box fading to black over fw px at its left and right ends (the
// scrolling text comes in and goes out softly); call right after the line is drawn, before anything over it
void fadeSides(int x, int w, int y, int h, int fw) {
  for (int yy = y; yy < y + h && yy < H; yy++)
    for (int i = 0; i < fw; i++) {
      u32 k = (u32)hud::udiv((u32)(i * 2 + 1) * 128u, (u32)fw);  // 0 .. 256 across the fade (no __aeabi_uidiv on the head unit)
      k = k * k >> 8;                              // eased: softer at the end
      u8 *a = g_hud + (yy * W + x + i) * 4, *b = g_hud + (yy * W + x + w - 1 - i) * 4;
      for (int c = 0; c < 3; c++)
        a[c] = (u8)(a[c] * k >> 8), b[c] = (u8)(b[c] * k >> 8);
    }
}
void mtvGear(int gy, const Font &f = kBig, int right = 258);
#include "nexthudmtvdart.h"  // the band for a diesel: 0 .. 6

// ---- idle: the rev band and the gear ---------------------------------------------------------------------------------------------
alignas(8) int g_mtvRpm = 0;
alignas(8) bool g_mtvBottom = false;  // v1.3 beta: the gauge at the bottom (the intro's band sweep ends where the idle screen has it)
// the light's colour by the engine speed (the driver: "the gauge's colour changing with the rpm"): light blue, white, yellow, orange,
// red; mode 1: the whole lit part by the engine speed, 2: each part by its own place on the band (zones)
alignas(8) int g_mtvColMode = 2;  // v1.2 beta: the driver chose the zones (B)
alignas(8) static const short kMtvColRpm[5] = { 0, 3000, 5000, 6000, 6800 };
alignas(8) static const u8 kMtvCol[5][3] = { { 150, 200, 255 }, { 255, 255, 255 }, { 255, 222, 80 }, { 255, 140, 30 }, { 255, 45, 30 } };
void mtvTint(int rpm, int *c) {
  int k = 0;
  while (k < 3 && rpm >= kMtvColRpm[k + 1])
    k++;
  int span = kMtvColRpm[k + 1] - kMtvColRpm[k];
  int t = rpm - kMtvColRpm[k];
  t = t < 0 ? 0 : t > span ? span : t;
  int f = (int)hud::udiv((u32)t * 256u, (u32)span);  // 0 .. 256
  for (int i = 0; i < 3; i++)
    c[i] = kMtvCol[k][i] + ((kMtvCol[k + 1][i] - kMtvCol[k][i]) * f >> 8);
}
// v1.4 (the driver: "the gauge red while speeding"; of the two he saw, the lit part alone): over the limit of a warning (the car's
// or a camera's, as the menu says; a warning with no limit, or no speed known: its own colours), the lit part turns red in 0.2 s, its brightness
// breathing every 0.6 s; back to its own colours in 0.25 s. The unlit part, the gear and the lines stay as they are
alignas(8) int g_mtvOver = 0;     // how far red: 0 .. 256
alignas(8) int g_mtvOverLv = 256;  // the red's brightness now: 184 .. 256
alignas(8) u32 g_mtvOverT = 0;    // the last pass
bool mtvSpeeding(int speed10) {  // speed10: km/h x10, -1 not known
  if (!g_w.on)
    return false;
  if (g_w.over)  // v1.5: the car says so itself
    return true;
  if (g_w.avg)  // test12: a section's average, under the limit
    return false;
  int lim = g_w.lim > 0 ? g_w.lim : g_own.on ? g_own.lim : 0;
  return lim > 0 && speed10 >= 0 && speed10 > lim * 10;
}
void mtvOverStep(bool over, u32 now) {
  u32 dt = now - g_mtvOverT;
  if (!g_mtvOverT || dt > 1000)  // another screen was on meanwhile (a route, reverse): at once
    g_mtvOver = over ? 256 : 0;
  else
    g_mtvOver += over ? (int)(dt * 256 / 200) : -(int)(dt * 256 / 250);
  g_mtvOver = g_mtvOver < 0 ? 0 : g_mtvOver > 256 ? 256 : g_mtvOver;
  g_mtvOverT = now ? now : 1;
  if (g_mtvOver) {
    g_mtvOverLv = 220 + (hud::isin((int)(now % 600u) * 3 / 5) * 36 >> 10);
    g_fastUntil = now + 200;
  }
}
// the band lit to rpm (0 .. 9999), faded by a256 (0 .. 256), its top-left at (10, y0)
void mtvBand(int rpm, int y0, u32 a256) {
  const MtvBand &b = g_diesel ? kMtvBandD : kMtvBand;  // a diesel: 0 .. 6 over the whole band (issue #10)
  int r8 = rpm * 131 >> 12;  // rpm / 31.25: the map's scale (32 = 1000 rpm)
  alignas(8) int tw[3] = { 256, 256, 256 };
  if (g_mtvColMode == 1)
    mtvTint(rpmEq(rpm), tw);
  alignas(8) static int zone[256][3];  // mode 2: the colour of each map value (x 31.25 rpm)
  alignas(8) static int zoneOk = 0;  // made for: 1 petrol, 2 diesel (its colours come sooner)
  if (g_mtvColMode == 2 && zoneOk != 1 + (int)g_diesel) {
    for (int v = 0; v < 256; v++)
      mtvTint(rpmEq(v * 125 >> 2), zone[v]);
    zoneOk = 1 + (int)g_diesel;
  }
  for (int dy = 0; dy < (int)b.h; dy++) {
    int y = y0 + dy;
    if (y < 0 || y > 148)
      continue;
    const u8 *bp = b.base + (u32)dy * b.w * 3, *lp = b.lit + (u32)dy * b.w * 3, *rp = b.rpm + (u32)dy * b.w;
    for (int dx = 0; dx < (int)b.w; dx++) {
      int x = 10 + dx;
      if (x < 7 || x > 269)
        continue;
      int al = (r8 - (int)rp[dx]) * 57 + 128;  // a soft edge 0.14 of 1000 rpm wide where the light ends
      al = al < 0 ? 0 : al > 256 ? 256 : al;
      u8 *q = g_hud + (y * W + x) * 4;
      const int *tc = g_mtvColMode == 2 ? zone[rp[dx]] : tw;
      for (int c = 0; c < 3; c++) {
        int lit = g_mtvColMode ? (int)lp[dx * 3 + c] * (tc[c] > 255 ? 256 : tc[c] + 1) >> 8 : (int)lp[dx * 3 + c];
        if (g_mtvOver) {  // v1.4: speeding: the lit picture's own light in red
          alignas(8) static const int kOver[3] = { 256, 26, 18 };
          int lm = lp[dx * 3] > lp[dx * 3 + 1] ? lp[dx * 3] : lp[dx * 3 + 1];
          lit += (((lm * kOver[c] >> 8) * g_mtvOverLv >> 8) - lit) * g_mtvOver >> 8;
        }
        int v = bp[dx * 3 + c] + ((lit - (int)bp[dx * 3 + c]) * al >> 8);
        v = v * (int)a256 >> 8;
        u8 &o = q[2 - c];  // BGRA
        o = (u8)(v > o ? v : o);
      }
    }
  }
}
// the gear under the band's 8, right-aligned at x 258: D (or M, light blue, in manual) and the gear's number as large; P / N alone
void mtvGear(int gy, const Font &f, int right) {
  alignas(8) char l[2] = { 0, 0 }, g[2] = { 0, 0 };
  bool digit = g_gear >= '1' && g_gear <= '8';
  if (digit)
    l[0] = driveLetter(), g[0] = g_gear;
  else if (g_gear == 'D' || g_gear == 'P' || g_gear == 'N')
    l[0] = g_gear == 'D' ? driveLetter() : g_gear;
  else
    return;
  int w1 = textWidth(f, l), w2 = g[0] ? textWidth(f, g) : 0;
  int x = right - w1 - (g[0] ? 2 + w2 : 0);
  Rgb lc = l[0] == 'M' || l[0] == 'S' ? kMtvLight : Rgb{ 200, 204, 212 };
  text(f, x, gy, l, lc);
  if (g[0])
    text(f, x + w1 + 2, gy, g, kWhite);
}
// v1.2 beta (the driver): the info lines under the band (they were not drawn in this theme): the top one to the right edge under the
// gear (raised to row 38), the bottom one inside the turn signals' arrows; both fading out at their sides
void mtvIdle(const State &st, const Info &in, u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  int was = g_mtvRpm;
  g_mtvRpm += (target - g_mtvRpm) * 96 >> 8;
  if (target - g_mtvRpm < 20 && g_mtvRpm - target < 20)
    g_mtvRpm = target;
  if (g_mtvRpm != was)
    g_fastUntil = now + 200;  // 40 ms frames while the needle moves
  mtvOverStep(mtvSpeeding(st.speed), now);  // v1.4: red while speeding
  if (in.mtvBottom) {  // v1.3 beta (the driver): the gauge at the bottom (ending above row ~140, the HUD's sight there), the info
    // lines at the top (inside the turn signals' arrows, which come to the top corners), the gear small under the gauge's right end
    mtvBand(g_mtvRpm, 78, 256);
    u32 n;
    if (!warnLine(44, 178, 2)) {
      n = lineItems(st, in, 1, nullptr, nullptr);
      g_noEnds = true;
      drawItems(n, in.mode[0], 44, 178, 2, 0, lineKey(st, in, 1), now);
      g_noEnds = false;
      fadeSides(44, 178, 2, 30, 16);
    }
    n = lineItems(st, in, 2, nullptr, nullptr);
    g_noEnds = true;
    drawItems(n, in.mode[1], 44, 178, 31, 0, lineKey(st, in, 2), now);
    g_noEnds = false;
    fadeSides(44, 178, 31, 28, 16);
    mtvGear(102, kMid);
    return;
  }
  mtvBand(g_mtvRpm, 20, 256);
  u32 n;
  if (!warnLine(20, 237, kInfoY)) {  // v1.5: the warning in the top line's place
    n = lineItems(st, in, 1, nullptr, nullptr);
    g_noEnds = true;
    drawItems(n, in.mode[0], 20, 242, kInfoY, 0, lineKey(st, in, 1), now);
    g_noEnds = false;
    fadeSides(20, 242, kInfoY, 30, 16);
  }
  n = lineItems(st, in, 2, nullptr, nullptr);
  g_noEnds = true;
  drawItems(n, in.mode[1], 50, 172, kSongY, 0, lineKey(st, in, 2), now);
  g_noEnds = false;
  fadeSides(50, 172, kSongY, 28, 16);
  mtvGear(38);
}

// ---- intro -------------------------------------------------------------------------------------------------------------------------
// the eased steps (x1000), tools: an overshoot in (ease back, s 1.25), t^2.4 out, the band's sweep up (sin) and down (1 - (1-t)^2)
alignas(8) static const short kMtvEaseIn[7] = { 501, 818, 988, 1052, 1050, 1019, 1000 };
alignas(8) static const short kMtvEaseOut[7] = { 9, 49, 131, 261, 446, 691, 1000 };
alignas(8) static const short kMtvUp[14] = { 112, 223, 330, 434, 532, 623, 707, 782, 847, 901, 944, 975, 994, 1000 };
alignas(8) static const short kMtvDown[14] = { 138, 265, 383, 490, 587, 673, 750, 816, 872, 918, 954, 980, 995, 1000 };
const int kMtvBarG = 6;  // the bars' glow margin (nexthudart.h kMtvBar*)
// one bar at x (its shape's left, before the glow margin), a16, a trail of n copies behind it (to the left), a sweep at sx (screen)
void mtvBar(int i, int x, u32 a16, int trail, int sx = kNoSweep) {
  const BanPic &b = *kMtvBars[i];
  int x0 = x - kMtvBarG, y0 = 80 - (int)b.h / 2;
  for (int k = trail; k >= 1; k--) {
    u32 ta = a16 * (u32)(trail + 1 - k) * 9 >> 4;  // fading behind it, 0.55 at most
    ta = hud::udiv((int)ta, trail + 1);
    if (ta)
      banDraw(b, x0 - k, y0, ta, kNoSweep, false);
  }
  banDraw(b, x0, y0, a16, sx == kNoSweep ? kNoSweep : sx - x0, false);
}
void playMtvIntro(u32 &seq) {
  alignas(8) static const int kHome[3] = { 104, 124, 144 };
  bool ok = true;
  int shown = 0;
  auto post = [&](u32 ms) {
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    sleepMs(ms);
    shown++;
  };
  // in: one at a time, 0.28 s each, starting 0.16 s apart
  for (int f = 0; f < 17 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++) {
      int k = f - 4 * i;
      if (k < 0)
        continue;
      int s = k > 6 ? 6 : k;
      int x = -60 + (kHome[i] + 60) * kMtvEaseIn[s] / 1000;
      mtvBar(i, x, 16, k < 6 ? 22 * (6 - k) / 7 : 0);
    }
    post(40);
  }
  // settled: a light sweep left to right, then held
  for (int f = 0; f < 20 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++)
      mtvBar(i, kHome[i], 16, 0, f < 13 ? 70 + f * 11 : kNoSweep);
    post(40);
  }
  // out: one after another (red first), off to the right with a streak, fading
  for (int f = 0; f < 12 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++) {
      int k = f - (4 - 2 * i);
      if (k < 0) {
        mtvBar(i, kHome[i], 16, 0);
        continue;
      }
      if (k >= 6)
        continue;
      int x = kHome[i] + 190 * kMtvEaseOut[k] / 1000;
      mtvBar(i, x, (u32)(16 - 14 * (k + 1) / 7), 18 * (k + 1) / 7);
    }
    post(40);
  }
  // the band comes up: swept to its end and down to the engine speed, the gear with it
  extern int g_rpm;
  int end = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 750;
  for (int f = 0; f < 28 && ok; f++) {
    clear();
    const int top = g_diesel ? 6000 : 8000;
    int rpm = f < 14 ? top * kMtvUp[f] / 1000 : top - (top - end) * kMtvDown[f - 14] / 1000;
    u32 a = f < 7 ? (u32)(f + 1) * 256 / 7 : 256;
    mtvBand(rpm, g_mtvBottom ? 78 : 20, a);
    if (f >= 3)
      if (g_mtvBottom)
        mtvGear(102, kMid);
      else
        mtvGear(38);  // v1.2 beta: where the idle screen has it
    post(40);
  }
  g_mtvRpm = end;
  alignas(8) char b[80];
  snprintf(b, sizeof b, "nexthud: intro (M TrackView): %d of 77 frames%s", shown, ok ? "" : " (a post refused: stopped)");
  logLine(b);
}
