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
int mtvLowY();  // the bottom gauge's top
alignas(8) bool g_mtvEng = false;  // v1.7.8: nexthud_mtv_engine: the engine's values in place of the info lines
alignas(8) bool g_mtvBottom = false;  // v1.3 beta: the gauge at the bottom (the intro's band sweep ends where the idle screen has it)
// the light's colour by the engine speed (the driver: "the gauge's colour changing with the rpm"): light blue, white, yellow, orange,
// red: each part by its own place on the band (v1.2 beta: zones); the colours of each drive mode: kMoodCol
alignas(8) static const short kMtvColRpm[5] = { 0, 2000, 3500, 4500, 5500 };  // v1.7.7 (the driver): lower, was 3000, 5000, 6000, 6800; a diesel: 1500, 2600, 3400, 4100 (rpmEq)
alignas(8) bool g_mtvLow = false;  // the route's small band (v1.7.7, issue #25: its colours at the same engine speeds as the large one's)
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
// v1.7.7 (another driver's idea; of three the driver chose "the light, the rim and a soft glow"): the gauge in the drive mode's mood:
// comfort as it was, sport orange to red, eco pro blue to turquoise, adaptive the flowing sky blue and violet; high revs orange and red
// in every one. A change runs over the band from the left to the right. The small one during a route too
alignas(8) static const u8 kMoodCol[5][5][3] = {
  { { 150, 200, 255 }, { 255, 255, 255 }, { 255, 222, 80 }, { 255, 140, 30 }, { 255, 45, 30 } },
  { { 255, 176, 92 }, { 255, 132, 48 }, { 255, 88, 30 }, { 255, 52, 26 }, { 255, 22, 22 } },
  { { 40, 160, 255 }, { 50, 205, 255 }, { 110, 240, 225 }, { 255, 200, 60 }, { 255, 90, 30 } },
  { { 150, 170, 255 }, { 190, 170, 255 }, { 235, 190, 235 }, { 255, 140, 90 }, { 255, 45, 30 } },
  { { 255, 186, 112 }, { 255, 236, 200 }, { 255, 222, 80 }, { 255, 140, 30 }, { 255, 45, 30 } }  // comfort with the lights on (issue #23): its blues warm
};
alignas(8) static const u8 kMoodRim[5][3] = { { 255, 255, 255 }, { 255, 84, 60 }, { 70, 185, 255 }, { 160, 160, 255 }, { 255, 214, 168 } };
alignas(8) static const int kMoodGlow[5] = { 120, 250, 200, 200, 120 };
const int kBandW = 252, kBandH = 60;  // the band's picture (both engines)
alignas(8) int g_moodA = -1, g_moodB = 0;  // from, to: 0 comfort, 1 sport, 2 eco pro, 3 adaptive
alignas(8) u32 g_moodT = 0;
int moodKind() { return nightOn() ? 4 : modeAdaptive() ? 3 : modeKind(g_driveMode); }
void moodStep(u32 now) {
  const int k = moodKind();
  if (g_moodA < 0)
    g_moodA = g_moodB = k, g_moodT = now - 5000u;
  if (k != g_moodB)
    g_moodA = g_moodB, g_moodB = k, g_moodT = now;
}
int moodReach(int dx, u32 el) {  // 0 the old mood .. 256 the new one
  if (el >= 1500u)
    return 256;
  const int v = (((int)el * 93 >> 8) - dx) * 117 >> 5;  // 400 px in 1.1 s, 70 px soft (no __aeabi_idiv on the head unit)
  return v < 0 ? 0 : v > 256 ? 256 : v;
}
// the light's colour (r, g, b) at an engine speed; flow: how much of adaptive's flowing colour takes its place there
void moodAt(int kind, int rpm, int *c, int *flow) {
  const short *at = kMtvColRpm;
  int k = 0;
  while (k < 3 && rpm >= at[k + 1])
    k++;
  const int span = at[k + 1] - at[k];
  int t = rpm - at[k];
  t = t < 0 ? 0 : t > span ? span : t;
  const int f = (int)hud::udiv((u32)t * 256u, (u32)span);
  for (int i = 0; i < 3; i++)
    c[i] = kMoodCol[kind][k][i] + ((kMoodCol[kind][k + 1][i] - kMoodCol[kind][k][i]) * f >> 8);
  *flow = kind != 3 || rpm > at[2] ? 0 : rpm < at[1] ? 256 : (int)hud::udiv((u32)(at[2] - rpm) * 256u, (u32)(at[2] - at[1]));
}
struct MoodZone { int key; int c[256][4]; };  // the colour (and the flow) of each value of the band's map
const MoodZone &moodZone(int slot, int kind) {
  alignas(8) static MoodZone z[2];
  MoodZone &m = z[slot];
  const int key = 1 + kind + (g_diesel ? 8 : 0);
  if (m.key != key) {
    for (int v = 0; v < 256; v++)
      moodAt(kind, rpmEq(v * 125 >> 2), m.c[v], &m.c[v][3]);
    m.key = key;
  }
  return m;
}
// each column's place for the glow: the light's row (its middle, smoothed over the marks) and the map's value there
struct MoodLine { int made; short row[kBandW], val[kBandW]; };
const MoodLine &moodLine(const MtvBand &b) {
  alignas(8) static MoodLine l[2];
  MoodLine &m = l[g_diesel ? 1 : 0];
  if (m.made)
    return m;
  alignas(8) static int raw[kBandW], mid[kBandW];
  alignas(8) int a[24];
  for (int x = 0; x < kBandW; x++) {
    int top = 60, s = 0, n = 0;
    for (int y = 0; y < kBandH; y++) {
      const u8 *q = b.lit + (y * kBandW + x) * 3;
      const int v = q[0] > q[2] ? q[0] : q[2];
      top = v > top ? v : top;
    }
    for (int y = 0; y < kBandH; y++) {
      const u8 *q = b.lit + (y * kBandW + x) * 3;
      if ((q[0] > q[2] ? q[0] : q[2]) * 4 > top * 3)
        s += y, n++;
    }
    raw[x] = n ? (int)hud::udiv((u32)s, (u32)n) : -1;
  }
  for (int x = 0; x < kBandW; x++) {  // the middle one of 21
    int n = 0;
    for (int k = x - 10; k <= x + 10; k++)
      if (k >= 0 && k < kBandW && raw[k] >= 0) {
        int j = n++;
        for (; j && a[j - 1] > raw[k]; j--)
          a[j] = a[j - 1];
        a[j] = raw[k];
      }
    mid[x] = n ? a[n >> 1] : 8;
  }
  int run = 0;
  for (int x = 0; x < kBandW; x++) {
    int s = 0;
    for (int k = x - 4; k < x + 4; k++)
      s += mid[k < 0 ? 0 : k >= kBandW ? kBandW - 1 : k];
    m.row[x] = (short)(s >> 3);
    const int v = b.rpm[m.row[x] * kBandW + x];
    run = v > run && v < 250 ? v : run;
    m.val[x] = (short)run;
  }
  m.made = 1;
  return m;
}
// the soft light under (and a little over) the lit part, before the band
void moodGlow(const MtvBand &b, int r8, int y0, u32 a256, const MoodZone &za, const MoodZone &zb, u32 el) {
  const MoodLine &l = moodLine(b);
  const int bottom = g_mtvLow ? y0 + 63 : 148;
  for (int dx = 1; dx < kBandW; dx++) {
    const int x = 10 + dx, v = l.val[dx];
    int lv = (r8 - v) * 12 + 128;
    lv = lv < 0 ? 0 : lv > 256 ? 256 : lv;
    lv = dx < 22 ? lv * dx * 93 >> 11 : dx > kBandW - 22 ? lv * (kBandW - dx) * 93 >> 11 : lv;
    if (!lv || x > 269)
      continue;
    const int k = moodReach(dx, el);
    const Rgb fl = flowAt(g_moodA == 3 || g_moodB == 3 ? kAdapt : kWhite, x);
    alignas(8) const int fc[3] = { fl.r, fl.g, fl.b };
    const int amp = (kMoodGlow[g_moodA] + ((kMoodGlow[g_moodB] - kMoodGlow[g_moodA]) * k >> 8)) * lv >> 8;
    alignas(8) int m[3];
    for (int c = 0; c < 3; c++) {
      const int p = za.c[v][c] + ((fc[c] - za.c[v][c]) * za.c[v][3] >> 8), q = zb.c[v][c] + ((fc[c] - zb.c[v][c]) * zb.c[v][3] >> 8);
      m[c] = (p + ((q - p) * k >> 8)) * (int)a256 >> 8;
    }
    for (int d = -14; d <= 38; d++) {
      const int y = y0 + l.row[dx] + d;
      if (y < 0 || (g_mtvLow && y < y0) || y >= bottom)
        continue;
      int g = d < 0 ? (14 + d) * (14 + d) * amp * 334 >> 16 : (38 - d) * (38 - d) * amp * 45 >> 16;
      g = bottom - y < 12 ? g * (bottom - y) * 171 >> 11 : g;  // softly out at the screen's foot
      u8 *q = g_hud + (y * W + x) * 4;
      for (int c = 0; c < 3; c++) {
        const int o = q[2 - c] + (m[c] * g >> 8);
        q[2 - c] = (u8)(o > 255 ? 255 : o);
      }
    }
  }
}
// the band lit to rpm (0 .. 9999), faded by a256 (0 .. 256), its top-left at (10, y0)
void mtvBand(int rpm, int y0, u32 a256) {
  const MtvBand &b = g_diesel ? kMtvBandD : kMtvBand;  // a diesel: 0 .. 6 over the whole band (issue #10)
  int r8 = rpm * 131 >> 12;  // rpm / 31.25: the map's scale (32 = 1000 rpm)
  const u32 now = nowMs();
  moodStep(now);
  const u32 el = now - g_moodT;
  if (el < 1500u)
    g_fastUntil = now + 200;
  const MoodZone &za = moodZone(0, g_moodA), &zb = moodZone(1, g_moodB);
  moodGlow(b, r8, y0, a256, za, zb, el);
  // each column: how far the new mood has come, the flowing colour there, the rim's
  alignas(8) static int reach[kBandW], flow[kBandW][3], rim[kBandW][3];
  const bool flows = g_moodA == 3 || g_moodB == 3;
  for (int dx = 0; dx < kBandW; dx++) {
    const int k = reach[dx] = moodReach(dx, el);
    const Rgb fl = flowAt(flows ? kAdapt : kWhite, 10 + dx);
    flow[dx][0] = fl.r, flow[dx][1] = fl.g, flow[dx][2] = fl.b;
    for (int c = 0; c < 3; c++) {
      const int p = g_moodA == 3 ? flow[dx][c] : kMoodRim[g_moodA][c], q = g_moodB == 3 ? flow[dx][c] : kMoodRim[g_moodB][c];
      rim[dx][c] = p + ((q - p) * k >> 8) + 1;
    }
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
      const int *ca = za.c[rp[dx]], *cb = zb.c[rp[dx]];
      for (int c = 0; c < 3; c++) {
        int tc = cb[c] + ((flow[dx][c] - cb[c]) * cb[3] >> 8);
        if (reach[dx] < 256) {
          const int o = ca[c] + ((flow[dx][c] - ca[c]) * ca[3] >> 8);
          tc = o + ((tc - o) * reach[dx] >> 8);
        }
        int lit = (int)lp[dx * 3 + c] * (tc > 255 ? 256 : tc + 1) >> 8;
        const int bs = bp[dx * 3 + c] * rim[dx][c] >> 8;
        int v = bs + ((lit - bs) * al >> 8);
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
// the band's top-left (x0, y0), its scale / 256; the figures' small and large size (1/16 px)
void mtvDigits(int rpm, int x0, int y0, int scale, int small16, int big16, u32 a256) {
  const int n = g_diesel ? 6 : 8, eq = rpmEq(rpm);
  const MtvAt *at = g_diesel ? kMtvAtD : kMtvAtP;
  int hi = rpm - (g_diesel ? 4000 : 5700);  // over the gear a little smaller
  hi = hi < 0 ? 0 : hi > 700 ? 700 : hi;
  const int big = big16 - hi * (big16 / 5) / 700;
  alignas(8) static const u8 kHot[3][3] = { { 255, 200, 80 }, { 40, 190, 255 }, { 40, 60, 255 } };  // BGR
  alignas(8) u8 mood[4];
  const int mk = g_moodA >= 0 && moodReach(120, nowMs() - g_moodT) < 128 ? g_moodA : g_moodB;
  if (mk) {
    alignas(8) int mc[3];
    int fw;
    moodAt(mk, eq, mc, &fw);
    for (int i = 0; i < 3; i++)
      mood[2 - i] = (u8)mc[i];
    if (mk == 4 && eq < 3500)
      mood[0] = 80, mood[1] = 164, mood[2] = 255;  // amber: the zone is nearly white there
  }
  const u8 *hot = mk ? mood : kHot[eq >= 5200 ? 2 : eq >= 3500 ? 1 : 0];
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
int mtvLowY() { return g_mtvEng ? 86 : 78; }  // a little lower under the engine's rows
// ---- v1.7.8 (issue #27; the driver chose the design "라"): in place of the two info lines the torque (a dot moving over red dots), the
// power, the oil's and the coolant's temperature and the range. Off unless ticked (nexthud_mtv_engine); a speed warning comes in the place
// of the lower row. The dots' end: the greatest torque this car has shown (kept), 200 Nm at first
alignas(8) int g_mtvTq = 0, g_mtvTqMax = 0;
void mtvEngBar(int x, int y, int w, int part, Rgb c) {
  for (int yy = 0; yy < 3; yy++)
    for (int i = 0; i < w; i++)
      blend256(x + i, y + yy, i < part ? c : Rgb{ 54, 52, 53 }, (i == 0 || i == w - 1 || i == part - 1) && yy != 1 ? 130 : 256);
}
int mtvUnit(int x, int y, const char *n, const char *u, int tz, const Font &f) {  // a figure and its unit; the width
  const Rgb grey = { 160, 165, 174 };
  g_tz = tz;
  const int w = text(f, x, y, n, kWhite);
  g_tz = 12;
  const int w2 = text(kSmall, x + w + 2, y + (&f == &kMid ? (tz < 12 ? 5 : 8) : tz < 16 ? 0 : 5), u, grey);
  g_tz = 16;
  return w + 2 + w2;
}
// v2.0.2-test39 (issue #38): the place, the drive's time and way in the drive mode's colour too, a pale one (the red is a warning's): over with
// the gauge's in a second. Comfort by night in the night's colours, as before
Rgb mtvInfoCol(Rgb plain, bool song) {
  // v2.0.3 (the driver: "but for sport they look the same"; the song's too): the gauge's own: comfort an icy white, sport orange, eco pro blue, adaptive violet; comfort by night as before (the night's tone)
  alignas(8) static const Rgb kI[5] = { { 214, 232, 255 }, { 255, 132, 60 }, { 56, 160, 255 }, { 190, 158, 255 }, { 0, 0, 0 } };
  alignas(8) static const Rgb kS[5] = { { 255, 224, 130 }, { 255, 190, 110 }, { 110, 238, 226 }, { 240, 190, 235 }, { 0, 0, 0 } };
  const Rgb *kC = song ? kS : kI;
  if (g_moodA < 0 || g_moodA > 4 || g_moodB < 0 || g_moodB > 4)
    return plain;
  const Rgb a = kC[g_moodA].r ? kC[g_moodA] : plain, b = kC[g_moodB].r ? kC[g_moodB] : plain;
  const u32 el = nowMs() - g_moodT;
  const int k = el >= 1000u ? 256 : (int)(el * 256u / 1000u);
  return Rgb{ (u8)(a.r + ((b.r - a.r) * k >> 8)), (u8)(a.g + ((b.g - a.g) * k >> 8)), (u8)(a.b + ((b.b - a.b) * k >> 8)) };
}
void mtvEngine(u32 now, int up, int down) {  // the rows' tops: the torque's, the temperatures'
  extern int g_rpm;
  if (!g_mtvTqMax) {
    alignas(8) static char v[16];
    alignas(8) char p[96];
    snprintf(p, sizeof p, "%s/nexthud_torque_max", kCfgDirs[0]);
    const int k = readFile(p, v, sizeof v) > 0 ? toInt(v) : 0;
    g_mtvTqMax = k >= 200 && k <= 1200 ? k : 200;
  }
  const int tq = g_torqueOk && g_torque > 0 ? (g_torque > 1200 ? 1200 : g_torque) : 0;
  if (tq > g_mtvTqMax) {
    g_mtvTqMax = tq;
  }
  alignas(8) static int kept = 0;
  alignas(8) static u32 tKept = 0;
  if (!kept)
    kept = g_mtvTqMax;
  if (g_mtvTqMax > kept + 4 && now - tKept >= 20000) {
    kept = g_mtvTqMax, tKept = now;
    alignas(8) char p[96], v[16];
    snprintf(p, sizeof p, "%s/nexthud_torque_max", kCfgDirs[0]);
    snprintf(v, sizeof v, "%d\n", kept);
    writeFile(p, v);
  }
  const int was = g_mtvTq, d16 = tq * 16 - g_mtvTq;  // 1/16 Nm, eased as the revs
  g_mtvTq += d16 * 96 >> 8;
  if (d16 < 48 && d16 > -48)
    g_mtvTq = tq * 16;
  if (g_mtvTq != was)
    g_fastUntil = now + 200;
  // the dots: 22 from x 72 to 200, brighter towards the torque
  const int x16 = 72 * 16 + (int)hud::udiv((u32)(g_mtvTq > 0 ? g_mtvTq : 0) * 128u, (u32)g_mtvTqMax);
  alignas(8) const Rgb red = { 255, 41, 31 };
  for (int i = 0; i < 22; i++) {
    const int dx16 = 72 * 16 + i * 12483 / 128, off = x16 - dx16;  // 128 px / 21, x 16
    const bool on = off >= 0;
    const u32 a = on ? (off < 800 ? 256u - (u32)off * 141 / 800 : 115u) : 72u;
    disc8(dx16 >> 1, up * 8, 11, 11, Rgb{ (u8)(red.r * a >> 8), (u8)(red.g * a >> 8), (u8)(red.b * a >> 8) }, 16);
  }
  if (g_torqueOk) {
    const int cx = x16 >> 4;
    for (int y = -8; y <= 8; y++)
      for (int x = -8; x <= 8; x++) {
        const int r = x * x + y * y;
        if (r < 64)
          blend256(cx + x, up + y, red, (u32)((64 - r) * (64 - r) * 150 >> 12));
      }
    disc8(x16 >> 1, up * 8, 25, 25, Rgb{ 255, 77, 56 }, 16);
    disc8(x16 >> 1, up * 8, 11, 11, Rgb{ 255, 235, 225 }, 16);
  }
  alignas(8) char b[16];
  const int nm = (g_mtvTq + 8) >> 4, rpm = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  if (g_torqueOk)
    snprintf(b, sizeof b, "%d", tqShown(nm));
  const int tz = nm > 999 || g_us ? 10 : 12;
  if (g_torqueOk)
    mtvUnit(69, up + 3, b, tqUnit(), tz, kMid);
  if (g_torqueOk && g_rpm >= 0) {
    snprintf(b, sizeof b, "%d", (int)(g_us ? ((u32)nm * (u32)rpm + 3560u) / 7121u : ((u32)nm * (u32)rpm * 7u + 33421u) / 66843u));  // Nm x rpm / 9549 kW
    g_tz = g_us ? 10 : 12;
    int w = textWidth(kMid, b);
    g_tz = 12;
    w += 2 + textWidth(kSmall, g_us ? "hp" : "kW");
    g_tz = 16;
    mtvUnit(203 - w, up + 3, b, g_us ? "hp" : "kW", g_us ? 10 : 12, kMid);
  }
  if (warnLine(44, 189, down + 8))
    return;
  // inside the turn signals' arrows and the blind spot's pictures: x 52 .. 218 (a range of four figures to 228)
  alignas(8) static const char *const kName[3] = { "오일", "냉각수", "주행가능" };
  alignas(8) const Rgb amber = { 255, 168, 87 }, blue = { 115, 204, 255 }, grey = { 160, 165, 174 };
  for (int k = 0; k < 3; k++) {
    const int x = 52 + k * 59, w = 48, v = k == 0 ? g_tOil : k == 1 ? g_tWater : g_range;
    const bool has = k == 2 ? v >= 0 : v > -99;
    g_tz = 12;
    text(kSmall, x, down - 6, tr(kName[k]), grey);
    g_tz = 16;
    int part = 0;
    if (!has)
      text(kSmall, x, down + 10, "--", grey);
    else if (k < 2) {
      snprintf(b, sizeof b, "%d°", g_us ? (v * 9 + (v < 0 ? -2 : 2)) / 5 + 32 : v);
      text(kSmall, x, down + 10, b, kWhite);
      part = (v - 40) * w / 100;  // 40 .. 140
    } else {
      const int far = g_us ? mphOf(v > 9999 ? 9999 : v) : v > 9999 ? 9999 : v;  // km -> mi as km/h -> mph
      snprintf(b, sizeof b, "%d", far);
      mtvUnit(x, down + (far > 999 ? 15 : 10), b, g_us ? "mi" : "km", far > 999 ? 12 : 16, kSmall);
      part = (v > 800 ? 800 : v) * w / 800;
    }
    mtvEngBar(x, down + 38, w, part < 0 ? 0 : part > w ? w : part, k < 2 ? amber : blue);
  }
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
  // v1.7.7 (the driver): speeding: the gauge keeps its place and its colours, the warning's words in the upper info line blink
  if (in.mtvBottom) {  // v1.3 beta (the driver): the gauge at the bottom (ending above row ~140, the HUD's sight there), the info
    // lines at the top (inside the turn signals' arrows, which come to the top corners), the gear small under the gauge's right end
    const int y0 = mtvLowY();
    mtvBand(g_mtvRpm, y0, 256);
    mtvDigits(g_mtvRpm, 10, y0, 256, 120, 15 * 16, 256);
    if (g_mtvEng) {  // v1.7.8
      mtvEngine(now, 5, 41);  // the driver: all of it on the side away from the gauge
      mtvGear(108, kMid);
      return;
    }
    u32 n;
    if (!warnLine(44, 178, 2)) {
      n = lineItems(st, in, 1, nullptr, nullptr);
      g_noEnds = true;
      drawItems(n, in.mode[0], 44, 178, 2, 0, lineKey(st, in, 1), now);
      g_noEnds = false;
      if (g_itOver)  // v1.7.7: a text at rest whole (its ends were faded: "2026" and "(일)" cut)
        fadeSides(44, 178, 2, 30, 16);
    }
    n = lineItems(st, in, 2, nullptr, nullptr);
    g_noEnds = true;
    drawItems(n, in.mode[1], 44, 178, 31, 0, lineKey(st, in, 2), now);
    g_noEnds = false;
    if (g_itOver)  // v1.7.7: a text at rest whole (its ends were faded: "2026" and "(일)" cut)
      fadeSides(44, 178, 31, 28, 16);
    mtvGear(102, kMid);
    return;
  }
  mtvBand(g_mtvRpm, 20, 256);
  mtvDigits(g_mtvRpm, 10, 20, 256, 120, 15 * 16, 256);
  if (g_mtvEng) {
    mtvEngine(now, 64, 105);  // v2.0-test25 (the driver): 4 px lower: the torque's dot stood right under the 2 grown large
    mtvGear(38);
    return;
  }
  u32 n;
  if (!warnLine(20, 237, kInfoY)) {
    n = lineItems(st, in, 1, nullptr, nullptr);
    g_noEnds = true;
    drawItems(n, in.mode[0], 20, 242, kInfoY, 0, lineKey(st, in, 1), now);
    g_noEnds = false;
    if (g_itOver)  // v1.7.7: a text at rest whole (its ends were faded: "2026" and "(일)" cut)
      fadeSides(20, 242, kInfoY, 30, 16);
  }
  n = lineItems(st, in, 2, nullptr, nullptr);
  g_noEnds = true;
  drawItems(n, in.mode[1], 50, 172, kSongY, 0, lineKey(st, in, 2), now);
  g_noEnds = false;
  if (g_itOver)  // v1.7.7: a text at rest whole (its ends were faded: "2026" and "(일)" cut)
    fadeSides(50, 172, kSongY, 28, 16);
  mtvGear(38);
}
