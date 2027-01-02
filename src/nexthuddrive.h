// v1.8: "드라이브 뷰": the driver's own car from behind on its lane, the road running under it at the car's speed. The theme
// (nexthud_theme 11: dvIdle), the route guidance (nexthud_route_style 11: dvRoute) and the opening (dvIntro). Included from nexthud.h
// (inside namespace nexthud) after nexthudmtv.h.
// The road: 1/256 m, x to the right, z ahead of the car's place; on the screen x = 138.5 + 175 x / (z + 9.5), y = 30 + 929 / (z + 9.5).
// The straight part is drawn row by row from tables (kGrZ / S / F: each row's z, px a metre, strength; 34 places of the camera, the last the
// driving view), the bends as polygons. The lane alone takes the drive mode's colour (the driver); the car stays white.
int blindLamp(int s, u32 now);
bool mpIdle(const State &st, u32 now);  // nexthudmap.h
void laneRead(u32 now);
void laneNo(const State &st, u32 now);
// v1.8-test20: the lane we are in (0 the leftmost, -1 not known) of g_lnOf, from the camera's lines and the map (nexthudplace.h)
alignas(8) int g_lnNo = -1, g_lnOf = 0;
void placeStep(const State &st, u32 now);
void dvBays(u32 now);  // nexthudpark.h
void mpTrue();  // nexthudmap.h
bool mpRoute(const State &st, u32 now, bool known, int turn, int dm, int n, const bool *take, int li, bool ut);
const char *seaStop(u32 now, bool moving);
alignas(8) int g_dvDist = 0;  // how far the car has come, 1/256 m of the picture (0.44 of the real way), within 8 m
// v1.8-test19: the vehicles ahead (nexthudcamq.h): to our right, ahead (1/256 m), the lane from ours (99: in none), where it goes, its strength
alignas(8) bool g_simCam = false;
struct DvObj { int x, z, k, deg, a, id, px = 0, pz = 0, fr = 0; };  // px, pz: where it really is from us; fr: how much by that, of 256  // id: which of the camera's, -1: none (its picture is remembered by it)

alignas(8) DvObj g_dvObj[16];
alignas(8) int g_dvObjN = 0;
int toInt(const char *s, const char **e);
void objRead(u32 now) {
  (void)now;
#ifdef NEXTHUD_SIM  // the simulator's: "x z lane degrees strength" a line
  if (g_simCam)
    return;
  alignas(8) char b[400];
  const int n = readFile("/dev/shmem/nexthud.objects", b, sizeof b - 1);
  g_dvObjN = 0;
  if (n <= 0)
    return;
  b[n] = 0;
  for (const char *p = b; *p && g_dvObjN < 16;) {
    int v[5] = { 0, 0, 99, 0, 256 };
    for (int i = 0; i < 5; i++) {
      while (*p == ' ')
        p++;
      if (*p && *p != '\n')
        v[i] = toInt(p, &p);
    }
    while (*p && *p != '\n')
      p++;
    if (*p)
      p++;
    g_dvObj[g_dvObjN++] = DvObj{ v[0], v[1], v[2], v[3], v[4], g_dvObjN };
  }
#endif
}
alignas(8) u32 g_dvT = 0;
struct Look {
  Rgb road, roadS, edge, edgeS, pave, white, yel, t0, t1, t2, pole, light, lane, band;
  int ew, mw, fx;  // the edge line's width, the marks', fx: shadow, mist, pool of light, the band's glow
};
alignas(8) const Look kLook[6] = {
  { { 22, 30, 38 }, { 16, 21, 27 }, { 110, 120, 130 }, { 70, 78, 88 }, { 34, 37, 42 }, { 225, 232, 240 }, { 226, 176, 40 }, { 14, 38, 32 }, { 22, 56, 44 }, { 34, 78, 58 }, { 96, 106, 118 }, { 255, 226, 160 }, { 10, 48, 64 }, { 0, 0, 0 }, 56, 21, 0 },
  // graphite: greys only, the way a blue light (v2.0-test17, the driver chose it; it was ice-white)
  { { 25, 27, 31 }, { 18, 20, 23 }, { 128, 134, 142 }, { 62, 66, 72 }, { 15, 16, 18 }, { 196, 202, 210 }, { 150, 136, 104 }, { 22, 25, 29 }, { 31, 35, 40 }, { 44, 49, 55 }, { 66, 70, 76 }, { 236, 226, 206 }, { 14, 44, 92 }, { 58, 146, 255 }, 34, 14, 1 },
  // midnight blue
  { { 13, 21, 38 }, { 9, 15, 27 }, { 84, 118, 172 }, { 40, 58, 90 }, { 9, 13, 23 }, { 176, 200, 236 }, { 158, 146, 116 }, { 12, 24, 42 }, { 18, 35, 60 }, { 30, 54, 88 }, { 50, 68, 98 }, { 214, 226, 255 }, { 22, 64, 142 }, { 64, 150, 255 }, 34, 14, 1 },
  // champagne
  { { 27, 25, 24 }, { 19, 18, 17 }, { 150, 138, 118 }, { 72, 67, 60 }, { 17, 16, 15 }, { 218, 210, 196 }, { 172, 142, 92 }, { 26, 25, 23 }, { 37, 35, 31 }, { 54, 50, 43 }, { 84, 77, 66 }, { 255, 226, 172 }, { 88, 72, 48 }, { 240, 196, 122 }, 34, 14, 1 },
  // sport: a deep red light
  { { 26, 20, 21 }, { 18, 14, 15 }, { 142, 112, 110 }, { 70, 54, 54 }, { 15, 12, 13 }, { 218, 206, 204 }, { 160, 128, 96 }, { 26, 22, 23 }, { 37, 31, 32 }, { 54, 45, 46 }, { 84, 70, 70 }, { 255, 220, 200 }, { 128, 22, 26 }, { 255, 70, 50 }, 34, 14, 1 },
  // lines only
  { { 2, 3, 4 }, { 2, 3, 4 }, { 158, 176, 194 }, { 58, 68, 80 }, { 0, 0, 0 }, { 150, 164, 180 }, { 138, 120, 82 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 14, 66, 90 }, { 90, 222, 255 }, 34, 14, 3 },
};
alignas(8) const int g_look = 1;  // v1.8-test20: always (kLook[0]: the look before)
// the drive mode's look: comfort graphite, eco pro midnight blue, sport red, sport+ champagne, adaptive lines; over about a second from one to
// the next
alignas(8) Look g_lkNow, g_lkFrom;
alignas(8) int g_lkTo = -1;
alignas(8) u32 g_lkT = 0;
const Look &lk() { return g_look > 0 ? g_lkNow : kLook[0]; }
void lkStep0(u32 now) {
  const int m = g_driveMode, to = m == 2 ? 3 : modeAdaptive() ? 5 : modeKind(m) == 1 ? 4 : modeKind(m) == 2 ? 2 : 1;
  if (g_lkTo < 0)
    g_lkNow = g_lkFrom = kLook[to], g_lkTo = to, g_lkT = now - 2000;
  if (to != g_lkTo)
    g_lkFrom = g_lkNow, g_lkTo = to, g_lkT = now;
  const u32 t = now - g_lkT;
  if (t >= 1100) {
    g_lkNow = kLook[to];
    return;
  }
  const int u = (int)(t * 256 / 1100), k = u * u * (768 - 2 * u) >> 16;
  const u8 *a = (const u8 *)&g_lkFrom, *b = (const u8 *)&kLook[to];
  u8 *o = (u8 *)&g_lkNow;
  for (u32 i = 0; i < 14 * sizeof(Rgb); i++)
    o[i] = (u8)(a[i] + ((b[i] - a[i]) * k >> 8));
  g_lkNow.ew = g_lkFrom.ew + ((kLook[to].ew - g_lkFrom.ew) * k >> 8), g_lkNow.mw = g_lkFrom.mw + ((kLook[to].mw - g_lkFrom.mw) * k >> 8);
  g_lkNow.fx = kLook[to].fx & g_lkFrom.fx;
  g_fastUntil = now + 300;
}
// v2.0-test21 (the driver): over the limit our lane and the way's light on it are red together, breathing (they blinked, violet on the way from blue
// and back; the blue way lay over the red). Under it only the words at the top: the lane as it is
void nightStep(u32 now);
alignas(8) extern int g_dvNight;
alignas(8) int g_slN = 0, g_slX[12], g_slZ[12];  // the street lamps drawn: where their light falls
alignas(8) int g_ovE = 0;  // of 256: how far over to red
extern bool g_dvMap, g_dvPaint;
// v2.0.3 (the driver chose it): by night, in comfort, the way is a deep amber, as the car's own instruments are lit; not blue, and no white in it
alignas(8) const Rgb kNightLane = { 104, 58, 14 }, kNightBand = { 149, 97, 36 };
bool wayNight() { return g_dvNight > 0 && g_lkTo == 1; }
Rgb wayMix(Rgb a, Rgb b) {
  return Rgb{ (u8)(a.r + ((b.r - a.r) * g_dvNight >> 8)), (u8)(a.g + ((b.g - a.g) * g_dvNight >> 8)), (u8)(a.b + ((b.b - a.b) * g_dvNight >> 8)) };
}
extern int g_cruise;  // nexthudcds.h
extern int g_fasOn;  // nexthudcrz.h
// v2.0.3 (the driver: "with the driver assistance on a rainbow way as Tesla's"; of three he chose the quiet aurora): while the cruise control holds the
// speed our lane and the way on it go slowly through blue, violet and pink. It uses the red's way in and out (g_ovE): what is red then is
// turned into its colour by auPaint; g_auK, of 256: how much. Over the limit it is red as ever
alignas(8) int g_auK = 0;
alignas(8) int g_icX0 = 0, g_icX1 = 0, g_icY1 = 0;  // v2.0.3 (the driver: "the camera's icon is dyed too"): where a camera's sign and its limit are
alignas(8) bool g_auDone = false;  // done under the gauges in this picture: their own red stays
void lkStep(u32 now) {
  alignas(8) static Look clean;
  alignas(8) static bool have = false;
  alignas(8) static u32 last = 0, t0 = 0;
  if (have)
    g_lkNow = clean;
  lkStep0(now);
  clean = g_lkNow, have = true;
  if (wayNight())
    g_lkNow.lane = wayMix(g_lkNow.lane, kNightLane), g_lkNow.band = wayMix(g_lkNow.band, kNightBand);
  const bool red1 = g_lampWarn && !g_lampGreen, au = g_cruise == 2 || g_fasOn == 1, over = red1 || au;
  const u32 dt = now - last > 200 ? 200 : now - last;
  last = now;
  if (over && !g_ovE)
    t0 = now, g_auK = red1 ? 0 : 256;
  if (over) {
    if (red1 && g_auK == 256)
      t0 = now;
    g_auK += red1 ? -(int)dt * 2 / 3 : (int)dt * 2 / 3;
    g_auK = g_auK < 0 ? 0 : g_auK > 256 ? 256 : g_auK;
  }
  g_ovE += over ? (int)dt * 2 / 5 : -(int)dt * 2 / 5;
  g_ovE = g_ovE < 0 ? 0 : g_ovE > 256 ? 256 : g_ovE;
  if (!g_ovE)
    return;
  if (g_ovE < 256 || g_auK < 256)  // the aurora itself asks for no more pictures than the drive has
    g_fastUntil = now + 200;
  const int ph = (int)((now - t0) % 1800u) / 5, br0 = 212 + (44 * hud::isin((ph + 90) % 360) >> 10);  // 1.8 s a breath
  const int br = br0 + ((256 - br0) * g_auK >> 8);
  const Rgb rd = g_lkNow.road, grey = { (u8)(rd.r * 3), (u8)(rd.g * 3), (u8)(rd.b * 3) }, none = { 0, 0, 0 };
  const Rgb red[2] = { { 134, 14, 20 }, { 255, 62, 46 } };
  for (int i = 0; i < 2; i++) {
    Rgb &c = i ? g_lkNow.band : g_lkNow.lane;
    const Rgb via = i ? grey : rd, from = i || g_dvPaint ? c : g_dvMap ? rd : none;
    const int k = g_ovE < 128 ? g_ovE * 2 : (g_ovE - 128) * 2;  // by the road's own grey, not by violet
    const Rgb a = g_ovE < 128 ? from : via, b = g_ovE < 128 ? via : Rgb{ (u8)(red[i].r * br >> 8), (u8)(red[i].g * br >> 8), (u8)(red[i].b * br >> 8) };
    c = Rgb{ (u8)(a.r + ((b.r - a.r) * k >> 8)), (u8)(a.g + ((b.g - a.g) * k >> 8)), (u8)(a.b + ((b.b - a.b) * k >> 8)) };
  }
}
// v1.8 (issue #18, the driver chose it): the camera's distance. g_dvD0: how far behind the picture's near line it stands (1/256 m), g_dvNum its
// height; g_dvK the car's size, 256 as its pictures are. Further back it stands higher too: the car keeps its row and its angle
alignas(8) int g_dvD0 = 2432, g_dvNum = 1903104, g_dvK = 256;
alignas(8) int g_dvF = 1400;   // v2.0-test16: across: 1/8 px of 1/256 m at the depth 1 (175 px)
alignas(8) int g_hiW = 0, g_hiJ = 0, g_hiR = 0, g_hiHz = 240;  // the high camera: of 256; the turn's depth; how far is seen (1/16 m)
alignas(8) int g_dvHz = 240;   // the horizon, 1/8 px (row 30; v1.8-test15: up to row 8, the whole HUD): the camera higher, our car's row (117) stays
alignas(8) int g_dvMode = 0;  // nexthud_drive_zoom: 0 by itself, 1 near, 2 far
void dvZoom(int k) {
  g_dvF = 1400;
  if (k > 253) {
    g_dvK = 256, g_dvD0 = 2432, g_dvNum = 1903104;
  } else {
    const int d = (int)hud::udiv(2732u * 256u, (u32)k);
    g_dvK = k, g_dvD0 = d - 300, g_dvNum = d * 697;
  }
  if (g_dvHz != 240)
    g_dvNum = (g_dvNum >> 3) * (936 - g_dvHz) / 87;  // 936: row 117
}
alignas(8) int g_dvCam1 = 256 * 64, g_dvCam2 = 256 * 64;  // on its way: two easings one after the other (no jerk at the start)
alignas(8) u32 g_dvCamT = 0, g_dvWide = 0;
alignas(8) bool g_dvZooming = false;
// v1.8-test29 (the driver): fast as seen from far, slow as seen from near; a junction or a roundabout near as well (until now it went back
// there, and when a car was beside). Up to 20 km/h the nearest, 100 km/h and more the farthest
void dvCam(u32 now, bool close) {  // close: a junction or a roundabout near
  const int v = g_carSpeed > 0 ? g_carSpeed : 0, far = v <= 20 ? 256 : v >= 100 ? 156 : 256 - (v - 20) * 5 / 4;
  if (close && v < 80)
    g_dvWide = (now + 1200) | 1;
  const bool w = g_dvWide && (int)(g_dvWide - now) > 0;
  // test54 (the driver: "the road view not too far, the map farther"): in the wide view the map tells what is far, the road what is near
  const int to = (g_dvMode == 1 ? 256 : g_dvMode == 2 ? 164 : w ? 256 : g_wide && far < 208 ? 208 : far) * 64;
  u32 dt = now - g_dvCamT;
  if (!g_dvCamT || dt > 3000)
    g_dvCam1 = g_dvCam2 = to;  // not seen for a while: at once
  dt = dt > 160 ? 160 : dt;
  g_dvCamT = now | 1;
  g_dvCam1 += (to - g_dvCam1) * (int)dt / 520, g_dvCam2 += (g_dvCam1 - g_dvCam2) * (int)dt / 520;
  const int e = to - g_dvCam2;
  g_dvZooming = e > 48 || e < -48;
  if (g_dvZooming)
    g_fastUntil = now + 300;
  dvZoom((g_dvZooming ? g_dvCam2 : to) >> 6);
}
int dvHalf(int d) { return g_dvF == 1400 ? d * 13 >> 4 : (int)hud::udiv((u32)(d < 0 ? 0 : d) * 1138u, (u32)g_dvF); }  // half of what is seen across at the depth d
// v2.0-test16 (the driver: "seen from higher and farther away, by the speed: fast, from farther"): before a turn of the route the camera goes up
// and back: at 20 km/h 150 m of the road are in the picture, at 50 490 m, at 80 820 m, at 100 1 km, never much more than to the turn itself: it comes down with the
// car. dist: 1/256 m to the turn (-1: none). Our car keeps its row (117), larger than it would be so far away; the turn's row is about 46
void dvHigh(int dist, u32 now) {
  alignas(8) static int r1 = 0, r2 = 0;  // 1/16 m, two easings one after the other
  alignas(8) static u32 was = 0;
  const int v = g_carSpeed > 0 ? g_carSpeed : 0, kLow = 95 * 16;
  // on the way a little of it, so that nothing jumps when a turn comes: 95 m up to 30 km/h, 137 m at 100
  int to = g_dvMode || v < 30 ? kLow : kLow + ((v > 100 ? 100 : v) - 30) * 48 / 5;
  if (dist > 0) {
    to = v < 20 ? 2400 : v > 100 ? 16800 : 2400 + (v - 20) * 180;
    // v2.0-test26: up to 40 m more within the last 100 m: the road round the turn is seen from above, not from the side; down in the last 40 m
    const int more = dist > 38400 ? 0 : dist > 25600 ? (38400 - dist) / 20 : dist > 10240 ? 640 : dist >> 4;
    const int m = (dist >> 4) + 35 * 16 + more;
    to = to > m ? m : to;
    to = to < kLow ? kLow : to;
  }
  if (g_wide && !g_dvMode) {  // test54: 125 m of road at 30 km/h, 160 at 60, 210 at 100
    const int most = 1520 + v * 18;
    to = to > most ? most : to;
  }
  u32 dt = now - was;
  if (!was || dt > 3000)
    r1 = r2 = to;
  dt = dt > 160 ? 160 : dt;
  was = now | 1;
  r1 += (to - r1) * (int)dt / 640, r2 += (r1 - r2) * (int)dt / 640;
  if (to - r2 > (r2 >> 7) || to - r2 < -(r2 >> 7))
    g_fastUntil = now + 300;
  g_hiR = r2, g_hiW = 0;
  const int up = r2 - kLow;
  if (up < 12)
    return;
  int w = up > 800 ? 256 : up * 256 / 800;
  w = w * w * (768 - 2 * w) >> 16;
  w = w < 1 ? 1 : w;
  alignas(8) static int top = 0;  // how high at most, by the speed: eased too (km/h come in whole steps)
  const int tt = (560 + (v > 110 ? 110 : v) * 12) * 16;
  top = top ? top + (tt - top) * (int)dt / 900 : tt;
  const int uc = up > top >> 4 ? top >> 4 : up, d16 = 341 + (uc * 44 >> 8), e = 64 + (uc * 15 >> 10);  // how far behind (1/16 m); how steep it looks down (of 256)
  const u32 s = hud::udiv(68u * (hud::udiv(1u << 24, (u32)d16) + hud::udiv(1u << 24, (u32)r2)), (u32)e);  // px a metre at our car x 4096
  const int dc = d16 * 8, fx = (int)(s * (u32)dc >> 17), num = (int)((((u32)e * s >> 8) * (u32)(dc >> 2) >> 6) * (u32)dc >> 8);
  const int k = (int)(s * (u32)(256 + (w * 150 >> 8)) >> 8) / 262;
  g_dvD0 += (dc - 300 - g_dvD0) * w >> 8, g_dvF += (fx - g_dvF) * w >> 8, g_dvNum += ((num - g_dvNum) >> 8) * w, g_dvK += (k - g_dvK) * w >> 8;
  g_hiHz = g_dvHz, g_hiW = w;
  g_dvHz = 936 - (int)hud::udiv((u32)g_dvNum, (u32)(g_dvD0 + 300));
}
void dvLow() {  // a new picture: the usual camera's horizon again
  if (g_hiW)
    g_dvHz = g_hiHz, g_hiW = 0, g_dvF = 1400;
  g_hiJ = 0;
}
const int kDvLane = 461, kDvSide = 934;  // the own lane's half (1.8 m), its neighbour's middle (3.65 m)
void dvMove(u32 now) {
  dvLow();
  lkStep(now), nightStep(now);
  objRead(now);  // v1.8-test15: the other cars' places
  const int v = g_carSpeed > 0 ? g_carSpeed : 0;  // km/h
  u32 dt = g_dvT ? now - g_dvT : 0;
  dt = dt > 300 ? 300 : dt;
  g_dvT = now;
  g_dvDist = (g_dvDist + (int)((u32)v * dt * 32 / 1000)) & 2047;  // x 0.44 / 3.6 x 256 = 31.3
  if (v > 0)
    g_fastUntil = now + 300, g_heavy = true;  // 80 ms a picture while it rolls
}
alignas(8) bool g_dvRoad = true;   // v1.8-test29: a road is drawn (else only the cars)
alignas(8) bool g_dvPaint = true;  // v1.8-test29: our lane in the drive mode's colour: only on a route
Rgb dvLaneCol(u32 now) {  // the own lane: the drive mode's, or a speed warning's, eased
  alignas(8) static int c[3] = { -1, 0, 0 };
  alignas(8) static u32 t = 0;
  Rgb w = lk().lane;
  if (g_look <= 0 && g_lampWarn && g_lampRed)
    w = g_lampGreen ? Rgb{ 16, 84, 130 } : Rgb{ 140, 16, 20 };
  if (c[0] < 0)
    c[0] = w.r * 16, c[1] = w.g * 16, c[2] = w.b * 16;
  const u32 dt = now - t > 200 ? 200 : now - t;
  t = now;
  const int to[3] = { w.r * 16, w.g * 16, w.b * 16 };
  for (int i = 0; i < 3; i++) {
    const int d = to[i] - c[i], s = d * (int)dt / 260;
    if (d && !s)
      c[i] = to[i];
    else
      c[i] += s;
    if (d)
      g_fastUntil = now + 100;
  }
  return { (u8)(c[0] >> 4), (u8)(c[1] >> 4), (u8)(c[2] >> 4) };
}
// one row's piece from xa to xb (1/16 px) at k of 256, its ends by their share of the pixel
void dvSpan(int y, int xa, int xb, Rgb c, int k) {
  if (k <= 0 || xb <= xa)
    return;
  int a = xa >> 4, b = (xb + 15) >> 4;
  a = a < 0 ? 0 : a, b = b > W ? W : b;
  for (int x = a; x < b; x++) {
    const int l = x * 16 < xa ? xa : x * 16, r = x * 16 + 16 > xb ? xb : x * 16 + 16;
    if (r > l)
      blend256(x, y, c, (u32)((r - l) * k >> 4));
  }
}
struct DvRoad {
  int f;            // the camera's place, 0 .. kGrN - 1
  int al, reveal;   // of 256; reveal: the road coming from the front
  int zEnd;         // the lanes end there (a junction), 1/256 m
  Rgb lane;
  int nl, li, lw;   // lanes, ours, the others' width (0: the lane beside on each side)
  int warn;         // 1 left, 2 right: a car beside (not drawn on the road since v2.0-test17)
  int band;         // the way's band: its strength, 0 none
  int band0, band1; // from .. to (its light gone there)
  int mid, mid0, mid1; // a U-turn: the centre line's side (-1 left, 1 right, 0 none; 2: only the opening's two outer lines), open from .. to
};
int dvLaneX(const DvRoad &r, int i) {  // lane i's middle
  const int d = i - r.li;
  return d == 0 ? 0 : d > 0 ? kDvLane + r.lw / 2 + (d - 1) * r.lw : -(kDvLane + r.lw / 2 + (-d - 1) * r.lw);
}
int dvBandAt(const DvRoad &r, int s) {  // the band's strength s from its start: full, then slowly gone (the driver: far places fade out)
  const int len = r.band1 - r.band0;
  if (s < 0 || s >= len || len <= 0)
    return 0;
  if (s < 384)
    return r.band;
  int u = (int)hud::udiv((u32)(s - 384) << 8, (u32)(len - 384 > 0 ? len - 384 : 1));  // 0 .. 256
  u = u * u * (768 - 2 * u) >> 16;
  return r.band * (256 - u) >> 8;
}
Rgb dvBandCol(int s, u32 now) {  // light running along it
  const Rgb c = g_look > 0 ? lk().band : g_arrowCol;
  const int ph = ((s >> 2) - (int)(now * 9 * 64 / 1000)) % 384;  // 6 m a wave, 9 m a second
  const int q = ph < 0 ? ph + 384 : ph, d = q < 192 ? 192 - q : q - 192;  // 0 .. 192
  int k = d * d >> 8;
  k = k * d >> 9;  // 0 .. 54
  k = g_look > 0 ? k * 3 >> 2 : k * 2;  // calmer: no steps across the way
  if (wayNight() && !g_ovE) {  // a little more of the colour, not of white
    const Rgb t = wayMix(Rgb{ 255, 255, 255 }, Rgb{ 226, 150, 62 });
    return { (u8)(c.r + ((t.r - c.r) * k >> 8)), (u8)(c.g + ((t.g - c.g) * k >> 8)), (u8)(c.b + ((t.b - c.b) * k >> 8)) };
  }
  return { (u8)(c.r + ((255 - c.r) * k >> 8)), (u8)(c.g + ((255 - c.g) * k >> 8)), (u8)(c.b + ((255 - c.b) * k >> 8)) };
}
bool dvSideRed(int s);
extern int g_dvLat;
void dvPlaceDraw(u32 now);
void dvGround(const DvRoad &r, u32 now) {
  const Rgb white = lk().white, dim = { 95, 110, 125 };  // v2.0-test17: a car beside no longer turns our lane's line orange (read as the road's middle line): dvWaves
  const short *tz = kGrZ + r.f * 149, *ts = kGrS + r.f * 149;
  if ((g_dvK < 254 || g_dvHz != 240) && r.f == kGrN - 1) {  // further back: the rows' places worked out
    alignas(8) static short zz[149], ss[149];
    alignas(8) static int was = 0;
    if (was != g_dvK * 1024 + g_dvHz) {
      was = g_dvK * 1024 + g_dvHz;
      const int q = (int)hud::udiv(11468800u * 128u, (u32)g_dvNum);
      for (int y = 148; y >= 0; y--) {
        const int z = y * 8 > g_dvHz + 8 ? (int)hud::udiv((u32)g_dvNum, (u32)(y * 8 - g_dvHz)) - g_dvD0 : 99999;
        zz[y] = (short)(z > 15360 ? 15360 : z), ss[y] = z > 15360 && y < 148 ? ss[y + 1] : (short)((y * 8 - g_dvHz + 4) * q >> 7);
      }
    }
    tz = zz, ts = ss;
  }
  const u8 *tf = kGrF + r.f * 149;
  const int cx = 138 * 16 + 8;
  const int nL = r.nl ? r.li : 1, nR = r.nl ? r.nl - 1 - r.li : 1;  // lanes at our left, right
  for (int y = 0; y < 148; y++) {
    int f = tf[y] * r.al >> 8;
    if (g_dvHz != 240 && r.f == kGrN - 1) {  // its own fade under the higher horizon
      const int u = (y - (g_dvHz >> 3) - 11) * 256 / 34, g = (148 - y) * 256 / 12;
      f = (u < 0 ? 0 : u > 256 ? 256 : u) * (g > 256 ? 256 : g) >> 8, f = (f > 255 ? 255 : f) * r.al >> 8;
    }
    if (r.reveal < 256) {  // coming up from the screen's foot
      const int q = (y - 150) * 256 / 12 + r.reveal * 14;
      f = q <= 0 ? 0 : q < 256 ? f * q >> 8 : f;
    }
    if (f <= 0)
      continue;
    const int z = tz[y], z1 = tz[y + 1], s = ts[y];
    if (z1 >= r.zEnd)
      continue;
    auto px = [&](int x) { return cx + ((x + g_dvLat) * s >> 12); };  // 1/256 m x px/256 a metre -> 1/16 px
    if (r.mid != 2)
      dvSpan(y, px(-kDvLane), px(kDvLane), r.lane, f);
    // how much of this row a stroke of the dashes takes (3.4 m of 8)
    int dash = 0;
    {
      const int a = (z1 + g_dvDist) & 2047, b = a + (z - z1), len = b - a < 1 ? 1 : b - a;
      int in = (b < 870 ? b : 870) - a;
      in = in < 0 ? 0 : in;
      if (b > 2048)
        in += (b - 2048 < 870 ? b - 2048 : 870);
      dash = len >= 2048 ? 108 : in >= len ? 256 : (int)hud::udiv((u32)in << 8, (u32)len);
    }
    const int hw = 21;  // 0.08 m
    auto line = [&](int x, bool dashed, Rgb c) { dvSpan(y, px(x - hw), px(x + hw) + 4, c, dashed ? f * dash >> 8 : f); };
    for (int side = -1; side <= 1; side += 2) {
      const int n = side < 0 ? nL : nR;
      if (r.mid == 2) {  // the opening's two lines alone
        line(side * (r.mid0 ? r.mid0 : kDvLane + 947), false, r.mid0 ? r.lane : dim);
        continue;
      }
      if (r.mid == side) {  // the centre line, yellow, open where one turns; the way back beyond it
        if (z < r.mid0 || z1 > r.mid1)
          line(side * 540, false, Rgb{ 226, 176, 40 });
        line(side * 1610, false, dim);
        continue;
      }
      line(side * kDvLane, n > 0, white);
      const int lw = r.nl ? r.lw : 947;
      for (int i = 1; i <= n; i++)
        line(side * (kDvLane + i * lw), i < n, i < n ? white : dim);
    }
    if (r.band) {
      const int s0 = ((z + z1) >> 1) - r.band0, k = dvBandAt(r, s0) * f >> 8;
      if (k > 0) {
        const Rgb c = dvBandCol(s0, now);
        dvSpan(y, px(-230) - 16, px(230) + 16, c, k * 40 >> 8);  // its light on the road
        dvSpan(y, px(-230), px(230), c, k);
      }
    }
  }
}
// ---- the bends: points of the way ------------------------------------------------------------------------------------------------
extern bool g_dvMap;
P8 dvP(int x, int z) {
  int d = z + g_dvD0;
  d = d < 300 ? 300 : d;
  P8 p;
  x += g_dvMap ? 0 : g_dvLat;
  const u32 ax = (u32)(x < 0 ? -x : x);
  const int q = (int)hud::udiv(ax * (u32)g_dvF, (u32)d);
  p.x = 1108 + (x < 0 ? -q : q);
  p.y = g_dvHz + (int)hud::udiv((u32)g_dvNum, (u32)d);
  return p;
}
// a convex polygon in one colour, points in 1/8 px: four lines a row, each from its left side to its right one (the sides walked down, no
// pixel looked at that is not in it); the cover of a side's pixel to 1/256
typedef u32 __attribute__((may_alias)) MpPx;
alignas(8) u8 g_glow[277 * 148];
alignas(8) int g_fillA = 0;  // not 0: a polygon goes into g_glow with this strength (the most of them stays)
void mpFill(const P8 *p, int k, Rgb c) {
  const int kSub = 148 * 4;
  alignas(8) static int le[kSub], ri[kSub];
  int lo = p[0].y, hi = p[0].y;
  for (int i = 1; i < k; i++)
    lo = p[i].y < lo ? p[i].y : lo, hi = p[i].y > hi ? p[i].y : hi;
  int i0 = lo >> 1, i1 = hi >> 1;  // lines at 1, 3, 5, 7 eighths of a row
  i0 = i0 < 0 ? 0 : i0, i1 = i1 > kSub ? kSub : i1;
  if (i0 >= i1)
    return;
  for (int i = i0; i < i1; i++)
    le[i] = 0x7fffffff, ri[i] = -0x7fffffff;
  for (int i = 0; i < k; i++) {
    P8 a = p[i], b = p[i + 1 < k ? i + 1 : 0];
    if (a.y == b.y)
      continue;
    if (a.y > b.y) {
      const P8 t = a;
      a = b, b = t;
    }
    int f = a.y >> 1, e = b.y >> 1;
    f = f < i0 ? i0 : f, e = e > i1 ? i1 : e;
    if (f >= e)
      continue;
    const int dx = b.x - a.x;
    int sl = (int)hud::udiv((u32)(dx < 0 ? -dx : dx) << 13, (u32)(b.y - a.y));
    sl = dx < 0 ? -sl : sl;
    int x = (a.x << 13) + sl * (2 * f + 1 - a.y);
    for (int j = f; j < e; j++, x += 2 * sl) {
      const int v = x >> 8;
      le[j] = v < le[j] ? v : le[j], ri[j] = v > ri[j] ? v : ri[j];
    }
  }
  const int cl = g_clipL > 7 ? g_clipL : 7, cr = g_clipR < 270 ? g_clipR : 270;
  const u32 full = (u32)c.b | (u32)c.g << 8 | (u32)c.r << 16;
  for (int y = i0 >> 2; y <= (i1 - 1) >> 2; y++) {
    int j0 = y * 4, j1 = j0 + 4;
    j0 = j0 < i0 ? i0 : j0, j1 = j1 > i1 ? i1 : j1;
    int a = 0x7fffffff, sa = -0x7fffffff, b = -0x7fffffff, sb = 0x7fffffff;
    for (int j = j0; j < j1; j++)
      a = le[j] < a ? le[j] : a, sa = le[j] > sa ? le[j] : sa, b = ri[j] > b ? ri[j] : b, sb = ri[j] < sb ? ri[j] : sb;
    if (b <= a || b <= cl * 256 || a >= cr * 256)
      continue;
    a >>= 8, b = (b + 255) >> 8, sa = (sa + 255) >> 8, sb >>= 8;
    a = a < cl ? cl : a, b = b > cr ? cr : b;
    if (j1 - j0 < 4 || sb <= sa)
      sa = sb = b;  // no pixel wholly in it
    if (g_fillA)
      sa = sb = b;
    sa = sa < a ? a : sa > b ? b : sa, sb = sb < sa ? sa : sb > b ? b : sb;
    MpPx *q = (MpPx *)(g_hud + y * W * 4);
    for (int x = a; x < b; x++) {
      if (x == sa && sb > sa) {
        for (; x < sb; x++)
          q[x] = full;
        if (x >= b)
          break;
      }
      int v = 0;
      for (int j = j0; j < j1; j++) {
        const int l = le[j] > x * 256 ? le[j] : x * 256, h = ri[j] < x * 256 + 256 ? ri[j] : x * 256 + 256;
        v += h > l ? h - l : 0;
      }
      if (g_fillA) {
        const int a = v * g_fillA >> 10;
        u8 &t = g_glow[y * W + x];
        t = a > t ? (u8)a : t;
        continue;
      }
      v >>= 2;
      if (v > 0) {  // two colours at a time
        const u32 o = q[x], w = 256 - (u32)v;
        q[x] = (((o & 0xff00ff) * w + (full & 0xff00ff) * (u32)v) >> 8 & 0xff00ff) | (((o & 0xff00) * w + (full & 0xff00) * (u32)v) >> 8 & 0xff00);
      }
    }
  }
}
void mpPoly(const int *vx, const int *vz, int n, Rgb c) {  // cut at the near and far ends, then filled
  const int kN = -1180, kF = g_hiW ? 150000 : g_dvD0 > 3000 ? 24000 : 18500;
  int ax[24], az[24], bx[24], bz[24], m = 0, k = 0;  // up to 20 points and one more a cut
  for (int i = 0; i < n; i++) {
    const int j = i + 1 < n ? i + 1 : 0;
    const bool in = vz[i] >= kN, jn = vz[j] >= kN;
    if (in)
      ax[m] = vx[i], az[m++] = vz[i];
    if (in != jn) {
      const int d = vz[j] - vz[i], t = kN - vz[i];
      const u32 q = hud::udiv((u32)(t < 0 ? -t : t) << 10, (u32)(d < 0 ? -d : d));
      ax[m] = vx[i] + (int)(((vx[j] - vx[i]) >> 2) * (int)q >> 8), az[m++] = kN;
    }
  }
  for (int i = 0; i < m; i++) {
    const int j = i + 1 < m ? i + 1 : 0;
    const bool in = az[i] <= kF, jn = az[j] <= kF;
    if (in)
      bx[k] = ax[i], bz[k++] = az[i];
    if (in != jn) {
      const int d = az[j] - az[i], t = kF - az[i];
      const u32 q = hud::udiv((u32)(t < 0 ? -t : t) << 10, (u32)(d < 0 ? -d : d));
      bx[k] = ax[i] + (int)(((ax[j] - ax[i]) >> 2) * (int)q >> 8), bz[k++] = kF;
    }
  }
  if (k < 3)
    return;
  P8 p[24];
  int lo = 0x7fffffff, hi = -0x7fffffff;
  for (int i = 0; i < k; i++) {
    p[i] = dvP(bx[i], bz[i]);
    p[i].x = p[i].x > 24000 ? 24000 : p[i].x < -24000 ? -24000 : p[i].x;
    lo = p[i].x < lo ? p[i].x : lo, hi = p[i].x > hi ? p[i].x : hi;
  }
  if (hi < 0 || lo > W * 8)
    return;
  mpFill(p, k, c);
}
alignas(8) bool g_dvClear = false;  // a U-turn, a roundabout: its far side stays clear
int dvFade(int y8) {  // as the rows' strength
  const int y = y8 >> 3, h = g_dvHz >> 3;
  int a = g_dvClear ? (y - h - 11) * 256 / 16 : (y - h - 13) * 256 / 40, b = g_dvClear ? 256 : (147 - y) * 256 / 12;
  a = a < 0 ? 0 : a > 256 ? 256 : a, b = b < 0 ? 0 : b > 256 ? 256 : b;
  return a * b >> 8;
}
void dvQuad(int xa, int za, int xb, int zb, int xc, int zc, int xd, int zd, Rgb c, int k) {
  const int lim = 9000;
  if ((za < -430 && zb < -430 && zc < -430 && zd < -430) || za > 16000 || zc > 16000 || xa > lim || xa < -lim || xc > lim || xc < -lim)
    return;
  P8 q[4] = { dvP(xa, za), dvP(xb, zb), dvP(xc, zc), dvP(xd, zd) };
  k = k * dvFade((q[0].y + q[2].y) >> 1) >> 8;
  if (k < 8)
    return;
  if (g_dvClear)  // solid, its strength in its colour: pieces lie over each other, no seams
    fillQuadW(q, Rgb{ (u8)(c.r * k >> 8), (u8)(c.g * k >> 8), (u8)(c.b * k >> 8) }, 16);
  else
    fillQuadW(q, c, (u32)(k + 8) >> 4);
}
void dvSeg(int x0, int z0, int x1, int z1, int hw, Rgb c, int k) {  // a line on the ground, in pieces
  const int dx = x1 - x0, dz = z1 - z0, ax = dx < 0 ? -dx : dx, az = dz < 0 ? -dz : dz;
  const int n = (ax > az ? ax : az) / 700 + 1;
  const int inv = (int)hud::udiv(4096u, (u32)n);
  for (int i = 0; i < n; i++) {
    const int a = i * inv, b = i + 1 == n ? 4096 : a + inv;
    const int xa = x0 + (dx * a >> 12), za = z0 + (dz * a >> 12), xb = x0 + (dx * b >> 12), zb = z0 + (dz * b >> 12);
    if (ax > az)
      dvQuad(xa, za - hw, xa, za + hw, xb, zb + hw, xb, zb - hw, c, k);
    else
      dvQuad(xa - hw, za, xa + hw, za, xb + hw, zb, xb - hw, zb, c, k);
  }
}
int dvSin(int a16) {  // a in 1/16 degree, x 1024
  const int d = a16 >> 4, f = a16 & 15, s = hud::isin(d);
  return s + ((hud::isin(d + 1) - s) * f >> 4);
}
struct DvWay {
  int ls, r, deg, dir, arc;  // straight to ls, a bend of deg degrees (radius r) to dir (1 right, -1 left), straight on
};
void dvAt(const DvWay &w, int s, int o, int &x, int &z) {  // s along the way, o across it (to the right)
  if (s <= w.ls || !w.deg) {
    x = o, z = s;
    return;
  }
  const int oo = o * w.dir;  // to the inside
  int t = s - w.ls;
  const int a16 = t >= w.arc ? w.deg * 16 : (int)hud::udiv((u32)(t * w.deg * 16), (u32)w.arc);
  const int sn = dvSin(a16), cs = dvSin(a16 + 90 * 16), rr = w.r - oo;
  x = w.r - (rr * cs >> 10), z = w.ls + (rr * sn >> 10);
  if (t > w.arc)
    t -= w.arc, x += t * sn >> 10, z += t * cs >> 10;
  x *= w.dir;
}
void dvStrip(const DvWay &w, int o0, int o1, int s0, int s1, Rgb c, int k, const DvRoad *band, u32 now) {
  const int step = 220;
  for (int s = s0; s < s1; s += step) {
    const int e = s + step > s1 ? s1 : s + step;
    int k2 = k;
    Rgb cc = c;
    if (band) {
      const int m = ((s + e) >> 1) - band->band0;
      k2 = dvBandAt(*band, m);
      cc = dvBandCol(m, now);
    }
    if (k2 < 8)
      continue;
    int x[4], z[4];
    dvAt(w, s, o0, x[0], z[0]), dvAt(w, s, o1, x[1], z[1]), dvAt(w, e, o1, x[2], z[2]), dvAt(w, e, o0, x[3], z[3]);
    dvQuad(x[0], z[0], x[1], z[1], x[2], z[2], x[3], z[3], cc, k2);
  }
}
// v2.0-test26: round the turn the way lies flat across the picture, a pixel or two high and dark: its light there at least 5 px, bright, gone at its end
int mpLen(int x, int y);  // nexthudmap.h
void mpUnit(int x, int y, int &ux, int &uy);
void dvTurnFine(const DvWay &w, int s1, int s00, u32 now) {
  const int s0 = w.ls - 300, l = s1 - w.ls - w.arc;
  int x, z;
  dvAt(w, s0, 0, x, z);
  P8 a = dvP(x, z);
  for (int s = s0; s < s1; s += 220) {
    dvAt(w, s + 220, 0, x, z);
    const P8 b = dvP(x, z);
    int ux, uy;
    if (mpLen(b.x - a.x, b.y - a.y) < 6)
      continue;
    mpUnit((b.x - a.x) * 16, (b.y - a.y) * 16, ux, uy);
    const int t = s - w.ls, in = t >= w.arc ? 256 : t < 0 ? 100 : 100 + (int)hud::udiv((u32)t * 200u, (u32)(w.arc | 1)), h = 20 * (in > 256 ? 256 : in) >> 8;
    const int e = (int)hud::udiv((u32)(s1 - s) * 400u, (u32)(l < 1 ? 1 : l)), le = (b.x - 42 * 8) * 256 / (20 * 8), k0 = e > 256 ? 256 : e, k = le < 256 ? (le < 0 ? 0 : k0 * le >> 8) : k0,  // softly gone before the gear at the left
              px = uy * h >> 12, py = -ux * h >> 12, ex = ux * 6 >> 12, ey = uy * 6 >> 12;
    const Rgb c = dvBandCol(s - s00, now);
    const P8 q[4] = { { a.x - px, a.y - py }, { a.x + px, a.y + py }, { b.x + px + ex, b.y + py + ey }, { b.x - px + ex, b.y - py + ey } };
    if (k > 8 && h > 2)
      mpFill(q, 4, Rgb{ (u8)(c.r * k >> 8), (u8)(c.g * k >> 8), (u8)(c.b * k >> 8) });
    a = b;
  }
}
// ---- a way of any shape: a U-turn, a roundabout ----------------------------------------------------------------------------------
struct DvPath {
  int n;
  short x[80], z[80];
  int s[80];         // how far along
  short nx[80], nz[80];  // across it, to the right, x 256
};
alignas(8) DvPath g_dvPath;
void dvAdd(int x, int z) {
  DvPath &p = g_dvPath;
  if (p.n < 80)
    p.x[p.n] = (short)x, p.z[p.n] = (short)z, p.n++;
}
int dvLen(int x, int z) {
  u32 v = (u32)(x * x) + (u32)(z * z), b = 1u << 30, o = 0;
  if (!v)
    return 0;
  b = 1u << ((31 - __builtin_clz(v)) & 30);
  for (; b; b >>= 2)
    if (v >= o + b)
      v -= o + b, o = (o >> 1) + b;
    else
      o >>= 1;
  return (int)o;
}
// a lane's arrow painted on the road at x, z (1/256 m of the view, its foot), along the way (ux, uz: the way ahead there, x 4096, uz as long as
// it is on the road). Every point is laid on the ground and seen from the camera as the road is: it leans exactly as its lane does.
// THE DRIVER'S RULE (2026-12-25): every lane mark ALWAYS leans along its lane; never set one upright.
struct DvPaint {
  int x, z, nx, nz, tx, tz, su, sv, ox;
  Rgb c;
  void poly(const int *u, const int *v, int n) const {
    int vx[8], vz[8];
    for (int i = 0; i < n; i++) {
      const int a = (u[i] + ox) * su >> 5, b = v[i] * sv >> 5;
      vx[i] = x + (a * nx >> 12) + (b * tx >> 11), vz[i] = z + (a * nz >> 12) + (b * tz >> 11);
    }
    mpPoly(vx, vz, n, c);
  }
  void line(int u0, int v0, int u1, int v1) const {  // a stroke, 14 wide, its ends a little on
    int du = u1 - u0, dv = v1 - v0;
    const int l = dvLen(du < 0 ? -du : du, dv < 0 ? -dv : dv);
    if (l < 1)
      return;
    const int inv = (int)hud::udiv(4096u, (u32)l), pu = -dv * 7 * inv >> 12, pv = du * 7 * inv >> 12, eu = du * 2 * inv >> 12, ev = dv * 2 * inv >> 12;
    const int u[4] = { u0 - eu + pu, u1 + eu + pu, u1 + eu - pu, u0 - eu - pu }, v[4] = { v0 - ev + pv, v1 + ev + pv, v1 + ev - pv, v0 - ev - pv };
    poly(u, v, 4);
  }
  void head(int u0, int v0, int u1, int v1, int u2, int v2) const {
    const int u[3] = { u0, u1, u2 }, v[3] = { v0, v1, v2 };
    poly(u, v, 3);
  }
};
void dvArrow(const Lane &ln, int x, int z, int ux, int uz, int half) {
  if (z < -1500 || z > 9000)
    return;
  const P8 f = dvP(x, z < -1000 ? -1000 : z);
  if (f.x < -900 || f.x > W * 8 + 900)
    return;
  alignas(8) int ways[8];
  bool named = false;
  const u32 nw = laneWays(ln, ways, &named);
  if (!nw)
    return;
  bool straight = false;
  int lo = -22, hi = 22;
  for (u32 k = 0; k < nw; k++) {
    const int w = wayOf(ways[k]), e = w == 2 || w == -2 ? 50 : w == 3 || w == -3 ? 44 : w ? 52 : 22;
    straight |= w == 0;
    if (w >= 0)
      hi = e > hi ? e : hi;
    if (w <= 0)
      lo = -e < lo ? -e : lo;
  }
  if (nw == 1 && lo == -22 && hi > 22)
    lo = -7;
  if (nw == 1 && hi == 22 && lo < -22)
    hi = 7;
  DvPaint p;
  p.x = x, p.z = z, p.nx = uz, p.nz = -ux >> 1, p.tx = ux, p.tz = uz >> 1;  // twice the way along: the picture's road is half as long
  p.ox = -(lo + hi) / 2;
  p.su = 250;  // 1/256 m a unit x 32: a head 1.3 m wide, the whole 6 m of the picture long
  const int room = (int)hud::udiv((u32)(half * 13 / 16) * 64u, (u32)(hi - lo));
  p.su = p.su > room ? room : p.su, p.sv = p.su * 15 / 8;
  const Rgb on = g_routeM ? kRouteM[0] : kCyan, white = ln.status >= 2 ? Rgb{ 250, 252, 255 } : ln.status >= 1 ? Rgb{ 194, 199, 204 } : Rgb{ 104, 112, 121 };
  for (int k = (int)nw - 1; k >= 0; k--) {  // the way to take last, over the others
    const int w = wayOf(ways[k]), s = w < 0 ? -1 : 1, a = w * s;
    const bool combo = straight && nw > 1;
    p.c = named && k == 0 ? on : white;
    if (w == 0) {
      p.line(0, 0, 0, 72), p.head(-22, 66, 0, 106, 22, 66);
    } else if (a == 1) {
      const int y = combo ? 30 : 54;
      p.line(0, 0, 0, y - 10), p.line(0, y - 10, s * 4, y - 3), p.line(s * 4, y - 3, s * 12, y), p.line(s * 12, y, s * 28, y);
      p.head(s * 26, y + 20, s * 52, y, s * 26, y - 20);
    } else if (a == 3) {
      const int y = combo ? 26 : 46;
      p.line(0, 0, 0, y), p.line(0, y, s * 22, y + 24), p.head(s * 8, y + 38, s * 42, y + 46, s * 36, y + 8);
    } else {
      p.line(0, 0, 0, 52), p.line(0, 52, s * 5, 63), p.line(s * 5, 63, s * 16, 68), p.line(s * 16, 68, s * 27, 63), p.line(s * 27, 63, s * 32, 52), p.line(s * 32, 52, s * 32, 40);
      p.head(s * 14, 44, s * 32, 8, s * 50, 44);
    }
  }
}
void dvBez(int x0, int z0, int x1, int z1, int x2, int z2, int n) {  // from the point before to x2, z2
  const int st = (int)hud::udiv(256u, (u32)n);
  for (int i = 1; i <= n; i++) {
    const int t = i == n ? 256 : i * st, u = 256 - t;
    dvAdd((x0 * (u * u >> 4) + x1 * (2 * u * t >> 4) + x2 * (t * t >> 4)) >> 12, (z0 * (u * u >> 4) + z1 * (2 * u * t >> 4) + z2 * (t * t >> 4)) >> 12);
  }
}
void dvPathEnd() {
  DvPath &p = g_dvPath;
  p.s[0] = 0;
  for (int i = 0; i < p.n; i++) {
    const int a = i ? i - 1 : 0, b = i + 1 < p.n ? i + 1 : i, dx = p.x[b] - p.x[a], dz = p.z[b] - p.z[a], l = dvLen(dx, dz);
    if (i)
      p.s[i] = p.s[i - 1] + dvLen(p.x[i] - p.x[i - 1], p.z[i] - p.z[i - 1]);
    const u32 k = hud::udiv(65536u, (u32)(l < 1 ? 1 : l));
    p.nx[i] = (short)(dz * (int)k >> 8), p.nz[i] = (short)(-dx * (int)k >> 8);
  }
}
void dvAlong(int o0, int o1, int s0, int s1, Rgb c, int k, bool band, u32 now) {  // between o0 and o1 across, s0 .. s1 along
  const DvPath &p = g_dvPath;
  const int all = p.s[p.n - 1];
  for (int i = 0; i + 1 < p.n; i++) {
    const int m = (p.s[i] + p.s[i + 1]) >> 1;
    if (m < s0 || m > s1)
      continue;
    int k2 = k;
    Rgb cc = c;
    if (band) {  // bright by the car, weaker along the way, gone at its end
      const int u = (int)hud::udiv((u32)m << 8, (u32)(all < 1 ? 1 : all)), e = (all - m) * 256 / 1100;
      k2 = 256 - (u * 60 >> 8);  // v2.0-test26: was 130, too weak round the turn
      k2 = e < 256 ? k2 * e >> 8 : k2;
      cc = dvBandCol(m, now);
      cc = { (u8)((cc.r * k2 + c.r * (256 - k2)) >> 8), (u8)((cc.g * k2 + c.g * (256 - k2)) >> 8), (u8)((cc.b * k2 + c.b * (256 - k2)) >> 8) };
      k2 = 256;
    }
    const int xa = p.x[i], za = p.z[i], xa1 = p.x[i + 1], za1 = p.z[i + 1];
    // a pixel over the next piece
    const int dd = (za1 + g_dvD0) >> 4, more = i + 2 < p.n ? 24 + (dd * dd >> 9) : 0, xb = xa1 - (more * p.nz[i + 1] >> 8), zb = za1 + (more * p.nx[i + 1] >> 8);
    dvQuad(xa + (o0 * p.nx[i] >> 8), za + (o0 * p.nz[i] >> 8), xa + (o1 * p.nx[i] >> 8), za + (o1 * p.nz[i] >> 8), xb + (o1 * p.nx[i + 1] >> 8), zb + (o1 * p.nz[i + 1] >> 8),
           xb + (o0 * p.nx[i + 1] >> 8), zb + (o0 * p.nz[i + 1] >> 8), cc, k2);
  }
}
const int kDvBack = 1080, kDvRing = 1500, kDvRingW = 470;  // a U-turn's width; the ring's middle and half width
void dvRing(int zc, int r0, int r1, Rgb c, int k) {
  for (int a = 0; a < 360; a += 10) {
    const int s0 = hud::isin(a), c0 = hud::isin(a + 90), s1 = hud::isin(a + 14), c1 = hud::isin(a + 104);
    dvQuad(r0 * s0 >> 10, zc - (r0 * c0 >> 10), r1 * s0 >> 10, zc - (r1 * c0 >> 10), r1 * s1 >> 10, zc - (r1 * c1 >> 10), r0 * s1 >> 10, zc - (r0 * c1 >> 10), c, k);
  }
}
void dvArm(int zc, int a, int o0, int o1, int from, int to, Rgb c, int k) {  // a road out of the ring, a degrees round from ours
  const int sn = hud::isin(a), cs = hud::isin(a + 90);
  for (int d = from; d < to; d += 600) {
    const int e = d + 800 > to ? to : d + 800, k3 = k * (int)hud::udiv((u32)(to - d) << 8, (u32)(to - from)) >> 8;
    dvQuad((d * sn + o0 * cs) >> 10, zc - ((d * cs - o0 * sn) >> 10), (d * sn + o1 * cs) >> 10, zc - ((d * cs - o1 * sn) >> 10), (e * sn + o1 * cs) >> 10,
           zc - ((e * cs - o1 * sn) >> 10), (e * sn + o0 * cs) >> 10, zc - ((e * cs - o0 * sn) >> 10), c, k3);
  }
}
// a roundabout, its middle at zc: the ring, its roads, the way through it (d: 1 anticlockwise, -1 left-hand traffic)
void dvRoundabout(const State &st, int zc, int d, Rgb lane) {
  const bool uturn = st.type == 19;
  const int e = uturn ? hud::kRbUturn : d * (st.angle < -180 ? -180 : st.angle > 180 ? 180 : st.angle), A = hud::rbArc(e);
  const u32 n = st.type >= 28 ? (u32)st.type - 27 : 0;
  int roads[8];
  const u32 nr = n < 5 ? hud::passedExits(roads, n, A) : 0;
  alignas(8) const Rgb white = { 222, 230, 238 }, dim = { 120, 135, 150 };
  const Rgb side = { (u8)(lane.r * 5 >> 3), (u8)(lane.g * 5 >> 3), (u8)(lane.b * 5 >> 3) };
  dvRing(zc, kDvRing + kDvRingW, kDvRing + kDvRingW + 40, dim, 256);
  for (u32 i = 0; i <= nr; i++) {
    const int a = d * (i == nr ? A : 180 - roads[i]);
    dvArm(zc, a, -kDvLane, kDvLane, kDvRing + 300, kDvRing + 5200, i == nr ? lane : side, 256);
    dvArm(zc, a, -kDvLane - 24, -kDvLane + 24, kDvRing + kDvRingW + 80, kDvRing + 5200, dim, 256);
    dvArm(zc, a, kDvLane - 24, kDvLane + 24, kDvRing + kDvRingW + 80, kDvRing + 5200, dim, 256);
  }
  dvArm(zc, 0, -kDvLane, kDvLane, kDvRing + 300, kDvRing + kDvRingW + 200, lane, 256);
  dvRing(zc, kDvRing - kDvRingW, kDvRing + kDvRingW, lane, 256);
  dvRing(zc, kDvRing - kDvRingW - 44, kDvRing - kDvRingW, white, 256);
  // the way: in, round, out; the corners eased (30 degrees each)
  g_dvPath.n = 0;
  const int in = kDvRing * 1182 >> 10, z0 = zc - in - 700;  // 1 / cos 30
  for (int z = 160; z < z0; z += 500)
    dvAdd(0, z);
  dvAdd(0, z0);
  auto at = [&](int a, int rr, int &x, int &z) { x = d * (rr * hud::isin(a) >> 10), z = zc - (rr * hud::isin(a + 90) >> 10); };
  int x1, z1, x2, z2;
  at(30, kDvRing, x1, z1);
  dvBez(0, z0, 0, zc - in, x1, z1, 6);
  for (int a = 38; a < A - 30; a += 8)
    at(a, kDvRing, x1, z1), dvAdd(x1, z1);
  at(A - 30, kDvRing, x1, z1);
  dvAdd(x1, z1);
  at(A, in, x2, z2);
  int x3, z3;
  at(A, in + 700, x3, z3);
  dvBez(x1, z1, x2, z2, x3, z3, 6);
  for (int q = 1100; q <= 2300; q += 400)
    at(A, in + q, x3, z3), dvAdd(x3, z3);
  dvPathEnd();
}
// ---- the cars --------------------------------------------------------------------------------------------------------------------
alignas(8) int g_dvYaw = 0;   // the car turned in the view, to the right, steps of 1.3 degrees (nexthudmap.h)
alignas(8) u32 g_dvYawT = 0;
void dvPic(const Rp &p, bool left, u32 k) {  // a picture of a car at the camera's size about ours on the road (138.5, 117); between two sizes no step
  const int K = g_dvK * 205 >> 8;  // kDvOwn
  if (K > 253) {
    if (left)
      rpDrawM(p, k);
    else
      rpDraw(p, 0, 0, k);
    return;
  }
  g_carKeep = false;
  const u8 *o = rpOpen(p, 1), *pal = carPal(p.pal);
  g_carKeep = true;
  const int inv = (int)hud::udiv(65536u * 16u, (u32)K);  // the picture's px a screen px x 4096
  const int px = left ? W - p.x - p.w : p.x;
  int x0 = (138 * 256 + 128 + ((px * 2 - W) * K >> 1)) >> 8, x1 = ((138 * 256 + 128 + (((px + p.w) * 2 - W) * K >> 1)) >> 8) + 1;
  int y0 = (117 * 256 + (p.y - 117) * K) >> 8, y1 = ((117 * 256 + (p.y + p.h - 117) * K) >> 8) + 1;
  x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > W ? W : x1, y1 = y1 > 148 ? 148 : y1;
  for (int y = y0; y < y1; y++) {
    int v[4];
    for (int j = 0; j < 4; j++) {
      const int q = 117 * 4096 + ((y * 8 + j * 2 + 1 - 117 * 8) * inv >> 3) - p.y * 4096;
      v[j] = q < 0 || (q >> 12) >= p.h ? -1 : (q >> 12) * p.w;
    }
    for (int x = x0; x < x1; x++) {
      u32 t[4] = { 0, 0, 0, 0 };
      for (int i = 0; i < 4; i++) {
        const int q = 138 * 4096 + 2048 + ((x * 8 + i * 2 + 1 - 138 * 8 - 4) * inv >> 3) - px * 4096;
        int u = q >> 12;
        if (q < 0 || u >= p.w)
          continue;
        u = left ? p.w - 1 - u : u;
        for (int j = 0; j < 4; j++)
          if (v[j] >= 0) {
            const u8 *a = pal + o[v[j] + u] * 4;
            t[0] += a[0], t[1] += a[1], t[2] += a[2], t[3] += a[3];
          }
      }
      if (t[0] | t[1] | t[2] | t[3]) {
        const u8 a[4] = { (u8)(t[0] >> 4), (u8)(t[1] >> 4), (u8)(t[2] >> 4), (u8)(t[3] >= 4000 ? 255 : t[3] >> 4) };
        rpPx(x, y, a, k);
      }
    }
  }
}
inline void lightAdd(int x, int y, Rgb c, int k);
int blindLamp(int s, u32 now);
void bpSigns(u32 now);
void dvWaves(u32 now);
void bpSignStep(const State &st, bool map, u32 now);
void bpPlain(bool floor);
#include "nexthudothers.h"
const int kDvOwn = 205;  // of 256: our car's size in the view (the driver: smaller cars)
// the turn signal on the car itself (the driver: no chevrons in this view): the lamp's light on the road under it, then the lamp on it
void dvSignal(bool lamp) {
  const int sig = g_turnNow & 3, K = g_dvK * kDvOwn >> 8;
  if (!sig || !g_blinkE)
    return;
  const int w = (lamp ? 12 : 14) * K >> 8, cy = 127 - (10 * g_dvK >> 8);
  const u32 inv = hud::udiv(65536u, (u32)K);
  for (int s = 0; s < 2; s++) {
    if (!(sig >> s & 1))
      continue;
    const int cx = s ? 138 + w : 138 - w;
    for (int y = -14; y <= 14; y++)
      for (int x = -21; x <= 21; x++) {
        const int px = cx + x, py = cy + y;
        if (!lamp) {
          const int d = x * x * 196 + y * y * 441;
          if (d < 86436) {
            const int q = (86436 - d) >> 8;  // 0 .. 337
            lightAdd(px, py, Rgb{ 255, 130, 10 }, (q * q >> 8) * (int)g_blinkE * 3 >> 11);
          }
          continue;
        }
        const int e = (int)((u32)(x * x * 32 + y * y * 130) * inv >> 8);
        if (e >= 784 || px < 7 || px > 269 || py < 4 || py > 148)
          continue;
        const int k = (e < 400 ? 256 : (784 - e) * 2 / 3) * (int)g_blinkE >> 8, m = e < 120 ? 50 : 0;
        const int c[3] = { 8 + m, 140 + m, 255 };
        u8 *o = g_hud + (py * W + px) * 4;
        for (int q = 0; q < 3; q++)
          o[q] = (u8)(o[q] + ((c[q] - o[q]) * (k > 256 ? 256 : k) >> 8));
      }
  }
}
// v1.8-test28 (the driver): the hazard lights at the car's front too: at both front corners, their light on the road before them
void dvHazard() {
  // v2.0 (the driver): a turn signal too, on its own side; the corners go with the car when it is turned
  const int sig = g_turnNow & 3;
  if (!sig || !g_blinkE)
    return;
  const int K = g_dvK * kDvOwn >> 8, w = 13 * K >> 8, tn = g_dvYaw < 0 ? -g_dvYaw : g_dvYaw, on = (g_dvYaw < 0 ? -1 : 1) * ((tn > 34 ? 34 * 5 + (tn - 34) * 3 : tn * 5) * K >> 11), cy = 119 - ((24 - (tn > 16 ? (tn - 16) / 4 : 0)) * K >> 8);
  for (int s = 0; s < 2; s++) {
    if (!(sig >> s & 1))
      continue;
    const int cx = (s ? 138 + w : 138 - w) + on;
    for (int y = -11; y <= 11; y++)
      for (int x = -17; x <= 17; x++) {
        const int d = x * x * 130 + y * y * 300;
        if (d < 36300) {
          const int q = (36300 - d) / 142;  // 0 .. 255
          lightAdd(cx + x, cy + y, Rgb{ 255, 140, 14 }, (q * q >> 8) * (int)g_blinkE * 5 >> 11);
        }
      }
  }
}
// v1.8-test20: its shadow on the road, soft. v2.0-test10 (the driver: "its front looks lifted"): it lay across whatever way the car was turned, and
// the front wheels stood over bare road: now it lies along the car, on the road's own picture (1/256 m), darker right under it
void dvShadow() {
  const int K = g_dvK * kDvOwn >> 8, a = (g_dvYaw < 0 ? -g_dvYaw : g_dvYaw) * 330 >> 4;  // 1/16 degree
  const int sn = g_dvYaw < 0 ? -dvSin(a) : dvSin(a), cs = dvSin(a + 1440), inv = (int)hud::udiv(65536u, (u32)(K < 32 ? 32 : K));
  int y0 = 117 - (37 * K >> 8), y1 = 117 + (34 * K >> 8);
  y1 = y1 > 148 ? 148 : y1;
  for (int y = y0; y < y1; y++) {
    const int up = 87 * 256 + (y - 117) * inv;  // rows under the horizon at the pictures' size x 256
    if (up < 40 * 256)
      continue;
    const int far = (int)hud::udiv(929u * 256 * 256, (u32)up), z = far - 2432 - 520;  // from the car's middle, 1/256 m
    for (int x = 138 - (70 * K >> 8); x <= 138 + (70 * K >> 8); x++) {
      if (x < 1 || x >= W)
        continue;
      const int gx = ((x - 138) * inv >> 4) * (far >> 4) / 175;  // to the right
      const int u = (gx * cs - z * sn) >> 10, v = (gx * sn + z * cs) >> 10;
      const int p = u * 256 / 370, q = v * 256 / 660, d = (p * p + q * q) >> 8;  // 256: the soft edge's middle
      const int k = d < 120 ? 205 : d > 560 ? 0 : (560 - d) * 205 / 440;
      if (k > 0)
        for (int c = 0; c < 3; c++)
          g_hud[(y * W + x) * 4 + c] = (u8)(g_hud[(y * W + x) * 4 + c] * (256 - k) >> 8);
    }
  }
}
// v2.0-test21 (the driver: "a night effect, the headlights too"): with the lights on (g_dvNight of 256, over a second and a half) all is darker away from
// our light: two beams from the front corners over the road, as far as 45 m, a little farther at the right (low beam); the red of our tail lamps on the
// road behind. A factor for each row and column worked out by the road's own depth, so that it lies on it
alignas(8) int g_dvNight = 0;
void nightStep(u32 now) {
  alignas(8) static u32 last = 0;
  const u32 dt = now - last > 200 ? 200 : now - last;
  last = now;
  const int to = nightNow() && g_nightOpt ? 256 : 0, s = (int)dt * 256 / 1500 + 1, d = to - g_dvNight;
  g_dvNight += d > s ? s : d < -s ? -s : d;
  if (d)
    g_fastUntil = now + 100;
}
void dvBeams() {
  if (g_dvNight <= 0)
    return;
  const int K = g_dvK * kDvOwn >> 8, tn = g_dvYaw * 330 >> 4, sn = dvSin(tn < 0 ? tn + 5760 : tn), top = (g_dvHz >> 3) + 3;
  const int y0 = 34 > top ? 34 : top;
  for (int y = y0; y < 148; y++) {
    const int soft = y - y0 < 30 ? (y - y0) * 9 : 256;  // no edge where the darkening begins
    const int up = y * 8 - g_dvHz;
    const int d = up > 8 ? (int)hud::udiv((u32)g_dvNum, (u32)up) : 99999, z = d - g_dvD0;  // half the metres ahead x 256
    const int near = z < 400 ? 0 : z < 1000 ? (z - 400) * 256 / 600 : 256;
    const int inv = (int)hud::udiv((u32)(d > 60000 ? 60000 : d) << 8, (u32)g_dvF);  // 1/256 m each 1/8 px, x 256
    int bc[2] = { 0, 0 }, bf[2] = { 0, 0 }, bh = 1, bi = 0;  // this row's beams: their middles, strength, half width and 256 / it (x 256)
    if (near && z < 6400) {
      bh = 260 + (z * 3 >> 3), bi = (int)hud::udiv(65536u, (u32)(bh > 0 ? bh : 1));
      for (int s = 0; s < 2; s++) {
        const int far = s ? 6200 : 5000, f = z < far ? 256 - (z > 0 ? (int)hud::udiv((u32)z * 256u, (u32)far) : 0) : 0;
        bc[s] = (s ? 1 : -1) * (170 + (z >> 4)), bf[s] = f * (512 - f) >> 8;
      }
    }
    for (int x = 2; x < W - 2; x++) {
      if (y < 48 && x > 190 && g_w.on)
        break;  // the warning's second line
      if (g_auDone && y > 76 && (x < 81 || x > W - 82)) {  // issue #41: the gauges are no part of the road: not darker by night
        const int ax = x < 81 ? x - 40 : x - (W - 40), ay = y - 114;
        if (ax * ax + ay * ay < 32 * 32)
          continue;
      }
      const int gx = ((x - 138) * 8 * inv >> 8) - (z > 0 ? z * sn >> 9 : 0);  // across, at that depth; the beam turns with the car
      int l = 0;
      if (bi)
        for (int s = 0; s < 2; s++) {
          const int q = gx - bc[s], a = q < 0 ? -q : q, e = 256 - (a * bi >> 8);
          if (a < bh && e > 0)
            l += (e * e >> 8) * bf[s] >> 8;
        }
      l = (l > 256 ? 256 : l) * near >> 8;
      int back = 0;  // softly in from our bumper on, out over 5 m
      if (z < -40 && z > -1300 && gx < 460 && gx > -460) {
        const int u = -40 - z, f = u < 420 ? u * 256 / 420 : (1260 - u) * 256 / 840, q = 256 - gx * gx / 827;
        back = f > 0 && q > 0 ? (f * f >> 8) * q >> 8 : 0;
      }
      u8 *p = g_hud + (y * W + x) * 4;
      int dk = 128 - (l * 128 >> 8);
      const int blue = p[0] - p[2], red2 = p[2] - p[0];  // the way's light (blue, or red over the limit) stays as it is
      int own = blue > red2 ? blue : g_ovE || g_lkTo == 4 ? red2 : 0;
      if (g_auK && g_ovE > 128) {  // the aurora: whatever is coloured
        const int hi = p[0] > p[2] ? p[0] : p[2];
        own = hi - (p[1] < hi ? p[1] : hi);
        own = own > 40 ? own * 2 : own;
      } else if (wayNight() && !g_ovE && red2 > 0) {  // the amber way: by its own colour, however bright
        const int v = p[2], e0 = p[0] * kNightBand.r - kNightBand.b * v, e1 = p[1] * kNightBand.r - kNightBand.g * v;
        const int e = (e0 < 0 ? -e0 : e0) + (e1 < 0 ? -e1 : e1);
        own = v > 40 && x > 60 && x < 268 && y > 36 ? e < v * 53 ? v : e < v * 88 ? v / 2 : 0 : 0;
      }
      back = own > 70 ? back / 4 : own > 30 ? back * (90 - own) / 75 : back;
      dk = own > 70 ? dk / 5 : own > 30 ? dk * (90 - own) / 75 : dk;
      const int k = 256 - ((g_dvNight * dk >> 8) * soft >> 8), w = (wayNight() || g_auK ? l * (200 - (own > 200 ? 200 : own)) / 200 : l) * g_dvNight >> 8;  // our beams lie on the road, not on the way's light
      const int b = (p[0] * k >> 8) + (w * 42 >> 8), g = (p[1] * k >> 8) + (w * 49 >> 8), r = (p[2] * k >> 8) + (w * 52 >> 8) + (back * g_dvNight >> 10);
      p[0] = (u8)(b > 255 ? 255 : b), p[1] = (u8)(g > 255 ? 255 : g), p[2] = (u8)(r > 255 ? 255 : r);
    }
  }
}
void dvPools() {  // the street lamps' light on the road, at night
  for (int i = 0; i < g_slN && g_dvNight > 0; i++) {
    const int d = g_slZ[i] + g_dvD0;
    if (g_slZ[i] < -600 || d < 600)
      continue;
    const P8 c = dvP(g_slX[i], g_slZ[i]);
    const int rx = (int)hud::udiv(620u * (u32)g_dvF, (u32)d) >> 3, ry = rx * 5 / 16 + 1, cx = c.x >> 3, cy = c.y >> 3, fa = g_slZ[i] > 5000 ? (9000 - g_slZ[i]) / 16 : 256;
    if (rx < 3 || fa <= 0)
      continue;
    const u32 ix = hud::udiv(65536u, (u32)(rx * rx)), iy = hud::udiv(65536u, (u32)(ry * ry));
    for (int y = -ry; y <= ry; y++)
      for (int x = -rx; x <= rx; x++) {
        const int e = 256 - (int)((x * x * ix + y * y * iy) >> 8);
        if (e > 0 && cy + y > 36)
          lightAdd(cx + x, cy + y, Rgb{ 255, 214, 150 }, (e * e >> 8) * fa * g_dvNight >> 19);
      }
  }
}
// v2.0.2-test60 (the driver: "richer"): green, cyan, blue, violet and pink flow away from us, bent to and fro across the lane like a curtain, brighter and
// darker in folds; a streak of light runs ahead on it every 2.4 s, and it glows over the lane's edges onto the road beside
Rgb auHue(int h) {  // h of 1536
  alignas(8) static const Rgb kAu[7] = { { 36, 240, 168 }, { 30, 206, 255 }, { 62, 112, 255 }, { 148, 72, 255 }, { 255, 72, 208 }, { 126, 92, 255 }, { 36, 240, 168 } };
  const Rgb a = kAu[h >> 8], b = kAu[(h >> 8) + 1];
  const int k = h & 255;
  return Rgb{ (u8)(a.r + ((b.r - a.r) * k >> 8)), (u8)(a.g + ((b.g - a.g) * k >> 8)), (u8)(a.b + ((b.b - a.b) * k >> 8)) };
}
void auPaint(u32 now) {
  if (g_ovE <= 128 || !g_auK) {
    g_icX1 = 0;
    return;
  }
  const int nk = 330 - (g_dvNight * 90 >> 8);  // by night deeper
  const int run = 900 + (int)(now % 2400u) * 9;       // how far ahead the streak is
  const int glow = g_auK * (g_ovE - 128) >> 7;
  const int begin = (int)(now % 2400u) < 400 ? (int)(now % 2400u) * 256 / 400 : 256;
  const int ix0 = g_icX0, ix1 = g_icX1, iy1 = g_icY1;
  g_icX1 = 0;  // of this picture only
  int l16 = 0, r16 = 0, dl = 0, dr = 0;  // its sides, 1/16 px, and how they go from row to row: no jags
  for (int y = 14; y < 152; y++) {
    const int up = y * 8 - g_dvHz;
    int d = up > 8 ? (int)hud::udiv((u32)g_dvNum, (u32)up) : 40000;
    d = d > 40000 ? 40000 : d;
    // the words, their arrows and lines are as they are
    const int end = y < 58 && g_w.on ? 160 : g_wdA[1] && y > 36 ? 212 : W, x0 = y < 34 ? (g_topX < end ? g_topX : end) : 17;
    u8 *row = g_hud + y * W * 4;
    int l = -1, r = -1;  // the lane in this row
    const int i0 = y < iy1 ? ix0 : W, i1 = y < iy1 ? ix1 : W;  // the camera's icon and its limit: as they are
    for (int x = x0; x < end; x++) {
      if (x >= i0 && x < i1)
        continue;
      const u8 *p = row + x * 4;
      if (p[2] - (p[0] < p[1] ? p[0] : p[1]) >= 64)
        l = l < 0 ? x : l, r = x;
    }
    if (l >= 0 && y >= 60 && r16) {
      const int nl = l16 + dl, nr = r16 + dr, el = l * 16 - nl, er = r * 16 - nr;
      dl += (el > 32 ? 32 : el < -32 ? -32 : el) / 16, dr += (er > 32 ? 32 : er < -32 ? -32 : er) / 16;
      l16 = nl + (el > 48 ? 48 : el < -48 ? -48 : el) / 4, r16 = nr + (er > 48 ? 48 : er < -48 ? -48 : er) / 4;
      l = l16 >> 4, r = r16 >> 4;
      l = l < x0 ? x0 : l, r = r >= end ? end - 1 : r;
    } else if (l >= 0)
      l16 = l * 16, r16 = r * 16;
    if (r <= l)
      l = r = -1;
    const int wide = r - l + 1, inv = l < 0 ? 0 : (int)hud::udiv(65536u, (u32)wide);
    const int far = (int)((u32)d / 6u), t4 = (int)(now / 3u);
    const int sway = hud::isin((int)(((u32)d / 40u + now / 14u) % 360u));                       // -1024 .. 1024
    const int fold0 = (int)(((u32)d / 22u + 7200u - now / 9u % 7200u) % 360u);
    int sd = d - run;
    sd = sd < 0 ? -sd : sd;
    const int streak = sd < 1500 ? ((1500 - sd) * 190 / 1500) * begin >> 8 : 0;
    for (int x = x0; x < end; x++) {
      if (x >= i0 && x < i1)
        continue;
      u8 *p = row + x * 4;
      const int mn = p[0] < p[1] ? p[0] : p[1], s = p[2] - mn;
      if (s < 12)
        continue;
      const int u = l < 0 ? 128 : x < l ? 0 : x > r ? 255 : (x - l) * inv >> 8;  // across the lane, of 256
      const int h = (far + t4 + (sway * (u - 128) >> 9) + 1536) % 1536;
      const Rgb c = auHue(h);
      const int fa = fold0 + u * 5 / 4, fold = hud::isin(fa >= 360 ? fa - 360 : fa);
      int q = s * nk >> 8;
      q = q * (214 + (fold * 66 >> 10)) >> 8;
      q = q > 300 ? 300 : q;
      const int e = u < 128 ? u : 255 - u, w = streak * (e > 64 ? 256 : e * 4) >> 8;  // the streak in the lane's middle
      const int v[3] = { mn + (c.b * q >> 8), mn + (c.g * q >> 8), mn + (c.r * q >> 8) };
      for (int i = 0; i < 3; i++) {
        int n = v[i] > 255 ? 255 : v[i];
        n += (255 - n) * w >> 9;
        p[i] = (u8)(p[i] + ((n - p[i]) * g_auK >> 8));
      }
    }
    if (wide >= 5 && y >= 36) {  // its light beside it
      const int R = 3 + wide * 3 / 10, iv = (int)hud::udiv(65536u, (u32)R);
      const int ff = y > 138 ? (152 - y) * 18 : 256;
      for (int sgn = -1; sgn <= 1; sgn += 2) {
        const Rgb c = auHue((far + t4 + (sway * sgn >> 2) + 1536) % 1536);
        for (int k = 1; k < R; k++) {
          const int x = sgn < 0 ? l - k : r + k;
          if (x < x0 || x >= end || (x >= i0 && x < i1))
            break;
          const int e = 256 - (k * iv >> 8), a = ((e * e >> 8) * glow >> 8) * (ff > 256 ? 256 : ff) >> 8;
          u8 *p = row + x * 4;
          const int b[3] = { c.b, c.g, c.r };
          for (int i = 0; i < 3; i++) {
            const int n = p[i] + (b[i] * a * 5 >> 11);
            p[i] = (u8)(n > 255 ? 255 : n);
          }
        }
      }
    }
  }
}
void dvCar(u32 now) {  // a car beside while its mirror's lamp is lit (the blind spot's warning), then ours with its lamps
  if (!g_auDone)
    auPaint(now);
  dvBeams(), dvPools();
  g_lodKind = (g_auDone ? 3 : wideNow(false) ? 2 : 1) + (g_auK && g_ovE > 128 ? 4 : 0);
  g_auDone = false;
  dvShadow();
  dvSignal(false);
  dvHazard();
  dvWaves(now);
  dvOthers(now);
  bpSigns(now);  // v1.8-test37
  if (g_dvYaw && now - g_dvYawT > 600)
    g_dvYaw = 0;
  const int turned = g_dvYaw < 0 ? -g_dvYaw : g_dvYaw;
  if (turned > 0) {  // it turns: its picture from that side, its lamps with it
    const int i = (turned > 46 ? 46 : turned) - 1, sg = g_turnNow && g_blinkLit ? g_turnNow & 3 : 0;
    const bool left = g_dvYaw < 0;
    auto put = [&](const Rp &p, u32 k) {
      dvPic(p, left, k);
    };
    put(*kCV[i], 256);
    if (g_brakeE)
      put(*kCVK[i], g_brakeE);
    if (sg & 1)
      put(left ? *kCVR[i] : *kCVL[i], g_blinkE);
    if (sg & 2)
      put(left ? *kCVL[i] : *kCVR[i], g_blinkE);
    dvSignal(true);
    g_carSignal = true;
    return;
  }
  dvPic(kC_E, false, 256);
  if (g_brakeE)
    dvPic(kC_EK, false, g_brakeE);
  const int sig = g_turnNow && g_blinkLit ? g_turnNow & 3 : 0;
  if (sig & 1)
    dvPic(kC_EL, false, g_blinkE);
  if (sig & 2)
    dvPic(kC_ER, false, g_blinkE);
  dvSignal(true);
  g_carSignal = true;
}
int dvWarnSides(u32 now) { return g_blKind == kBlDrive ? (blindLamp(0, now) ? 1 : 0) | (blindLamp(1, now) ? 2 : 0) : 0; }
// the sport gauges at both sides, the engine speed over the right one
void auPaint(u32 now);
int luxT(int x, int base, const char *t, int z, Rgb c, int maxW);  // nexthudwide.h
int luxW(const char *t, int z);
void luxMetal(int x0, int y0, int x1, int y1);
extern const Rgb kLxLab, kLxW;
void ringSeg(int cx, int cy, int ri, int ro, int a, int b, Rgb c, u32 a16);
void dvGauges(u32 now) {
  auPaint(now), g_auDone = true;
  extern int g_rpm, g_torque;
  extern bool g_torqueOk;
  const ModeLook ml = modeLook();
  alignas(8) const Rgb black = { 0, 0, 0 };
  const int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  g_rpmShown += (target - g_rpmShown) * 96 >> 8;
  if (target - g_rpmShown < 30 && g_rpmShown - target < 30)
    g_rpmShown = target;
  if (modeKind(g_driveMode) == 1 || g_rpmShown != target)
    g_fastUntil = now + 400, g_heavy = true;
  if (g_rpmShown >= g_rpmPeak || now - g_rpmPeakT > 1000)
    g_rpmPeak = g_rpmShown, g_rpmPeakT = now;
  // v2.0.3 (issue #41: "the rpm's figures too small, hard to see"; of seven designs the driver chose the fine arc): an arc open below that fills with
  // light, a white mark at its end, the figure in it, the gear in its gap. The driver: "their size as it was, only easy to see": the rings' and the
  // figures' old size, pure white on black
  const int lx = 40, rx = W - 40, cy = 114;
  for (int y = cy - 33; y <= cy + 33; y++)  // the road's edges out of their way
    for (int x = -33; x <= 33; x++) {
      const int d = x * x + (y - cy) * (y - cy);
      if (d < 33 * 33) {
        const u32 k = d < 28 * 28 ? 256 : (u32)(33 * 33 - d) * 256 / 305;
        blend256(lx + x, y, black, k), blend256(rx + x, y, black, k);
      }
    }
  const bool shift = rpmEq(g_rpmShown) >= 6000, flash = shift && ((now / 100) & 1);
  const Rgb ac = nightOn() ? Rgb{ 255, 142, 80 } : ml.b, track = { 62, 68, 80 };
  alignas(8) char q[8];
  for (int s = g_torqueOk ? 0 : 1; s < 2; s++) {
    const int cx = s ? rx : lx, v = s ? rr2(g_rpmShown) : g_torque < 0 ? 0 : g_torque > 500 ? 500 : g_torque;
    const int f = s ? v * 256 / 7000 : v * 256 / 500, pk = s ? rr2(g_rpmPeak) * 256 / 7000 : 0;  // of 256
    for (int i = 0; i < 48; i++) {
      const int a = 150 + i * 5, u = i * 256 / 48;
      ringSeg(cx, cy, 24, 26, a, a + 5, track, 8);
      if (u < f) {
        const Rgb c = !s ? ac : flash ? kWhite : u >= 220 ? Rgb{ 255, 58, 50 } : u >= 175 ? Rgb{ 255, 176, 52 } : ac;  // 4800, 6000 of 7000
        ringSeg(cx, cy, 23, 26, a, a + 5, c, 16), ringSeg(cx, cy, 26, 29, a, a + 5, c, 4);
      }
    }
    if (pk > f + 8) {  // the highest of the last second
      const int e = 150 + (pk * 240 >> 8);
      ringSeg(cx, cy, 23, 27, e - 2, e + 2, ac, 12);
    }
    if (f > 2) {
      const int e = 150 + (f * 240 >> 8);
      ringSeg(cx, cy, 23, 29, e - 3, e + 3, kWhite, 16);
    }
    snprintf(q, sizeof q, "%d", s ? g_rpmShown : tqShown(g_torque > 9999 ? 9999 : g_torque < -999 ? -999 : g_torque));
    const int z = s ? 13 : 12;
    luxT(cx - luxW(q, z) / 2, 118, q, z, s && shift ? Rgb{ 255, 70, 60 } : kWhite, 0);
  }
  if (g_torqueOk)
    luxT(lx - luxW(tqUnit(), 9) / 2, 130, tqUnit(), 9, Rgb{ 178, 186, 200 }, 0);
  if (g_gear != '-') {
    alignas(8) char l[2] = { gearLetter(), 0 }, n[2] = { g_gear >= '1' && g_gear <= '8' ? g_gear : (char)0, 0 };
    const int z = n[0] ? 9 : 12, w1 = luxW(l, z), x = rx - (w1 + (n[0] ? luxW(n, 13) + 2 : 0)) / 2;
    luxT(x, 133, l, z, n[0] ? Rgb{ 178, 186, 200 } : kWhite, 0);
    if (n[0])
      luxT(x + w1 + 2, 133, n, 13, kWhite, 0);
  }
}
// v1.8-test32 (the driver: "the opening's end and the view's start do not quite meet"): the opening ended on its own wide lane under a lower horizon,
// and the next picture was another road at once. Now the view fades in over the opening's last picture in 0.8 s, our car in its place; the same
// when the map comes later, once a start
alignas(8) static u8 g_dvOld[kHudW * kHudH * 4], g_dvLast[kHudW * kHudH * 4];
alignas(8) bool g_dvFirst = false;  // the first real road after the opening: its two lines go over to our lane's edges
alignas(8) u32 g_dvLineT = 0;
void dvLines(u32 now);
alignas(8) bool g_dvArm = false, g_dvFade = false;  // g_dvFade: the picture changes over softly without the map coming or going
alignas(8) u32 g_dvMixT = 0;
int dvEase(int a, int b, int t);
void dvMix(u32 now) {
  alignas(8) static u32 tLast = 0;
  alignas(8) static bool map = false;
  const bool cont = tLast && (int)(now - tLast) < 500;
  if (g_dvFirst) {  // v2.0-test13: the road comes up out of the dark (g_dvOld: the car alone, dvFirst), the lines move
    g_dvFirst = g_dvArm = false, g_dvMixT = g_dvLineT = now ? now : 1;
  } else if (g_dvArm)
    g_dvArm = false, g_dvMixT = now ? now : 1;
  else if (cont && (map != g_dvMap || g_dvFade))  // the map comes or goes (v1.8-test33: always, not only after the opening)
    memcpy(g_dvOld, g_dvLast, sizeof g_dvOld), g_dvMixT = now ? now : 1;
  else if (!cont)
    g_dvMixT = 0;
  map = g_dvMap, g_dvFade = false;
  const int t = g_dvMixT ? (int)(now - g_dvMixT) : 800;
  if (t >= 0 && t < 800) {
    const int k = dvEase(0, 800, t);
    const u32 r2 = g_w.on ? W * 48 * 4 : 0;  // v2.0-test21: nor the warning's second line at the right
    for (u32 i = W * 37 * 4; i < sizeof g_dvOld; i++) {  // v2.0-test20: not the text at the top: two distances lay over each other
      if (i < r2 && i % (W * 4) > 190 * 4)
        continue;
      g_hud[i] = (u8)(g_dvOld[i] + ((g_hud[i] - g_dvOld[i]) * k >> 8));
    }
    g_fastUntil = now + 100;
  } else
    g_dvMixT = 0;
  dvLines(now);
  memcpy(g_dvLast, g_hud, sizeof g_dvLast), tLast = now ? now : 1;
}
void dvSky(int to, u32 now) {  // the horizon up to its place (from the opening's and the reverse's) in half a second
  alignas(8) static u32 t = 0;
  u32 dt = now - t;
  dt = dt > 200 ? 200 : dt, t = now;
  if (g_dvArm)
    g_dvHz = to;  // the first picture after the opening: it fades in, nothing slides
  const int d = to - g_dvHz, s = d * (int)dt / 220;
  g_dvHz = d < 4 && d > -4 ? to : g_dvHz + (s ? s : d > 0 ? 1 : -1);
  if (g_dvHz != to)
    g_fastUntil = now + 200;
}
int laneSides(u32 now);
extern int g_dvPlace, g_laneW;
extern u32 g_laneT;
// v1.8-test36 (the driver chose it: "where there are no lanes no lines: as in a wide space"): only light on the floor, wide, out softly to every side
// v2.0.3-test71 (the driver: "it is hardly seen"; he chose the light alone, brighter): 1150, was 420; gone at its foot (it ended in an edge)
void dvOpen(int al) {
  if (al <= 0)
    return;
  const int top = g_dvHz >> 3;
  const Rgb fl = lk().road;
  const int R = fl.r * 1150 >> 8, G = fl.g * 1150 >> 8, B = fl.b * 1150 >> 8;
  for (int y = top + 2; y < 148; y++) {
    const int q = y < 116 ? (int)hud::udiv((u32)(116 - y) * 256u, (u32)(116 - top)) : (y - 116) * 256 / 32, v = 256 - (q * q >> 8);
    if (v <= 0)
      continue;
    const int half = 104 + ((y - top) * 28 >> 7), inv = (int)hud::udiv(256u << 16, (u32)(half * half));
    u8 *o = g_hud + (y * W + 8) * 4;
    for (int x = 8; x < 269; x++, o += 4) {
      const int d = x < 138 ? 138 - x : x - 138;
      if (d >= half)
        continue;
      const int e = 256 - (d * d * inv >> 16), a = ((e * e >> 8) * v >> 8) * al >> 8;
      const int r = o[2] + (R * a >> 8), g = o[1] + (G * a >> 8), b = o[0] + (B * a >> 8);
      o[2] = (u8)(r > 255 ? 255 : r), o[1] = (u8)(g > 255 ? 255 : g), o[0] = (u8)(b > 255 ? 255 : b), o[3] = 255;
    }
  }
}
// the map has a road here but we are not on one: a small way (a car park's), or well beside ours; slow, and no lines seen for 4 s
bool mpLoose();  // nexthudmap.h
alignas(8) bool g_openMap = false, g_openLines = false;  // g_openLines: the camera sees our lane's lines, for sure
void dvOpenStep(u32 now) {
  alignas(8) static u32 tLine = 0, tNone = 0;
  const bool seen = g_laneW && g_laneT && (int)(now - g_laneT) < 1500;
  if (!seen)
    tNone = now ? now : 1;
  else if (g_carSpeed >= 15 || (int)(now - tNone) > 1500)  // slowly: a parking space's lines come and go
    tLine = now ? now : 1;
  g_openLines = tLine && (int)(now - tLine) < 4000;
  const bool loose = mpLoose() && !g_openLines && g_dvPlace == 0;
  const bool was = g_openMap;
  g_openMap = loose && g_carSpeed <= (g_openMap ? 25 : 20);
  if (was != g_openMap)
    logLine(g_openMap ? "OPEN no lanes here: a wide space" : "OPEN over: a road again");
}
alignas(8) bool g_dvBegun = false;  // a road of our own has been there since the opening (or it was given up)
void dvLines(u32 now) {  // the opening's two lines on their way to our lane's edges: narrower, the horizon up, white, gone into them
  const int t = g_dvLineT ? (int)(now - g_dvLineT) : 1000;
  if (t < 0 || t >= 1000) {
    g_dvLineT = 0;
    return;
  }
  const int e = dvEase(0, 760, t), al = 256 - dvEase(700, 1000, t), hz = g_dvHz, wide = kDvLane + 947;
  g_dvHz = 240 + ((hz - 240) * e >> 8);
  dvZoom(g_dvK);
  const Rgb w = lk().white;
  const DvRoad r = { kGrN - 1, al, 256, 32000, Rgb{ (u8)(95 + ((w.r - 95) * e >> 8)), (u8)(110 + ((w.g - 110) * e >> 8)), (u8)(125 + ((w.b - 125) * e >> 8)) },
                     0, 0, 0, 0, 0, 0, 0, 2, wide + ((kDvLane - wide) * e >> 8), 0 };
  dvGround(r, now);
  g_dvHz = hz;
  dvZoom(g_dvK);
  g_fastUntil = now + 100;
}
void dvFirst(u32 now, bool gear) {  // called once the first real road is drawn: the car and the gear alone kept as the picture before it
  if (g_dvBegun)
    return;
  g_dvBegun = true;
  alignas(8) static u8 keep[sizeof g_dvOld];
  memcpy(keep, g_hud, sizeof keep);
  clear();
  dvCar(now);
  (void)gear;
  memcpy(g_dvOld, g_hud, sizeof g_dvOld);
  memcpy(g_hud, keep, sizeof keep);
  g_dvFirst = true;
}
void dvIdle0(const State &st, const Info &in, u32 now) {
  g_dvPaint = false;
  dvMove(now);
  dvSky(64, now);
  mpTrue();
  laneRead(now), placeStep(st, now);
  dvOpenStep(now);
  g_dvMap = false;
  // v2.0-test12 (the opening's two lines went out until the map had our place): they stay as the lane until the first real road, at most 15 s;
  // not in a car park, nor where the map itself says a wide space
  alignas(8) static u32 tBegin = 0;
  bool &begun = g_dvBegun, first = false;
  if (!tBegin)
    tBegin = now ? now : 1;
  if (!mpIdle(st, now)) {
    if (!begun && (now - tBegin > 15000 || g_openMap || g_dvPlace))
      begun = g_dvFade = true;
    g_dvMap = false;  // the real roads (nexthudmap.h), else the drawn one
    dvCam(now, false);
    // v1.8-test27 (the driver: the navigation switched off, one lane was left alone): the lanes the camera sees beside ours: a dashed line, a
    // lane beyond it. As long as nothing is seen: one lane
    const int sd0 = laneSides(now), sd = g_dvPlace ? 0 : sd0;
    DvRoad r = { kGrN - 1, 256, 256, 32000, g_ovE ? dvLaneCol(now) : Rgb{ 0, 0, 0 }, 1 + (sd & 1) + (sd >> 1), sd & 1, kDvSide, dvWarnSides(now), 0, 0, 0 };  // v1.8-test19 (the driver): no map: one lane
    // v1.8-test29 (a photo from a yard, the driver: "take the lane away there, only the car and what is around it"): no road of the map here and no
    // line in the camera's sight for 4 s: no lane drawn
    alignas(8) static u32 tDraw = 0;
    alignas(8) static int al = 0;
    g_dvRoad = g_dvPlace == 1 || (g_dvPlace != 2 && !g_openMap && (g_openLines || !begun));  // v1.8-test36: a car park has none either
    const int dt = (int)(now - tDraw) < 0 || now - tDraw > 1000 ? 1000 : (int)(now - tDraw), to = g_dvRoad ? 256 : 0;
    tDraw = now;
    al = al < to ? (al + dt / 2 > to ? to : al + dt / 2) : al > to ? (al - dt / 2 < to ? to : al - dt / 2) : to;
    if (al != to)
      g_fastUntil = now + 100;
    r.al = al;
    const int hz = g_dvHz;
    if (!begun) {  // just as the opening left them
      dvZoom(256), g_dvHz = 240, al = 256;
      r = { kGrN - 1, 256, 256, 32000, Rgb{ 0, 0, 0 }, 0, 0, 0, 0, 0, 0, 0, 2 };
    }
    dvOpen(256 - al);
    if (g_dvPlace == 1) {
      bpPlain(true);
      if (!g_dvPaint && !g_ovE)
        r.lane = lk().road;
    }
    if (al > 0)
      dvGround(r, now);
    g_dvHz = hz;
    if (g_dvPlace == 1)
      dvPlaceDraw(now);
    else if (g_dvPlace == 2)
      dvBays(now);
  } else
    g_dvRoad = true, first = true;
  const bool gauges = gaugesOn(in);
  alignas(8) static bool gWas = false;
  if (gauges != gWas)
    g_dvFade = true, gWas = gauges;
  if (gauges)
    dvGauges(now);
  dvCar(now);
  if (!warnLine(12, 246, 4)) {
  // v1.8-test15 (the driver): the whole HUD for the road: no date, no song
  }
  if (!gauges)
    luxGear(0, 265);  // v2.0.3: back, D small and its number large (nexthudwide.h)
  if (first)
    dvFirst(now, !gauges);
}
void dvIdle(const State &st, const Info &in, u32 now) {
  dvIdle0(st, in, now);
  dvMix(now);
}
// ---- the route -------------------------------------------------------------------------------------------------------------------
// each lane's directions painted along it, as the other styles' (drawLaneMarks), in this road's own perspective
// known: a turn (0 straight on) dm metres ahead; else a picture of the maneuver (a U-turn, a roundabout)
void dvRoute0(const State &st, u32 now, bool known, int turn, int dm, int n, const bool *take, bool gauge) {
  g_dvPaint = g_dvRoad = true;
  dvMove(now);
  dvSky(144, now);  // under the distance and the street
  g_roadBottom = kSafeBottom;
  const int am = turn < 0 ? -turn : turn;
  const bool near = dm >= 0 && dm <= g_farTurnM, lanes = n > 0;
  int li = 0;
  if (lanes) {
    int first = -1, last = -1;
    for (int i = 0; i < n; i++)
      if (take[i])
        first = first < 0 ? i : first, last = i;
    li = first < 0 ? n >> 1 : turn > 0 ? last : turn < 0 ? first : (first + last) >> 1;
  }
  const int m = dm < 0 ? 0 : dm > 300 ? 300 : dm;
  DvWay w = { 768 + m * 34, am >= 60 ? 2304 : 4600, near ? am : 0, turn < 0 ? -1 : 1, 0 };  // 3 m .. 43 m ahead
  w.arc = w.r * w.deg * 143 >> 13;  // x pi / 180
  const bool bend = known && w.deg;
  // v1.8: a U-turn and a roundabout on the road itself
  const bool lht = st.side == 1, ut = near && !known && (st.type == 4 || st.type == 18 || st.type == 26 || (st.type < 6 && am == 0 && (st.angle >= 160 || st.angle <= -160)));
  const bool rb = near && !known && (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46));
  mpTrue();
  laneRead(now), placeStep(st, now);
  g_dvMap = false;
  const bool onMap = mpRoute(st, now, known, turn, dm, n, take, li, ut);
  bpSignStep(st, onMap, now);
  if (onMap) {
    if (gauge)
      dvGauges(now);
    dvCar(now);
    return;
  }
  g_dvMap = false;
  g_roadBottom = kSafeBottom;
  dvCam(now, near);
  const int uz = 1150 + m * 20, zc = 1000 + kDvRing + kDvRingW + m * 20, us = lht ? 1 : -1;
  const int out = lanes ? (li > n - 1 - li ? li : n - 1 - li) : 0;  // how many lanes to our farther side
  int lw = kDvSide;
  if (out > 1) {  // every lane on the screen at row 100: 111 px to a side = 8.4 m
    const int fit = (int)hud::udiv((u32)(2156 - kDvLane) * 2u, (u32)(2 * out - 1));
    lw = fit < lw ? fit : lw;
  }
  DvRoad r = { kGrN - 1, 256, 256, bend ? w.ls : 32000, dvLaneCol(now), lanes ? n : 1, lanes ? li : 0, lw, dvWarnSides(now), 0, 1434, 0 };
  const int end = w.ls + w.arc;
  if (rb)
    r.zEnd = zc - kDvRing - kDvRingW + 60, r.lane = r.lane;
  if (ut) {
    if (!lanes)
      r.nl = 2, r.li = lht ? 1 : 0;
    r.mid = us, r.mid0 = uz - 200, r.mid1 = uz + 1500;
  }
  if ((near || (st.have && dm > g_farTurnM)) && !ut && !rb) {  // v1.8-test19 (the driver): the way's light from far too
    r.band = 256;
    r.band1 = bend ? end + 5200 : 1434 + 3840;
    if (r.band1 < r.band0 + 3840)
      r.band1 = r.band0 + 3840;
    g_fastUntil = now + 300, g_heavy = true;  // the light runs along it
  }
  alignas(8) const Rgb white = { 222, 230, 238 }, dim = { 92, 106, 122 };
  if (bend) {
    if (am >= 60) {  // the crossing's other arms
      const int zc = w.ls + w.r, d = w.dir;
      dvSeg(-1408 * d, zc + 1408, -8000 * d, zc + 1408, 18, dim, 256);
      dvSeg(-1408 * d, zc - 461, -8000 * d, zc - 461, 18, dim, 256);
      dvSeg(-1408, zc + 1408, -1408, zc + 12000, 18, dim, 256);
      dvSeg(1408, zc + 1408, 1408, zc + 12000, 18, dim, 256);
    }
    dvStrip(w, -kDvLane, kDvLane, w.ls, end + 9000, r.lane, 256, 0, now);
    dvStrip(w, w.dir * kDvLane - 21, w.dir * kDvLane + 21, w.ls, end + 9000, white, 256, 0, now);  // the inner edge
    dvStrip(w, -w.dir * 1408 - 18, -w.dir * 1408 + 18, end + 256, end + 9000, dim, 256, 0, now);
    for (int s = end - (g_dvDist & 2047) + 256; s < end + 9000; s += 2048)
      if (s > end)
        dvStrip(w, -w.dir * kDvLane - 21, -w.dir * kDvLane + 21, s, s + 870, white, 256, 0, now);
  }
  if (rb) {
    g_dvClear = true;
    dvRoundabout(st, zc, lht ? -1 : 1, r.lane);
    g_dvClear = false;
  }
  if (!near && g_dvPlace == 1) {
    bpPlain(true);
    if (!g_dvPaint && !g_ovE)
      r.lane = lk().road;
  }
  dvGround(r, now);
  if (!near)
    dvPlaceDraw(now);
  if (ut) {
    DvPath &p = g_dvPath;
    p.n = 0;
    for (int z = 160; z < uz; z += 400)
      dvAdd(0, z);
    for (int a = 0; a <= 180; a += 9)
      dvAdd(us * (kDvBack - (kDvBack * hud::isin(a + 90) >> 10)) / 2, uz + (kDvBack * 7 / 8 * hud::isin(a) >> 10));
    for (int z = uz - 200; z > -900; z -= z > 1200 ? 500 : 110)
      dvAdd(us * kDvBack, z);
    dvPathEnd();
    g_dvClear = true;
    dvAlong(-kDvLane, kDvLane, uz, 32000, r.lane, 256, false, now);
  }
  if (ut || rb) {
    g_dvClear = true;
    dvAlong(-230, 230, 0, 32000, r.lane, 256, true, now);
    g_dvClear = false;
    const int inv = (int)hud::udiv(1400u * 65536u, (u32)g_dvNum);
    if (ut)  // the way back goes out at the screen's foot, row by row
      for (int y = 135; y < H; y++) {
        const int f = y < 147 ? (147 - y) * 256 / 12 : 0, xm = 138 - (kDvBack * (y - (g_dvHz >> 3)) * inv >> 16), hw = (kDvLane * (y - (g_dvHz >> 3)) * inv >> 16) + 2;
        const int x0 = us < 0 ? xm - hw : 277 - xm - hw, x1 = x0 + 2 * hw;
        for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < W; x++)
          for (int c = 0; c < 3; c++)
            g_hud[(y * W + x) * 4 + c] = (u8)(g_hud[(y * W + x) * 4 + c] * f >> 8);
      }
    g_fastUntil = now + 300, g_heavy = true;
  }
  if (bend) {
    dvStrip(w, -230, 230, w.ls, r.band1, r.lane, 0, &r, now);
    if (am >= 45)
      dvTurnFine(w, r.band1, r.band0, now);
  }
  if (lanes) {  // the lanes' arrows on the road, coming towards the car with it: every 16 m of the picture
    alignas(8) static int along = 0, was = 0;
    along = (along + ((g_dvDist - was) & 2047)) & 4095, was = g_dvDist;
    for (int m = 3; m >= 0; m--) {
      const int z = m * 4096 + 2300 - along;
      if (z > w.ls - 1500)
        continue;
      for (int i = 0; i < n; i++)
        if (i != li || !r.band)
          dvArrow(st.lanes[i], dvLaneX(r, i), z, 0, 4096, i == li ? kDvLane : lw / 2);
    }
  }
  if (!known && !ut && !rb)
    shapeBox(st, 176, 46, 88, g_arrowCol);
  if (gauge)
    dvGauges(now);
  dvCar(now);
}
void dvRoute(const State &st, u32 now, bool known, int turn, int dm, int n, const bool *take, bool gauge) {
  {  // v2.0-test20: the next guidance's road over the last one's softly
    alignas(8) static u32 kWas = 0;
    const u32 k = strHash(2166136261u, st.road) + (u32)st.type * 977u + (u32)st.angle * 31u;
    if (kWas && k != kWas)
      g_dvFade = true;
    kWas = k;
  }
  dvRoute0(st, now, known, turn, dm, n, take, gauge);
  if (g_dvMap)
    dvFirst(now, false);
  g_dvBegun = true;
  dvMix(now);
}
// ---- the opening (the driver chose it): the road from above, NEXTHUD painted on it, the car drives in over it, the camera comes down behind it
void dvLogo(int f, int z0, int wipe, int len) {  // z0: its foot, len: its height along the road (1/256 m); wipe of 256: how far it is painted
  const short *tz = kGrZ + f * 149, *ts = kGrS + f * 149;
  const u8 *tf = kGrF + f * 149;
  const int wd = 2637;  // 10.3 m wide
  const u32 inv = hud::udiv((u32)kDvLogoH << 16, (u32)len);
  for (int y = 0; y < 148; y++) {
    const int zm = (tz[y] + tz[y + 1]) >> 1, s = ts[y];
    if (!tf[y] || zm < z0 || zm >= z0 + len || s < 16)
      continue;
    const int v16 = (int)((u32)(z0 + len - zm) * inv >> 8), v = v16 >> 8, fv = v16 & 255;
    const int half = wd * s >> 17;  // px
    const u32 wInv = hud::udiv(65536u, (u32)(2 * half + 1));
    const u32 st = hud::udiv((u32)kDvLogoW << 16, (u32)(wd * s >> 8));  // logo px a screen px, x 256
    for (int x = 138 - half; x <= 139 + half; x++) {
      if (x < 0 || x >= W)
        continue;
      const int u16_ = ((x * 2 + 1 - 277) * (int)st >> 1) + kDvLogoW * 128, step = (int)st;
      u32 t[4] = { 0, 0, 0, 0 }, cnt = 0;
      for (int j = 0; j < 2; j++)
        for (int i = -1; i < 2; i++) {
          const int uu = (u16_ + i * step / 3) >> 8, vv = v + (j && fv > 127 ? 1 : 0);
          cnt++;
          if ((u32)uu >= (u32)kDvLogoW || (u32)vv >= (u32)kDvLogoH)
            continue;
          const u8 *c = kDvLogoP + kDvLogo[vv * kDvLogoW + uu] * 4;
          for (int q = 0; q < 4; q++)
            t[q] += c[q];
        }
      const int at = (int)((u32)(x - (138 - half)) * wInv >> 8), k0 = wipe >= 256 ? 256 : (wipe * 294 >> 8) - at;
      const int k = wipe >= 256 ? tf[y] : k0 <= 0 ? 0 : (k0 > 26 ? 256 : k0 * 10) * tf[y] >> 8;
      if (k <= 0)
        continue;
      const u8 c[4] = { (u8)(t[0] * 171 >> 10), (u8)(t[1] * 171 >> 10), (u8)(t[2] * 171 >> 10), (u8)(t[3] * 171 >> 10) };
      rpPx(x, y, c, (u32)(k * 257 >> 8));
    }
  }
}
int dvEase(int a, int b, int t) {  // 0 .. 256, smooth
  if (t <= a)
    return 0;
  if (t >= b)
    return 256;
  const int u = (int)hud::udiv((u32)(t - a) << 8, (u32)(b - a));
  return u * u * (768 - 2 * u) >> 16;
}
void dvIntro(u32 &seq, const State &st, const Info &in) {
  g_dvHz = 240;
  dvZoom(256);
  const u32 t0 = nowMs();
  u32 look = 0, shown = 0, worst = 0, sum = 0;
  const char *stop = 0;
  bool ok = true;
  alignas(8) static u8 text[kHudW * 56 * 4];
  bool have = false;
  for (;;) {
    const u32 f0 = nowMs(), t = f0 - t0;
    if (t >= 5400 || !ok)
      break;
    if (t >= look) {
      look = t + 200;
      if ((stop = seaStop(f0, false)))
        break;
    }
    // the car's way: from 1.85 s on, 6.2 m/s2 up to 11 m/s, from 4.1 s on slower, standing at 5.2 s
    int way = 0;  // 1/256 m
    {
      const int u = (int)t - 1850, a = u < 0 ? 0 : u > 1774 ? 1774 : u;
      way = (int)((u32)(a * a >> 6) * 794 / 15625);  // 3.1 m x (ms / 1000)^2 x 256
      if (u > 1774) {
        const int b = u - 1774 > 476 ? 476 : u - 1774;
        way += b * 2816 / 1000;
        const int c = u - 2250 < 0 ? 0 : u - 2250 > 1100 ? 1100 : u - 2250;
        way += c * 2816 / 1000 - (int)((u32)(c * c >> 6) * 82 / 1000);
      }
    }
    int fr = ((int)t - 2000) / 50;
    fr = fr < 0 ? 0 : fr > kGrN - 1 ? kGrN - 1 : fr;
    g_dvDist = way & 2047;
    clear();
    DvRoad r = { fr, 256, dvEase(50, 800, (int)t), 32000, dvLaneCol(f0), 0, 0, 0, 0, 0, 0, 0 };
    dvGround(r, f0);
    const int z0 = 1472 - way, len = 396 + (fr * 218 / (kGrN - 1));
    if (z0 + len > -1000)
      dvLogo(fr, z0, dvEase(550, 1300, (int)t), len);
    if (t >= 750) {
      if (fr < kGrN - 1) {
        int k = ((int)t - 750) / 50;
        k = k > 25 ? 25 : k;
        if (fr < 4)
          rpDraw(*kCIn[fr], 0, fr ? 0 : kDvInY[k], 256, 148);
        else {  // down behind it: to the drive view's size
          const Rp &q = *kCIn[fr];
          // v2.0-test13: to just that size and place (it was a fifth larger to the last picture, then small at once)
          const int e = fr - 4, w = q.w * (256 - e * 80 / 29) >> 8, h = q.h * (256 - e * 69 / 29) >> 8;
          rpSize(q, 1, (q.x * 2 + q.w - w + 1) >> 1, q.y + q.h - h - e * 5 / 29, w, h, false);
        }
      } else
        dvCar(f0);
    }
    const int q = dvEase(3900, 4350, (int)t);
    if (q) {  // the theme's own lines come in
      if (!have) {
        alignas(8) static u8 keep[kHudW * kHudH * 4];
        memcpy(keep, g_hud, sizeof keep);
        clear();
        const u32 fast = g_fastUntil;
        warnLine(12, 246, 4);  // v1.8-test15: no date / song lines in the drive view
        g_fastUntil = fast;
        memcpy(text, g_hud, sizeof text);
        memcpy(g_hud, keep, sizeof keep);
        have = true;
      }
      for (u32 i = 0; i < sizeof text; i++) {
        const int v = text[i] * q >> 8;
        g_hud[i] = v > g_hud[i] ? (u8)v : g_hud[i];
      }
    }
    const u32 took = nowMs() - f0;
    worst = took > worst ? took : worst, sum += took, shown++;
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    const u32 all = nowMs() - f0;
    sleepMs(all < 45 ? 50 - all : 5);
  }
  if (!stop && ok)
    memcpy(g_dvOld, g_hud, sizeof g_dvOld), g_dvArm = true;
  g_dvT = 0;
  g_dvCam1 = g_dvCam2 = 256 * 64, g_dvCamT = nowMs() | 1;  // from the opening's size on to its own
  alignas(8) char b[160];
  snprintf(b, sizeof b, "nexthud: opening: drive view: %u pictures, drawn in %u ms (most %u)%s%s", shown, shown ? (u32)hud::udiv(sum, shown) : 0, worst, stop ? ", ended: " : "", stop ? stop : "");
  logLine(b);
}
