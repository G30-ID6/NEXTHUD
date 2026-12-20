// v1.1 beta: the M TrackView theme (menu HUD 테마 > M TrackView). Included from nexthud.h (inside namespace nexthud), after the
// drawing helpers it uses (blend, text, banDraw, the lane marks' mk* pieces, mkDraw).
//
// - Idle: the driver's rev band (nexthudart.h kMtvBand: his unlit and lit pictures, each pixel's rpm) lit up to the engine speed with
//   a soft edge, the gear under the band's 8 at the right: D (M in manual, light blue) and the gear number in the large figures.
// - Intro: the three stripes fly in one by one with a little overshoot and a trail, a light sweeps over them, they leave to the
//   right (red first), then the band sweeps 0 -> 8 -> the engine speed.
// - Route: the road laid on the ground in perspective from the driver's asphalt strip and roundabout ring (kMtvRoad, kMtvRingR):
//   the lanes from the lane data (their count, the ones to take tinted, each lane's arrows fitted inside it, small), the junction
//   or the roundabout coming nearer with the distance, the arrow on the ground (light blue to deep blue, a white rim, a blue glow,
//   a red chevron on its head). The ground's tables (kMtvZ ...) make it free of divisions: the head unit's libc has no
//   __aeabi_idiv / uidivmod, so nothing here divides by a variable (hud::udiv where a quotient is needed once a frame).
//
// Ground units: a lane is 100. X across (right +), J along the road from the junction's (or the ring's) middle (ahead +). The camera
// sees row y at depth kMtvZ[y - 64] (650 at the bottom row 149 .. 2398 at row 64), X = (x - 172) * kMtvKx[y - 64] / 256.

alignas(8) const Rgb kMtvLight = { 110, 185, 255 }, kMtvDeep = { 40, 72, 205 }, kMtvRed = { 232, 40, 28 };
const int kMtvVx = 172, kMtvTop = 64, kMtvLane = 100;

// ---- idle: the rev band and the gear ---------------------------------------------------------------------------------------------
alignas(8) int g_mtvRpm = 0;
// the band lit to rpm (0 .. 9999), faded by a256 (0 .. 256), its top-left at (10, y0)
void mtvBand(int rpm, int y0, u32 a256) {
  const MtvBand &b = kMtvBand;
  int r8 = rpm * 131 >> 12;  // rpm / 31.25: the map's scale (32 = 1000 rpm)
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
      for (int c = 0; c < 3; c++) {
        int v = bp[dx * 3 + c] + (((int)lp[dx * 3 + c] - (int)bp[dx * 3 + c]) * al >> 8);
        v = v * (int)a256 >> 8;
        u8 &o = q[2 - c];  // BGRA
        o = (u8)(v > o ? v : o);
      }
    }
  }
}
// the gear under the band's 8, right-aligned at x 258: D (or M, light blue, in manual) and the gear's number as large; P / N alone
void mtvGear() {
  alignas(8) char l[2] = { 0, 0 }, g[2] = { 0, 0 };
  bool digit = g_gear >= '1' && g_gear <= '8';
  if (digit)
    l[0] = g_manual ? 'M' : 'D', g[0] = g_gear;
  else if (g_gear == 'D' || g_gear == 'P' || g_gear == 'N')
    l[0] = g_manual && g_gear == 'D' ? 'M' : g_gear;
  else
    return;
  int w1 = textWidth(kBig, l), w2 = g[0] ? textWidth(kBig, g) : 0;
  int x = 258 - w1 - (g[0] ? 2 + w2 : 0);
  Rgb lc = l[0] == 'M' ? kMtvLight : Rgb{ 200, 204, 212 };
  text(kBig, x, 62, l, lc);
  if (g[0])
    text(kBig, x + w1 + 2, 62, g, kWhite);
}
void mtvIdle(u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  int was = g_mtvRpm;
  g_mtvRpm += (target - g_mtvRpm) * 96 >> 8;
  if (target - g_mtvRpm < 20 && g_mtvRpm - target < 20)
    g_mtvRpm = target;
  if (g_mtvRpm != was)
    g_fastUntil = now + 200;  // 40 ms frames while the needle moves
  mtvBand(g_mtvRpm, 20, 256);
  mtvGear();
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
  // the band comes up: swept to 8000 and down to the engine speed, the gear with it
  extern int g_rpm;
  int end = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 750;
  for (int f = 0; f < 28 && ok; f++) {
    clear();
    int rpm = f < 14 ? 8000 * kMtvUp[f] / 1000 : 8000 - (8000 - end) * kMtvDown[f - 14] / 1000;
    u32 a = f < 7 ? (u32)(f + 1) * 256 / 7 : 256;
    mtvBand(rpm, 20, a);
    if (f >= 3)
      mtvGear();
    post(40);
  }
  g_mtvRpm = end;
  alignas(8) char b[80];
  snprintf(b, sizeof b, "nexthud: intro (M TrackView): %d of 77 frames%s", shown, ok ? "" : " (a post refused: stopped)");
  logLine(b);
}

// ---- route: the road on the ground ------------------------------------------------------------------------------------------------
struct MtvPx {
  int r, g, b;
};
inline MtvPx mtv565(unsigned short v) {
  return { (v >> 11) << 3 | (v >> 13), ((v >> 5) & 63) << 2 | ((v >> 9) & 3), (v & 31) << 3 | ((v >> 2) & 7) };
}
// the strip at column u (0 .. 63: 0 .. 10 glow, 11 .. 52 the road, 53 .. 63 glow), row v (any: it repeats)
inline MtvPx mtvRoadTex(int u, int v) {
  return mtv565(kMtvRoad[((v & 63) << 6) | (u & 63)]);
}
inline void mtvMax(MtvPx &c, const MtvPx &t) {
  c.r = t.r > c.r ? t.r : c.r, c.g = t.g > c.g ? t.g : c.g, c.b = t.b > c.b ? t.b : c.b;
}
// a road of width rw (its lines) at across-coordinate a (its middle 0) and along-coordinate v: the strip's texel; interior: between
// its edge lines (the glow outside them is taken as the brighter of the two). inv: 4096 * 42 / rw. False: outside its glow
inline bool mtvRoadAt(int a, int along, int rw, int inv, MtvPx &t, bool &interior) {
  int u = 11 + (((a + (rw >> 1)) * inv) >> 12);  // 42 texels between the lines
  if (u < 0 || u > 63)
    return false;
  interior = u >= 11 && u <= 52;
  t = mtvRoadTex(u, (along * inv) >> 12);
  return true;
}
// a ground point on the screen (1/8 px); false: behind the camera's nearest or past its farthest
bool mtvProj(int X, int Zc, P8 &p) {
  int k = Zc >> 3;
  if (k < 1 || k > 511)
    return false;
  p.y = kMtvRowOfZ[k];
  p.x = kMtvVx * 8 + (int)(((long long)X * kMtvFoZ[k] * 8) >> 16);
  return true;
}
// the arrow on the ground: segments (a point, its unit direction x1024, its length), a head (three corners and its edges' unit
// normals), the red chevron's two segments
struct MtvSeg {
  int ax, ay, ux, uy, len;
};
struct MtvArrow {
  MtvSeg s[48];
  int n;
  int hx[3], hy[3], nx[3], ny[3];  // the head's corners (base right, tip, base left) and inward unit normals x1024
  MtvSeg c[2];                      // the chevron
  int w;                            // the shaft's half width
  bool on;
};
alignas(8) MtvArrow g_mtvA;
alignas(8) int g_mtvAy0 = 64, g_mtvAy1 = 149;  // the arrow's rows: its colour light blue at the bottom to deep blue at the top
int mtvIsqrt(long long v) {
  if (v <= 0)
    return 0;
  long long r = 0, bit = 1LL << 40;
  while (bit > v)
    bit >>= 2;
  while (bit) {
    if (v >= r + bit)
      v -= r + bit, r = (r >> 1) + bit;
    else
      r >>= 1;
    bit >>= 2;
  }
  return (int)r;
}
void mtvSegSet(MtvSeg &s, int ax, int ay, int bx, int by) {
  int dx = bx - ax, dy = by - ay;
  int len = mtvIsqrt((long long)dx * dx + (long long)dy * dy);
  s.ax = ax, s.ay = ay, s.len = len;
  s.ux = len ? (dx < 0 ? -hud::udiv(-dx * 1024, len) : hud::udiv(dx * 1024, len)) : 0;
  s.uy = len ? (dy < 0 ? -hud::udiv(-dy * 1024, len) : hud::udiv(dy * 1024, len)) : 1024;
}
// the squared distance (units^2) from (x, y) to the segment
inline long long mtvSegD2(const MtvSeg &s, int x, int y) {
  int qx = x - s.ax, qy = y - s.ay;
  int t = (qx * s.ux + qy * s.uy) >> 10;
  if (t <= 0)
    return (long long)qx * qx + (long long)qy * qy;
  if (t >= s.len) {
    int rx = qx - (s.ux * s.len >> 10), ry = qy - (s.uy * s.len >> 10);
    return (long long)rx * rx + (long long)ry * ry;
  }
  int p = (qx * s.uy - qy * s.ux) >> 10;
  return (long long)p * p;
}
// the arrow from a path (ground points), w its half width, the head along its last direction (dx, dy x1024)
void mtvArrowSet(const int *px, const int *py, int n, int w, int dx, int dy) {
  MtvArrow &a = g_mtvA;
  a.n = 0;
  for (int i = 0; i + 1 < n && a.n < 48; i++)
    if (px[i] != px[i + 1] || py[i] != py[i + 1])
      mtvSegSet(a.s[a.n++], px[i], py[i], px[i + 1], py[i + 1]);
  a.w = w;
  int ex = px[n - 1], ey = py[n - 1];
  int hw = w * 410 >> 8, hl = w * 3;  // the head: 1.6 half widths either side, 3 half widths long (it lies flat)
  int nx = -dy, ny = dx;              // to the left of the way
  a.hx[0] = ex - (nx * hw >> 10), a.hy[0] = ey - (ny * hw >> 10);
  a.hx[1] = ex + (dx * hl >> 10), a.hy[1] = ey + (dy * hl >> 10);
  a.hx[2] = ex + (nx * hw >> 10), a.hy[2] = ey + (ny * hw >> 10);
  // inward normals of the three edges (0 -> 1, 1 -> 2, 2 -> 0)
  for (int e = 0; e < 3; e++) {
    int ax = a.hx[e], ay = a.hy[e], bx = a.hx[(e + 1) % 3], by = a.hy[(e + 1) % 3];
    MtvSeg t;
    mtvSegSet(t, ax, ay, bx, by);
    a.nx[e] = -t.uy, a.ny[e] = t.ux;  // left of the edge
    int cx = (a.hx[0] + a.hx[1] + a.hx[2]) / 3 - ax, cy = (a.hy[0] + a.hy[1] + a.hy[2]) / 3 - ay;
    if (cx * a.nx[e] + cy * a.ny[e] < 0)
      a.nx[e] = -a.nx[e], a.ny[e] = -a.ny[e];
  }
  // the chevron: from each base corner's inner half to the tip
  int c1x = ex - (nx * hw * 55 / 100 >> 10) + (dx * hl * 45 / 100 >> 10), c1y = ey - (ny * hw * 55 / 100 >> 10) + (dy * hl * 45 / 100 >> 10);
  int c2x = ex + (nx * hw * 55 / 100 >> 10) + (dx * hl * 45 / 100 >> 10), c2y = ey + (ny * hw * 55 / 100 >> 10) + (dy * hl * 45 / 100 >> 10);
  mtvSegSet(a.c[0], c1x, c1y, a.hx[1], a.hy[1]);
  mtvSegSet(a.c[1], c2x, c2y, a.hx[1], a.hy[1]);
  a.on = a.n > 0;
}
// the head: the least of the signed distances to its edges (units; >= 0 inside)
inline int mtvHeadSd(int x, int y) {
  const MtvArrow &a = g_mtvA;
  int m = 1 << 30;
  for (int e = 0; e < 3; e++) {
    int d = ((x - a.hx[e]) * a.nx[e] + (y - a.hy[e]) * a.ny[e]) >> 10;
    m = d < m ? d : m;
  }
  return m;
}

// the scene: 0 the road straight on, 1 a junction (a side road through it at bearing sideB), 2 a roundabout
struct MtvScene {
  int kind, n, rw, inv, sideB, zj;  // zj: the camera's depth of the junction / ring (J = Z - zj)
  int nb, sb[4], cb[4];             // the side roads' bearings' sine and cosine x1024 (a junction 1, a roundabout 3 or 4)
  bool take[8];
  bool lanes;                       // the lane data shown (dashes and marks)
};
const int kMtvCross = 400, kMtvRingR = 400;  // the side road's width; the ring's outer edge (radius)
// the pixel at (x, row y): the ground's colour, the road only
void mtvGround(const MtvScene &sc, int x, int y, MtvPx &c) {
  int ri = y - kMtvTop;
  int Z = kMtvZ[ri], kx = kMtvKx[ri], ik = kMtvInvKx[ri];
  int X = ((x - kMtvVx) * kx) >> 8, J = Z - sc.zj;
  c = { 0, 0, 0 };
  MtvPx t;
  bool in;
  int half = sc.rw >> 1;
  if (sc.kind == 2) {  // the roundabout: the way in, three ways out (right, ahead, left) and the exit taken, the ring over them
    if (J < 0 && mtvRoadAt(X, -J, sc.rw, sc.inv, t, in)) {
      if (in)
        c = t;
      else
        mtvMax(c, t);
    }
    const int inv2 = 4096 * 42 / 200;
    for (int k = 0; k < sc.nb; k++) {
      int sb = sc.sb[k], cb = sc.cb[k];
      int along = (X * sb + J * cb) >> 10, across = (X * cb - J * sb) >> 10;
      if (along > 0 && mtvRoadAt(across, along, 200, inv2, t, in)) {
        if (in)
          c = t;
        else
          mtvMax(c, t);
      }
    }
    long long r2 = (long long)X * X + (long long)J * J;
    if (X > -470 && X < 470 && J > -470 && J < 470) {
      int tx = 64 + (X * 469 >> 12), ty = 64 - (J * 469 >> 12);  // 46.9 texels for the 400 units of its radius
      if (tx >= 0 && tx < 128 && ty >= 0 && ty < 128) {
        MtvPx rt = mtv565(kMtvRing[ty * 128 + tx]);
        if (r2 < (long long)(kMtvRingR + 8) * (kMtvRingR + 8))
          c = rt;
        else
          mtvMax(c, rt);
      }
    }
    // the mouths: the ring's outer line cut where the roads join it
    if (r2 > (long long)(kMtvRingR - 30) * (kMtvRingR - 30) && r2 < (long long)(kMtvRingR + 60) * (kMtvRingR + 60)) {
      bool mouth = J < 0 && X > -half + 6 && X < half - 6;
      for (int k = 0; k < sc.nb && !mouth; k++) {
        int sb = sc.sb[k], cb = sc.cb[k];
        int along = (X * sb + J * cb) >> 10, across = (X * cb - J * sb) >> 10;
        mouth = along > 0 && across > -94 && across < 94;
      }
      if (mouth)
        c = { kMtvAsph[0], kMtvAsph[1], kMtvAsph[2] };
    }
  } else {
    int jn = sc.kind == 1 ? -(kMtvCross >> 1) : 1 << 30;  // our road's end: the junction's near side
    if (J < jn && mtvRoadAt(X, -J, sc.rw, sc.inv, t, in)) {
      if (in)
        c = t;
      else
        mtvMax(c, t);
    }
    if (sc.kind == 1) {
      if (J > (kMtvCross >> 1) && mtvRoadAt(X, -J, sc.rw, sc.inv, t, in)) {  // beyond the junction: dimmed (a crossroad, not a way)
        t.r = t.r * 140 >> 8, t.g = t.g * 140 >> 8, t.b = t.b * 140 >> 8;
        mtvMax(c, t);
      }
      int sb = sc.sb[0], cb = sc.cb[0];
      int along = (X * sb + J * cb) >> 10, across = (X * cb - J * sb) >> 10;
      const int invC = 4096 * 42 / kMtvCross;
      bool sin_;
      if (mtvRoadAt(across, along, kMtvCross, invC, t, sin_)) {
        if (sin_)
          c = t;
        else
          mtvMax(c, t);
        if (across > -(kMtvCross >> 1) - 10 && across < (kMtvCross >> 1) + 10 && X > -half && X < half)
          c = { kMtvAsph[0], kMtvAsph[1], kMtvAsph[2] };  // the junction itself: no line across it
      }
    }
  }
  // the lanes: dashed lines between them, the ones to take tinted, the stop line (a junction)
  int jEnd = sc.kind == 1 ? -(kMtvCross >> 1) : sc.kind == 2 ? -kMtvRingR : 1 << 30;
  if (J < jEnd - 40 && X > -half && X < half) {
    if (sc.lanes) {
      int lane = 0, xl = X + half;
      while (xl >= kMtvLane && lane < 7)
        xl -= kMtvLane, lane++;
      if (sc.take[lane]) {
        c.r = (c.r * 205 >> 8) + (kMtvLight.r * 28 >> 8), c.g = (c.g * 205 >> 8) + (kMtvLight.g * 28 >> 8),
        c.b = (c.b * 205 >> 8) + (kMtvLight.b * 28 >> 8);
      }
    }
    int g = jEnd - 60 - J;  // along, from the dashes' end
    if (g > 0 && (g % 110) < 55) {
      int hw16 = (5 * ik) >> 9;  // 2.5 units in px x16
      for (int i = 1; i < sc.n; i++) {
        int dX = X - (-half + i * kMtvLane);
        dX = dX < 0 ? -dX : dX;
        int cov = hw16 - (dX * ik >> 8) + 8;
        cov = cov < 0 ? 0 : cov > 16 ? 16 : cov;
        if (cov) {
          c.r += (150 - c.r) * cov >> 4, c.g += (156 - c.g) * cov >> 4, c.b += (168 - c.b) * cov >> 4;
        }
      }
    }
    if (sc.kind == 1 && X < 0) {  // the stop line, our half
      int dJ = J - (jEnd - 14);
      dJ = dJ < 0 ? -dJ : dJ;
      int hw16 = (9 * ik) >> 8;  // 4.5 units
      int cov = hw16 - (dJ * ik >> 8) + 8;
      cov = cov < 0 ? 0 : cov > 16 ? 16 : cov;
      if (cov)
        c.r += (200 - c.r) * cov >> 4, c.g += (204 - c.g) * cov >> 4, c.b += (212 - c.b) * cov >> 4;
    }
  }
  int f = (y - kMtvTop) * 256 / 22;  // the far end fading into the dark
  if (f < 256)
    c.r = c.r * f >> 8, c.g = c.g * f >> 8, c.b = c.b * f >> 8;
}
// the arrow over the road at (x, row y): blended into the pixel
void mtvArrowPx(int x, int y) {
  const MtvArrow &a = g_mtvA;
  int ri = y - kMtvTop;
  int Z = kMtvZ[ri], kx = kMtvKx[ri];
  int X = ((x - kMtvVx) * kx) >> 8, J = Z;  // J here: the camera's depth (the arrow's points are in camera depth)
  long long d2 = 1LL << 50;
  for (int i = 0; i < a.n; i++) {
    long long d = mtvSegD2(a.s[i], X, J);
    d2 = d < d2 ? d : d2;
  }
  int px1 = kx >> 8 > 0 ? kx >> 8 : 1;  // ~ a pixel in units (at least 1)
  (void)px1;
  int rimU = kx * 13 / 2560, glowU = kx * 4 >> 8, aa = kx >> 9;  // 1.3 px, 4 px, half a pixel (units)
  int w = a.w;
  int hsd = mtvHeadSd(X, J);  // >= 0 inside the head
  u8 *q = g_hud + (y * W + x) * 4;
  // the glow: round the shaft and the head
  int dS = mtvIsqrt(d2);
  int outS = dS - w, outH = -hsd;
  int out = outS < outH ? outS : outH;  // units outside the arrow (<= 0 inside)
  if (out > 0) {
    if (out < rimU + glowU) {
      int k = out <= rimU ? 16 : 16 - hud::udiv((out - rimU) * 16, glowU + 1);
      if (out <= rimU) {  // the rim, white, its outer half antialiased
        int cov = out < rimU - aa ? 16 : (rimU + aa - out > 0 ? hud::udiv((rimU + aa - out) * 8, aa + 1) : 0);
        cov = cov < 0 ? 0 : cov > 16 ? 16 : cov;
        Rgb rc = { 235, 242, 255 };
        blend(x, y, rc, (u32)(cov * 14 >> 4));
      } else if (k > 0) {
        Rgb gc = kMtvLight;
        blend(x, y, gc, (u32)(k * 6 >> 4));  // a soft blue glow, 0.37 at the rim
      }
    }
    return;
  }
  // inside: light blue at the bottom to deep blue up the road; the red chevron on the head
  int span = g_mtvAy1 - g_mtvAy0;
  int gr = span > 4 ? hud::udiv((g_mtvAy1 - y < 0 ? 0 : g_mtvAy1 - y) * 256, span) : 128;
  gr = gr > 256 ? 256 : gr;
  Rgb col = { (u8)(kMtvLight.r + ((kMtvDeep.r - kMtvLight.r) * gr >> 8)), (u8)(kMtvLight.g + ((kMtvDeep.g - kMtvLight.g) * gr >> 8)),
              (u8)(kMtvLight.b + ((kMtvDeep.b - kMtvLight.b) * gr >> 8)) };
  int cw = kx * 14 / 2560 + 1;  // the chevron 1.4 px either side
  long long c2 = mtvSegD2(a.c[0], X, J), c3 = mtvSegD2(a.c[1], X, J);
  c2 = c3 < c2 ? c3 : c2;
  if (hsd >= 0 && c2 <= (long long)cw * cw)
    col = kMtvRed;
  blend(x, y, col, 16);
  (void)q;
}

// the lane marks: each lane's ways (the iPhone's angles, as drawLaneMarks), small and fitted inside the lane, as paint on the road
// at camera depth zb (their bottom). Design units: a lane 40 wide (2.15 ground units each across), along stretched 1.35
const int kMtvMkPts = 40;
struct MtvMk {
  int x[kMtvMkPts], y[kMtvMkPts], n;  // a stroke (n points) or a head (3)
  bool head, hot;
};
alignas(8) MtvMk g_mtvMk[12];
alignas(8) int g_mtvMkN = 0;
MtvMk &mtvMkNew(bool head, bool hot) {
  MtvMk &m = g_mtvMk[g_mtvMkN < 11 ? g_mtvMkN++ : 11];
  m.n = 0, m.head = head, m.hot = hot;
  return m;
}
inline void mtvMkPt(MtvMk &m, int x, int y) {
  if (m.n < kMtvMkPts)
    m.x[m.n] = x, m.y[m.n] = y, m.n++;
}
void mtvWay(int way, bool hot, bool combo) {
  MtvMk &s = mtvMkNew(false, hot);
  mtvMkPt(s, 0, 0);
  if (way == 0) {
    mtvMkPt(s, 0, 76);
    MtvMk &h = mtvMkNew(true, hot);
    mtvMkPt(h, -13, 74), mtvMkPt(h, 0, 100), mtvMkPt(h, 13, 74);
  } else if (way == 1 || way == -1) {
    int sx = way, y0 = combo ? 22 : 50, r = combo ? 12 : 16;
    mtvMkPt(s, 0, y0);
    for (int t = 15; t <= 90; t += 15)
      mtvMkPt(s, sx * (r - (hud::icos(t) * r >> 10)), y0 + (hud::isin(t) * r >> 10));
    int yb = y0 + r, xb = combo ? 24 : 28;
    mtvMkPt(s, sx * xb, yb);
    MtvMk &h = mtvMkNew(true, hot);
    if (combo)
      mtvMkPt(h, sx * (xb - 2), yb + 11), mtvMkPt(h, sx * (xb + 15), yb), mtvMkPt(h, sx * (xb - 2), yb - 11);
    else
      mtvMkPt(h, sx * (xb - 2), yb + 13), mtvMkPt(h, sx * (xb + 18), yb), mtvMkPt(h, sx * (xb - 2), yb - 13);
  } else if (way == 3 || way == -3) {
    int sx = way > 0 ? 1 : -1, y0 = combo ? 26 : 48, e = combo ? 16 : 22;
    mtvMkPt(s, 0, y0), mtvMkPt(s, sx * e, y0 + e);
    int hx = sx * e, hy = y0 + e, t = combo ? 18 : 22, w = combo ? 10 : 13;
    MtvMk &h = mtvMkNew(true, hot);
    mtvMkPt(h, hx - sx * w * 7 / 10, hy + w * 7 / 10), mtvMkPt(h, hx + sx * t * 7 / 10, hy + t * 7 / 10),
        mtvMkPt(h, hx + sx * w * 7 / 10, hy - w * 7 / 10);
  } else {
    int sx = way > 0 ? 1 : -1;
    mtvMkPt(s, 0, 56);
    for (int t = 15; t <= 165; t += 15)
      mtvMkPt(s, sx * (20 - (hud::icos(t) * 20 >> 10)), 56 + (hud::isin(t) * 40 >> 10));
    mtvMkPt(s, sx * 40, 56), mtvMkPt(s, sx * 40, 34);
    MtvMk &h = mtvMkNew(true, hot);
    mtvMkPt(h, sx * 40 - 12, 32), mtvMkPt(h, sx * 40, 12), mtvMkPt(h, sx * 40 + 12, 32);
  }
}
alignas(8) Rgb g_mkCyan = { 79, 214, 234 };  // (kCyan, written out: no constructor at load) mkDraw's colour of the way to take (M TrackView: its light blue)
void mtvMarks(const State &st, const MtvScene &sc, int zb) {
  int half = sc.rw >> 1;
  for (int i = 0; i < sc.n; i++) {
    const Lane &ln = st.lanes[i];
    bool hlOnly = !ln.na && ln.hl != 1000;
    if (!ln.na && !hlOnly)
      continue;
    g_mtvMkN = 0;
    bool hasStraight = false;
    for (u32 k = 0; k < (hlOnly ? 1u : ln.na) && k < 4; k++) {
      int a = hlOnly ? ln.hl : ln.ang[k];
      hasStraight = hasStraight || (a < 20 && a > -20);
    }
    for (u32 k = 0; k < (hlOnly ? 1u : ln.na) && k < 4; k++) {
      int a = hlOnly ? ln.hl : ln.ang[k], am = a < 0 ? -a : a;
      int way = am < 20 ? 0 : am >= 150 ? (a > 0 && a < 180 ? 2 : -2) : am <= 70 ? (a < 0 ? -3 : 3) : (a < 0 ? -1 : 1);
      bool hot = sc.take[i] && (hlOnly || (ln.hl != 1000 && ln.hl == ln.ang[k]) || (ln.hl == 1000 && ln.na == 1));
      mtvWay(way, hot, hasStraight && way != 0 && way != 2 && way != -2);
    }
    // fitted inside the lane: to its middle, narrowed when wider than 32 units
    int lo = 1 << 20, hi = -(1 << 20);
    for (int m = 0; m < g_mtvMkN; m++)
      for (int j = 0; j < g_mtvMk[m].n; j++)
        lo = g_mtvMk[m].x[j] < lo ? g_mtvMk[m].x[j] : lo, hi = g_mtvMk[m].x[j] > hi ? g_mtvMk[m].x[j] : hi;
    int mid = (lo + hi) >> 1, k256 = hi - lo > 32 ? hud::udiv(32 * 256, hi - lo) : 256;
    int xc = -half + i * kMtvLane + (kMtvLane >> 1);
    // the paint: 3 units half wide at the mark's middle depth
    P8 pb;
    if (!mtvProj(xc, zb, pb))
      continue;
    int kz = zb >> 3;
    int hw = (int)(((long long)3 * 215 / 100 * kMtvFoZ[kz > 511 ? 511 : kz] * 8) >> 16);
    hw = hw * (160 + 96 * k256 / 256) >> 8;
    hw = hw < 5 ? 5 : hw;
    g_mkNp = g_mkNc = 0;
    for (int m = 0; m < g_mtvMkN; m++) {
      const MtvMk &mk = g_mtvMk[m];
      if (mk.head) {
        if (g_mkNp + 3 > 64 || g_mkNc >= 16)
          break;
        g_mkPc[g_mkNc++] = { 1, (u8)mk.hot, (u8)g_mkNp, (u8)(g_mkNp + 3) };
      } else
        mkStart(mk.hot);
      for (int j = 0; j < mk.n; j++) {
        int gx = xc + (((mk.x[j] - mid) * k256 >> 8) * 215 / 100);
        int gz = zb + mk.y[j] * 215 * 135 / 10000;
        P8 p;
        if (!mtvProj(gx, gz, p))
          p = pb;
        if (mk.head) {
          if (g_mkNp < 64)
            g_mkPt[g_mkNp++] = p;
        } else
          mkPoint(p);
      }
      if (!mk.head)
        mkEnd();
    }
    g_mkCyan = kMtvLight;
    if (sc.take[i])
      mkDraw(hw * 3, 2);
    mkDraw(hw, sc.take[i] ? 16 : 7);
    g_mkCyan = kCyan;
  }
}
// the route's road and arrow (screenRoute's text above it is drawn as for the other themes). turn: degrees (turnOf), known: a turn
// this drawing knows; take / n / lanes: the lanes as screenRoute found them; dm: the distance shown (m)
void mtvRoad(const State &st, int n, const bool *take, bool lanes, bool known, int turn, bool uturn, int dm) {
  alignas(8) static MtvScene sc;
  bool rb = st.type == 6 || st.type == 7 || (st.type >= 28 && st.type <= 46);
  sc.n = lanes ? n : 2;
  sc.lanes = lanes;
  sc.rw = sc.n * kMtvLane;
  sc.inv = hud::udiv(4096 * 42, sc.rw);
  for (int i = 0; i < 8; i++)
    sc.take[i] = lanes && i < n && take[i];
  int d = dm < 0 ? 0 : dm > 300 ? 300 : dm;
  int zj = 1210 + d * 37 / 10;
  sc.zj = zj;
  sc.nb = 0;
  if (rb) {
    sc.kind = 2;
    int a = st.angle < -180 ? -180 : st.angle > 180 ? 180 : st.angle;
    sc.sideB = a;
    alignas(8) static const int kWays[3] = { 90, 0, -90 };
    for (int k = 0; k < 3; k++)
      sc.sb[sc.nb] = hud::isin(kWays[k]), sc.cb[sc.nb++] = hud::icos(kWays[k]);
    if (a != 90 && a != 0 && a != -90)
      sc.sb[sc.nb] = hud::isin(a), sc.cb[sc.nb++] = hud::icos(a);
  } else if (known && turn && !uturn) {
    sc.kind = 1;
    sc.sideB = turn;
    sc.sb[0] = hud::isin(turn), sc.cb[0] = hud::icos(turn), sc.nb = 1;
  } else
    sc.kind = 0;
  // the arrow's path (ground X, camera depth)
  int first = -1, last = -1;
  for (int i = 0; i < sc.n; i++)
    if (sc.take[i])
      first = first < 0 ? i : first, last = i;
  int half = sc.rw >> 1;
  int ax = first < 0 ? (turn > 0 ? 50 : turn < 0 ? -50 : 0) : -half + ((first + last + 1) * kMtvLane >> 1);
  int span = first < 0 ? 1 : last - first + 1;
  int w = (48 + 42 * (span - 1)) >> 1;  // the half width
  alignas(8) static int px[64], py[64];
  int np = 0;
  g_mtvA.on = false;
  if (sc.kind == 1) {
    int t = turn, s = t > 0 ? 1 : -1, at = t < 0 ? -t : t;
    int r = 150;
    int jb = at == 90 ? (s > 0 ? -100 - r : 100 - r) : -(r * hud::isin(at) >> 10);
    px[np] = ax, py[np++] = zj - (kMtvCross >> 1) - 330;
    px[np] = ax, py[np++] = zj + jb;
    for (int k = 1; k <= 12; k++) {
      int h = at * k / 12;
      px[np] = ax + s * (r - (r * hud::icos(h) >> 10)), py[np++] = zj + jb + (r * hud::isin(h) >> 10);
    }
    int dx = s * hud::isin(at), dy = hud::icos(at);
    int run = at == 90 ? 150 : 200;  // on past the bend, the head still in sight
    px[np] = px[np - 1] + (dx * run >> 10), py[np] = py[np - 1] + (dy * run >> 10), np++;
    mtvArrowSet(px, py, np, w, dx, dy);
  } else if (sc.kind == 2) {
    int rm = kMtvRingR - 85, a = sc.sideB;
    int sweep = 180 - a;
    sweep = sweep <= 0 ? sweep + 360 : sweep;
    px[np] = ax, py[np++] = zj - kMtvRingR - 330;
    px[np] = ax, py[np++] = zj - kMtvRingR - 40;
    for (int k = 0; k <= 36 && np < 60; k++) {
      int b = 180 - sweep * k / 36;
      px[np] = rm * hud::isin(b) >> 10, py[np++] = zj + (rm * hud::icos(b) >> 10);
    }
    int dx = hud::isin(a), dy = hud::icos(a);
    px[np] = (kMtvRingR + 120) * dx >> 10, py[np] = zj + ((kMtvRingR + 120) * dy >> 10), np++;
    mtvArrowSet(px, py, np, w, dx, dy);
  } else if (known && !uturn) {  // straight on: a short arrow up its lane
    px[np] = ax, py[np++] = 1010;
    px[np] = ax, py[np++] = 1360;
    mtvArrowSet(px, py, np, w, 0, 1024);
  }
  // the road, every pixel of the ground's rows
  int yEnd = g_roadBottom < 148 ? g_roadBottom : 148;
  for (int y = kMtvTop; y <= yEnd; y++)
    for (int x = 7; x <= 269; x++) {
      MtvPx c;
      mtvGround(sc, x, y, c);
      if (c.r | c.g | c.b) {
        u8 *q = g_hud + (y * W + x) * 4;
        q[0] = (u8)(c.b > 255 ? 255 : c.b), q[1] = (u8)(c.g > 255 ? 255 : c.g), q[2] = (u8)(c.r > 255 ? 255 : c.r);
      }
    }
  // the lane marks: two sets before the junction (they come nearer with the car), clear of the arrow
  if (lanes) {
    int jEnd = sc.kind == 1 ? -(kMtvCross >> 1) : sc.kind == 2 ? -kMtvRingR : -(1 << 20);
    if (sc.kind == 0)
      mtvMarks(st, sc, 700);
    else
      for (int k = 0; k < 2; k++) {
        int zb = zj + jEnd - 720 - 700 * k;
        if (zb > 660 && zb < 2300)
          mtvMarks(st, sc, zb);
      }
  }
  // the arrow: over the rows its points reach
  if (g_mtvA.on) {
    int y0 = 149, y1 = kMtvTop;
    for (int i = 0; i < np; i++) {
      P8 p;
      if (mtvProj(px[i], py[i], p)) {
        int yy = p.y >> 3;
        y0 = yy < y0 ? yy : y0, y1 = yy > y1 ? yy : y1;
      }
    }
    g_mtvAy0 = y0, g_mtvAy1 = y1;
    y0 -= 14, y1 += 4;
    y0 = y0 < kMtvTop ? kMtvTop : y0;
    y1 = y1 > yEnd ? yEnd : y1;
    for (int y = y0; y <= y1; y++)
      for (int x = 7; x <= 269; x++)
        mtvArrowPx(x, y);
  }
}
