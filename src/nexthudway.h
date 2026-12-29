// v1.8-test13: the basic and the M light guidance on the real roads (nexthudmap.h): the way's own shape instead of a straight carpet
// with a square bend. Three pictures: the road ahead with its bends (straight on), a junction with the way's true angle, a roundabout
// with its true size and way out; the junction's other roads only as dim lines. No map, no place, the junction not found or too slow:
// the drawing as it was (drawRoad, drawArrow), the carpet's change between the two eased. Whole numbers only (no __aeabi_*div*).
// The ground's units are gp()'s; the places of the way are kept x 16.
struct WyAt {  // map place (1/256 m) -> ground: turned to our way there, sc a metre, z0 the place itself
  int ox, oy, hx, hy, sc, z0;
};
alignas(8) WyAt g_wy = {};
alignas(8) int g_wyArmN = 0, g_wyArmAt[13], g_wyArmX[160], g_wyArmY[160];  // the other roads' lines (map places)
alignas(8) u8 g_wyArmRing[13];
alignas(8) int g_wyKey = -1, g_wyTilt16 = 0, g_wyHw16 = 56 * 16, g_wyCost16 = 0;
alignas(8) u32 g_wyT = 0, g_wyMapT = 0, g_wySlowT = 0;
void wyIso(int x, int y, int &u, int &z) {
  const int dx = x - g_wy.ox, dy = y - g_wy.oy;
  z = g_wy.z0 * 16 + (((dx >> 1) * g_wy.hx + (dy >> 1) * g_wy.hy) >> 11) * g_wy.sc / 16;
  u = (((dx >> 1) * g_wy.hy - (dy >> 1) * g_wy.hx) >> 11) * g_wy.sc / 16;
}
int wyDeg(int du, int dz) {  // 0 = ahead, 90 = right
  const int a = du < 0 ? -du : du, b = dz < 0 ? -dz : dz, hi = a > b ? a : b, lo = a > b ? b : a;
  if (!hi)
    return 0;
  const int t = (int)hud::udiv((u32)lo << 10, (u32)hi);
  int d = (t * 45 + (t * (1024 - t) >> 10) * 16 + 512) >> 10;  // the arc's tangent within half a degree
  d = a > b ? 90 - d : d;
  d = dz < 0 ? 180 - d : d;
  return du < 0 ? -d : d;
}
bool wyRing(int s) { return g_mpR[g_mpV[mpAt(s) + 1].r].ring; }
void wyArm(int r, int j, int d, bool ring) {  // a road from its point j on, up to 45 m
  if (g_wyArmN >= 12)
    return;
  const MpRoad &q = g_mpR[r];
  int n = g_wyArmAt[g_wyArmN], run = 0;
  for (int p = j; p >= 0 && p < q.np && n < 160 && (ring || run < 11500); p += d) {
    g_wyArmX[n] = g_mpX[q.first + p], g_wyArmY[n] = g_mpY[q.first + p];
    if (p != j)
      run += mpLen(g_wyArmX[n] - g_wyArmX[n - 1], g_wyArmY[n] - g_wyArmY[n - 1]);
    n++;
  }
  if (n - g_wyArmAt[g_wyArmN] < 2)
    return;
  g_wyArmRing[g_wyArmN] = ring;
  g_wyArmAt[++g_wyArmN] = n;
}
// the other roads at the junction (js) or round the ring (js in, je out); ours left out. Looked for once a junction
void wyArms(int js, int je, bool ring) {
  const int key = (js >> 8) * 64 + (je >> 8) + g_mpTy * 131 + g_mpTx * 17 + (ring ? 7 : 0);
  if (key == g_wyKey)
    return;
  g_wyKey = key, g_wyArmN = 0, g_wyArmAt[0] = 0;
  int ax, ay, bx, by, ix, iy, ox, oy, cx, cy, ex, ey;
  mpOurs(js - 3000, ax, ay), mpOurs(js - 800, bx, by), mpUnit(ax - bx, ay - by, ix, iy);  // where we come from
  mpOurs(je + 1000, ax, ay), mpOurs(je + 3200, bx, by), mpUnit(bx - ax, by - ay, ox, oy);  // where we go
  mpOurs(js, cx, cy), mpOurs(je, ex, ey);
  if (!ring)
    cx = ex = g_mpGx, cy = ey = g_mpGy;
  for (int i = 0; i < g_mpNr; i++) {
    const MpRoad &r = g_mpR[i];
    if (r.c >= 6 || r.x1 < cx - 15000 || r.x0 > cx + 15000 || r.y1 < cy - 15000 || r.y0 > cy + 15000)
      continue;
    if (ring && r.ring) {
      wyArm(i, 0, 1, true);
      continue;
    }
    for (int j = 0; j < r.np; j++) {
      const int x = g_mpX[r.first + j], y = g_mpY[r.first + j];
      bool at = !ring && x - cx < 95 && x - cx > -95 && y - cy < 95 && y - cy > -95;
      if (ring && (j == 0 || j == r.np - 1))  // roads end at the ring
        for (int q = 0; q < g_mpNr && !at; q++) {
          const MpRoad &g = g_mpR[q];
          if (!g.ring || x < g.x0 - 95 || x > g.x1 + 95 || y < g.y0 - 95 || y > g.y1 + 95)
            continue;
          for (int p = 0; p < g.np && !at; p++) {
            const int dx = x - g_mpX[g.first + p], dy = y - g_mpY[g.first + p];
            at = dx < 95 && dx > -95 && dy < 95 && dy > -95;
          }
        }
      if (!at)
        continue;
      for (int d = -1; d <= 1; d += 2) {
        if (j + d < 0 || j + d >= r.np)
          continue;
        int ux, uy;
        mpDir(i, j, d, ux, uy);
        const int in = (ux * ix + uy * iy) >> 12, out = (ux * ox + uy * oy) >> 12, lim = ring ? 2400 : 3480;
        if ((in > lim && mpLen(x - cx, y - cy) < 3000) || (out > lim && mpLen(x - ex, y - ey) < 4000))
          continue;
        wyArm(i, j, d, false);
      }
    }
  }
}
// the carpet's places for this picture into g_wu, g_wz. false: the drawing as it was
bool wayMake(const State &st, u32 now, bool known, int turn, int dm, int zTurn) {
  alignas(8) static int pu[320], pz[320], al[320];
  alignas(8) static u8 pg[320];
  alignas(8) static int askedS = 0;
  const bool ring = !known && (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46));
  if (!known && !ring) {
    g_wayN = 0;
    return false;
  }
  const bool ask = dm >= 0 && dm <= 220 && ((known && turn) || ring);
  const int t = ring ? (st.type == 19 ? 180 : st.angle) : turn, key = ask ? st.type * 977 + t * 31 + 1 : 0;
  if (g_wyCost16 > 26 * 16)  // far too slow here (ms x 16 a picture): half a minute without
    g_wySlowT = now | 1, g_wyCost16 = 0, logLine("nexthud: way: too slow: the plain drawing for 30 s");
  if (g_wySlowT && now - g_wySlowT > 30000)
    g_wySlowT = 0;
  g_mpSig = 0;
  bool on = !g_wySlowT && mpMove(st, now) && g_mpNv > 2;
  if (on) {
    if (key != g_mpKey || g_mpLanes || g_mpLane != -1 || (ask && !g_mpGot && (g_mpS > askedS + 2560 || g_mpS < askedS))) {
      g_mpKey = key, askedS = g_mpS;
      g_mpAsk = ask, g_mpAskRing = ask && ring, g_mpTurn = t, g_mpTs = g_mpS + dm * 256, g_mpGot = false;
      g_mpLanes = 0, g_mpLane = -1;
      mpAgain();
    }
    mpGrid();
  }
  int js = -1, je = -1, np = 0;
  if (on && ring && ask) {
    for (int s = (g_mpS - 2560) & ~511; s < g_mpS + 38000; s += 512) {
      const bool r = wyRing(s);
      js = r && js < 0 ? s : js;
      je = r ? s : je;
      if (js >= 0 && !r && s > je + 1500)
        break;
    }
  } else if (on && ask && g_mpGot)
    js = je = g_mpGs;
  if (js > g_mpS + 30000)  // 117 m: the way beyond it is not all there yet
    js = -1;
  int kind = 0;
  if (js >= 0) {
    int ax, ay, bx, by, cx, cy, hx, hy;
    mpOurs(js - 4600, ax, ay), mpOurs(js - (ring ? 2600 : 1400), bx, by), mpUnit(bx - ax, by - ay, hx, hy);
    if (ring)
      mpOurs(js, cx, cy);
    else
      cx = g_mpGx, cy = g_mpGy;
    const int w = ((cx - bx) * hx + (cy - by) * hy) >> 12;  // onto our own line
    g_wy = { bx + (hx * w >> 12), by + (hy * w >> 12), hx, hy, ring ? 6 : 8, ring ? zTurn * 35 / 100 + 225 : zTurn * 55 / 100 + 215 };
    const int lead = ring ? (g_wy.z0 - 262) * 256 / 6 : (g_wy.z0 - 262) * 32;
    for (int s = js - lead; s < je + 9500 && np < 320; s += 160, np++) {
      int x, y;
      mpOurs(s, x, y);
      wyIso(x, y, pu[np], pz[np]);
      pg[np] = ring ? s > js - 1500 && s < je + 1800 : s > js - 3300 && s < js + 3500;
    }
    if (!ring)  // the bend softened
      for (int q = 0; q < 5; q++) {
        alignas(8) static int a[320], b[320];
        for (int i = 6; i + 6 < np; i++) {
          int x = 0, y = 0;
          for (int j = -6; j <= 6; j++)
            x += pu[i + j], y += pz[i + j];
          a[i] = x / 13, b[i] = y / 13;
        }
        for (int i = 6; i + 6 < np; i++)
          pu[i] = a[i], pz[i] = b[i];
      }
    const int u0 = pu[0], ln = (int)hud::udiv((u32)lead, 160u), il = ln > 0 ? (int)hud::udiv(4096u, (u32)ln) : 0;
    for (int i = 0; i < np && i < ln; i++)  // from the picture's middle
      pu[i] -= u0 * (4096 - i * il) >> 12;
    wyArms(js, je, ring);
    kind = ring ? 2 : 1;
  } else if (on && known && !turn) {  // (a turn still far keeps the plain picture of it)
    int ax, ay, bx, by, x, y, hx, hy;
    mpOurs(g_mpS - 1800, ax, ay), mpOurs(g_mpS + 2600, bx, by), mpUnit(bx - ax, by - ay, hx, hy);
    mpOurs(g_mpS, x, y);
    g_wy = { x, y, hx, hy, 4, 270 };
    for (int s = g_mpS; s < g_mpS + 38900 && np < 320; s += 256, np++) {
      mpOurs(s, x, y);
      wyIso(x, y, pu[np], pz[np]), pg[np] = 0;
    }
    kind = 3;
  }
  if (kind)
    g_wyMapT = now;
  else if (ring || !g_wayN || now - g_wyMapT > 700) {
    g_wayN = 0;
    return false;
  }
  const u32 dt = now - g_wyT;
  const bool fresh = !g_wayN || dt > 600;
  g_wyT = now;
  alignas(8) static int qu[320], qz[320];
  alignas(8) static u8 qg[320];
  if (fresh && !ring)
    g_wyTilt16 = 0, g_wyHw16 = 56 * 16;
  for (int pass = kind && fresh && !ring ? 0 : 1; pass < 2; pass++) {  // new: from the plain shape on
    const bool plain = !kind || !pass;
    int n = np;
    if (pass == 0)
      memcpy(qu, pu, sizeof qu), memcpy(qz, pz, sizeof qz), memcpy(qg, pg, sizeof qg);
    else if (kind && fresh && !ring)
      memcpy(pu, qu, sizeof qu), memcpy(pz, qz, sizeof qz), memcpy(pg, qg, sizeof qg);
    if (plain) {
      int u = 0, z = 270, deg = 0;
      n = 0;
      for (; z < zTurn && n < 200; z += 8)
        pu[n] = 0, pz[n] = z * 16, n++;
      for (int k = 0; k < (turn < 0 ? -turn : turn) / 10 && n < 230; k++) {
        const int dir = turn < 0 ? -10 : 10;
        u += hud::isin(deg + dir / 2) * 15 >> 10, z += hud::icos(deg + dir / 2) * 15 >> 10, deg += dir;
        pu[n] = u * 16, pz[n] = z * 16, n++;
      }
      for (int k = 1; k < (turn ? 20 : 60); k++)
        pu[n] = (u + (hud::isin(deg) * k * 10 >> 10)) * 16, pz[n] = (z + (hud::icos(deg) * k * 10 >> 10)) * 16, n++;
      for (int k = 0; k < n; k++)
        pg[k] = 0;
    }
    int m = 2;
    al[0] = 0;
    for (int i = 1; i < n; i++)
      al[i] = al[i - 1] + dvLen(pu[i] - pu[i - 1], pz[i] - pz[i - 1]);
    for (; m < n; m++) {  // as far as the picture goes
      const P8 q = gp(pu[m] >> 4, pz[m] >> 4);
      if (q.x < g_leftIn * 8 || q.x > (W - 10) * 8 || (pz[m] > 330 * 16 && q.y > (g_roadBottom - 2) * 8))
        break;
    }
    const int each = (int)hud::udiv((u32)al[m - 1], (u32)(kWayN - 1));
    const int to16 = pass == 0 || (fresh && ring) || !g_wayN ? 256 : fresh ? 0 : (int)hud::udiv(dt << 8, dt + 130);
    for (int k = 0, i = 1; k < kWayN; k++) {
      const int a = each * k;
      while (i + 1 < m && al[i] < a)
        i++;
      const int l = al[i] - al[i - 1], f = l > 0 ? (int)hud::udiv((u32)(a > al[i - 1] ? a - al[i - 1] : 0) << 8, (u32)l) : 0, g = f > 256 ? 256 : f;
      const int u = pu[i - 1] + ((pu[i] - pu[i - 1]) * g >> 8), z = pz[i - 1] + ((pz[i] - pz[i - 1]) * g >> 8);
      g_wu[k] += (u - g_wu[k]) * to16 >> 8, g_wz[k] += (z - g_wz[k]) * to16 >> 8, g_wg[k] = pg[i];
    }
    g_wayN = kWayN;
  }
  const int wt = (kind == 1 || kind == 2 ? 256 : kind == 3 ? 77 : 0) * 16, wh = (kind == 1 ? 33 : kind == 2 ? 32 : kind == 3 ? 52 : 56) * 16;
  const int k = fresh ? (ring ? 256 : 0) : (int)hud::udiv(dt << 8, dt + 160);
  g_wyTilt16 += (wt - g_wyTilt16) * k >> 8, g_wyHw16 += (wh - g_wyHw16) * k >> 8;
  g_wayKind = kind;
  g_fastUntil = now + 300;
  return true;
}
void wyLine(int ua, int za, int ub, int zb, int hw, u32 a16) {  // places x 16; thinner far off as roadLine's
  const int du = ub - ua, dz = zb - za, l = dvLen(du, dz);
  if (l < 8 || !a16)
    return;
  const int nu = (int)hud::udiv((u32)((dz < 0 ? -dz : dz) * hw * 16), (u32)l) * (dz < 0 ? -1 : 1);
  const int nz = (int)hud::udiv((u32)((du < 0 ? -du : du) * hw * 16), (u32)l) * (du < 0 ? 1 : -1);
  ua -= du >> 2, za -= dz >> 2, ub += du >> 2, zb += dz >> 2;  // over the next piece's start: no seam
  const int m = (za + zb) >> 5;
  const u32 f = m < 380 ? 16 : m < 480 ? 13 : m < 620 ? 10 : m < 820 ? 7 : 5;
  gQuad((ua + nu) >> 4, (za + nz) >> 4, (ub + nu) >> 4, (zb + nz) >> 4, (ub - nu) >> 4, (zb - nz) >> 4, (ua - nu) >> 4, (za - nz) >> 4, kRoad, a16 * f >> 4);
}
void wyBeside(int ua, int za, int ub, int zb, int off, int &ou, int &oz) {  // off to the right of a line
  const int du = ub - ua, dz = zb - za, l = dvLen(du, dz);
  const int o = off < 0 ? -off : off, s = off < 0 ? -1 : 1;
  ou = l ? (int)hud::udiv((u32)((dz < 0 ? -dz : dz) * o * 16), (u32)l) * (dz < 0 ? -s : s) : 0;
  oz = l ? (int)hud::udiv((u32)((du < 0 ? -du : du) * o * 16), (u32)l) * (du < 0 ? s : -s) : 0;
}
void wayRoad() {  // the road's edges beside the carpet, and the junction's other roads
  const int edge = g_wyHw16 * 25 >> 8;
  layerBegin();
  int vis = 0;
  for (int k = 0; k < g_wayN && !g_wg[k]; k++)
    vis = (g_wz[k] >> 4) - 256;
  for (int side = -1; side <= 1 && vis > 45; side += 2) {
    int lu = 0, lz = 0;
    bool have = false;
    for (int k = 0; k < g_wayN; k++) {
      const int a = k > 1 ? k - 2 : 0, b = k + 2 < g_wayN ? k + 2 : g_wayN - 1;
      int ou, oz;
      wyBeside(g_wu[a], g_wz[a], g_wu[b], g_wz[b], edge * side, ou, oz);
      const int u = g_wu[k] + ou, z = g_wz[k] + oz;
      if (g_wg[k] || z < 256 * 16) {
        have = false;
        continue;
      }
      const int f = k * 2 < g_wayN ? 16 : 16 - (k * 2 - g_wayN) * 16 / kWayN;
      if (have)
        wyLine(lu, lz, u, z, 3, (u32)f);
      lu = u, lz = z, have = true;
    }
  }
  if ((g_wayKind == 1 || g_wayKind == 2) && g_wyCost16 < 15 * 16)
    for (int i = 0; i < g_wyArmN; i++) {
      const bool ring = g_wyArmRing[i];
      int run = 0, lu, lz;
      wyIso(g_wyArmX[g_wyArmAt[i]], g_wyArmY[g_wyArmAt[i]], lu, lz);
      for (int p = g_wyArmAt[i] + 1; p < g_wyArmAt[i + 1]; p++) {
        int u, z;
        wyIso(g_wyArmX[p], g_wyArmY[p], u, z);
        const int du = u - lu, dz = z - lz, l = dvLen(du, dz), off = ring ? g_wyHw16 * 21 >> 8 : 58;
        if (l > 0) {
          int ou, oz;
          wyBeside(lu, lz, u, z, off, ou, oz);
          const int from = ring ? 0 : (g_wayKind == 1 ? 118 : 30) * 16, step = ring ? l : 32 * 16;
          for (int a = 0; a < l; a += step) {
            const int b = a + step > l ? l : a + step;
            if (!ring && (run + a < from || run + b > 420 * 16))
              continue;
            const int ka = (int)hud::udiv((u32)a << 8, (u32)l), kb = (int)hud::udiv((u32)b << 8, (u32)l);
            const int ua = lu + (du * ka >> 8), za = lz + (dz * ka >> 8), ub = lu + (du * kb >> 8), zb = lz + (dz * kb >> 8);
            if (za > (ring ? 1200 : 640) * 16 || ua > 700 * 16 || ua < -700 * 16)
              continue;
            const u32 k = ring ? 9 : run + a < 200 * 16 ? 12 : run + a < 300 * 16 ? 9 : 6;
            for (int s = -1; s <= 1; s += 2)
              if (za + s * oz > 250 * 16 && zb + s * oz > 250 * 16)
                wyLine(ua + s * ou, za + s * oz, ub + s * ou, zb + s * oz, 3, k);
          }
        }
        run += l, lu = u, lz = z;
      }
    }
  layerEnd(kRoad, 230, 120);
}
// true: drawn (road and carpet)
bool wayDraw(const State &st, u32 now, bool known, int turn, int dm, int zTurn) {
  const u32 t0 = nowMs();
  if (!known)
    g_roadX = st.angle > 20 ? 118 : st.angle < -20 ? 158 : 138;
  g_wayTilt = g_wayN ? g_wyTilt16 >> 4 : 0;
  g_wayOn = wayMake(st, now, known, turn, dm, zTurn);
  if (!g_wayOn) {
    g_wayTilt = 0;
    return false;
  }
  g_wayTilt = g_wyTilt16 >> 4;
  if (g_wayKind)
    wayRoad();
  else {
    alignas(8) static const bool none[8] = {};
    g_edgeU = 86;
    drawRoad(1, none, zTurn, turn ? zTurn : 0);
    g_edgeU = 256;
  }
  drawArrow(0, zTurn, known ? turn : 45, false, g_wyHw16 >> 4, now);
  g_wayTilt = 0, g_wayOn = false;
  const u32 ms = nowMs() - t0;
  g_wyCost16 += (int)(ms > 100 ? 100 : ms) - (g_wyCost16 >> 4);
  return true;
}
