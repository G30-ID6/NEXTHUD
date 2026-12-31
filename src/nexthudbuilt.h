// v1.8-test37 (the driver chose them from pictures): what is built about the road in the drive view: a tunnel as a vault with a line of light
// at both sides, a bridge's concrete parapets, the bridge over our road with its pillars and shadow, the signs before a turn. From the map's
// levels (nexthudmap.h: MpRoad::ly); a tunnel also without the map (dvPlaceDraw). Integers only, no division by a variable but hud::udiv
P8 bpP(int x, int z, int h) {  // h over the road, 1/256 m
  P8 a = dvP(x, z);
  const int d = z + g_dvD0 < 300 ? 300 : z + g_dvD0;
  a.y -= (int)hud::udiv((u32)(h < 0 ? 0 : h) * (u32)g_dvF, (u32)d);
  return a;
}
Rgb bpC(Rgb c, int z) {  // darker into the distance
  const int k = z < 2500 ? 256 : z > 11000 ? 0 : ((11000 - z) >> 2) * 256 / 2125;
  return Rgb{ (u8)(c.r * k >> 8), (u8)(c.g * k >> 8), (u8)(c.b * k >> 8) };
}
alignas(8) int g_bpA = 256;      // of 256: all of it, coming or going
alignas(8) bool g_bpLite = false;  // it took long here: without the soft lights
// a convex polygon over the picture, a of 256; softer at the picture's sides and foot as the road is
void bpMix(const P8 *p, int n, Rgb c, int a) {
  a = a > 256 ? g_bpA : a * g_bpA >> 8;
  if (a <= 2)
    return;
  alignas(8) static int le[148], ri[148];
  int lo = p[0].y, hi = p[0].y;
  for (int i = 1; i < n; i++)
    lo = p[i].y < lo ? p[i].y : lo, hi = p[i].y > hi ? p[i].y : hi;
  int y0 = (lo + 3) >> 3, y1 = (hi + 3) >> 3;  // the rows whose middle lies in it
  y0 = y0 < 0 ? 0 : y0, y1 = y1 > 148 ? 148 : y1;
  if (y0 >= y1)
    return;
  for (int y = y0; y < y1; y++)
    le[y] = 0x7fffffff, ri[y] = -0x7fffffff;
  for (int i = 0; i < n; i++) {
    P8 q = p[i], w = p[i + 1 < n ? i + 1 : 0];
    if (q.y == w.y)
      continue;
    if (q.y > w.y) {
      const P8 t = q;
      q = w, w = t;
    }
    int f = (q.y + 3) >> 3, e = (w.y + 3) >> 3;
    f = f < y0 ? y0 : f, e = e > y1 ? y1 : e;
    if (f >= e)
      continue;
    int dx = w.x - q.x;
    dx = dx > 60000 ? 60000 : dx < -60000 ? -60000 : dx;
    int sl = (int)hud::udiv((u32)(dx < 0 ? -dx : dx) << 8, (u32)(w.y - q.y));  // 1/8 px x 256 a 1/8 row
    sl = dx < 0 ? -sl : sl;
    long long x = (long long)q.x * 256 + (long long)sl * (f * 8 + 4 - q.y);
    for (int y = f; y < e; y++, x += sl * 8) {
      const int v = (int)(x >> 3);  // px x 256
      le[y] = v < le[y] ? v : le[y], ri[y] = v > ri[y] ? v : ri[y];
    }
  }
  const u32 rb = (u32)c.b | (u32)c.r << 16, gg = (u32)c.g << 8;
  for (int y = y0; y < y1; y++) {
    const int l = le[y] < 7 * 256 ? 7 * 256 : le[y], r = ri[y] > 270 * 256 ? 270 * 256 : ri[y];
    if (r <= l)
      continue;
    const int ka = y > 136 ? a * (148 - y) / 12 : a;
    MpPx *w = (MpPx *)(g_hud + y * W * 4);
    for (int x = l >> 8, e = (r + 255) >> 8; x < e; x++) {
      int k = ka;
      if (x * 256 < l)
        k = k * (x * 256 + 256 - l) >> 8;
      if (x * 256 + 256 > r)
        k = k * (r - x * 256) >> 8;
      const int s = x < 138 ? x : 276 - x;
      if (s < 30)
        k = k * ((s - 6) * 11 > 256 ? 256 : (s - 6) * 11) >> 8;
      if (k <= 0)
        continue;
      const u32 o = w[x], m = (u32)(256 - k);
      w[x] = ((((o & 0xff00ff) * m + rb * (u32)k) >> 8) & 0xff00ff) | ((((o & 0xff00) * m + gg * (u32)k) >> 8) & 0xff00);
    }
  }
}
// ---- the tunnel --------------------------------------------------------------------------------------------------------------------
struct BpSec {
  int xl, zl, xr, zr, s;  // the walls' feet; its place along the way
  bool in, ok;
  bool flat;        // an underpass: square, not round
  int h;            // its walls' height here (1/256 m), 0 none
};
struct BpArc {
  P8 p[17];
  int z;
};
void bpArc(const BpSec &q, int top, int out, BpArc &a, bool flat = false) {  // foot, wall, round, wall, foot; out: larger by
  const int cx = (q.xl + q.xr) / 2, cz = (q.zl + q.zr) / 2, hx = (q.xl - q.xr) / 2, hz = (q.zl - q.zr) / 2, o = hx < 0 ? -out : out, base = 480;
  a.z = cz;
  for (int i = 0; i < 17; i++) {
    int k = 1024, h = 0;
    if (i > 0 && i < 16) {
      const int an = (i - 1) * 180 / 14;
      k = hud::isin(an + 90), h = base + ((top + out - base) * hud::isin(an) >> 10);
      if (flat)  // up to the corner, straight over
        k = i == 1 ? 1024 : i == 15 ? -1024 : 1024 - (i - 2) * 2048 / 12, h = i == 1 || i == 15 ? (top + out) / 2 : top + out;
    } else if (i)
      k = -1024;
    a.p[i] = bpP(cx + ((hx + o) * k >> 10), cz + (hz * k >> 10), h);
  }
}
P8 bpOn(P8 a, P8 b, int k) {  // from a to b, k of 256
  P8 r;
  r.x = a.x + ((b.x - a.x) * k >> 8), r.y = a.y + ((b.y - a.y) * k >> 8);
  return r;
}
Rgb bpLight() {  // the thin lines of light on what is built: the way's colour, paler
  const Rgb b = lk().band;
  return Rgb{ (u8)((b.r + 2 * 225) / 3), (u8)((b.g + 2 * 235) / 3), (u8)((b.b + 2 * 248) / 3) };
}
// v2.0-test17: seen from above as the camera now does (the vault until then hid the road and broke up at its edge): no roof; two low walls of dark
// glass with one line of light each, thin ribs over the road, a clearer one where it begins and ends
void bpVault(const BpSec *q, int n) {  // q: from far to near
  alignas(8) static BpArc A, C;
  const Rgb li = bpLight();
  bool have = false, was = false;
  int bn = 0;
  for (int i = 0; i < n; i++) {
    const BpSec &c = q[i];
    if (!c.ok) {
      have = false;
      continue;
    }
    if ((c.zl + c.zr) / 2 + g_dvD0 < 420)
      break;
    const int z = (c.zl + c.zr) / 2 < 0 ? 0 : (c.zl + c.zr) / 2;
    if (have && (c.h > 0 || q[bn].h > 0)) {
      const BpSec &b = q[bn];
      const int wh = c.h, wb = b.h;
      for (int e = 0; e < 2; e++) {
        const int x0 = e ? c.xr : c.xl, z0 = e ? c.zr : c.zl, x1 = e ? b.xr : b.xl, z1 = e ? b.zr : b.zl, in = e ? -1 : 1;
        for (int w = 1; w < 4 && !g_bpLite; w++) {  // its light on the road
          const P8 g[4] = { bpP(x0, z0, 0), bpP(x0 + in * w * 170, z0, 0), bpP(x1 + in * w * 170, z1, 0), bpP(x1, z1, 0) };
          bpMix(g, 4, bpC(li, z), 16);
        }
        const P8 w1[4] = { bpP(x0, z0, 0), bpP(x1, z1, 0), bpP(x1, z1, wb / 2), bpP(x0, z0, wh / 2) }, w2[4] = { w1[3], w1[2], bpP(x1, z1, wb), bpP(x0, z0, wh) };
        bpMix(w1, 4, bpC(Rgb{ 20, 26, 36 }, z), 225), bpMix(w2, 4, bpC(Rgb{ 34, 44, 60 }, z), 225);
        if (!g_bpLite) {
          const P8 g[4] = { bpP(x0, z0, wh - 130), bpP(x1, z1, wb - 130), bpP(x1, z1, wb + 170), bpP(x0, z0, wh + 170) };
          bpMix(g, 4, bpC(li, z), 34);
        }
        const P8 l[4] = { bpP(x0, z0, wh - 6), bpP(x1, z1, wb - 6), bpP(x1, z1, wb + 46), bpP(x0, z0, wh + 46) };
        bpMix(l, 4, bpC(li, z), 256);
      }
    }
    // the ribs: every 16 m; where it begins and ends
    const bool edge = have && c.in != was;
    if (edge || (c.in && have && !(c.s >> 10 & 3))) {
      const int near = z > 2600 ? 256 : z < 900 ? 0 : (z - 900) * 256 / 1700, a = (edge ? 230 : 120) * near >> 8;
      if (a > 6) {
        const bool fl = c.flat || (edge && q[bn].flat);
        const int tp = fl ? 960 : 1180;
        bpArc(c, tp, 0, A, fl), bpArc(c, tp, edge ? (fl ? 200 : 70) : 38, C, fl);  // an underpass: the slab's edge over the way in
        for (int j = 0; j < 16; j++) {
          const P8 k[4] = { A.p[j], A.p[j + 1], C.p[j + 1], C.p[j] };
          bpMix(k, 4, bpC(li, z), a);
        }
      }
    }
    was = c.in, have = true, bn = i;
  }
}
// without the map: a straight one about the drawn lane; floor: its road, before the lane's lines
void bpPlain(bool floor) {
  alignas(8) static BpSec q[24];
  if (floor) {
    for (int i = 9; i >= 0; i--) {
      const int z0 = i * 1000 - 1500, z1 = z0 + 1010;
      const P8 f[4] = { bpP(-1500, z0, 0), bpP(1500, z0, 0), bpP(1500, z1, 0), bpP(-1500, z1, 0) };
      bpMix(f, 4, bpC(lk().road, z0 < 0 ? 0 : z0), 256);
    }
    return;
  }
  const int go = g_dvDist & 2047;  // round after 16 m: the pieces and the joints pass by
  for (int i = 0; i < 24; i++) {
    const int z = (17 - i) * 512 - go;
    q[i] = BpSec{ -1500, z, 1500, z, (17 - i) << 10, true, true, false, 560 };
  }
  bpVault(q, 24);
}
// ---- on the map --------------------------------------------------------------------------------------------------------------------
// is it surely the tunnel? Beside many underpasses the road on the ground runs along: the GPS cannot tell them apart. Then only once it is gone
alignas(8) bool g_tunSure = false, g_tunRun = false;  // sure: no fix in it; run: the way goes on by the speed alone
bool bpBeside(int i) {  // a road on the ground along the tunnel i, within 25 m
  struct Kept { int ty, tx, x, y; bool on; };
  alignas(8) static Kept c[8];
  alignas(8) static int at = 0;
  const MpRoad &r = g_mpR[i];
  for (int k = 0; k < 8; k++)
    if (c[k].ty == g_mpTy + 1 && c[k].tx == g_mpTx && c[k].x == r.x0 && c[k].y == r.y0)
      return c[k].on;
  bool on = false;
  const int m = r.first + (r.np - 1) / 2, x = (g_mpX[m] + g_mpX[m + 1]) / 2, y = (g_mpY[m] + g_mpY[m + 1]) / 2;
  int ux, uy;
  mpUnit(g_mpX[m + 1] - g_mpX[m], g_mpY[m + 1] - g_mpY[m], ux, uy);
  for (int j = 0; j < g_mpNr && !on; j++) {
    const MpRoad &q = g_mpR[j];
    if (q.ly < 0 || q.c == 7 || x < q.x0 - 6400 || x > q.x1 + 6400 || y < q.y0 - 6400 || y > q.y1 + 6400)
      continue;
    for (int p = q.first; p + 1 < q.first + q.np && !on; p++) {
      int vx, vy;
      const int dx = g_mpX[p + 1] - g_mpX[p], dy = g_mpY[p + 1] - g_mpY[p], l = mpLen(dx, dy);
      if (l < 64)
        continue;
      mpUnit(dx, dy, vx, vy);
      const int cs = (ux * vx + uy * vy) >> 12, px = (x - g_mpX[p]) >> 4, py = (y - g_mpY[p]) >> 4;
      const int t = (px * vx + py * vy) >> 8, o = (px * vy - py * vx) >> 8;
      on = (cs > 3700 || cs < -3700) && t > -1280 && t < l + 1280 && o < 6400 && o > -6400;
    }
  }
  c[at] = Kept{ g_mpTy + 1, g_mpTx, r.x0, r.y0, on };
  at = (at + 1) & 7;
  return on;
}
alignas(8) u32 g_tgT = 0;  // when it was last told: none without a route
alignas(8) u32 g_ugT = 0;  // v2.0-test18: the guidance names an underpass: into it, seen before the GPS goes
bool bpTunnel(int i) { return g_mpR[i].ly < 0 && (g_tunSure || (g_ugT && g_tgT) || !bpBeside(i)); }
bool bpAt(int s, BpSec &q, int &x, int &y, int &nx, int &ny, int &road) {
  const int k = mpAt(s);
  q.ok = false;
  if (k + 1 >= g_mpNv)
    return false;
  const MpV &v = g_mpV[k + 1];
  const int h = mpHalf(g_mpR[v.r]) + 110;
  road = v.r;
  mpOurs(s, x, y), mpAcross(s, nx, ny);
  const int a = -h - v.lat, b = h - v.lat;
  mpTo(x + (a * nx >> 12), y + (a * ny >> 12), q.xl, q.zl), mpTo(x + (b * nx >> 12), y + (b * ny >> 12), q.xr, q.zr);
  q.s = s, q.in = false, q.ok = true, q.flat = false, q.h = 0;
  return true;
}
// over ours: where the roads of a higher level cross it. shade: only their shadow on the road, under the lines' light and the cars
struct BpX {
  int s, x, y, ux, uy, h, nx, ny;
};
alignas(8) BpX g_bpX[8];
alignas(8) int g_bpXn = 0;
void bpFind() {
  g_bpXn = 0;
  if (g_mpNv < 2)
    return;
  const int k0 = mpAt(g_mpS), ly = g_mpR[g_mpV[k0 + 1].r].ly;
  if (ly < 0)
    return;
  alignas(8) static short near[64];
  int n = 0;
  const int cx = g_mpW.x + (g_mpW.hx * 12000 >> 12), cy = g_mpW.y + (g_mpW.hy * 12000 >> 12);
  for (int i = 0; i < g_mpNr && n < 64; i++) {
    const MpRoad &r = g_mpR[i];
    if (r.ly <= ly || (r.c > 4 && r.c != 8) || r.x0 > cx + 16000 || r.x1 < cx - 16000 || r.y0 > cy + 16000 || r.y1 < cy - 16000)
      continue;
    bool own = false;
    for (int k = k0; k < g_mpNv && !own; k++)
      own = g_mpV[k].r == i;
    if (!own)
      near[n++] = (short)i;
  }
  if (!n)
    return;
  int ax, ay, bx, by;
  mpOurs(g_mpS - 2048, ax, ay);
  for (int s = g_mpS - 2048; s < g_mpS + 24576; s += 512, ax = bx, ay = by) {
    mpOurs(s + 512, bx, by);
    const int ex = bx - ax, ey = by - ay;
    for (int i = 0; i < n; i++) {
      const MpRoad &r = g_mpR[near[i]];
      if (r.x0 > ax + 1024 || r.x1 < ax - 1024 || r.y0 > ay + 1024 || r.y1 < ay - 1024)
        continue;
      for (int p = r.first; p + 1 < r.first + r.np && g_bpXn < 8; p++) {
        const int wx = (g_mpX[p] - ax) >> 4, wy = (g_mpY[p] - ay) >> 4, dx = (g_mpX[p + 1] - g_mpX[p]) >> 4, dy = (g_mpY[p + 1] - g_mpY[p]) >> 4;
        if (wx > 16000 || wx < -16000 || wy > 16000 || wy < -16000 || dx > 16000 || dx < -16000 || dy > 16000 || dy < -16000)
          continue;
        int d = ex * dy - ey * dx, t = (wx * dy - wy * dx) * 1, u = wx * ey - wy * ex;
        if (d < 0)
          d = -d, t = -t, u = -u;
        // our piece: t x 16 of d; the road's: u of d
        if (d < 64 || t < 0 || t > (d >> 4) || u < 0 || u > d)
          continue;
        const int f = (int)hud::udiv((u32)t << 10, (u32)(d >> 4));
        BpX c;
        c.s = s + (f >> 1), c.x = ax + (ex * f >> 10), c.y = ay + (ey * f >> 10), c.h = mpHalf(r) + 200;
        mpUnit(dx, dy, c.ux, c.uy), mpUnit(ex, ey, c.nx, c.ny);
        const int sn = (c.nx * c.uy - c.ny * c.ux) >> 12;
        if (sn < 1600 && sn > -1600)  // along ours rather than across
          continue;
        g_bpX[g_bpXn++] = c;
      }
    }
  }
}
void bpOver(bool shade) {
  const int H = (int)hud::udiv((u32)g_dvNum, (u32)g_dvF), hb = H * 58 / 100, ht = H * 70 / 100;
  for (int i = g_bpXn - 1; i >= 0; i--) {
    const BpX &c = g_bpX[i];
    int px = c.uy, py = -c.ux;  // across the bridge, towards us
    if (px * g_mpW.hx + py * g_mpW.hy > 0)
      px = -px, py = -py;
    int mx, mz;
    mpTo(c.x, c.y, mx, mz);
    const int d = mz + g_dvD0 < 600 ? 600 : mz + g_dvD0;
    int cs = (c.ux * g_mpW.hy - c.uy * g_mpW.hx) >> 12;
    cs = cs < 0 ? -cs : cs;
    cs = cs < 1400 ? 1400 : cs;
    int L = (int)hud::udiv((u32)(d * 4 / 5 + 900) << 12, (u32)cs) + (shade ? 0 : 300);
    {  // v2.0-test17: not across the whole picture (it ran under the letters): our road and 3 m on either side
      const MpV &v0 = g_mpV[mpAt(c.s) + 1];
      const int over = (int)hud::udiv((u32)(mpHalf(g_mpR[v0.r]) + (v0.lat < 0 ? -v0.lat : v0.lat) + 1000) << 12, (u32)cs);
      L = L > over ? over : L;
    }
    L = L > 9000 ? 9000 : L;
    int nx[2], nz[2], fx[2], fz[2];
    for (int e = 0; e < 2; e++) {
      const int o = e ? L : -L, x0 = c.x + (c.ux * o >> 12), y0 = c.y + (c.uy * o >> 12);
      mpTo(x0 + (px * c.h >> 12), y0 + (py * c.h >> 12), nx[e], nz[e]), mpTo(x0 - (px * c.h >> 12), y0 - (py * c.h >> 12), fx[e], fz[e]);
    }
    const int z = (nz[0] + nz[1]) / 2, zf = (fz[0] + fz[1]) / 2, zz = z < 0 ? 0 : z;
    if (shade) {
      if (zf + g_dvD0 < 420)
        continue;
      const P8 p[4] = { bpP(nx[0], nz[0], 0), bpP(nx[1], nz[1], 0), bpP(fx[1], fz[1], 0), bpP(fx[0], fz[0], 0) };
      bpMix(p, 4, Rgb{ 0, 0, 0 }, 110);
      continue;
    }
    const int fa = zf > 2600 ? 256 : zf < 500 ? 0 : (zf - 500) * 256 / 2100;
    if (fa <= 0)
      continue;
    // the pillars beside our road
    const MpV &v = g_mpV[mpAt(c.s) + 1];
    const int w = mpHalf(g_mpR[v.r]) + 700;
    int ax, ay;
    mpAcross(c.s, ax, ay);
    const int al = (c.ux * ax + c.uy * ay) >> 12, m = al < 0 ? (al > -1500 ? 1500 : -al) : al < 1500 ? 1500 : al;
    for (int far = 1; far >= 0; far--)
      for (int e = -1; e <= 1; e += 2) {
        const int a = e * w - v.lat, q = (int)hud::udiv((u32)(a < 0 ? -a : a) << 12, (u32)m), o = (a < 0) != (al < 0) ? -q : q, g = (far ? -c.h : c.h) * 6 / 10;
        int vx, vz;
        mpTo(c.x + (c.ux * o >> 12) + (px * g >> 12), c.y + (c.uy * o >> 12) + (py * g >> 12), vx, vz);
        if (vz < 60)
          continue;
        const int k = vz > 1100 ? 256 : (vz - 60) * 256 / 1040;
        const P8 a1[4] = { bpP(vx - 100, vz, 0), bpP(vx + 45, vz, 0), bpP(vx + 45, vz, hb), bpP(vx - 100, vz, hb) };
        const P8 a2[4] = { bpP(vx + 45, vz, 0), bpP(vx + 100, vz + 50, 0), bpP(vx + 100, vz + 50, hb), bpP(vx + 45, vz, hb) };
        bpMix(a1, 4, bpC(Rgb{ 52, 64, 84 }, vz), k * 5 >> 3), bpMix(a2, 4, bpC(Rgb{ 30, 38, 52 }, vz), k * 5 >> 3);
      }
    const P8 un[4] = { bpP(nx[0], nz[0], hb), bpP(nx[1], nz[1], hb), bpP(fx[1], fz[1], hb), bpP(fx[0], fz[0], hb) };
    const P8 fr[4] = { un[0], un[1], bpP(nx[1], nz[1], ht), bpP(nx[0], nz[0], ht) };
    const P8 ln[4] = { un[0], un[1], bpP(nx[1], nz[1], hb + 34), bpP(nx[0], nz[0], hb + 34) };
    // v2.0-test17: a deck of dark glass, the road goes on in sight under it; a line of light along both its edges
    const P8 bk[4] = { un[3], un[2], bpP(fx[1], fz[1], hb + 26), bpP(fx[0], fz[0], hb + 26) };
    bpMix(un, 4, bpC(Rgb{ 24, 32, 46 }, zz), fa * 150 >> 8), bpMix(fr, 4, bpC(Rgb{ 36, 47, 66 }, zz), fa * 190 >> 8);
    bpMix(bk, 4, bpC(bpLight(), zz), fa * 110 >> 8), bpMix(ln, 4, bpC(bpLight(), zz), fa * 230 >> 8);
  }
}
// where another road on the bridge comes in at our side (e: 1 the right one): no parapet there
alignas(8) static short g_bpNear[48];
alignas(8) int g_bpNn = 0;
void bpMouths() {
  g_bpNn = 0;
  const int cx = g_mpW.x + (g_mpW.hx * 10000 >> 12), cy = g_mpW.y + (g_mpW.hy * 10000 >> 12);
  for (int i = 0; i < g_mpNr && g_bpNn < 48; i++) {
    const MpRoad &r = g_mpR[i];
    if (r.ly <= 0 || r.x0 > cx + 16000 || r.x1 < cx - 16000 || r.y0 > cy + 16000 || r.y1 < cy - 16000)
      continue;
    bool own = false;
    for (int k = 0; k < g_mpNv && !own; k++)
      own = g_mpV[k].r == i;
    if (!own)
      g_bpNear[g_bpNn++] = (short)i;
  }
}
bool bpMouth(int s, int e) {
  if (!g_bpNn)
    return false;
  const int k = mpAt(s);
  if (k + 1 >= g_mpNv)
    return false;
  int x, y, nx, ny;
  mpOurs(s, x, y), mpAcross(s, nx, ny);
  const MpV &v = g_mpV[k + 1];
  const int o = (e ? 1 : -1) * (mpHalf(g_mpR[v.r]) + 350) - v.lat;
  x += o * nx >> 12, y += o * ny >> 12;
  for (int i = 0; i < g_bpNn; i++) {
    const MpRoad &r = g_mpR[g_bpNear[i]];
    const int h = mpHalf(r) + 100;
    if (x < r.x0 - h || x > r.x1 + h || y < r.y0 - h || y > r.y1 + h)
      continue;
    for (int p = r.first; p + 1 < r.first + r.np; p++) {
      int ux, uy;
      const int dx = g_mpX[p + 1] - g_mpX[p], dy = g_mpY[p + 1] - g_mpY[p], l = mpLen(dx, dy);
      if (l < 2)
        continue;
      mpUnit(dx, dy, ux, uy);
      const int qx = (x - g_mpX[p]) >> 4, qy = (y - g_mpY[p]) >> 4, a = (qx * ux + qy * uy) >> 8, b = (qx * uy - qy * ux) >> 8;
      if (a > -h && a < l + h && b < h && b > -h)
        return true;
    }
  }
  return false;
}
bool bpInAt(int s) {
  const int k = mpAt(s);
  return k + 1 < g_mpNv && s >= g_mpV[0].s && bpTunnel(g_mpV[k + 1].r);
}
void bpToll(u32 now);
void bpDraw(u32 now) {  // over the finished ground, under the cars
  alignas(8) static BpSec q[40];
  alignas(8) static int al = 0;  // the tunnel: there at once when seen from far, eased when only told by the lost GPS
  alignas(8) static u32 last = 0;
  const u32 dt = now - last > 400 ? 400 : now - last;
  last = now;
  if (g_mpNv < 2)
    return;
  bool tun = false, bridge = false;
  int n = 0, x[2], y[2], nx[2], ny[2], road = 0;
  alignas(8) static u8 up[40];
  for (int s = (g_mpS + 24576) >> 11 << 11; s > g_mpS - 5200 && n < 40; s -= s > g_mpS + 12288 ? 2048 : 1024) {
    BpSec &c = q[n];
    if (bpAt(s, c, x[0], y[0], nx[0], ny[0], road))
      c.in = bpTunnel(road) || (bpInAt(s - 6400) && bpInAt(s + 6400)), up[n] = g_mpR[road].ly > 0;  // v2.0-test18: a gap in the map's tunnel (14 m on 2026-12-28): on through it
    else
      up[n] = 0;
    if (c.ok && c.in)
      c.h = 560, c.flat = g_mpR[road].ly < 0 && bpBeside(road);
    tun = tun || c.in, bridge = bridge || up[n];
    n++;
  }
  if (tun)  // v2.0-test18: an underpass: down to it and up again between walls that grow over 50 m
    for (int i = 0; i < n; i++) {
      if (!q[i].ok || q[i].in)
        continue;
      int d = 12800;
      for (int j = 0; j < n; j++)
        if (q[j].ok && q[j].in && q[j].flat) {
          const int e = q[j].s > q[i].s ? q[j].s - q[i].s : q[i].s - q[j].s;
          d = e < d ? e : d;
        }
      q[i].h = d < 12800 ? (12800 - d) * 560 / 12800 : 0;
    }
  bool here = false;  // in it from the first picture on: eased
  for (int i = 0; i < n; i++)
    here = here || (q[i].ok && q[i].in && q[i].s <= g_mpS + 1024 && q[i].s > g_mpS - 1024);
  al = !tun ? 0 : al && al < 256 ? (al + (int)dt * 5 / 8 > 256 ? 256 : al + (int)dt * 5 / 8) : al ? 256 : here ? 1 + (int)dt / 2 : 256;
  if (al > 0 && al < 256)
    g_fastUntil = now + 100;
  if (bridge)
    bpMouths();
  if (bridge)  // the parapets: concrete, 1.1 m; open where another road comes in
    for (int i = 1; i < n; i++) {
      const BpSec &a = q[i], &b = q[i - 1];
      if (!a.ok || !b.ok || !up[i] || a.zl + g_dvD0 < 420 || a.zr + g_dvD0 < 420)
        continue;
      for (int e = 0; e < 2; e++) {
        const int x0 = e ? a.xr : a.xl, z0 = e ? a.zr : a.zl, x1 = e ? b.xr : b.xl, z1 = e ? b.zr : b.zl, in = e ? -170 : 170, zm = (z0 + z1) / 2;
        if (bpMouth(a.s + 512, e) || bpMouth(a.s, e))
          continue;
        const P8 k[4] = { bpP(x0, z0, 0), bpP(x0 + in / 2, z0, 0), bpP(x1 + in / 2, z1, 0), bpP(x1, z1, 0) };
        bpMix(k, 4, bpC(bpLight(), zm), 26);
        const P8 w[4] = { k[0], k[3], bpP(x1, z1, 250), bpP(x0, z0, 250) }, c[4] = { bpP(x0, z0, 244), bpP(x1, z1, 244), bpP(x1, z1, 284), bpP(x0, z0, 284) };
        bpMix(w, 4, bpC(Rgb{ 30, 40, 56 }, zm), 215), bpMix(c, 4, bpC(bpLight(), zm), 235);
      }
    }
  if (tun)
    g_bpA = al, bpVault(q, n), g_bpA = 256;
  bpOver(false);
  bpToll(now);
}
// ---- the signs ---------------------------------------------------------------------------------------------------------------------
// the driver chose the one at the right roadside: 150 m and 50 m before a turn, with the way to go and the road's name as the iPhone tells it
alignas(8) char g_sgRoad[128], g_sgExit[16];
alignas(8) int g_sgAng = 0, g_sgRem[2] = { -1, -1 };  // 1/256 m to each
alignas(8) u32 g_sgT = 0;
const int kSgAt[2] = { 50, 150 };
// v2.0-test17 (the driver: "nothing like a junction as a sign"): an exit, an interchange, a toll gate; not a crossing nor a street turned into
bool bpHas(const char *s, const char *w) {
  for (; *s; s++) {
    u32 i = 0;
    while (w[i] && s[i] == w[i])
      i++;
    if (!w[i])
      return true;
  }
  return false;
}
void bpCut(char *s) {  // "서산IC / 서울,당진": the first part
  for (; *s; s++)
    if (s[0] == ' ' && s[1] == '/') {
      *s = 0;
      return;
    }
}
bool bpSignFor(const State &st) {
  static const char *const kNo[7] = { "교차로", "사거리", "삼거리", "오거리", "네거리", "육거리", "로터리" };
  static const char *const kYes[8] = { "IC", "JC", "나들목", "분기점", "TG", "요금소", "휴게소", "출구" };
  for (u32 i = 0; i < 7; i++)
    if (bpHas(st.road, kNo[i]))
      return false;
  if (st.exitNo[0])
    return true;
  for (u32 i = 0; i < 8; i++)
    if (bpHas(st.road, kYes[i]))
      return true;
  return false;
}
// v2.0-test18: a toll gate, as the guidance names it (the map has none): how far (1/256 m), far below 0: none
alignas(8) int g_tgRem = -100000;
void bpNamed(const State &st, bool map, u32 now) {
  alignas(8) static u32 last = 0, tT = 0;
  alignas(8) static int acc = 0;
  const u32 dt = now - last > 400 ? 400 : now - last;
  if (now - last > 3000)
    tT = 0, g_ugT = 0, g_tgRem = -100000;
  last = now, g_tgT = now | 1;
  const int v = g_carSpeed >= 0 ? g_carSpeed : 0, m = st.have ? shownM(st) : -1;
  acc += v * (int)dt * 16;
  const int go = acc / 225;
  acc -= go * 225;
  if (st.have && m >= 0 && m < 400 && bpHas(st.road, "지하차도") && !bpHas(st.road, "옆") && !bpHas(st.road, "측도") && !bpHas(st.road, "우측") && !bpHas(st.road, "좌측"))
    g_ugT = now | 1;
  else if (g_ugT && now - g_ugT > 20000)
    g_ugT = 0;
  const bool toll = map && st.have && m >= 0 && m < 500 && bpSignFor(st) && (bpHas(st.road, "TG") || bpHas(st.road, "요금소") || bpHas(st.road, "영업소"));
  if (toll) {
    const int w = m * 256 - (v * 1000 / 14), d = w - (g_tgRem - go);
    g_tgRem = g_tgRem < -5000 || !tT || d > 12800 || d < -12800 ? w : g_tgRem - go + d * (int)dt / 900;
    tT = now | 1;
  } else if (tT) {
    g_tgRem -= go;
    if (g_tgRem < -6400 || now - tT > 15000)
      tT = 0, g_tgRem = -100000;
  } else
    g_tgRem = -100000;
}
void bpToll(u32 now) {  // wider than the road: a roof of dark glass with a line of light, an island and a post at each lane's line, a light over each lane
  if (!g_tgT || (int)(now - g_tgT) > 1000 || g_tgRem < -7000 || g_tgRem > 60000 || g_mpNv < 2)
    return;
  const int s = g_mpS + g_tgRem;
  const MpV &v = g_mpV[mpAt(s) + 1];
  const MpRoad &r = g_mpR[v.r];
  const int n = (r.n < 2 ? 2 : r.n) + 2, h = n * (kLw / 2) + 260, H = 1010, T = 1420, hr = mpHalf(r);
  int x[2], y[2], nx[2], ny[2];
  const int sa[2] = { s, s + 2800 };  // its front, its back
  for (int i = 0; i < 2; i++)
    mpOurs(sa[i], x[i], y[i]), mpAcross(sa[i], nx[i], ny[i]);
  auto at = [&](int e, int o, int hg) {
    int vx, vz;
    const int a = o - v.lat;
    mpTo(x[e] + (a * nx[e] >> 12), y[e] + (a * ny[e] >> 12), vx, vz);
    return bpP(vx, vz < -1700 ? -1700 : vz, hg);
  };
  const int z = g_tgRem >> 1, zz = z < 0 ? 0 : z > 7000 ? 7000 : z, fa = z > 2200 ? 256 : z < 200 ? 0 : (z - 200) * 256 / 2000, in = z > 24000 ? (30000 - z) * 256 / 6000 : 256;
  const Rgb li = bpLight(), rd = bpC(lk().road, zz);
  for (int e = -1; e <= 1 && z > -1000; e += 2) {  // the ground of the outer lanes
    const P8 b[4] = { at(0, e * hr, 0), at(1, e * hr, 0), at(1, e * h, 0), at(0, e * h, 0) };
    bpMix(b, 4, rd, in);
  }
  if (z > -1100)
    for (int l = 0; l <= n; l++) {
      const int o = (2 * l - n) * (kLw / 2);
      const P8 t[4] = { at(0, o - 110, 120), at(0, o + 110, 120), at(1, o + 110, 120), at(1, o - 110, 120) }, f[4] = { at(0, o - 110, 0), at(0, o + 110, 0), t[1], t[0] };
      bpMix(t, 4, bpC(Rgb{ 64, 80, 106 }, zz), in), bpMix(f, 4, bpC(li, zz), in * 230 >> 8);
      if (fa > 8)
        for (int e = 1; e >= 0; e--) {
          const P8 p[4] = { at(e, o - 60, 120), at(e, o + 60, 120), at(e, o + 60, H), at(e, o - 60, H) };
          bpMix(p, 4, bpC(e ? Rgb{ 34, 44, 62 } : Rgb{ 60, 76, 102 }, zz), fa * in * 13 >> 12);
        }
    }
  if (fa > 8) {
    const int a = fa * in >> 8;
    const P8 u[4] = { at(0, -h, H), at(0, h, H), at(1, h, H), at(1, -h, H) }, f[4] = { u[0], u[1], at(0, h, T), at(0, -h, T) };
    const P8 l[4] = { at(0, -h, H - 14), at(0, h, H - 14), at(0, h, H + 40), at(0, -h, H + 40) }, g[4] = { at(0, -h, H - 130), at(0, h, H - 130), at(0, h, H), at(0, -h, H) };
    bpMix(u, 4, bpC(Rgb{ 22, 30, 44 }, zz), a * 190 >> 8), bpMix(f, 4, bpC(Rgb{ 36, 48, 70 }, zz), a * 235 >> 8), bpMix(g, 4, bpC(li, zz), a * 40 >> 8), bpMix(l, 4, bpC(li, zz), a);
    for (int k = 0; k < n; k++) {
      const int o = (2 * k + 1 - n) * (kLw / 2);
      const P8 w[4] = { at(0, o - 230, H + 130), at(0, o + 230, H + 130), at(0, o + 230, H + 290), at(0, o - 230, H + 290) };
      bpMix(w, 4, bpC(lk().band, zz), a);
    }
  }
}
void bpSignStep(const State &st, bool map, u32 now) {  // how far they are: by the way driven, eased onto what the map or the iPhone says
  bpNamed(st, map, now);
  alignas(8) static u32 last = 0, key = 0;
  alignas(8) static int acc = 0;
  const u32 dt = now - last > 400 ? 400 : now - last;
  last = now;
  if (!st.have || !st.known || !st.road[0] || st.dist < 0 || !bpSignFor(st)) {
    g_sgT = 0, key = 0;
    return;
  }
  const u32 k = strHash(strHash(2166136261u, st.road), st.exitNo) + (u32)st.angle * 77u;
  const bool fresh = k != key;
  key = k;
  const int v = g_carSpeed >= 0 ? g_carSpeed : st.speed > 0 ? st.speed / 10 : 0;
  acc += v * (int)dt * 16;
  const int go = acc / 225, m = st.dist > 3000 ? 3000 : st.dist;
  acc -= go * 225;
  const int to = map && g_mpGot && g_mpGs > g_mpS ? g_mpGs - g_mpS : m * 256;
  for (int i = 0; i < 2; i++) {
    int &r = g_sgRem[i];
    const int w = to - kSgAt[i] * 256, d = w - (r - go);
    if (fresh || d > 12800 || d < -12800)
      r = w;
    else
      r += -go + d * (int)dt / 900;
  }
  if (fresh)
    for (int i = 0; i < 2; i++)
      if (g_sgRem[i] < 2560)  // told late: not one that springs up beside the car
        g_sgRem[i] = -100000;
  copyLine(g_sgRoad, sizeof g_sgRoad, st.road), bpCut(g_sgRoad), copyLine(g_sgExit, sizeof g_sgExit, st.exitNo);
  g_sgAng = st.angle, g_sgT = now | 1;
}
void bpBox(int x0, int y0, int x1, int y1, Rgb c) {  // 1/8 px
  const P8 p[4] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
  mpFill(p, 4, c);
}
// v2.0-test17: a turn's arrow of one line's width with a round bend: (cx, cy) its middle, s its size in px, a: degrees to the right (-: left)
void dvTurnArrow(int cx, int cy, int s, int a, Rgb c) {
  const int g = a < 0 ? -1 : 1, d = a * g > 170 ? 170 : a * g, t = s * 8 * 9 / 100, r = d > 120 ? s * 8 * 22 / 100 : s * 8 * 26 / 100;
  P8 p[24];
  int n = 0;
  // from the foot up, round the bend, out; put into its box afterwards
  p[n++] = { 0, s * 8 * 54 / 100 }, p[n++] = { 0, 0 };
  for (int k = 1; k <= 8; k++) {
    const int w = d * k / 8;
    p[n++] = { g * (r - (r * hud::isin(w + 90) >> 10)), -(r * hud::isin(w) >> 10) };
  }
  const int ux = g * hud::isin(d), uy = -hud::isin(d + 90), out = s * 8 * (d < 40 ? 20 : 12) / 100;
  p[n] = { p[n - 1].x + (ux * out >> 10), p[n - 1].y + (uy * out >> 10) }, n++;
  const int hl = s * 8 * 30 / 100, hw = s * 8 * 24 / 100, ex = p[n - 1].x, ey = p[n - 1].y;
  P8 h[3] = { { ex + (ux * hl >> 10), ey + (uy * hl >> 10) }, { ex - (uy * hw >> 10), ey + (ux * hw >> 10) }, { ex + (uy * hw >> 10), ey - (ux * hw >> 10) } };
  int x0 = 99999, x1 = -99999, y0 = 99999, y1 = -99999;
  auto box = [&](const P8 &q) { x0 = q.x < x0 ? q.x : x0, x1 = q.x > x1 ? q.x : x1, y0 = q.y < y0 ? q.y : y0, y1 = q.y > y1 ? q.y : y1; };
  for (int i = 0; i < n; i++)
    box(p[i]);
  for (int i = 0; i < 3; i++)
    box(h[i]);
  const int ox = cx * 8 - (x0 + x1) / 2, oy = cy * 8 - (y0 + y1) / 2;
  auto disc = [&](int x, int y, int q) {
    P8 o[12];
    for (int i = 0; i < 12; i++)
      o[i] = { x + (q * hud::isin(i * 30) >> 10), y + (q * hud::isin(i * 30 + 90) >> 10) };
    mpFill(o, 12, c);
  };
  for (int i = 0; i < n; i++)
    p[i].x += ox, p[i].y += oy;
  for (int i = 0; i + 1 < n; i++) {
    int vx, vy;
    if (mpLen(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y) < 2)
      continue;
    mpUnit((p[i + 1].x - p[i].x) * 16, (p[i + 1].y - p[i].y) * 16, vx, vy);
    const int nx = vy * t >> 12, ny = -vx * t >> 12;
    const P8 q[4] = { { p[i].x - nx, p[i].y - ny }, { p[i].x + nx, p[i].y + ny }, { p[i + 1].x + nx, p[i + 1].y + ny }, { p[i + 1].x - nx, p[i + 1].y - ny } };
    mpFill(q, 4, c), disc(p[i].x, p[i].y, t);
  }
  // the head, its corners round
  const int q = t * 5 / 8;
  P8 b[3];
  const int mx = (h[0].x + h[1].x + h[2].x) / 3 + ox, my = (h[0].y + h[1].y + h[2].y) / 3 + oy;
  for (int i = 0; i < 3; i++)
    b[i] = { mx + (h[i].x + ox - mx) * 3 / 4, my + (h[i].y + oy - my) * 3 / 4 }, disc(b[i].x, b[i].y, q);
  for (int i = 0; i < 3; i++) {
    const P8 &u = b[i], &v = b[(i + 1) % 3];
    int vx, vy;
    mpUnit((v.x - u.x) * 16, (v.y - u.y) * 16, vx, vy);
    const int nx = vy * q >> 12, ny = -vx * q >> 12;
    const P8 e[4] = { { u.x - nx, u.y - ny }, { u.x + nx, u.y + ny }, { v.x + nx, v.y + ny }, { v.x - nx, v.y - ny } };
    mpFill(e, 4, c);
  }
  mpFill(b, 3, c);
}
// v2.0-test17 (the driver: "find another way"; as Tesla shows it: coloured lines spreading from the car's side): a car beside or behind at a side:
// three waves from our car's flank, amber; red when we signal to that side
void dvWaves(u32 now) {
  alignas(8) static int e[2] = { 0, 0 };
  alignas(8) static u32 was = 0;
  const u32 dt = now - was > 200 ? 200 : now - was;
  was = now;
  const int on = dvWarnSides(now), K = g_dvK * kDvOwn >> 8;
  for (int s = 0; s < 2; s++) {
    const int to = on >> s & 1 ? 256 : 0, by = (int)dt;
    e[s] = e[s] < to ? (e[s] + by > to ? to : e[s] + by) : (e[s] - by < to ? to : e[s] - by);
    if (!e[s])
      continue;
    g_fastUntil = now + 300;
    const bool red = g_turnNow == s + 1;
    const Rgb c = red ? Rgb{ 255, 52, 44 } : Rgb{ 255, 150, 48 };
    const int g = s ? 1 : -1, cx = 138 * 8 + 4 + g * (6 * K * 8 >> 8), cy = (127 * 8) - (9 * K * 8 >> 8);
    for (int j = 0; j < 3; j++) {
      const int R = (26 + 9 * j) * K * 8 >> 8, t = (red ? 13 : 11) * K >> 8;
      const int ph = (int)(((now * (red ? 85u : 51u) >> 8) + 512 - (u32)j * 64) & 255), beat = ph < 128 ? ph : 255 - ph;  // running outwards
      const int a = (110 + beat - j * 28) * e[s] >> 8;
      P8 u{}, v{};
      for (int k = 0; k <= 10; k++) {
        const int w = 62 + k * 9, sn = hud::isin(w), cs = hud::isin(w + 90);
        const P8 p = { cx + g * ((R - t) * sn >> 10), cy - ((R - t) * cs >> 10) * 5 / 8 }, q = { cx + g * ((R + t) * sn >> 10), cy - ((R + t) * cs >> 10) * 5 / 8 };
        if (k) {
          const P8 f[4] = { u, v, q, p };
          const int m = k < 6 ? k : 11 - k;
          bpMix(f, 4, c, a * (m > 3 ? 4 : m) / 4);
        }
        u = p, v = q;
      }
    }
  }
}
void bpRound(int x0, int y0, int x1, int y1, int r, Rgb c, int a) {  // 1/8 px; its corners round
  P8 p[20];
  for (int q = 0, n = 0; q < 4; q++)
    for (int k = 0; k < 5; k++, n++) {
      const int w = q * 90 + k * 90 / 4, cx = q == 0 || q == 1 ? x1 - r : x0 + r, cy = q == 1 || q == 2 ? y1 - r : y0 + r;
      p[n] = { cx + (r * hud::isin(w) >> 10), cy - (r * hud::isin(w + 90) >> 10) };
    }
  if (a >= 256)
    mpFill(p, 20, c);
  else
    bpMix(p, 20, c, a);
}
// v2.0-test17 (the driver chose it): the sign before an exit: a card of dark glass, the way to go on a blue field
void bpCard(int x0, int y0, int w, int h, int m, int fa) {
  alignas(8) static u8 under[kHudW * 148 * 4];
  if (fa < 256)
    memcpy(under, g_hud, sizeof under);
  const int X = x0 * 8, Y = y0 * 8, X1 = X + w * 8, Y1 = Y + h * 8;
  bpRound(X - 16, Y - 16, X1 + 16, Y1 + 16, 64, Rgb{ 0, 0, 0 }, 170);  // the road dimmed about it
  bpRound(X, Y, X1, Y1, 48, Rgb{ 96, 112, 132 }, 256);
  bpRound(X + 8, Y + 8, X1 - 8, Y1 - 8, 41, Rgb{ 20, 27, 37 }, 256);
  for (int y = y0 + 1; y < y0 + h - 1; y++) {  // light from above
    const int k = (y0 + h - y) * 20 / 44;
    for (int x = x0 + 2; x < x0 + w - 2; x++) {
      u8 *q = g_hud + (y * W + x) * 4;
      const int a = k, b = k, c = k * 3 / 2;
      q[0] = (u8)(q[0] + c > 255 ? 255 : q[0] + c), q[1] = (u8)(q[1] + b > 255 ? 255 : q[1] + b), q[2] = (u8)(q[2] + a > 255 ? 255 : q[2] + a);
    }
  }
  const Rgb wh = { 250, 252, 255 };
  const int aw = h - 8;
  bpRound(X + 32, Y + 32, X + 32 + aw * 8, Y1 - 32, 36, Rgb{ 30, 104, 214 }, 256);
  dvTurnArrow(x0 + 4 + aw / 2, y0 + h / 2, aw * 76 / 100, g_sgAng, wh);
  const int was = g_tz, tx = x0 + aw + 9, tw = x0 + w - 5 - tx;
  g_tz = 16;
  const int nat = textWidth(kSmall, g_sgRoad);
  int z = 18;
  if (nat * z > tw * 16)
    z = (int)hud::udiv((u32)tw * 16u, (u32)nat);
  g_tz = z < 9 ? 9 : z;
  text(kSmall, tx, y0 + h * 29 / 100 - 15 * g_tz / 16 + 1, g_sgRoad, wh, tw);
  alignas(8) char b[40];
  if (g_sgExit[0])
    snprintf(b, sizeof b, tr("출구 %s"), g_sgExit);
  else
    snprintf(b, sizeof b, "%s", distText(m).s);
  g_tz = 14;
  text(kSmall, tx, y0 + h * 76 / 100 - 15 * g_tz / 16 + 1, b, Rgb{ 130, 190, 255 }, tw);
  g_tz = was;
  if (fa < 256)
    for (int y = y0 - 2 < 0 ? 0 : y0 - 2; y < y0 + h + 2 && y < 148; y++)
      for (int i = (y * W + (x0 - 2 < 0 ? 0 : x0 - 2)) * 4, e = (y * W + (x0 + w + 2 > W ? W : x0 + w + 2)) * 4; i < e; i++)
        g_hud[i] = (u8)((g_hud[i] * fa + under[i] * (256 - fa)) >> 8);
}
alignas(8) u32 g_sgSeen = 0;  // v2.0.2-test38: a card is there
void bpSigns(u32 now) {  // over the cars: nearer than most of them
  if (!g_sgT || (int)(now - g_sgT) > 300)
    return;
  if (g_hiJ) {  // v2.0-test17 (the driver: "hard to see, larger"): one of them, still, from 350 m on until 45 m before the turn, beside and under it
    const int m = g_hiJ >> 7, w = 108, h = 50, fa = m > 330 ? (350 - m) * 256 / 20 : m < 70 ? (m - 45) * 256 / 25 : 256;
    int y = dvP(0, g_hiJ).y / 8 + 8;
    y = y < 56 ? 56 : y > 68 ? 68 : y;
    if (fa > 0)
      g_sgSeen = now ? now : 1, bpCard(266 - w, y, w, h, g_topM > 0 && g_topM < m + 70 && g_topM > m - 70 ? g_topM : (m + 5) / 10 * 10, fa > 256 ? 256 : fa);
    return;
  }
  for (int i = 0; i < 2; i++) {
    const int rem = g_sgRem[i];
    int rx = 1850, rz = rem >> 1;
    if (rem < 0 || rem > 26000)
      continue;
    if (g_dvMap && g_mpOn && g_mpNv > 1) {
      BpSec q;
      int x, y, nx, ny, road;
      if (!bpAt(g_mpS + rem, q, x, y, nx, ny, road) || g_mpR[road].ly < 0)
        continue;
      rx = q.xr + 240, rz = q.zr;
    }
    const int rx0 = rx, rz0 = rz;
    if (rz < 100 || rz > 12400)
      continue;
    const int d = rz + g_dvD0;
    if (rz < 100 || rz > 12400)
      continue;
    const int fa = rz < 1300 ? (rz - 100) * 256 / 1200 : rz0 > 10400 ? (12400 - rz0) * 256 / 2000 : 256;
    int w = (int)hud::udiv(287u * (u32)g_dvF, (u32)d);
    const int wm = g_hiJ ? 86 : 118;  // v2.0-test15: smaller while the turn is in sight behind it
    w = w < 104 ? 104 : w > wm ? wm : w;
    const int h = w * 42 / 100, pw = (int)hud::udiv(50u * (u32)g_dvF, (u32)d) + 3;
    const P8 f = bpP(rx0, rz0, 0), c = bpP(rx0, rz0, 620);
    int x0 = c.x / 8 - w / 5;
    x0 = 266 - w;  // v2.0-test18: at the side: it stood on the way ahead
    int yb = c.y / 8, yt = yb - h;
    if (yt < 32)  // under the text at the top
      yb += 32 - yt, yt = 32;
    if (g_hiJ) {  // v2.0-test15: the turn is in sight behind it: at the picture's side, below it
      const int jz = g_hiJ;
      const int top = dvP(0, jz).y / 8 + 7, sx = 266 - w > x0 ? 266 - w : x0, by = top > yt ? top - yt : 0;
      yt += by, yb += by, x0 = sx;
    }
    const Rgb pole = bpC(Rgb{ 120, 130, 142 }, rz);
    for (int e = 0; e < 2; e++) {
      const int px = (x0 + (e ? w * 4 / 5 : w / 5)) * 8, foot = f.y > yb * 8 ? f.y : yb * 8 + 8;
      const P8 a[4] = { { px - pw, yb * 8 }, { px + pw, yb * 8 }, { px + pw, foot }, { px - pw, foot } };
      bpMix(a, 4, pole, fa);
    }
    g_sgSeen = now ? now : 1;
    bpCard(x0, yt, w, h, g_topM > 0 && g_topM < 1000 ? g_topM : kSgAt[i], fa);  // v2.0-test20: the same distance as at the top
  }
}
