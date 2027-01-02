// v2.0.2-test38 (issue #39: "a wide view as in the picture"; of three designs the driver chose the three fields): beside the drive view's road the
// roads around from above at the left (our way up; on a route the way to take in blue), at the right the gear, the time and the song. Off unless
// ticked (nexthud_wide). The left field on a route only, and only with the map. A side goes away while something there matters more: a vehicle in the mirror's blind spot,
// a road sign's card; none with the Sport gauges
alignas(8) bool g_wide = false;  // the menu's
const int kWdX = 4, kWdY = 42, kWdW = 67, kWdH = 107, kWdCx = 33, kWdR = 210;
alignas(8) int g_wdH = kWdH, g_wdCy = 76, g_wdFar = 250;  // g_wdFar: test54: metres ahead in the map: by the speed, and always as far as the next turn  // test53: the map shorter, and 3.5 m a pixel, over the time of arrival
alignas(8) u8 g_wdM[kWdW * kWdH * 4];
// v2.0.3 (the driver: "with the gear, and all of it classier"; of his six designs the brushed metal): the drive view's letters: the figures large and white,
// their units small and grey, one accent (ice blue, by night the car's red orange), the figures running to a cool blue at their foot
void luxMetal(int x0, int y0, int x1, int y1);
int luxFit(const char *t, int z, int w);
int luxT(int x, int base, const char *t, int z, Rgb c, int maxW = 0);
inline Rgb luxAcc();
extern const Rgb kLxLab, kLxW;
alignas(8) int g_wdA[2] = { 0, 0 };  // how much of the left, the right field is there, of 256
alignas(8) u32 g_wdT = 0, g_wdMapT = 0;
int blindLamp(int s, u32 now);
bool wideNow(bool gauges) { return g_wide && !gauges; }
alignas(8) int g_wdM16 = 1638;  // 1/16 px a 1/64 m, x 65536
void wdAt(int x, int y, int &px, int &py) {  // 1/16 px of the field; 2.5 m a pixel
  const int dx = (x - g_mpW.x) >> 2, dy = (y - g_mpW.y) >> 2;
  const int ex = (dx * g_mpW.hy >> 10) - (dy * g_mpW.hx >> 10), ey = (dx * g_mpW.hx >> 10) + (dy * g_mpW.hy >> 10);
  px = kWdCx * 16 + (ex * g_wdM16 >> 16), py = g_wdCy * 16 - (ey * g_wdM16 >> 16);
}
void wdLine(int ax, int ay, int bx, int by, int hw, Rgb c) {  // hw: half its width, 1/16 px
  const int m = hw + 16;
  int x0 = ((ax < bx ? ax : bx) - m) >> 4, x1 = ((ax > bx ? ax : bx) + m) >> 4, y0 = ((ay < by ? ay : by) - m) >> 4, y1 = ((ay > by ? ay : by) + m) >> 4;
  x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 >= kWdW ? kWdW - 1 : x1, y1 = y1 >= g_wdH ? g_wdH - 1 : y1;
  if (x0 > x1 || y0 > y1)
    return;
  int ux, uy;
  mpUnit(bx - ax, by - ay, ux, uy);
  const int l = mpLen(bx - ax, by - ay) + (hw >> 1);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      const int qx = x * 16 + 8 - ax, qy = y * 16 + 8 - ay;
      const int t = (qx * ux + qy * uy) >> 12;
      int d = (qx * uy - qy * ux) >> 12;
      d = d < 0 ? -d : d;
      if (t < -(hw >> 1) || t > l || d >= hw + 8)
        continue;
      const int k = d <= hw - 8 ? 16 : hw + 8 - d;
      u8 *p = g_wdM + (y * kWdW + x) * 4;
      p[0] = (u8)(p[0] + ((c.b - p[0]) * k >> 4)), p[1] = (u8)(p[1] + ((c.g - p[1]) * k >> 4)), p[2] = (u8)(p[2] + ((c.r - p[2]) * k >> 4));
    }
}
// test55 (the last turn of 30 Dec 16:43, into an apartment block's drive): a turn whose road the map has not (it has no service roads): where the
// iPhone tells it, 1/256 m along the way; -1: none, or the map has its junction
int wdTold() { return g_mpAsk && !g_mpAskRing && !g_mpGot && g_mpNv > 1 && g_mpTs > g_mpS && (g_mpTurn > 20 || g_mpTurn < -20) ? g_mpTs : -1; }
void wdMap(bool route) {
  memset(g_wdM, 0, sizeof g_wdM);
  const int far = g_wdFar * 360, fd = g_wdFar < 350 ? 256 : g_wdFar > 750 ? 56 : 256 - (g_wdFar - 350) / 2;  // the small roads fainter from afar
  g_wdM16 = (int)hud::udiv(4096u * (u32)(g_wdCy - 2), (u32)g_wdFar);
  const int thin = g_wdFar > 500 ? 4 : g_wdFar > 330 ? 2 : 0;
  alignas(8) const Rgb small = { (u8)(58 * fd >> 8), (u8)(65 * fd >> 8), (u8)(77 * fd >> 8) }, large = { 108, 118, 134 };
  const bool wn = wayNight();
  const Rgb under = wn ? wayMix(Rgb{ 14, 54, 116 }, kNightLane) : Rgb{ 14, 54, 116 }, way = wn ? wayMix(Rgb{ 60, 158, 255 }, Rgb{ 190, 124, 46 }) : Rgb{ 60, 158, 255 };
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < g_mpNr; i++) {
      const MpRoad &r = g_mpR[i];
      if ((r.c < 5) != (pass == 1) || r.x0 > g_mpW.x + far || r.x1 < g_mpW.x - far || r.y0 > g_mpW.y + far || r.y1 < g_mpW.y - far)
        continue;
      int ax, ay, bx, by;
      wdAt(g_mpX[r.first], g_mpY[r.first], ax, ay);
      for (int k = 1; k < r.np; k++) {
        wdAt(g_mpX[r.first + k], g_mpY[r.first + k], bx, by);
        const int lx = bx - ax, ly = by - ay;
        if (k + 1 < r.np && lx < 12 && lx > -12 && ly < 12 && ly > -12)  // under a pixel: on to the next
          continue;
        wdLine(ax, ay, bx, by, (pass ? 20 : 12) - thin, pass ? large : small);
        ax = bx, ay = by;
      }
    }
  const int told = wdTold();
  if (route)
    for (int pass = 0; pass < 2; pass++) {
      int ax = kWdCx * 16, ay = g_wdCy * 16;
      for (int i = 0; i < g_mpNv && g_mpV[i].s < g_mpS + g_wdFar * 384; i++) {
        if (g_mpV[i].s <= g_mpS)
          continue;
        if (told >= 0 && i && g_mpV[i].s >= told) {  // up to there, and off to its side: 9 px
          const MpV &v = g_mpV[i - 1], &w = g_mpV[i];
          int ux, uy, tx, ty, cx, cy;
          mpUnit(w.x - v.x, w.y - v.y, ux, uy);
          const int go = told > v.s ? told - v.s : 0, x = v.x + (ux * (go >> 6) >> 6), y = v.y + (uy * (go >> 6) >> 6);
          const int sn = hud::isin(g_mpTurn), cs = hud::isin(g_mpTurn + 90), wx = (ux * cs + uy * sn) >> 10, wy = (uy * cs - ux * sn) >> 10;
          const int out = g_wdFar * 46;  // of 256ths of a metre: about 9 px
          wdAt(x, y, tx, ty), wdAt(x + (wx * (out >> 4) >> 8), y + (wy * (out >> 4) >> 8), cx, cy);
          wdLine(ax, ay, tx, ty, pass ? 26 : 38, pass ? way : under), wdLine(tx, ty, cx, cy, pass ? 26 : 38, pass ? way : under);
          break;
        }
        int bx, by;
        wdAt(g_mpV[i].x, g_mpV[i].y, bx, by);
        const int lx = bx - ax, ly = by - ay;
        if (lx < 12 && lx > -12 && ly < 12 && ly > -12)
          continue;
        wdLine(ax, ay, bx, by, pass ? 26 : 38, pass ? way : under);
        ax = bx, ay = by;
      }
    }
  // we: an arrow head, 9 px
  for (int y = g_wdCy - 6; y <= g_wdCy + 5; y++)
    for (int x = kWdCx - 6; x <= kWdCx + 6; x++) {
      int n = 0;
      for (int j = 0; j < 4; j++) {
        const int qx = (x - kWdCx) * 16 + (j & 1 ? 12 : 4), qy = (y - g_wdCy) * 16 + (j & 2 ? 12 : 4), a = qx < 0 ? -qx : qx;
        n += qy > -96 && a * 11 < (qy + 96) * 5 && qy < 32 + a * 5 / 8;
      }
      if (n) {
        u8 *p = g_wdM + (y * kWdW + x) * 4;
        for (int c = 0; c < 3; c++)
          p[c] = (u8)(p[c] + ((250 - p[c]) * n >> 2));
      }
    }
}
int wdEdge(int x, int y, int r) {  // how far inside the field with its round corners, 1/16 px
  const int l = x * 16 + 8, h = y * 16 + 8, L = kWdW * 16 - l, H1 = g_wdH * 16 - h, ex = l < L ? l : L, ey = h < H1 ? h : H1;
  const int rx = r - ex, ry = r - ey;
  return rx > 0 && ry > 0 ? r - (dvLen(rx * 4, ry * 4) >> 2) : ex < ey ? ex : ey;
}
void wdText(int x, int y, const char *s, Rgb c, int z, int maxW, bool shrink) {
  g_tz = z;
  while (shrink && g_tz > 9 && textWidth(kSmall, s) > maxW)
    g_tz--;
  textFit(kSmall, x, y, s, c, maxW);
  g_tz = 16;
}
void wideDraw(const State &st, bool route, bool gear, bool gauges, u32 now) {
  int dt = g_wdT ? (int)(now - g_wdT) : 1000;
  g_wdT = now ? now : 1;
  dt = dt < 0 || dt > 1000 ? 1000 : dt;
  const bool on = wideNow(gauges) && !(g_banSeen && (int)(now - g_banSeen) < 250);  // the drive mode's name goes over all of it
  for (int s = 0; s < 2; s++) {
    // v2.0.2-test60 (the driver: "the clock and the song went": 31 Dec 14:18:54, the right mirror's lamp): they stay, the car beside is clear of them
    const bool may = on && (s ? !(g_sgSeen && (int)(now - g_sgSeen) < 400) : route && g_mpOn && (g_dvMap || g_mpAsk));  // test40 (the driver): the map on a route only
    int &a = g_wdA[s];
    const int was = a;
    a += may ? dt * 2 / 3 : -dt;
    a = a < 0 ? 0 : a > 256 ? 256 : a;
    if (a != was)
      g_fastUntil = now + 100;
  }
  if (g_wdA[0] <= 0 && g_wdA[1] <= 0)
    return;
  for (int y = 37; y < 160; y++)  // the road runs out softly towards them
    for (int e = 0; e < 26 + 67; e++)
      for (int s = 0; s < 2; s++) {
        const int x = s ? kWdR - 26 + e : 92 - e, k0 = e >= 26 ? 256 : e * 10, k = 256 - (k0 * g_wdA[s] >> 8);
        if (k >= 256 || x < 0 || x >= W || y < g_wdTop[s])
          continue;
        u8 *p = g_hud + (y * W + x) * 4;
        p[0] = (u8)(p[0] * k >> 8), p[1] = (u8)(p[1] * k >> 8), p[2] = (u8)(p[2] * k >> 8);
      }
  const bool eta = route && st.leftS > 0;
  if (eta != (g_wdH != kWdH))
    g_wdMapT = 0, g_wdH = eta ? 64 : kWdH, g_wdCy = eta ? 50 : 78;
  {  // how far: 300 m up to 30 km/h, 800 at 100; the next turn, from 900 m on, a fifth under the map's top, never nearer than 220 m
    alignas(8) static int f16 = 300 * 16;
    const int v = g_carSpeed < 30 ? 30 : g_carSpeed > 100 ? 100 : g_carSpeed;
    int want = 300 + (v - 30) * 7;
    const int left = g_mpOn && g_mpGot && !g_mpAskRing && g_mpGs > g_mpS ? (g_mpGs - g_mpS) >> 8 : g_mpOn && wdTold() >= 0 ? (wdTold() - g_mpS) >> 8 : -1;
    if (left >= 0 && left < 900)
      want = left * 5 / 4 < 220 ? 220 : left * 5 / 4;
    f16 = dt >= 1000 ? want * 16 : f16 + (want * 16 - f16) * dt / 1000;
    g_wdFar = f16 >> 4;
  }
  if (g_wdA[0] > 0) {
    if (g_mpOn && (g_dvMap || g_mpAsk) && (!g_wdMapT || now - g_wdMapT >= 100)) {
      g_wdMapT = now ? now : 1;
      const auto keep = g_mpW;
      if (!g_dvMap && g_mpNv > 1) {  // test55: the drawn junction on the road (the map has none there): the map beside stays: by our place on the way
        const int k = mpAt(g_mpS);
        int x, y, lat, i = k, ux, uy;
        mpPlace(g_mpS, x, y, lat, i);
        mpUnit(g_mpV[k + 1].x - g_mpV[k].x, g_mpV[k + 1].y - g_mpV[k].y, ux, uy);
        g_mpW.x = x, g_mpW.y = y, g_mpW.hx = ux, g_mpW.hy = uy;
      }
      wdMap(route);
      g_mpW = keep;
    }
    // v2.0.2-test42 (the driver, of three designs: "the map's edge finer"): no edge: the map runs out softly into the dark
    for (int y = g_wdTop[0] > kWdY ? g_wdTop[0] - kWdY : 0; y < g_wdH; y++)
      for (int x = 0; x < kWdW; x++) {
        const int e = wdEdge(x, y, 320);
        if (e <= 0)
          continue;
        const u8 *q = g_wdM + (y * kWdW + x) * 4;
        u8 *p = g_hud + ((y + kWdY) * W + x + kWdX) * 4;
        const int t = e >= 224 ? 256 : e * 8 / 7, in = t * t >> 8, k = (e >= 16 ? 256 : e * 16) * g_wdA[0] >> 8;
        for (int n = 0; n < 3; n++)
          p[n] = (u8)(p[n] + (((q[n] * in >> 8) - p[n]) * k >> 8));
      }
  }
  const int a = g_wdA[1];
  if (a <= 0)
    return;
  auto dim = [&](Rgb c) { return Rgb{ (u8)(c.r * a >> 8), (u8)(c.g * a >> 8), (u8)(c.b * a >> 8) }; };
  const int x = 214, w = 56;  // no route: the gear stands at the top, the rest follows it
  alignas(8) char d[48], tm[24];
  dateTime(d, sizeof d, tm, sizeof tm);
  const int o = route ? 0 : -21;
  if (route && gear && !g_w.on && g_gear != '-') {
    alignas(8) char l[2] = { gearLetter(), 0 }, n[2] = { g_gear >= '1' && g_gear <= '8' ? g_gear : (char)0, 0 };
    const int q = luxT(x, 60, l, n[0] ? 11 : 16, dim(kLxLab)) + 2;
    if (n[0])
      luxT(x + q, 60, n, 17, dim(kLxW));
  }
  luxT(x, 82 + o, tm, luxFit(tm, 15, w), dim(kLxW));
  luxMetal(x - 1, 42, W, 86 + o);
  if ((st.play == 1 || st.play == 3 || st.play == 4 || st.play == 255) && st.song[0] && g_songVisible) {
    for (int i = 0; i < w; i++)
      blend256(x + i, 90 + o, luxAcc(), (u32)(170 * (w - i) / 56 * a >> 8));
    // v2.0.3-test77 (the driver): the title alone, no artist, as large as the clock; the radio's band small, its figure under it: it stands still
    if ((startsWith(st.song, "FM ") || startsWith(st.song, "AM ")) && st.song[3] >= '0' && st.song[3] <= '9') {
      alignas(8) char bd[4] = { st.song[0], 'M', 0, 0 };
      luxT(x, 104 + o, bd, 11, dim(kLxLab));
      luxT(x, 121 + o, st.song + 3, 15, dim(kLxW), w);
    } else
      luxT(x, 111 + o, st.song, 15, dim(kLxW), w);
  }
}

// Corners (v2.0.2-test50, measured on the film of 30 Dec 16:42): the car's own line under our picture runs at row 156, up at its right end from (249, 156)
// over (260, 149) to (268, 135), at the left from (0, 146) to (30, 155): nothing to read there (tools/sim/corners.py)
// v2.0.2-test49 (issue #40: "the arrow's top is cut off; the next guidance beside it, smaller"; of three designs the driver chose the one
// line): the maneuver's picture a little smaller and lower, its distance, a fine line, the maneuver after it and how far it is from this one
int dvPic(const State &st, int x, int cy, int s, Rgb c) {  // its width; 0: no picture of it
  int a = 0;
  bool u = false;
  if (turnOf(st, a, u) && !u && (a >= 20 || a <= -20)) {
    dvTurnArrow(x + s / 2 - 1, cy, s, a, c);
    return s - 2;
  }
  const int w = nextArrow(st, x, cy - s / 2, s, s, c);
  return w ? w + 2 : 0;
}
extern const Rgb kLxLab = { 138, 148, 164 }, kLxSub = { 188, 198, 212 }, kLxW = { 246, 249, 255 }, kLxIce = { 118, 208, 255 };
inline Rgb luxAcc() { return nightOn() ? Rgb{ 255, 132, 76 } : kLxIce; }
int luxT(int x, int base, const char *t, int z, Rgb c, int maxW) {  // on a common baseline
  g_tz = z;
  const int y = base - (z * 47 + 16) / 32;
  g_noLeft = true;
  if (maxW)
    textFit(kSmall, x, y, t, c, maxW);
  else
    text(kSmall, x, y, t, c);
  g_noLeft = false;
  const int w = textWidth(kSmall, t);
  g_tz = 16;
  return w;
}
int luxW(const char *t, int z) {
  g_tz = z;
  const int w = textWidth(kSmall, t);
  g_tz = 16;
  return w;
}
int luxFit(const char *t, int z, int w) {  // the size at which it fits
  while (z > 9 && luxW(t, z) > w)
    z--;
  return z;
}
void luxSplit(const char *t, char *n, char *u) {  // "320m" -> 320, m
  int i = 0, j = 0;
  while (t[i] && ((t[i] >= '0' && t[i] <= '9') || t[i] == '.'))
    n[i] = t[i], i++;
  n[i] = 0;
  while (t[i] && j < 14)
    u[j++] = t[i++];
  u[j] = 0;
}
void luxHair(int x, int y0, int y1, Rgb c, int k) {  // a hairline that fades at both ends
  const int m = (y0 + y1) / 2, h = (y1 - y0) / 2 + 1, inv = (int)hud::udiv(65536u, (u32)(h * h));
  for (int y = y0; y <= y1; y++) {
    const int d = y < m ? m - y : y - m;
    blend256(x, y, c, (u32)(k * ((h * h - d * d) * inv >> 8) >> 8));
  }
}
void luxGear(int x, int right) {  // D small, the number large
  if (g_gear == '-')
    return;
  alignas(8) char l[2] = { gearLetter(), 0 }, n[2] = { g_gear >= '1' && g_gear <= '8' ? g_gear : (char)0, 0 };
  const int base = right ? 32 : 67, w = luxW(l, n[0] ? 11 : 16) + (n[0] ? 2 + luxW(n, 17) : 0);
  if (right)
    x = right - w;
  if (!right)
    for (int y = base - 24; y < base + 9; y++)
      for (int i = 0; i < x + w + 14; i++) {
        const int a = i > x + w ? i - x - w : 0, b = y < base - 17 ? base - 17 - y : y > base + 3 ? y - base - 3 : 0, d = a * 20 > b * 40 ? a * 20 : b * 40;
        u8 *p = g_hud + (y * W + i) * 4;
        if (d < 256)
          p[0] = (u8)(p[0] * d >> 8), p[1] = (u8)(p[1] * d >> 8), p[2] = (u8)(p[2] * d >> 8);
      }
  if (n[0])
    x += luxT(x, base, l, 11, kLxLab) + 2, luxT(x, base, n, 17, kLxW);
  else
    luxT(x, base, l, 16, kLxW);
  luxMetal(right ? right - w - 1 : 12, base - 20, right ? right + 2 : x + 24, base + 3);
}
void luxCam(int cx, int cy) {  // the camera's sign, small
  const CamPic &sign = camSign();
  const int n = 17, x0 = cx - 8, y0 = cy - 8;
  const Rgb c = { 255, 200, 72 };
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      u32 t = 0;
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++)
          t += sign.px[((y * 4 + j) * 20 / 68) * 20 + (x * 4 + i) * 20 / 68];
      if (t)
        blend256(x0 + x, y0 + y, c, t * 257 >> 12);
    }
}
void luxMetal(int x0, int y0, int x1, int y1) {  // white above, a cool blue below (by night a warm one); coloured ones (a warning's) as they are
  const bool nt = nightOn();
  x0 = x0 < 0 ? 0 : x0, x1 = x1 > W ? W : x1;
  const int inv = (int)hud::udiv(65536u, (u32)(y1 - y0));
  for (int y = y0; y < y1; y++) {
    const int k = (y - y0) * inv >> 8, lo = 256 - (k * 98 >> 8), mid = 256 - (k * 52 >> 8), hi = 256 - (k * 8 >> 8);
    for (int x = x0; x < x1; x++) {
      u8 *q = g_hud + (y * W + x) * 4;
      const int a = q[0] > q[2] ? q[0] : q[2], b = q[0] < q[2] ? q[0] : q[2];
      if (a < 24 || a - b > 40)
        continue;
      q[nt ? 0 : 2] = (u8)(q[nt ? 0 : 2] * lo >> 8), q[1] = (u8)(q[1] * mid >> 8), q[nt ? 2 : 0] = (u8)(q[nt ? 2 : 0] * hi >> 8);
    }
  }
}
int luxAvg(int x, int base, Rgb c, bool draw) {  // average 72 km/h; its width
  alignas(8) char n[8];
  snprintf(n, sizeof n, "%d", speedNum(secAvg() < 0 ? g_w.lim : secAvg()));
  const char *u = g_us ? "mph" : "km/h", *l = g_en ? "avg" : "평균";
  const int a = luxW(l, 11) + 4, b = luxW(n, 18) + 2, d = luxW(u, 10);
  if (draw)
    luxT(x, base, l, 11, kLxLab), luxT(x + a, base, n, 18, c), luxT(x + a + b, base, u, 10, kLxLab);
  return a + b + d;
}
int luxDist(int x, int base, const char *t, int z, Rgb c, bool draw) {
  alignas(8) char n[16], u[16];
  luxSplit(t, n, u);
  const int a = luxW(n, z) + 1, b = luxW(u, 10);
  if (draw)
    luxT(x, base, n, z, c), luxT(x + a, base, u, 10, kLxLab);
  return a + b;
}
void luxBar(int x, int mid, int len) {
  const int was = g_secBar;
  g_secBar = len;
  luxBar0(x, mid, luxAcc());
  g_secBar = was;
}
int luxLimit(int x, int base, Rgb c, bool draw) {  // 80 km/h, or the car's words where it tells no figure
  if (g_w.lim <= 0) {
    if (draw)
      luxT(x, base, g_w.shortT, 14, c);
    return luxW(g_w.shortT, 14);
  }
  alignas(8) char n[8];
  snprintf(n, sizeof n, "%d", speedNum(g_w.lim));
  const char *u = g_us ? "mph" : "km/h";
  const int a = luxW(n, 18) + 2;
  if (draw)
    luxT(x, base, n, 18, c), luxT(x + a, base, u, 10, kLxLab);
  return a + luxW(u, 10);
}
Rgb luxWarnCol(u32 now) { return g_w.red ? warnTone(now) : g_w.avg ? kLxW : kAmber; }  // a camera's limit amber, over it red
void luxWarn(int xr, u32 now) {  // on a route: at the right, what is left (or how far) under it
  const Rgb c = luxWarnCol(now);
  const int w = g_w.avg ? luxAvg(0, 0, c, false) : luxLimit(0, 0, c, false), x = xr - w;
  luxCam(x - 15, 26);
  g_icX0 = x - 25, g_icX1 = W, g_icY1 = 54;
  g_w.avg ? luxAvg(x, 32, c, true) : luxLimit(x, 32, c, true);
  const bool left = g_w.avg && g_w.left > 0;
  if (left || (!g_w.avg && g_warnDist > 0)) {
    const UnitText t = left ? secLeft() : distText(g_warnDist);
    const int d = luxDist(0, 0, t.s, 14, c, false);
    luxDist(xr - d, 50, t.s, 14, c, true);
    if (left)
      luxBar(xr - d - 48, 45, 42);
    g_wdTop[1] = 53;
  }
  luxMetal(x - 2, 12, W, 53);
}
void luxWarnLine(u32 now) {  // no route: one line from the left
  const Rgb c = luxWarnCol(now);
  luxCam(23, 26);
  int x = 39;
  x += (g_w.avg ? luxAvg(x, 32, c, true) : luxLimit(x, 32, c, true)) + 11;
  if (g_w.avg && g_w.left > 0)
    luxBar(x, 27, 30), luxDist(x + 36, 32, secLeft().s, 15, c, true);
  else if (!g_w.avg && g_warnDist > 0)
    luxDist(x, 32, distText(g_warnDist).s, 17, c, true);
  luxMetal(36, 12, 226, 36);
  g_icX0 = 13, g_icX1 = 226, g_icY1 = 37;
}
int dvTop(const State &st, const char *num, bool near, bool next) {
  int x = 14;
  const int pw = dvPic(st, x, 21, 26, luxAcc());
  if (pw)
    x += pw + 7;
  else
    x += luxT(x, 32, nextName(st), 14, kLxW) + 6;
  if (near)
    x += text(kMid, x, -1, num, kLxW) + 2;
  else
    x += luxT(x, 32, num, 18, kLxW) + 2;
  x += luxT(x, 32, unitName(st.units), 11, kLxLab);
  if (!next || !st.nxType || st.nxDist <= 0)
    return x - 12;
  alignas(8) static State n;
  n.type = st.nxType - 1, n.angle = st.nxAngle, n.side = st.nxSide, n.angTxt = 0, n.known = 1;
  alignas(8) char d[24], t[40];
  if (g_us || st.units == 1 || st.units == 3 || st.units == 4) {
    const int un = usDist(st.nxDist, d, sizeof d);
    snprintf(t, sizeof t, "%s%s", d, unitName(un));
  } else if (st.nxDist < 1000)
    snprintf(t, sizeof t, "%dm", st.nxDist < 100 ? st.nxDist : (st.nxDist + 5) / 10 * 10);
  else
    snprintf(t, sizeof t, "%d.%dkm", (st.nxDist + 50) / 1000, (st.nxDist + 50) / 100 % 10);
  const int tw = luxDist(0, 0, t, 14, kLxSub, false);
  if (x + 36 + tw > 206)
    return x - 12;
  x += 8;
  luxHair(x, 13, 34, { 150, 164, 186 }, 200);
  x += 8;
  const bool end = n.type == 10 || n.type == 12 || n.type == 24 || n.type == 25 || n.type == 27;
  if (end)
    x += luxT(x, 32, g_en ? "End" : "도착", 11, kLxLab) + 4;
  else {
    const int nw = dvPic(n, x, 23, 16, nightOn() ? Rgb{ 190, 116, 82 } : Rgb{ 112, 150, 182 });
    x += nw ? nw + 4 : 0;
  }
  luxDist(x, 32, t, 14, kLxSub, true);
  g_topX = x;
  luxMetal(44, 12, x + tw + 2, 36);
  return x + tw - 12;
}
void luxEta(const char *t) {
  const Rgb a = luxAcc();
  luxHair(14, 105, 139, a, 256), luxHair(15, 107, 137, a, 90);
  luxT(21, 116, g_en ? "ARRIVAL" : "도착", 10, kLxLab);
  luxT(21, 136, t, luxFit(t, 16, 58), kLxW);
  luxMetal(20, 121, 84, 139);
}
// v2.0.2-test53 (issue #40; the driver: "at the lower left, in the wide view at the same place"): when we arrive, clear of the car's own line below
void dvEta(const State &st, bool gauges, u32 now) {
  alignas(8) char t[16];
  if (!etaText(st, t, sizeof t) || gauges || (g_banSeen && (int)(now - g_banSeen) < 250))
    return;
  g_tz = 11;
  int x1 = 14 + textWidth(kSmall, tr("도착 예정"));
  g_tz = 14;
  const int x2 = 14 + textWidth(kSmall, t);
  g_tz = 16;
  x1 = x1 > x2 ? x1 : x2;
  x1 = x1 > 80 ? 80 : x1;
  for (int y = 97; y < 148; y++)  // the ground's marks, a car in the next lane dark behind it
    for (int x = 0; x < x1 + 18; x++) {
      const int a = x > x1 ? x - x1 : 0, b = y < 105 ? 105 - y : y > 138 ? y - 138 : 0, d = 40 + (a * 14 > b * 30 ? a * 14 : b * 30);
      u8 *p = g_hud + (y * W + x) * 4;
      if (d < 256)
        p[0] = (u8)(p[0] * d >> 8), p[1] = (u8)(p[1] * d >> 8), p[2] = (u8)(p[2] * d >> 8);
    }
  luxEta(t);
}
