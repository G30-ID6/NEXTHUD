// v1.7.3 (the driver: "the intro with NEXTHUD, impressive", each theme its own, turning into the theme's own picture): 5.2 s
//   basic, close-up  two pairs of angel eyes light the word; they rise and become the car's headlights, the car comes out of them
//   M TrackView      a rev counter lights the word; its arc straightens into the theme's own band
//   M light          the three M stripes run through and leave the word; the small mark grows into the three beams
// The end is the theme's own screen as it is now (drawn once, laid in). Reverse or a warning end it at once (seaStop).
// Whole numbers only, no division by a variable; the word and the lamps: tools/intro_assets.py.
#pragma once
#include "nexthudintroart.h"
alignas(8) static u8 g_ivTo[kHudW * kHudH * 4], g_ivGl[kHudW * kHudH * 4];  // the theme's screen, its glow
alignas(8) static u8 g_ivD[kHudW * kHudH];                                  // the way from the nearer lamp, px
alignas(8) static u8 g_ivB[kHudW * kHudH];                                  // the lamps' beams
alignas(8) int g_ivRpm = 750;  // the engine speed of that screen
alignas(8) static int g_ivInv[256];                                         // 65536 / i
inline int ivE(int v) { return v < 0 ? 256 : v >= 96 ? 0 : kIvE[v]; }  // v in 1/16
inline int ivG(int v) {
  v = v < 0 ? -v : v;
  return v >= 48 ? 0 : kIvG[v];
}
inline int ivMul(int d, int inv) { return (int)((long long)d * inv >> 16); }
int ivSin(int a16) {  // a in 1/16 degree, x 1024: between the whole degrees in a straight line
  int d = a16 >> 4, f = a16 & 15, s = hud::isin(d);
  return s + ((hud::isin(d + 1) - s) * f >> 4);
}
const IvX *g_ivX = nullptr;  // the word shown now: its X in the three M colours (the driver)
Rgb ivInk(int x, int y, Rgb c) {
  const IvX &w = *g_ivX;
  int p = x * 16 + 8 + ((y - w.cy) * w.sk >> 4);
  if (y < w.tb && y >= w.top - 1) {  // the T's right arm: slanted as the X's strokes
    int e = (w.tb - 1 - y) * 16 * 11 / 17;
    if (p >= w.t0 + e && p < w.t1)
      return { 60, 180, 255 };
  }
  if (p < w.x0 || p >= w.x1)
    return c;
  p = (p - w.x0) * 3;
  const int d = w.x1 - w.x0;
  return p < d ? Rgb{ 60, 180, 255 } : p < d * 2 ? Rgb{ 74, 92, 255 } : Rgb{ 255, 40, 48 };
}
int ivHump(int t0, int t1, int t) {  // up and down, 0 .. 256
  int u = seaU(t0, t1, t);
  return u <= 0 || u >= 1024 ? 0 : hud::isin(u * 180 >> 10) >> 2;
}
template <class F> void ivWord(const SeaWord &w, Rgb c, Rgb gc, int gk, F cov, bool ink = true) {  // cov(x, y): how much of it there, 0 .. 256; ink: the X in its colour
  for (int y = 0; y < w.h; y++)
    for (int x = 0; x < w.w; x++) {
      int m = w.m[y * w.w + x], g = w.g[y * w.w + x];
      if (!m && !g)
        continue;
      int k = cov(w.x + x, w.y + y);
      if (k <= 0)
        continue;
      if (g)
        lightAdd(w.x + x, w.y + y, ink ? ivInk(w.x + x, w.y + y, gc) : gc, g * gk * k >> 16);
      if (m)
        lightAdd(w.x + x, w.y + y, ink ? ivInk(w.x + x, w.y + y, c) : c, (m + (m >> 7)) * k >> 8);
    }
}
// the word going: smeared sideways (two passes of a running sum), fading. u 0 .. 1024
void ivGone(const SeaWord &w, int u, Rgb c, Rgb gc) {
  if (u >= 1024)
    return;
  int k = 256 - (u >> 2);
  if (u <= 0) {
    ivWord(w, c, gc, 154, [](int, int) { return 256; });
    return;
  }
  const int r = 1 + (u * 22 >> 10), inv = g_ivInv[2 * r + 1];
  alignas(8) static int a[W + 1], b[W];
  k = k * (256 + (u >> 2)) >> 8;
  for (int y = 0; y < w.h; y++) {
    const u8 *m = w.m + y * w.w;
    for (int x = 0; x < W; x++)
      b[x] = x >= w.x && x < w.x + w.w ? m[x - w.x] : 0;
    for (int p = 0; p < 2; p++) {
      a[0] = 0;
      for (int x = 0; x < W; x++)
        a[x + 1] = a[x] + b[x];
      for (int x = 0; x < W; x++) {
        int l = x - r < 0 ? 0 : x - r, e = x + r + 1 > W ? W : x + r + 1;
        b[x] = ivMul(a[e] - a[l], inv);
      }
    }
    for (int x = 7; x < 270; x++)
      if (b[x])
{
        Rgb i = ivInk(x, w.y + y, c);  // the X's colour running out into the others'
        const int f = u > 400 ? 256 : u * 164 >> 8;
        i = { (u8)(i.r + ((c.r - i.r) * f >> 8)), (u8)(i.g + ((c.g - i.g) * f >> 8)), (u8)(i.b + ((c.b - i.b) * f >> 8)) };
        lightAdd(x, w.y + y, i, b[x] * k >> 8);
      }
  }
}
void ivFlare(int cx, int cy, int k, int len) {  // a lamp's glare: a point, a halo and a fine streak
  if (k <= 0)
    return;
  const Rgb c = { 170, 225, 255 };
  const int inv = g_ivInv[len > 255 ? 255 : len] * 48;
  for (int y = cy - 24; y <= cy + 24; y++)
    for (int x = 7; x < 270; x++) {
      int dx = x - cx, dy = y - cy, ax = dx < 0 ? -dx : dx, v = 0;
      if (dy >= -1 && dy <= 1)
        v = (dy ? 74 : 256) * ivE(ivMul(ax, inv)) >> 8;
      if (ax < 26) {
        int d2 = dx * dx + dy * dy;
        v += (ivE(d2 * 228 >> 8) * 205 + ivE(d2 * 26 >> 8) * 64) >> 8;
      }
      if (v)
        lightAdd(x, y, c, v * k >> 8);
    }
}
// a pair of angel eyes, its middle at 1/8 px, z / 256 its size, k its light
void ivEyes(int cx8, int cy8, int z, int k, int sh) {  // sh: down to the right, / 256
  if (k <= 0 || z < 32)
    return;
  const Rgb wh = { 255, 255, 255 }, ic = { 170, 225, 255 };
  const int inv = hud::udiv(65536, z);  // source px for one px, x 256
  for (int p = 0; p < 2; p++) {
    const int sw = p ? 88 : 72, sht = p ? 40 : 48, sc = p ? 2 : 1;
    const u8 *m = p ? kIvEyeM : kIvEyeG;
    const int hw = (sw * z >> (p ? 10 : 9)) + 2, hh = (sht * z >> (p ? 10 : 9)) + 4;
    for (int y = (cy8 >> 3) - hh; y <= (cy8 >> 3) + hh; y++)
      for (int x = (cx8 >> 3) - hw; x <= (cx8 >> 3) + hw; x++) {
        int fx = ((x * 8 + 4 - cx8) * inv * sc >> 3) + sw * 128 - 128, fy = ((y * 8 + 4 - cy8 - ((x * 8 + 4 - cx8) * sh >> 8)) * inv * sc >> 3) + sht * 128 - 128;
        int ix = fx >> 8, iy = fy >> 8;
        if (ix < 0 || iy < 0 || ix >= sw - 1 || iy >= sht - 1)
          continue;
        fx &= 255, fy &= 255;
        const u8 *q = m + iy * sw + ix;
        int v = ((q[0] * (256 - fx) + q[1] * fx) * (256 - fy) + (q[sw] * (256 - fx) + q[sw + 1] * fx) * fy) >> 16;
        if (v)
          lightAdd(x, y, p ? wh : ic, v * k >> 8);
      }
  }
}
void ivBeam(int x0, int a16, int k) {  // from a lamp at (x0, 124) up, a16 from upright (1/16 degree), into g_ivB
  if (k <= 0)
    return;
  const int s = ivSin(a16), c = ivSin(a16 + 90 * 16);
  for (int y = 4; y < 124; y++)
    for (int x = 7; x < 270; x++) {
      int dx = x - x0, dy = 124 - y, al = (dx * s + dy * c) >> 10, pp = (dx * c - dy * s) >> 6;  // pp x 16
      if (al < 1 || al > 255)
        continue;
      int q = pp < 0 ? -pp : pp;
      if (q > al * 14)
        continue;
      int v = ivG(ivMul(q * 213 >> 6, g_ivInv[al])) * ivE(al * 48 >> 8) >> 8;
      v = v * (256 - ivE(al * 43 >> 4)) >> 8;
      v = g_ivB[y * W + x] + (v * k >> 8);
      g_ivB[y * W + x] = (u8)(v > 255 ? 255 : v);
    }
}
template <class F> void ivLay(F f) {  // the theme's screen laid in: f(x, y, i, a, g): a its light, g its glow's / 256
  for (int y = 0; y < 149; y++)
    for (int x = 7; x < 270; x++) {
      const int i = (y * W + x) * 4;
      const u8 *t = g_ivTo + i, *w = g_ivGl + i;
      if (!(w[0] | w[1] | w[2] | t[0] | t[1] | t[2]))
        continue;
      int a = 0, g = 0;
      f(x, y, a, g);
      if (a <= 0 && g <= 0)
        continue;
      u8 *p = g_hud + i;
      for (int k = 0; k < 3; k++) {
        int v = p[k] + ((t[k] * a + w[k] * g) >> 8);
        p[k] = (u8)(v > 255 ? 255 : v);
      }
    }
}
void ivTarget(const State &st, const Info &in, u32 now) {  // the theme's screen as it is now, and its glow
  extern int g_rpm;
  const int r = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 750;
  g_mtvRpm = g_mbRpm = g_rpmShown = g_ivRpm = r;
  g_closeK = g_closeOn ? 256 : 0, g_closeT = now;  // the close-up already close
  clear();
  g_carSignal = false;
  if (g_lights)
    g_headE = 256;  // the lamps already lit, where the eyes come to
  if (st.have && st.known)
    screenRoute(st, in, now);
  else
    screenIdle(st, in, now);
  g_clipL = 0, g_clipR = W;
  g_roadBottom = kSafeBottom;
  memcpy(g_ivTo, g_hud, sizeof g_ivTo);
  memcpy(g_ivGl, g_hud, sizeof g_ivGl);
  alignas(8) static u8 row[kHudW * 4];
  for (int p = 0; p < 2; p++) {  // 5 x 5 twice, one way after the other
    for (int y = 0; y < H; y++) {
      u8 *q = g_ivGl + y * W * 4;
      memcpy(row, q, sizeof row);
      for (int x = 8; x < (W - 2) * 4; x++)
        q[x] = (u8)((row[x - 8] + row[x - 4] + row[x] + row[x + 4] + row[x + 8]) * 51 >> 8);
    }
    for (int x = 0; x < W * 4; x++) {
      int a = 0, b = 0;  // the two above, as they were
      for (int y = 0; y < H - 2; y++) {
        u8 *q = g_ivGl + y * W * 4 + x;
        int v = q[0];
        q[0] = (u8)((a + b + v + q[W * 4] + q[W * 8]) * 51 >> 8);
        a = b, b = v;
      }
    }
  }
}
int ivRoot(int v) {
  int r = 0;
  for (int b = 256; b; b >>= 1)
    if ((r + b) * (r + b) <= v)
      r += b;
  return r;
}
// ---- the headlights ----------------------------------------------------------------------------------------------------------------
int ivBlink(int t, int t0) {  // a lamp coming on, 0 .. 256
  if (t < t0)
    return 0;
  if (t > t0 + 320)
    return 256;
  return ((t - t0) / 40 & 3) < 2 ? 256 : 40;
}
void ivLamps(int t, int lx8, int rx8, int ly8, int z1, int sh) {  // the car's own lamps: their middles (1/8 px), size, slant
  const int lx = lx8 >> 3, rx = rx8 >> 3, ly = ly8 >> 3;
  const Rgb wh = { 255, 255, 255 }, gl = { 120, 190, 255 };
  memset(g_ivB, 0, sizeof g_ivB);
  const int l = ivBlink(t, 300), r = ivBlink(t, 420);
  if (t < 3600) {
    const int k = seaE(seaU(1000, 1500, t)) >> 2, out = 256 - (seaU(3200, 3550, t) >> 2), sw = seaE(seaU(1000, 2200, t));
    ivBeam(72, -504 + (870 * sw >> 10), k * l * out >> 16);
    ivBeam(205, 504 - (870 * sw >> 10), k * r * out >> 16);
    for (int y = 4; y < 124; y++)
      for (int x = 7; x < 270; x++)
        if (int v = g_ivB[y * W + x])
          lightAdd(x, y, { 150, 200, 255 }, v * 108 >> 8);
  }
  if (t < 3300) {
    const int fu = seaE(seaU(2100, 2700, t)) >> 2;
    ivWord(kIvLamp, wh, gl, 154, [&](int x, int y) {
      int v = g_ivB[y * W + x] * 660 >> 8;
      return v > 256 ? 256 : v > fu ? v : fu;
    });
  } else
    ivGone(kIvLamp, seaU(3300, 3900, t), wh, gl);
  // the lamps: up to the car's own
  const int p = seaE(seaU(3250, 4050, t)), up = p <= 0 || p >= 1024 ? 0 : hud::isin(p * 180 >> 10) * 80 >> 10, y8 = 124 * 8 + ((ly8 - 124 * 8) * p >> 10) - up;
  const int z = 256 + ((z1 - 256) * p >> 10), fo = 256 - (seaU(4350, 4800, t) >> 2);
  ivEyes(72 * 8 + ((lx8 - 72 * 8) * p >> 10), y8, z, l * fo >> 8, sh * p >> 10);
  ivEyes(205 * 8 + ((rx8 - 205 * 8) * p >> 10), y8, z, r * fo >> 8, -(sh * p >> 10));
  int h = ivHump(2100, 3000, t);
  if (h)
    ivFlare(72, 124, h, 70), ivFlare(205, 124, h, 70);
  h = ivHump(3950, 4600, t) * 300 >> 8;
  if (h)
    ivFlare(lx, ly, h, 70), ivFlare(rx, ly, h, 70);
  if (t < 4050)
    return;
  const int rd = seaU(4050, 5080, t) * 230 >> 10, ek = 256 - (seaU(4800, 5100, t) >> 2);
  ivLay([&](int x, int y, int &a, int &g) {
    int d = rd - g_ivD[y * W + x], v = d <= 0 ? 0 : d >= 56 ? 256 : (d * d * (168 - 2 * d)) / 686;
    int e = ivG((d - 8) * 16 / 9) * ek >> 8;
    a = v, g = 0; (void)e;
  });
}
void ivFar(int lx, int rx, int ly) {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int a = x - lx, b = x - rx, c = (y - ly) * 295 >> 8;
      a = a * a, b = b * b;
      int v = ivRoot((a < b ? a : b) + c * c);
      g_ivD[y * W + x] = (u8)(v > 255 ? 255 : v);
    }
}
// ---- the rev counter ---------------------------------------------------------------------------------------------------------------
// A fine arc, blue to red (the driver chose it), that straightens; on the way the theme's own band comes up in it, bent along the same line
// ("the gauge and the one it turns into, more of a piece"), and is in its place when it is straight. Each of its points keeps its place beside the nearest of 61 points along the band's line
// (g_ivD), so that straight it is the band itself, point for point
P8 ivBand(int i) {  // the line's point i of 60, 1/8 px, the band's top-left at (0, 0)
  alignas(8) static const short kP[5][3] = { { 0, 5 * 8, 44 * 8 }, { 7, 30 * 8, 26 * 8 }, { 11, 42 * 8, 14 * 8 }, { 15, 56 * 8, 6 * 8 }, { 60, 244 * 8, 6 * 8 } };
  int k = 0;
  while (k < 3 && i > kP[k + 1][0])
    k++;
  const int u = seaU(kP[k][0], kP[k + 1][0], i);
  return { kP[k][1] + ((kP[k + 1][1] - kP[k][1]) * u >> 10), kP[k][2] + ((kP[k + 1][2] - kP[k][2]) * u >> 10) };
}
// the line's direction at each point (x 1024 for the whole step between its neighbours: tx, ty) and the step's length, 1/8 px
void ivSeg(P8 a, P8 b, int w8) {  // a piece of the line, a little longer at both ends: no seam where two meet
  const int ex = (b.x - a.x) * 3 / 8, ey = (b.y - a.y) * 3 / 8;
  edge8({ a.x - ex, a.y - ey }, { b.x + ex, b.y + ey }, w8, { 255, 255, 255 }, 16);
}
void ivWays(const P8 *q, P8 *w, int *len) {
  for (int i = 0; i <= 60; i++) {
    const P8 a = q[i ? i - 1 : 0], b = q[i < 60 ? i + 1 : 60];
    const int dx = b.x - a.x, dy = b.y - a.y, l = ivRoot((dx * dx + dy * dy) * 16);  // x 4
    const int inv = hud::udiv(1 << 22, l < 1 ? 1 : l);                               // 2^20 / l
    w[i] = { dx * inv >> 10, dy * inv >> 10 };
    len[i] = i && i < 60 ? l : l * 2;
  }
}
void ivNear(const P8 *q) {  // for each point of the band's picture the nearest of the line
  const MtvBand &b = g_diesel ? kMtvBandD : kMtvBand;
  for (int y = 0; y < (int)b.h; y++)
    for (int x = 0; x < (int)b.w; x++) {
      int best = 1 << 30, k = 0;
      for (int i = 0; i <= 60; i++) {
        const int dx = x * 8 - q[i].x, dy = y * 8 - q[i].y, d = dx * dx + dy * dy;
        if (d < best)
          best = d, k = i;
      }
      g_ivD[y * W + x] = (u8)k;
    }
  // the figures under the straight part in one piece: all of one with the point over its middle
  for (int x = 46, x0 = -1, gap = 0; x < (int)b.w + 3; x++) {
    bool ink = false;
    for (int y = 15; y < 28 && x < (int)b.w && !ink; y++)
      ink = b.base[(y * (int)b.w + x) * 3] > 90;
    if (ink) {
      x0 = x0 < 0 ? x : x0, gap = 0;
      continue;
    }
    if (x0 < 0 || ++gap < 3)
      continue;
    const int mid = (x0 + x - gap) >> 1;
    int k = 15;
    while (k < 60 && q[k].x < mid * 8)
      k++;
    for (int y = 14; y < 30; y++)
      for (int xx = x0 - 2; xx <= x - gap + 2; xx++)
        if (xx < (int)b.w)
          g_ivD[y * W + xx] = (u8)k;
    x0 = -1, gap = 0;
  }
}
void ivRev(int t, bool low) {
  const Rgb wh = { 255, 255, 255 }, ic = { 170, 225, 255 }, m3 = { 255, 35, 45 }, gl = { 130, 190, 255 };
  const int cx = 138, cy = 82, top = g_diesel ? 6000 : 8000, y0 = low ? mtvLowY() : 20;
  extern int g_rpm;
  int idle = g_rpm > 0 ? (g_rpm > top ? top : g_rpm) : 750;
  if (t >= 3000)
    idle = g_ivRpm;  // as the screen it ends in has it
  int n = t < 1450 ? top * seaE(seaU(350, 1350, t)) >> 10 : idle + ((top - idle) * (1024 - seaE(seaU(1500, 2600, t))) >> 10);
  if (t > 1300 && t < 1500)
    n -= (t >> 5 & 1) ? 130 : 0;
  const int on = seaU(0, 350, t) >> 2, p = seaE(seaU(3300, 4300, t)), f = seaE(seaU(4300, 4850, t)) >> 2;
  // the band, lit to n, on its own
  alignas(8) static u8 band[kHudW * 64 * 4];
  const MtvBand &b = g_diesel ? kMtvBandD : kMtvBand;
  const int bh = (int)b.h > 64 ? 64 : (int)b.h;
  const int mix = seaE(seaU(3300, 3950, t)) >> 2;  // the arc gives way to the band
  if (mix)
    mtvBand(n, 0, (u32)(mix * (256 - f) >> 8));
  memcpy(band, g_hud, sizeof band);
  clear();
  alignas(8) static P8 a[61], q[61], wa[61], wq[61];
  alignas(8) static int la[61], lq[61];
  for (int i = 0; i <= 60; i++) {
    a[i] = ivBand(i);
    const int a16 = (180 - i * 3) * 16;
    P8 c = { cx * 8 + (ivSin(a16 + 90 * 16) * 552 >> 10), cy * 8 - (ivSin(a16) * 552 >> 10) };
    int w = p * 3 / 2 - i * 512 / 60;  // the left first
    w = seaE(w < 0 ? 0 : w > 1024 ? 1024 : w);
    q[i] = { c.x + ((a[i].x + 80 - c.x) * w >> 10), c.y + ((a[i].y + y0 * 8 - c.y) * w >> 10) };
  }
  if (p >= 1024) {  // straight: as it is
    for (int y = 0; y < bh; y++)
      memcpy(g_hud + (y0 + y) * W * 4, band + y * W * 4, W * 4);
  } else if (mix) {
    ivWays(a, wa, la);
    ivWays(q, wq, lq);
    alignas(8) static int st[61];
    for (int i = 0; i <= 60; i++)
      st[i] = hud::udiv(lq[i] * 256, la[i] < 1 ? 1 : la[i]);  // the step's length now / its own, x 256
    alignas(8) static u16 acc[kHudW * kHudH * 3];
    memset(acc, 0, sizeof acc);
    const int soft = 100 * (1024 - p) >> 10;
    for (int y = 0; y < bh; y++)
      for (int x = 0; x < (int)b.w; x++) {
        const u8 *s = band + (y * W + x + 10) * 4;
        if (!(s[0] | s[1] | s[2]))
          continue;
        const int k = g_ivD[y * W + x], dx = x * 8 - a[k].x, dy = y * 8 - a[k].y;
        int u = dx * wa[k].x + dy * wa[k].y, v = dy * wa[k].x - dx * wa[k].y;  // along, across: x 1024 / 8 px
        u = (u >> 5) * st[k] >> 8, v >>= 5;                                    // x 256
        for (int h = -1; h < 2; h += 2) {  // two halves a little apart along it: no gaps where it opens out
          const int uu = u + h * soft, X = q[k].x * 32 + ((uu * wq[k].x - v * wq[k].y) >> 10), Y = q[k].y * 32 + ((uu * wq[k].y + v * wq[k].x) >> 10);
          const int ix = X >> 8, iy = Y >> 8, fx = X & 255, fy = Y & 255;
          if (ix < 7 || iy < 0 || ix > 268 || iy > 147)
            continue;
          for (int j = 0; j < 4; j++) {
            const int m = (j & 1 ? fx : 256 - fx) * (j & 2 ? fy : 256 - fy) >> 9;
            u16 *o = acc + ((iy + (j >> 1)) * W + ix + (j & 1)) * 3;
            o[0] = (u16)(o[0] + (s[0] * m >> 4)), o[1] = (u16)(o[1] + (s[1] * m >> 4)), o[2] = (u16)(o[2] + (s[2] * m >> 4));
          }
        }
      }
    for (int i = 0; i < W * H; i++)
      for (int c = 0; c < 3; c++) {
        const int v = acc[i * 3 + c] >> 4;
        g_hud[i * 4 + c] = (u8)(v > 255 ? 255 : v);
      }
  }
  if (mix < 256) {
    const Rgb m1 = { 60, 180, 255 }, m2 = { 60, 72, 255 };
    const int lit = hud::udiv(n * 60, top), dim = (256 - mix) * on >> 8;
    alignas(8) static P8 in[61];
    ivWays(q, wq, lq);
    for (int i = 0; i <= 60; i++) {  // the ticks' inner ends
      const int len = i % 15 ? 36 : 72;
      in[i] = { q[i].x - (wq[i].y * len >> 10), q[i].y + (wq[i].x * len >> 10) };
    }
    for (int part = 0; part < 3; part++) {  // the scale, its lit part brighter
      layerBegin();
      for (int i = 0; i <= 60; i++) {
        if ((i > 48 ? 2 : i <= lit ? 1 : 0) != part)
          continue;
        if (i < 60)
          ivSeg(q[i], q[i + 1], 4);
        if (i % 3 == 0)
          edge8(q[i], in[i], i % 15 ? 3 : 5, wh, 16);
      }
      const int k = (part == 1 ? 235 : 118) * dim >> 8;
      layerEnd(part == 2 ? m3 : ic, k, k);
    }
    for (int h = 0; h < 3 && lit > 0; h++)  // the lit part: light with a halo
      for (int part = 0; part < 3; part++) {
        const int a0 = part == 0 ? 0 : part == 1 ? 27 : 48, b0 = part == 0 ? 27 : part == 1 ? 48 : 60;
        if (lit <= a0)
          continue;
        layerBegin();
        for (int i = a0; i < b0 && i < lit; i++)
          ivSeg(q[i], q[i + 1], 9 + (2 - h) * 16);
        const int k = (h == 0 ? 34 : h == 1 ? 58 : 230) * dim >> 8;
        layerEnd(part == 0 ? m1 : part == 1 ? m2 : m3, k, k);
      }
  }
  if (t > 3700)  // v1.7.6: the band's figures (drawn by the program now), coming in where the screen after it has them
    mtvDigits(n, 10, y0, 256, 120, 15 * 16, (u32)((seaU(3700, 4250, t) >> 2) * (256 - f) >> 8));
  if (t < 3600) {  // the needle
    const int h = hud::udiv(n * 1024, top), a16 = 180 * 16 - (h * 180 >> 6), c = ivSin(a16 + 90 * 16), s = ivSin(a16), k = (256 - (seaU(3000, 3400, t) >> 2)) * on >> 8;
    P8 n0 = { cx * 8 + (c * 272 >> 10), cy * 8 - (s * 272 >> 10) }, n1 = { cx * 8 + (c * 520 >> 10), cy * 8 - (s * 520 >> 10) };
    for (int j = 0; j < 3; j++) {
      layerBegin();
      edge8(n0, n1, j == 0 ? 26 : j == 1 ? 15 : 6, wh, 16);
      const int v = (j == 0 ? 40 : j == 1 ? 80 : 256) * k >> 8;
      layerEnd(j == 2 ? wh : Rgb{ 255, 90, 70 }, v, v);
    }
  }
  if (t < 3300) {
    const int hx = t > 1350 ? 300 : 38 + (hud::udiv(n * 1024, top) * 200 >> 10);
    const int heat = t > 1350 ? ivE((t - 1350) * 12 >> 8) * 300 >> 8 : 0;
    ivWord(kIvRev, wh, gl, 110 + heat, [&](int x, int) { return x < hx - 4 ? 256 : x > hx + 4 ? 0 : (hx + 4 - x) * 32; });
    if (t < 1600)
      ivWord(kIvRev, m3, m3, 200, [&](int x, int) { return ivG((x - hx) * 16 / 9); }, false);
    if (heat > 8)
      for (int y = 82; y < 134; y++)
        for (int x = 20; x < 257; x++)
          lightAdd(x, y, ic, (ivG((y - 107) * 13 >> 4) * ivG((x - 138) * 2 >> 4) >> 8) * heat >> 10);
  } else
    ivGone(kIvRev, seaU(3300, 3950, t), wh, gl);
  if (t < 4150)
    return;
  const int gx = -20 + (seaE(seaU(4150, 4900, t)) * 330 >> 10);  // a glint along it, the rest of the screen coming up
  ivLay([&](int x, int y, int &aa, int &g) {
    aa = f;
    g = y >= y0 && y < y0 + bh ? ivG((gx - x) * 16 / 12) : 0;
  });
}
// ---- the M stripes -----------------------------------------------------------------------------------------------------------------
void ivBar(int xt8, int yt, int xb8, int yb, int hw8, Rgb c, u32 a) {
  P8 q[4] = { { xt8 - hw8, yt * 8 }, { xt8 + hw8, yt * 8 }, { xb8 + hw8, yb * 8 }, { xb8 - hw8, yb * 8 } };
  fillQuadW(q, c, a);
}
void ivStripes(int t, int dx) {
  const Rgb wh = { 255, 255, 255 };
  alignas(8) static const Rgb kM[3] = { { 60, 180, 255 }, { 50, 60, 230 }, { 255, 35, 45 } };
  int lead = -200;
  for (int i = 0; i < 3 && t < 1500; i++) {
    int u = seaU(250 + i * 130, 1100 + i * 130, t), x = -60 + (seaE(u) * 400 >> 10);
    if (i == 2 && u > 0)
      lead = x;
    if (u <= 0 || u >= 1024)
      continue;
    for (int y = 20; y < 128; y++) {
      int e = x - ((y - 74) * 82 >> 8), d = y - 74, f = ivE((d * d >> 6) * (d * d >> 6) >> 5);
      for (int xx = e > 269 ? 269 : e; xx > 6; xx--) {
        int v = ivE((e - xx) * 59 >> 8) * f >> 8;
        if (v < 6)
          break;
        lightAdd(xx, y, kM[i], v * 190 >> 8);
      }
    }
    ivBar((x + 14) * 8, 20, (x - 21) * 8, 128, 28, mixW(kM[i], 70), 16);
  }
  if (t < 3450) {
    const bool run = t < 1400;
    ivWord(kIvM, wh, { 150, 170, 255 }, 90, [&](int x, int y) {
      int e = lead - 8 - x - ((y - 74) * 82 >> 8);
      return !run ? 256 : e <= -6 ? 0 : e >= 6 ? 256 : (e + 6) * 21;
    });
    if (run)
      ivWord(kIvM, kM[2], kM[2], 100, [&](int x, int y) { return ivG(lead - 14 - x - ((y - 74) * 82 >> 8)) * 150 >> 8; }, false);
    if (t > 1900 && t < 2700) {
      const int gx = 20 + (seaU(1900, 2700, t) >> 2);
      ivWord(kIvM, wh, wh, 330, [&](int x, int y) { return ivG((x + ((y - 74) * 82 >> 8) - gx) * 16 / 9); }, false);
    }
  } else
    ivGone(kIvM, seaU(3450, 3950, t), wh, { 150, 170, 255 });
  // the small mark beside it, then the three beams
  const int fo = 256 - (seaE(seaU(4600, 5100, t)) >> 2);
  const bool wide = g_mbBar > 1 && !g_mHz;
  for (int i = 0; i < 3; i++) {
    const int o = (2 - i) * 100, up = seaU(1300 + i * 120, 1750 + i * 120, t), p = seaE(seaU(3250 + o, 4150 + o, t));
    if (up <= 0 || fo <= 0)
      continue;
    const int u3 = 1024 - ((1024 - up) * (1024 - up) >> 10);
    const int mid = !wide ? (dx ? 152 : 138) + (i - 1) * (dx ? 56 : 72) : (dx ? (g_mbBar == 3 ? 152 : 154) : 138) + (i - 1) * (g_mbBar == 3 ? 33 : dx ? 46 : 56);
    const int mh = kIvMX.foot - kIvMX.top + 4, bx0 = 150 + i * 62 - mh, tx0 = bx0 + (u3 * mh * 77 >> 15), by0 = (kIvMX.foot + 2) * 8, ty0 = by0 - (u3 * mh * 8 >> 10);
    int bx1 = mid * 8 - 125, tx1 = mid * 8 + 138, by1 = 83 * 8, ty1 = 5 * 8;
    int hz = 0, le = 0, ri = 0;  // le, ri: how much lower its left / right end is (the curve's slope)
    if (g_mHz) {  // v2.1: they lie down as the gauge's three parts
      const int w3 = (mhX1() - mhX0()) * 8 * 21846 >> 16, h = g_mhShape == 2 ? 34 : 12;
      bx1 = tx1 = mhX0() * 8 + w3 * i + w3 / 2, hz = w3 / 2 - 8;
      by1 = (g_mhShape == 2 ? 79 : g_mhShape == 1 ? 82 : i == 1 ? 63 : 76) * 8 + h, ty1 = by1 - h * 2;
      if (!g_mhShape && i != 1)
        le = i ? -90 : 90, ri = -le;
      le = le * p >> 10, ri = ri * p >> 10;
      tx1 += g_mhShape == 2 ? 17 : 0, bx1 -= g_mhShape == 2 ? 17 : 0;
    }
    const int bx = bx0 + ((bx1 - bx0) * p >> 10), tx = tx0 + ((tx1 - tx0) * p >> 10), by = by0 + ((by1 - by0) * p >> 10), ty = ty0 + ((ty1 - ty0) * p >> 10);
    const int hw1 = hz ? hz : wide ? 112 : g_mbBar ? 34 : 14, hw = 22 + ((hw1 - 22) * p >> 10);
    if (p > 0 && !g_mHz) {  // its light on both sides, falling off
      const int y0 = ty >> 3, y1 = by >> 3, st = hud::udiv(65536, y1 - y0 < 1 ? 1 : y1 - y0), kl = p * fo >> 10;
      for (int y = y0; y < y1; y++) {
        const int xc = tx + ivMul((bx - tx) * (y - y0), st), fy = y - y0 < 8 ? (y - y0) * 32 : y1 - y < 8 ? (y1 - y) * 32 : 256;
        for (int x = (xc - hw >> 3) - 34; x <= (xc + hw >> 3) + 34; x++) {
          int d = x * 8 + 4 - xc;
          d = (d < 0 ? -d : d) - hw;
          int v = (ivE(d * 40 >> 8) * 90 + ivE(d * 29 >> 7) * 110) >> 8;
          lightAdd(x, y, kM[i], (v * fy >> 8) * kl >> 8);
        }
      }
    }
    P8 q[4] = { { tx - hw, ty + le }, { tx + hw, ty + ri }, { bx + hw, by + ri }, { bx - hw, by + le } };
    layerBegin();
    fillQuadW(q, wh, 16);
    layerEnd(wide ? kM[i] : mixW(kM[i], p * 110 >> 10), fo, fo);
  }
  int h = ivHump(4150, 4750, t);
  if (h && !g_mHz)
    for (int x = 7; x < 270; x++)
      lightAdd(x, 86, wh, (ivG((x - 138) * 37 >> 8) * h >> 8) * 150 >> 8);
  if (t < 4400)
    return;
  const int a1 = seaE(seaU(4550, 5050, t)) >> 2, a2 = seaE(seaU(4400, 4800, t)) >> 2;
  ivLay([&](int x, int y, int &a, int &g) {
    int d = (150 * a2 >> 8) - (x < 138 ? 138 - x : x - 138);
    a = y < 91 ? a1 : d <= -8 ? 0 : a2 * (d >= 8 ? 256 : (d + 8) * 16) >> 8;
    g = 0;
  });
}
const u32 kIvMs = 5200;
void dvIntro(u32 &seq, const State &st, const Info &in);  // v1.8
void playIntro(u32 &seq, const State &st, const Info &in) {
  if (g_dvOn) {
    if (!(st.have && st.known))
      dvIntro(seq, st, in);
    return;
  }
  for (int i = 1; i < 256; i++)
    g_ivInv[i] = hud::udiv(65536, i);
  const bool route = st.have && st.known;
  const int dx = route ? 0 : carShift(in), rb = g_roadBottom;
  // the drawings' own headlights (1/8 px): the middle between the two eyes of each, how far apart they are (z: 21 px at 256), their slant
  int lx = g_closeOn ? 553 : 744, rx = g_closeOn ? 1663 : 1472, ly = g_closeOn ? 573 : 390, z1 = g_closeOn ? 164 : 107, sh = 26;
  lx += dx * 8, rx += dx * 8;
  if (route)  // the way opens from the lamps low at the sides
    lx = 60 * 8, rx = 217 * 8, ly = 104 * 8, z1 = 160, sh = 0;
  const int which = g_mtv ? 1 : g_mbLight ? 2 : 0;
  g_roadBottom = kSafeBottom;
  g_ivX = which == 1 ? &kIvRevX : which == 2 ? &kIvMX : &kIvLampX;
  if (which == 1) {
    alignas(8) static P8 q[61];
    for (int i = 0; i <= 60; i++)
      q[i] = ivBand(i);
    ivNear(q);
  }
  u32 t0 = nowMs(), t = 0, look = 0, worst = 0, sum = 0;
  int shown = 0;
  const char *stop = 0;
  bool ok = true, to = false;
  while (ok && t < kIvMs) {
    if (t >= look) {
      look = t + 200;
      if ((stop = seaStop(nowMs(), false)))
        break;
    }
    const u32 f0 = nowMs();
    if (!to && t >= 3000) {  // while the word stands still
      ivTarget(st, in, f0);
      if (!which)
        ivFar(lx >> 3, rx >> 3, ly >> 3);
      to = true;
    }
    clear();
    if (which == 1)
      ivRev((int)t, g_mtvBottom);
    else if (which == 2)
      ivStripes((int)t, dx);
    else
      ivLamps((int)t, lx, rx, ly, z1, sh);
    const u32 took = nowMs() - f0;
    worst = took > worst ? took : worst;
    sum += took;
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    const u32 all = nowMs() - f0;  // v1.7.3-test3: the post's own ~10 ms counted too (it was 50 ms a frame in the car)
    sleepMs(all < 30 ? 40 - all : 10);
    shown++;
    t = nowMs() - t0;
  }
  g_roadBottom = rb;
  g_layerOn = false;
  if (to && !stop && g_closeOn && !g_closeRear)
    g_closeFlashT = nowMs();  // the close-up's headlights flash, as when it came near
  else if (!to || stop)
    g_closeK = 0, g_closeT = 0;
  alignas(8) char b[200];
  snprintf(b, sizeof b, "nexthud: the opening (%s): %d frames, %u ms each, %u at most%s%s", which == 1 ? "rev counter" : which == 2 ? "M stripes" : "headlights",
           shown, shown ? (u32)hud::udiv((int)sum, shown) : 0u, worst, !ok ? " (a post refused: stopped)" : stop ? ", ended early: " : "", ok && stop ? stop : "");
  logLine(b);
}
