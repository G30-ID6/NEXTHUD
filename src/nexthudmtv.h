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
#include "nexthudmtvnum.h"  // v1.7.6: the figures' masks
#include "nexthudmtvdart.h"  // the band for a diesel: 0 .. 6

// ---- idle: the rev band and the gear ---------------------------------------------------------------------------------------------
alignas(8) int g_mtvRpm = 0;
alignas(8) bool g_mtvBottom = false;  // v1.3 beta: the gauge at the bottom (the intro's band sweep ends where the idle screen has it)
// the light's colour by the engine speed (the driver: "the gauge's colour changing with the rpm"): light blue, white, yellow, orange,
// red; mode 1: the whole lit part by the engine speed, 2: each part by its own place on the band (zones)
alignas(8) int g_mtvColMode = 2;  // v1.2 beta: the driver chose the zones (B)
alignas(8) static const short kMtvColRpm[5] = { 0, 3000, 5000, 6000, 6800 };
alignas(8) static const u8 kMtvCol[5][3] = { { 150, 200, 255 }, { 255, 255, 255 }, { 255, 222, 80 }, { 255, 140, 30 }, { 255, 45, 30 } };
alignas(8) bool g_mtvLow = false;  // the route's small band: its colours sooner
alignas(8) static const short kMtvColLow[5] = { 0, 1500, 2500, 3500, 4500 };
void mtvTint(int rpm, int *c) {
  const short *kMtvColRpm = g_mtvLow ? kMtvColLow : nexthud::kMtvColRpm;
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
  if (g_mtvColMode == 2 && zoneOk != 1 + (int)g_diesel + (g_mtvLow ? 2 : 0)) {
    for (int v = 0; v < 256; v++)
      mtvTint(rpmEq(v * 125 >> 2), zone[v]);
    zoneOk = 1 + (int)g_diesel + (g_mtvLow ? 2 : 0);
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
// v1.7.6 (issue #21; the driver chose "larger the nearer", in the gauge's own figures): a figure every 1000 rpm, drawn by the program
// (tools/mtv_digits.py: the masks, and the band's pictures without their figures). The nearer to the engine speed the larger; the
// nearest in the zone's colour (light blue, yellow, red); those passed brighter than those ahead
struct MtvAt { short x, y; };  // a figure's middle in the band's picture (at its small size; it grows down from its top)
alignas(8) static const MtvAt kMtvAtP[9] = { { 18, 55 }, { 38, 38 }, { 60, 24 }, { 90, 20 }, { 118, 20 }, { 149, 20 }, { 180, 20 }, { 211, 20 }, { 242, 20 } };
alignas(8) static const MtvAt kMtvAtD[7] = { { 18, 55 }, { 38, 38 }, { 60, 24 }, { 103, 20 }, { 150, 20 }, { 197, 20 }, { 243, 20 } };
// figure d, h16 / 16 px tall, its middle at cx16, its top at ty16 (1/16 px)
void mtvDigit(int d, int cx16, int ty16, int h16, const int *bgr, u32 a256) {
  const int gw = kMtvNum[d].w, gh = kMtvNumH;
  const u8 *px = kMtvNumPx + kMtvNum[d].off;
  const int inv = (int)hud::udiv((u32)gh << 16, (u32)h16);   // the mask's px for 1/16 px drawn, x 65536
  const int w16 = (int)hud::udiv((u32)(gw * h16), (u32)gh), x016 = cx16 - (w16 >> 1);
  for (int y = ty16 >> 4; y <= (ty16 + h16) >> 4; y++)
    for (int x = x016 >> 4; x <= (x016 + w16) >> 4; x++) {
      if (x < 7 || x > 269 || y < 0 || y > 148)
        continue;
      int v = 0;
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
          const int sx = x * 16 + i * 4 + 2 - x016, sy = y * 16 + j * 4 + 2 - ty16;
          if (sx < 0 || sy < 0)
            continue;
          const int mx = sx * inv >> 16, my = sy * inv >> 16;
          if (mx < gw && my < gh)
            v += px[my * gw + mx];
        }
      v = (v >> 4) * (int)a256 >> 8;
      v += v >> 7;  // 0 .. 256
      if (!v)
        continue;
      u8 *q = g_hud + (y * W + x) * 4;
      for (int c = 0; c < 3; c++)
        q[c] = (u8)(q[c] + ((bgr[c] - (int)q[c]) * v >> 8));
    }
}
// the band's top-left (x0, y0), its scale / 256; the figures' small and large size (1/16 px); low: the route's colours (sooner)
void mtvDigits(int rpm, int x0, int y0, int scale, int small16, int big16, bool low, u32 a256) {
  const int n = g_diesel ? 6 : 8, eq = rpmEq(rpm);
  const MtvAt *at = g_diesel ? kMtvAtD : kMtvAtP;
  int hi = rpm - (g_diesel ? 4000 : 5700);  // over the gear a little smaller
  hi = hi < 0 ? 0 : hi > 700 ? 700 : hi;
  const int big = big16 - hi * (big16 / 5) / 700;
  alignas(8) static const u8 kHot[3][3] = { { 255, 200, 80 }, { 40, 190, 255 }, { 40, 60, 255 } };  // BGR
  const u8 *hot = kHot[g_mtvOver > 128 || eq >= (low ? 4000 : 6500) ? 2 : eq >= (low ? 2500 : 5000) ? 1 : 0];
  for (int k = 0; k <= n; k++) {
    int d = rpm - k * 1000;
    d = d < 0 ? -d : d;
    int t = d < 150 ? 256 : d > 2150 ? 0 : (2150 - d) * 256 / 2000;
    t = t * (256 + t) >> 9;
    const int h = small16 + ((big - small16) * t >> 8), grow = h - small16;
    const int near = d < 420 ? 256 : d > 580 ? 0 : (580 - d) * 256 / 160;
    const int grey = k * 1000 <= rpm ? 220 : 165;
    alignas(8) int c[3];
    for (int i = 0; i < 3; i++)
      c[i] = grey + ((hot[i] - grey) * near >> 8);
    int cx = x0 * 16 + (at[k].x * scale >> 4);
    const int ty = y0 * 16 + (at[k].y * scale >> 4) - (small16 >> 1);
    // each grows away from its neighbour and from the band's bend
    cx += k == 2 ? grow * 5 / 8 : k == 3 && !g_diesel ? grow / 2 : k < 2 ? grow / 8 : k == n ? -(grow / 5) : 0;
    mtvDigit(k, cx, ty, h, c, a256);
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
    mtvDigits(g_mtvRpm, 10, 78, 256, 120, 15 * 16, false, 256);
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
  mtvDigits(g_mtvRpm, 10, 20, 256, 120, 15 * 16, false, 256);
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
