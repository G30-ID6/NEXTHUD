// v1.8: the real roads under the drive view: nexthud.map, made from OpenStreetMap (tools/osm_map.py; (c) OpenStreetMap contributors, ODbL),
// all of Korea in tiles of 0.01 degree. The car's place comes from the GPS sentences to the iPhone (once a second, 1 m), is laid onto a road
// and runs on along it with the car's speed in between. Included from nexthud.h after nexthuddrive.h (inside namespace nexthud).
// Lengths: 1/256 m from the south-west corner of the middle tile (x east, y north). Directions: x 4096.
// The file: "NHM2", LA0 LO0 (1/100 degree) NY NX, date, the largest tile, the size; NY u16 (1/256 m a 1e-5 degree of longitude, x 128); NY NX
// (offset, bytes) of the tiles; a tile: see tools/osm_map.cpp.
extern "C" long lseek(int, long, int);
extern int g_carSpeed, g_carWay, g_posLa, g_posLo;
extern u32 g_posT;
struct MpRoad {
  u8 c, n, ph, np;      // class, lanes, phase, points
  short ly;             // its level (0 the ground, 1 a bridge, -1 a tunnel)
  u8 ow, ring;
  int first;
  int x0, y0, x1, y1;   // its box
  short e0, e1;         // how round its ends are (1/256 m; -1: its own half)
};
const int kMpPts = 90000, kMpRoads = 6000;
alignas(8) int g_mpX[kMpPts], g_mpY[kMpPts];
alignas(8) u8 g_mpJ[kMpPts];  // 1 a junction of larger roads, 2 a wide one
alignas(8) MpRoad g_mpR[kMpRoads];
struct MpCorner {  // where two roads' sides meet; from there to where its rounding begins on either
  int x, y;
  short ax, ay, bx, by;
  int small;
};
const int kMpCorners = 9000;
alignas(8) MpCorner g_mpC[kMpCorners];
alignas(8) int g_mpNc = 0, g_mpWide = 0;  // g_mpWide: how often a road was made wider than the map has it (nexthudplace.h)
// the map's traffic lights (their places only: nothing tells their colour)
const int kMpLights = 4000;
alignas(8) int g_mpLx[kMpLights], g_mpLy[kMpLights];
alignas(8) int g_mpNl = 0;
alignas(8) int g_mpNr = 0, g_mpNp = 0, g_mpTy = -1, g_mpTx = -1, g_mpKx = 0;  // roads, points; the middle tile; its width of a 1e-5 degree x 128
alignas(8) int g_mpFd = -1, g_mpLa0, g_mpLo0, g_mpNy, g_mpNx;
alignas(8) u32 g_mpMax = 0, g_mpTry = 0;
// the way ahead (and behind): the road's middle, how far along, which road and which way through its points
struct MpV {
  int x, y, s, lat;  // lat: our lane's middle to the right of the road's
  short r;
  short i;           // the point of the road it stands on
  signed char d;
};
const int kMpV = 1500;  // v2.0-test16: 1.1 km of the way (420 until then)
alignas(8) MpV g_mpV[kMpV];
alignas(8) int g_mpNv = 0, g_mpS = 0, g_mpAcc = 0, g_mpPull = 0;  // the way's points; where we are on it; the speed's rest; still to correct
alignas(8) bool g_mpOn = false;
alignas(8) int g_mpBad = 0, g_mpSwitch = 0, g_mpFixLa = 0, g_mpFixLo = 0, g_mpFixes = 0;
// v2.0-test27: out over the outer line, onto the road beside (nexthudplace.h laneNo tells)
alignas(8) int g_mpExit = 0;  // 1 out at the right, -1 at the left
alignas(8) u32 g_mpExitT = 0;
alignas(8) int g_mpHold = 0, g_mpHoldDash = 0;  // on the road beside: which side it lies; the dashes seen since at the main road's side
// v2.0-test28 (the film of 2026-12-29 16:36:03): into the pocket for turning right, a street behind the guard rail beside it: taken for the road beside,
// 4 s of a road with one lane. Only where a road does leave ours at that side: how far ago the last one was passed (cm), 0 left, 1 right
alignas(8) int g_mpFork[2] = { 1 << 28, 1 << 28 };
alignas(8) u32 g_mpForkT = 0;
alignas(8) u32 g_mpT = 0, g_mpFixT = 0, g_mpGoodT = 0, g_mpDrawAvg = 0;
alignas(8) bool g_mpLite = false;
// what the route asks: the turn (degrees) at g_mpTs along the way; its junction once found
alignas(8) int g_mpTurn = 0, g_mpTs = -1, g_mpLanes = 0, g_mpLane = -1, g_mpKey = 0, g_mpSig = 0;
alignas(8) bool g_mpAsk = false, g_mpAskRing = false, g_mpGot = false;
alignas(8) int g_mpGx = 0, g_mpGy = 0, g_mpGs = 0, g_mpLaneTo = -1;  // the junction found, where on the way
extern int g_dvPlace;
alignas(8) int g_mpOff = 0;  // how far beside the way we take ourselves to be on, at the last fix (1/256 m)
const int kLw = 845;  // a lane: 3.3 m

// v1.8 (the driver: "put the steering wheel's angle in"): the car's own heading, carried on with the steering wheel between the GPS fixes: a
// turn shows as it begins (the GPS course is a second late). deg / 16 from north to the right; the wheel's sign is checked against the GPS
struct StH {
  u32 t;
  int x, y, h, m;  // the way driven by it (1/256 m), the heading, the turning alone
};
alignas(8) StH g_stH[64];
alignas(8) u32 g_stN = 0, g_stSeen = 0, g_stDevT = 0, g_stTook = 0;
alignas(8) int g_steer = 0, g_stSign = 1, g_stAcc = 0, g_stLastC = -1, g_stLastM = 0;
alignas(8) StH g_st0;           // now
alignas(8) bool g_stOk = false;  // the angle comes and the heading has been set by a fix
alignas(8) int g_mpFx = 0, g_mpFy = 0;  // the way to take at the junction the steering chose
void stRead(u32 now) {
  alignas(8) char b[64];
  const int n = readFile("/dev/shmem/nexthud.steer", b, sizeof b);
  if (n <= 0 || !startsWith(b, "steer "))
    return;
  const char *e = 0;
  const int v = toInt(b + 6, &e);
  if (!e || *e != ' ')
    return;
  const char *f = 0;
  (void)toInt(e + 1, &f);
  if (!f || f[0] != ' ' || f[1] != 'e')
    return;
  // the plugin stamps it every second while the car sends: an old stamp is an old angle (2026-12-27: -1.3 degrees for ten minutes)
  alignas(8) static u32 stamp = 0, tNew = 0;
  const char *g = 0;
  const u32 s = (u32)toInt(e + 1, &g);
  if (s != stamp || !tNew)
    stamp = s, tNew = now | 1;
  if (now - tNew > 2500 && (int)(now - tNew) > 0) {
    if (g_stSeen)
      logLine("nexthud: map: the steering angle no longer comes: by the GPS alone");
    g_stSeen = 0, g_stOk = false;
    return;
  }
  g_steer = v, g_stSeen = now | 1;
}
void stGo(int go, u32 now) {  // go: 1/256 m driven
  stRead(now);
  if (!g_stSeen)
    return;
  const int st = g_steer * g_stSign, k = 1024 + (int)((u32)(st * st) >> 12) / 60;  // the angle's tangent: 10 % more at 500 degrees
  g_stAcc -= (st * go >> 4) * k >> 10;  // left is positive: to the right less
  const int d = g_stAcc / 476;          // 1 / 16 at the wheels, 2.975 m between the axles: 0.021 degrees a metre and degree
  g_stAcc -= d * 476;
  g_st0.h += d, g_st0.m += d;
  g_st0.h = g_st0.h < 0 ? g_st0.h + 5760 : g_st0.h >= 5760 ? g_st0.h - 5760 : g_st0.h;
  g_st0.x += go * dvSin(g_st0.h) >> 10, g_st0.y += go * dvSin(g_st0.h + 1440) >> 10;
  g_st0.t = now;
  g_stH[g_stN++ & 63u] = g_st0;
}
const StH &stAt(u32 t) {  // as it was then
  u32 b = g_stN ? g_stN - 1 : 0;
  for (u32 i = 0; i < 63 && b > 0 && (int)(g_stH[b & 63u].t - t) > 0; i++)
    b--;
  return g_stH[b & 63u];
}
int stWrap(int d) { return d > 2880 ? d - 5760 : d < -2880 ? d + 5760 : d; }
void stFix(int course, int v, u32 now) {  // the fix's course is that of 0.8 s ago
  if (!g_stSeen || !g_stN || course < 0 || v < 8)
    return;
  const StH &p = stAt(now - 800);
  if (g_stLastC >= 0 && v >= 12) {
    const int dc = stWrap(course * 16 - g_stLastC), dm = p.m - g_stLastM;
    // over many turns together: a quick left and right within a second fits badly either way
    alignas(8) static int sum = 0, all = 0;
    const int q = (dc >> 2) * (dm >> 2) >> 4;  // 30 x 30 degrees: 900
    sum += q, all += q < 0 ? -q : q;
    if (all > 9000 && sum < -(all >> 1)) {
      g_stSign = -g_stSign, sum = all = 0, g_stOk = false;
      logLine("nexthud: map: the steering wheel's sign the other way round");
    } else if (all > 60000)
      sum >>= 1, all >>= 1;
  }
  g_stLastC = course * 16, g_stLastM = p.m;
  const int err = stWrap(course * 16 - p.h);
  const int by = !g_stOk || err > 720 || err < -720 ? err : err * 5 >> 4;
  g_st0.h += by;
  g_st0.h = g_st0.h < 0 ? g_st0.h + 5760 : g_st0.h >= 5760 ? g_st0.h - 5760 : g_st0.h;
  for (u32 i = 0; i < 64; i++) {
    int &h = g_stH[i].h;
    h += by;
    h = h < 0 ? h + 5760 : h >= 5760 ? h - 5760 : h;
  }
  g_stOk = true;
}
int mpLen(int x, int y) {
  const int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
  return ax < 40000 && ay < 40000 ? dvLen(ax, ay) : dvLen(ax >> 4, ay >> 4) << 4;
}
void mpUnit(int x, int y, int &ux, int &uy) {  // x 4096
  int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
  while (ax >= 40000 || ay >= 40000)
    ax >>= 2, ay >>= 2;
  const int l = dvLen(ax, ay);
  if (l < 1) {
    ux = 0, uy = 4096;
    return;
  }
  ux = (int)hud::udiv((u32)ax * 4096u, (u32)l), uy = (int)hud::udiv((u32)ay * 4096u, (u32)l);
  ux = x < 0 ? -ux : ux, uy = y < 0 ? -uy : uy;
}
u32 mpRead(u32 off, void *b, u32 n) {
  if (g_mpFd < 0 || lseek(g_mpFd, (long)off, 0) != (long)off)
    return 0;
  u32 k = 0;
  while (k < n) {
    const long r = read(g_mpFd, (u8 *)b + k, n - k);
    if (r <= 0)
      break;
    k += (u32)r;
  }
  return k;
}
void mpClose() {  // the map changed or gone (the menu's "Map", boot.sh): the next look opens what is there now, no restart
  if (g_mpFd >= 0)
    close(g_mpFd);
  g_mpFd = -1, g_mpTry = 0, g_mpOn = g_mpGot = false;
  g_mpTy = g_mpTx = -1, g_mpNr = g_mpNp = g_mpNc = g_mpNl = g_mpNv = 0;
  g_mpFixLa = g_mpFixLo = 0;
}
bool mpOpen(u32 now) {
  if (g_mapOff) {
    if (g_mpFd >= 0)
      mpClose(), logLine("nexthud: map: off by the menu");
    return false;
  }
  if (g_mpFd >= 0)
    return true;
  if (g_mpTry && now - g_mpTry < 5000)
    return false;
  g_mpTry = now | 1;
  static const char *const kAt[2] = { "/var/opt/nexthud-map/nexthud.map", "/fs/sda1/opt/nexthud-map/nexthud.map" };
  for (int i = 0; i < 2 && g_mpFd < 0; i++)
    g_mpFd = open(kAt[i], 0);
  if (g_mpFd < 0)
    return false;
  alignas(8) u32 h[8];
  if (mpRead(0, h, 32) != 32 || h[0] != 0x324d484eu || h[3] > 2000 || h[4] > 2000 || h[6] > 32768 || (u32)lseek(g_mpFd, 0, 2) != h[7]) {
    logLine("nexthud: map: the file is not whole: not used");
    close(g_mpFd);
    g_mpFd = -1;
    g_mpTry = now + 600000;  // not again for ten minutes
    return false;
  }
  g_mpLa0 = (int)h[1], g_mpLo0 = (int)h[2], g_mpNy = (int)h[3], g_mpNx = (int)h[4], g_mpMax = h[6];
  alignas(8) char b[120];
  snprintf(b, sizeof b, "nexthud: map: OpenStreetMap %u, %u KB", h[5], h[7] >> 10);
  logLine(b);
  return true;
}
// v1.8-test33 (the driver: "check the roads' shape"): a road bent at a place goes round there, as a road does: between two places of the map up to
// three more, on the curve through them; the map's own places stay (other roads end there)
alignas(8) short g_mpE[2 * kMpRoads][2];  // the way on from either end of a road where just one other goes on: its direction into it; 0 0 none
void mpRound(MpRoad &r, int i, int from) {  // its places are read at from, written on at g_mpNp
  alignas(8) static int x[256], y[256], ux[256], uy[256], l[256], tx[256], ty[256];
  alignas(8) static bool b[256];
  alignas(8) static u8 j[256];
  const int n = r.np;
  for (int k = 0; k < n; k++)
    x[k] = g_mpX[from + k], y[k] = g_mpY[from + k], j[k] = g_mpJ[from + k];
  for (int k = 0; k + 1 < n; k++)
    l[k] = mpLen(x[k + 1] - x[k], y[k + 1] - y[k]), mpUnit(x[k + 1] - x[k], y[k + 1] - y[k], ux[k], uy[k]);
  for (int k = 0; k < n; k++) {
    int ax, ay, bx, by;
    b[k] = false;
    if (k)
      ax = ux[k - 1], ay = uy[k - 1];
    else
      ax = -g_mpE[i * 2][0], ay = -g_mpE[i * 2][1];
    if (k + 1 < n)
      bx = ux[k], by = uy[k];
    else
      bx = g_mpE[i * 2 + 1][0], by = g_mpE[i * 2 + 1][1];
    if (!(ax | ay) || !(bx | by))
      continue;
    const int c = (ax * bx + ay * by) >> 12;
    b[k] = c < 4090 && c > 2630;  // 3 .. 50 degrees
    if (b[k])
      mpUnit(ax + bx, ay + by, tx[k], ty[k]);
  }
  r.first = g_mpNp;
  int left = 250 - n;
  auto put = [&](int px, int py, u8 q) { g_mpX[g_mpNp] = px, g_mpY[g_mpNp] = py, g_mpJ[g_mpNp++] = q; };
  for (int k = 0; k < n; k++) {
    put(x[k], y[k], j[k]);
    if (k + 1 >= n || l[k] < 2000 || (!b[k] && !b[k + 1]) || left < 3 || g_mpNp + n + 3 > from)  // never over what is still to be read
      continue;
    left -= 3;
    const int h = l[k] > 7680 ? 7680 : l[k];  // no wider a curve than 30 m asks for
    const int ax = (b[k] ? tx[k] : ux[k]) * h >> 12, ay = (b[k] ? ty[k] : uy[k]) * h >> 12, bx = (b[k + 1] ? tx[k + 1] : ux[k]) * h >> 12, by = (b[k + 1] ? ty[k + 1] : uy[k]) * h >> 12;
    const int cx = ux[k] * h >> 12, cy = uy[k] * h >> 12, dx = x[k + 1] - x[k], dy = y[k + 1] - y[k];
    for (int q = 1; q <= 3; q++) {  // off the straight line by the two ends' ways (Hermite)
      const int t = q * 256, u = 1024 - t, w0 = (t * u >> 10) * u >> 10, w1 = (t * t >> 10) * u >> 10;
      put(x[k] + (dx * q >> 2) + (((ax - cx) * w0 - (bx - cx) * w1) >> 10), y[k] + (dy * q >> 2) + (((ay - cy) * w0 - (by - cy) * w1) >> 10), 0);
    }
  }
  r.np = (u8)(g_mpNp - r.first);
  for (int k = r.first; k < g_mpNp; k++) {
    const int px = g_mpX[k], py = g_mpY[k];
    r.x0 = px < r.x0 ? px : r.x0, r.x1 = px > r.x1 ? px : r.x1, r.y0 = py < r.y0 ? py : r.y0, r.y1 = py > r.y1 ? py : r.y1;
  }
}
void mpRoundAll() {
  alignas(8) static int head[4096], next[2 * kMpRoads];
  memset(head, 0xff, sizeof head), memset(g_mpE, 0, sizeof g_mpE);
  auto end = [](int e) { const MpRoad &r = g_mpR[e >> 1]; return e & 1 ? r.first + r.np - 1 : r.first; };
  auto cell = [](int x, int y) { return (u32)((x >> 9) * 73 + (y >> 9) * 1009) & 4095u; };
  for (int e = 0; e < g_mpNr * 2; e++) {
    const u32 c = cell(g_mpX[end(e)], g_mpY[end(e)]);
    next[e] = head[c], head[c] = e;
  }
  for (int e = 0; e < g_mpNr * 2; e++) {
    const int p = end(e), x = g_mpX[p], y = g_mpY[p];
    int with = -1, many = 0;
    for (int k = 0; k < 4; k++) {  // it may lie at a cell's edge
      const int px = x + (k & 1 ? 64 : -64), py = y + (k & 2 ? 64 : -64);
      if ((k & 1 && px >> 9 == (x - 64) >> 9) || (k & 2 && py >> 9 == (y - 64) >> 9))
        continue;
      for (int o = head[cell(px, py)]; o >= 0; o = next[o]) {
        const int q = end(o), dx = g_mpX[q] - x, dy = g_mpY[q] - y;
        if (o != e && dx < 64 && dx > -64 && dy < 64 && dy > -64 && o != with)
          with = o, many++;
      }
    }
    if (many != 1)
      continue;
    const int q = end(with), w = with & 1 ? q - 1 : q + 1;
    int ux, uy;
    mpUnit(g_mpX[w] - g_mpX[q], g_mpY[w] - g_mpY[q], ux, uy);
    g_mpE[e][0] = (short)ux, g_mpE[e][1] = (short)uy;
  }
  const int off = kMpPts - g_mpNp, n = g_mpNp;  // all to the arrays' end, then written anew from their beginning
  if (off < 64)
    return;
  for (int k = n - 1; k >= 0; k--)
    g_mpX[k + off] = g_mpX[k], g_mpY[k + off] = g_mpY[k], g_mpJ[k + off] = g_mpJ[k];
  g_mpNp = 0;
  for (int i = 0; i < g_mpNr; i++)
    mpRound(g_mpR[i], i, g_mpR[i].first + off);
}
// a place (1e-5 degree) as x, y from the middle tile's corner
void mpXy(int la, int lo, int &x, int &y) {
  y = (la - (g_mpLa0 + g_mpTy) * 1000) * 284;           // 1.1095 m
  x = (lo - (g_mpLo0 + g_mpTx) * 1000) * g_mpKx >> 7;
}
void mpTile(int ty, int tx) {
  if (ty < 0 || tx < 0 || ty >= g_mpNy || tx >= g_mpNx)
    return;
  alignas(8) u32 at[2];
  alignas(8) static u8 b[32768];
  if (mpRead(32 + (u32)g_mpNy * 2 + (u32)(ty * g_mpNx + tx) * 8, at, 8) != 8 || !at[1] || at[1] > sizeof b || mpRead(at[0], b, at[1]) != at[1])
    return;
  const int nr = b[0] | b[1] << 8, ox = (tx - g_mpTx) * 1000 * g_mpKx >> 7, oy = (ty - g_mpTy) * 284000;
  u32 p = 4;
  for (int i = 0; i < nr && p + 4 <= at[1] && g_mpNr < kMpRoads; i++) {
    MpRoad &r = g_mpR[g_mpNr];
    r.c = b[p] & 15, r.ow = b[p] >> 4 & 1, r.ring = b[p] >> 5 & 1;
    r.n = b[p + 1] & 15, r.ly = (short)((b[p + 1] >> 4) - 3), r.ph = b[p + 2], r.np = b[p + 3];
    p += 4;
    if (r.np < 2 || p + 4 + (r.np - 1) * 2u > at[1] || g_mpNp + r.np > kMpPts)
      return;
    r.first = g_mpNp;
    r.n = r.n ? r.n : 1;
    r.e0 = r.e1 = -1;
    r.x0 = r.y0 = 0x7fffffff, r.x1 = r.y1 = -0x7fffffff;
    int dmx = 0, dmy = 0;
    for (int k = 0; k < r.np; k++) {
      int px = 0, py = 0;
      if (k && p + 2 <= at[1] && b[p] != 128)
        dmx += (signed char)b[p], dmy += (signed char)b[p + 1], p += 2;
      else {
        p += k ? 1 : 0;
        if (p + 4 > at[1])
          return;
        px = (short)(b[p] | b[p + 1] << 8), py = (short)(b[p + 2] | b[p + 3] << 8), p += 4;
        dmx = px >> 1, dmy = py >> 1;
      }
      const int x = ox + (dmx * 1638 >> 6), y = oy + (dmy * 1638 >> 6);  // dm x 25.6
      g_mpX[g_mpNp] = x, g_mpY[g_mpNp] = y;
      g_mpJ[g_mpNp++] = (u8)(px & 1 ? (py & 1 ? 2 : 1) : 0);
      r.x0 = x < r.x0 ? x : r.x0, r.x1 = x > r.x1 ? x : r.x1, r.y0 = y < r.y0 ? y : r.y0, r.y1 = y > r.y1 ? y : r.y1;
    }
    g_mpNr++;
  }
  // the places (crossings: not drawn; traffic lights), then the corners
  if (p + 2 > at[1])
    return;
  const u32 np = b[p] | b[p + 1] << 8;
  p += 2;
  for (u32 i = 0; i < np && p + 4 <= at[1]; i++, p += 4)
    if (b[p] & 1 && g_mpNl < kMpLights) {
      const int px = (short)(b[p] | b[p + 1] << 8), py = (short)(b[p + 2] | b[p + 3] << 8);
      g_mpLx[g_mpNl] = ox + ((px >> 1) * 1638 >> 6), g_mpLy[g_mpNl++] = oy + ((py >> 1) * 1638 >> 6);
    }
  if (p + 2 > at[1])
    return;
  const int nc = b[p] | b[p + 1] << 8;
  p += 2;
  for (int i = 0; i < nc && p + 8 <= at[1] && g_mpNc < kMpCorners; i++, p += 8) {
    MpCorner &c = g_mpC[g_mpNc++];
    const int px = (short)(b[p] | b[p + 1] << 8), py = (short)(b[p + 2] | b[p + 3] << 8);
    c.small = px & 1;
    c.x = ox + ((px >> 1) * 1638 >> 6), c.y = oy + ((py >> 1) * 1638 >> 6);
    c.ax = (short)((signed char)b[p + 4] * 32), c.ay = (short)((signed char)b[p + 5] * 32), c.bx = (short)((signed char)b[p + 6] * 32), c.by = (short)((signed char)b[p + 7] * 32);
  }
}
int mpHalf(const MpRoad &r) { return r.c == 7 ? 538 : (r.c == 5 || r.c == 6) && r.n <= 2 ? 717 : r.n * (kLw / 2); }
// our lane's middle from the road's, to the right of the way we go; own: the lane the route wants (-1 none), of n
int mpLat(const MpRoad &r, int d, int n, int own) {
  if (r.ow) {
    n = n > 0 ? n : r.n;
    const int k = own >= 0 && own < n ? own : (n - 1) / 2;
    // v2.0-test14 (the driver: "it runs in the middle of the lanes"): the navigation counts other lanes than the map (3 and 2): put about the
    // road's middle they lay half a lane beside the map's lines, our car on one of them. On the map's own lanes now, the others at the turn's side
    return (2 * k - (r.n - 1)) * kLw / 2 + ((g_mpTurn < 0 && n > r.n) || (g_mpTurn > 0 && n < r.n) ? (r.n - n) * kLw : 0);
  }
  if (r.c == 7)
    return 0;
  if ((r.c == 5 || r.c == 6) && r.n <= 2)
    return 340;
  // an odd number: the yellow line half a lane to the right of the road's middle, as it was drawn: one lane more against the way
  const int odd = r.n & 1 && r.n > 1 ? (d > 0 ? kLw / 2 : -(kLw / 2)) : 0;
  n = n > 0 ? n : (r.n + (d < 0 ? 1 : 0)) / 2;
  n = n < 1 ? 1 : n;
  const int k = own >= 0 && own < n ? own : (n - 1) / 2;
  return odd + k * kLw + kLw / 2;
}
// the road's piece nearest to x, y going along ux, uy (0 0: any way): its score in 1/256 m (large: none)
int mpFind(int x, int y, int ux, int uy, int ly, int &br, int &bi, int &bd, int reach) {
  int best = 0x7fffffff;
  br = -1;
  for (int i = 0; i < g_mpNr; i++) {
    const MpRoad &r = g_mpR[i];
    if (x < r.x0 - reach || x > r.x1 + reach || y < r.y0 - reach || y > r.y1 + reach)
      continue;
    for (int k = 0; k + 1 < r.np; k++) {
      const int a = r.first + k, dx = (g_mpX[a + 1] - g_mpX[a]) >> 4, dy = (g_mpY[a + 1] - g_mpY[a]) >> 4;
      const int px = (x - g_mpX[a]) >> 4, py = (y - g_mpY[a]) >> 4, l = dvLen(dx, dy);
      if (l < 1)
        continue;
      const int t = px * dx + py * dy, far2 = l * l;
      int off;
      if (t <= 0)
        off = dvLen(px, py);
      else if (t >= far2)
        off = dvLen(px - dx, py - dy);
      else {
        const int c = px * dy - py * dx;
        off = (int)hud::udiv((u32)(c < 0 ? -c : c), (u32)l);
      }
      off <<= 4;
      if (off > reach)
        continue;
      int d = 1, turn = 0;
      if (ux | uy) {
        const int c = (int)hud::udiv((u32)((dx * ux + dy * uy) < 0 ? -(dx * ux + dy * uy) : (dx * ux + dy * uy)), (u32)l);  // x 4096
        d = dx * ux + dy * uy < 0 ? -1 : 1;
        if (d < 0 && r.ow)
          continue;
        turn = (4096 - (c > 4096 ? 4096 : c)) * 8;  // 20 degrees: 7.7 m, 45: 37 m
      }
      const int sc = off + turn + (r.c >= 5 && r.c <= 7 ? 1024 : r.c == 8 ? 512 : 0) + (r.ly != ly ? 1280 : 0);
      if (sc < best)
        best = sc, br = i, bi = k, bd = d;
    }
  }
  return best;
}
// where one goes along road r from point i the way d: its direction over the first 15 m
void mpDir(int r, int i, int d, int &ux, int &uy) {
  const MpRoad &q = g_mpR[r];
  const int a = q.first + i;
  int j = i;
  while (j + d >= 0 && j + d < q.np) {
    j += d;
    if (mpLen(g_mpX[q.first + j] - g_mpX[a], g_mpY[q.first + j] - g_mpY[a]) > 3840)
      break;
  }
  mpUnit(g_mpX[q.first + j] - g_mpX[a], g_mpY[q.first + j] - g_mpY[a], ux, uy);
}
// v1.8-test20: the lanes our way on a road; the lane to draw us in when the navigation's do not say: the one the camera's lines told
alignas(8) int g_lnEase = 0, g_lnShift = 0;  // still to move over after a change; the lane to take, to the right of ours (1/256 m)
int mpWays(const MpRoad &r, int d) { return r.ow ? r.n : r.c == 7 ? 1 : (r.n + (d < 0 ? 1 : 0)) / 2; }
int mpOwn(int r, int d) {
  const int n = mpWays(g_mpR[r], d);
  return g_lnNo >= 0 && g_lnOf > 1 && n == g_lnOf ? g_lnNo : n == 2 ? 1 : -1;  // v1.8-test29: not known: the right one of two (it was the left one)
}
// v2.0-test16: the roads within about 120 m of a place, kept until the walk is well on (1 km of it looked at each of up to 6000 roads at every point)
alignas(8) short g_mpNear[kMpRoads];
int mpNear(int x, int y) {
  alignas(8) static int cx = 0, cy = 0, nr = -1, np = -1, ty = -1, tx = -1, n = 0;
  if (nr == g_mpNr && np == g_mpNp && ty == g_mpTy && tx == g_mpTx && x - cx < 20000 && cx - x < 20000 && y - cy < 20000 && cy - y < 20000)
    return n;
  cx = x, cy = y, nr = g_mpNr, np = g_mpNp, ty = g_mpTy, tx = g_mpTx, n = 0;
  for (int i = 0; i < g_mpNr; i++) {
    const MpRoad &q = g_mpR[i];
    if (x > q.x0 - 21000 && x < q.x1 + 21000 && y > q.y0 - 21000 && y < q.y1 + 21000)
      g_mpNear[n++] = (short)i;
  }
  return n;
}
bool mpPush(int r, int i, int d) {
  if (g_mpNv >= kMpV)
    return false;
  MpV &v = g_mpV[g_mpNv];
  const int a = g_mpR[r].first + i;
  v.x = g_mpX[a], v.y = g_mpY[a], v.r = (short)r, v.i = (short)i, v.d = (signed char)d;
  v.s = 0;
  if (g_mpNv) {
    const MpV &w = g_mpV[g_mpNv - 1];
    v.s = w.s + mpLen(v.x - w.x, v.y - w.y);
  }
  const bool lanes = g_mpLanes > 0 && (g_mpLaneTo < 0 || v.s <= g_mpLaneTo + 64);
  v.lat = mpLat(g_mpR[r], d, lanes ? g_mpLanes : 0, lanes ? g_mpLane : g_mpLaneTo < 0 || v.s <= g_mpLaneTo + 64 ? mpOwn(r, d) : -1);
  g_mpNv++;
  return true;
}
// the way on from its last point to end: straight on; with the turn signal to its side; at the route's junction its way
void mpWalk(int end, int only = -1) {
  int ex = 0, ey = 0, ringN = 0;  // the way into a ring
  bool ringAsk = false;
  while (g_mpNv && g_mpV[g_mpNv - 1].s < end && g_mpNv < kMpV) {
    const MpV v = g_mpV[g_mpNv - 1];
    const MpRoad &r = g_mpR[v.r];
    int ux, uy;  // how we come
    if (g_mpNv > 1)
      mpUnit(v.x - g_mpV[g_mpNv - 2].x, v.y - g_mpV[g_mpNv - 2].y, ux, uy);
    else
      mpDir(v.r, v.i, v.d, ux, uy);
    int wx = ux, wy = uy;  // where we want to go
    const bool here = only >= 0 && v.s >= only - 160 && v.s <= only + 160;
    if (here && (g_mpFx | g_mpFy))
      wx = g_mpFx, wy = g_mpFy;
    else if (here) {
      const int sn = hud::isin(g_mpTurn), cs = hud::isin(g_mpTurn + 90);  // to the right: x cos + y sin
      wx = (ux * cs + uy * sn) >> 10, wy = (uy * cs - ux * sn) >> 10;
    }
    int bs = -0x7fffffff, br = -1, bi = 0, bd = 0;
    const int sig = !g_mpAsk && g_mpSig && v.s > g_mpS + 768 && v.s < g_mpS + 20480 ? g_mpSig : 0;
    const int nn = mpNear(v.x, v.y);
    for (int in = 0; in < nn; in++) {
      const int i = g_mpNear[in];
      const MpRoad &q = g_mpR[i];
      if (v.x < q.x0 - 100 || v.x > q.x1 + 100 || v.y < q.y0 - 100 || v.y > q.y1 + 100)
        continue;
      for (int k = 0; k < q.np; k++) {
        const int dx = g_mpX[q.first + k] - v.x, dy = g_mpY[q.first + k] - v.y;
        if (dx > 90 || dx < -90 || dy > 90 || dy < -90)
          continue;
        for (int d = 1; d >= -1; d -= 2) {
          if (k + d < 0 || k + d >= q.np || (q.ow && d < 0))
            continue;
          if (i == v.r && k == v.i && d == -v.d)
            continue;
          int cx, cy;
          mpDir(i, k, d, cx, cy);
          if ((cx * ux + cy * uy) >> 12 < -3700)  // back where we came from
            continue;
          int sc = (cx * wx + cy * wy) >> 12;
          if (i == v.r && k == v.i)
            sc += 160;
          if (!here) {
            if (q.c != r.c && !r.ring)
              sc -= q.c >= 5 && q.c <= 7 && r.c < 5 ? 1200 : 200;
            const int side = (ux * cy - uy * cx) >> 12;  // left: more than 0
            if (sig && !r.ring && (sig == 1 ? side : -side) > 1700)
              sc += 6000;
          }
          if (r.ring && !(here && (g_mpFx | g_mpFy))) {
            if (q.ring)
              sc = -1000;  // round, as long as no way out fits
            else {
              // the ways out: the one the route names, else the straightest
              const int sn = ringAsk ? hud::isin(g_mpTurn) : 0, cs = ringAsk ? hud::isin(g_mpTurn + 90) : 1024;
              const int tx = (ex * cs + ey * sn) >> 10, ty = (ey * cs - ex * sn) >> 10;
              sc = (cx * tx + cy * ty) >> 12;
              sc = sc > 3100 || ringN > 40 ? sc : -2000;  // 41 degrees
            }
          }
          if (sc > bs)
            bs = sc, br = i, bi = k, bd = d;
        }
      }
    }
    if (br < 0)
      return;
    const MpRoad &q = g_mpR[br];
    if (q.ring && !r.ring) {
      ex = ux, ey = uy, ringN = 0;
      ringAsk = g_mpAskRing && v.s > g_mpTs - 12800 && v.s < g_mpTs + 12800;
      if (ringAsk)
        g_mpGot = true, g_mpGx = v.x, g_mpGy = v.y, g_mpGs = v.s;
    }
    ringN += q.ring;
    if (r.ring && !ex && !ey)
      ex = ux, ey = uy;
    if (!mpPush(br, bi + bd, bd))
      return;
  }
}
int mpAt(int s) {  // the way's piece that holds s
  int k = 0;
  while (k + 2 < g_mpNv && g_mpV[k + 1].s <= s)
    k++;
  return k;
}
void mpPlace(int s, int &x, int &y, int &lat, int &k) {  // on the road's middle; k: from there on
  while (k + 2 < g_mpNv && g_mpV[k + 1].s <= s)
    k++;
  const MpV &a = g_mpV[k], &b = g_mpV[k + 1];
  const int l = b.s - a.s;
  int t = l > 0 ? (int)hud::udiv((u32)((s - a.s) < 0 ? a.s - s : s - a.s) << 10, (u32)l) : 0;
  t = s < a.s ? -t : t;
  t = t > 2048 ? 2048 : t < -2048 ? -2048 : t;
  x = a.x + ((b.x - a.x) * t >> 10), y = a.y + ((b.y - a.y) * t >> 10), lat = b.lat;
}
void mpAhead();
void mpOurs(int s, int &x, int &y);
// the way kept to where we are, then walked again
void mpAgain() {
  if (g_mpNv < 2)
    return;
  const int k = mpAt(g_mpS);
  g_mpNv = k + 2;
  {
    MpV &v = g_mpV[k + 1];
    const bool lanes = g_mpLanes > 0 && !(g_mpGot && g_mpGs < v.s - 64);
    v.lat = mpLat(g_mpR[v.r], v.d, lanes ? g_mpLanes : 0, lanes ? g_mpLane : !(g_mpGot && g_mpGs < v.s - 64) ? mpOwn(v.r, v.d) : -1);
  }
  if (k > 40) {  // what lies far behind goes
    const int cut = k - 40;
    for (int i = cut; i < g_mpNv; i++)
      g_mpV[i - cut] = g_mpV[i];
    g_mpNv -= cut;
  }
  mpAhead();
}
void mpAhead() {
  // 160 m; v2.0-test15: to the turn asked for and 50 m on
  const int far = g_mpAsk && !g_mpAskRing && g_mpTs + 12800 > g_mpS + 40960 ? (g_mpTs > g_mpS + 260000 ? g_mpS + 260000 : g_mpTs) + (g_wide ? 51200 : 12800) + ((g_mpTs - g_mpS) >> 4) : g_mpS + (g_wide ? 204800 : 40960);  // test54: the wide view's map: 800 m, and 200 m past the turn
  const int keep = g_mpNv;
  const bool seen = g_mpGot;
  if (seen && g_mpGs <= g_mpV[keep - 1].s) {  // its junction is reached: the way on from it as it is
    g_mpLaneTo = g_mpGs;
    mpWalk(far, g_mpAskRing ? -1 : g_mpGs);
    g_mpGot = true;
    return;
  }
  g_mpGot = false, g_mpLaneTo = -1;
  if (!g_mpAsk || g_mpAskRing || (g_mpTurn < 25 && g_mpTurn > -25)) {
    mpWalk(far);
    return;
  }
  // the route's junction: along the straight way, the point near its distance that has a road its way; the nearest to it wins
  mpWalk(far);
  int best = 0x7fffffff, bs = -1, bx = 0, by = 0;
  // 25 m and an eighth of the way; v1.8-test19: near and still not found (2026-12-27: a left turn at a junction the map has): 45 m, 48 degrees
  const bool wide = g_mpTs - g_mpS < 28160;
  const int tol = (wide ? 11520 : 6400) + ((g_mpTs - g_mpS) * 3 >> 6);  // v2.0.2-test48: a twentieth of the way (an eighth until now: a junction 80 m before the right one)
  for (int k = keep > 1 ? keep - 1 : 1; k < g_mpNv; k++) {
    const MpV &v = g_mpV[k];
    int off = v.s - g_mpTs;
    off = off < 0 ? -off : off;
    if (off > tol)
      continue;
    int ux, uy;
    mpUnit(v.x - g_mpV[k - 1].x, v.y - g_mpV[k - 1].y, ux, uy);
    const int sn = hud::isin(g_mpTurn), cs = hud::isin(g_mpTurn + 90), wx = (ux * cs + uy * sn) >> 10, wy = (uy * cs - ux * sn) >> 10;
    const int nn = mpNear(v.x, v.y);
    for (int in = 0; in < nn; in++) {
      const int i = g_mpNear[in];
      const MpRoad &q = g_mpR[i];
      if (v.x < q.x0 - 100 || v.x > q.x1 + 100 || v.y < q.y0 - 100 || v.y > q.y1 + 100)
        continue;
      for (int j = 0; j < q.np; j++) {
        const int dx = g_mpX[q.first + j] - v.x, dy = g_mpY[q.first + j] - v.y;
        if (dx > 90 || dx < -90 || dy > 90 || dy < -90)
          continue;
        for (int d = 1; d >= -1; d -= 2) {
          if (j + d < 0 || j + d >= q.np || (q.ow && d < 0))
            continue;
          int cx, cy;
          mpDir(i, j, d, cx, cy);
          const int c = (cx * wx + cy * wy) >> 12, st = (cx * ux + cy * uy) >> 12;
          if (c < (wide ? 2740 : 3300) || st > 4000)  // 36 degrees off, or just straight on
            continue;
          const int sc = off + (4096 - c) * 3 + (q.c >= 5 && q.c <= 7 ? 1500 : 0);
          if (sc < best)
            best = sc, bs = v.s, bx = v.x, by = v.y;
        }
      }
    }
  }
  if (bs < 0)
    return;
  g_mpNv = keep, g_mpLaneTo = bs;
  mpWalk(far, bs);
  g_mpGot = true, g_mpGx = bx, g_mpGy = by, g_mpGs = bs;
}
// a new way through the piece found: some of it behind too
void mpNew(int r, int i, int d, int x, int y) {
  const MpRoad &q = g_mpR[r];
  g_mpNv = 0, g_mpGot = g_mpAsk = g_mpAskRing = false, g_mpKey = -1, g_mpLaneTo = -1;
  int j = d > 0 ? i : i + 1;
  const int at = j;
  while (j - d >= 0 && j - d < q.np && mpLen(g_mpX[q.first + j] - x, g_mpY[q.first + j] - y) < 7680)
    j -= d;
  for (; j != at + d; j += d)
    mpPush(r, j, d);
  mpPush(r, at + d, d);
  const MpV &a = g_mpV[g_mpNv - 2], &b = g_mpV[g_mpNv - 1];
  int ux, uy;
  mpUnit(b.x - a.x, b.y - a.y, ux, uy);
  g_mpS = a.s + (((x - a.x) >> 2) * ux + ((y - a.y) >> 2) * uy >> 10);
  g_mpS = g_mpS < 0 ? 0 : g_mpS;
  g_mpPull = 0;
  mpAhead();
}
// where a road ends at others: no rounder than those are wide (a wide road's round end stood out over a narrow one's far side), and
// none at a roundabout: it would lie on the island
void mpEnds() {
  for (int i = 0; i < g_mpNr; i++) {
    MpRoad &r = g_mpR[i];
    const int h = mpHalf(r);
    if (r.ring || h <= kLw)
      continue;
    for (int e = 0; e < 2; e++) {
      const int p = r.first + (e ? r.np - 1 : 0), x = g_mpX[p], y = g_mpY[p];
      if (!g_mpJ[p])
        continue;
      int most = -1;
      bool ring = false;
      for (int j = 0; j < g_mpNr; j++) {
        const MpRoad &q = g_mpR[j];
        if (j == i || x < q.x0 - 40 || x > q.x1 + 40 || y < q.y0 - 40 || y > q.y1 + 40)
          continue;
        for (int k = q.first; k < q.first + q.np; k++) {
          const int dx = g_mpX[k] - x, dy = g_mpY[k] - y;
          if (dx > 40 || dx < -40 || dy > 40 || dy < -40)
            continue;
          ring |= q.ring != 0;
          const int w = mpHalf(q);
          most = w > most ? w : most;
          break;
        }
      }
      if (most >= 0)
        (e ? r.e1 : r.e0) = (short)(ring ? 0 : most < h ? most : h);
    }
  }
}
void mpLoad(int ty, int tx) {
  int ox = 0, oy = 0, x = 0, y = 0, lat = 0, ux = 0, uy = 0, ly = 0;
  const bool had = g_mpOn && g_mpNv > 1 && g_mpTy >= 0;
  if (had) {
    int k = mpAt(g_mpS);
    ly = g_mpR[g_mpV[k + 1].r].ly;
    mpPlace(g_mpS, x, y, lat, k);
    mpUnit(g_mpV[k + 1].x - g_mpV[k].x, g_mpV[k + 1].y - g_mpV[k].y, ux, uy);
    g_mpNv = k + 1;
  }
  alignas(8) u16 kx = 0;
  mpRead(32 + (u32)ty * 2, &kx, 2);
  if (g_mpTy >= 0)
    ox = (tx - g_mpTx) * 1000 * (int)kx >> 7, oy = (ty - g_mpTy) * 284000;
  g_mpTy = ty, g_mpTx = tx, g_mpKx = kx, g_mpNr = g_mpNp = g_mpNc = g_mpNl = 0;
  mpTile(ty, tx);
  for (int j = -1; j <= 1; j++)
    for (int i = -1; i <= 1; i++)
      if (i || j)
        mpTile(ty + j, tx + i);
  mpRoundAll();
  mpEnds();
  if (!had)
    return;
  x -= ox, y -= oy;
  for (int i = 0; i < g_mpNv; i++)
    g_mpV[i].x -= ox, g_mpV[i].y -= oy;
  int r, i, d;
  if (mpFind(x, y, ux, uy, ly, r, i, d, 1280) > 2048 || r < 0) {
    g_mpOn = false;
    return;
  }
  const int n = g_mpNv, s = g_mpS;
  if (!mpPush(r, d > 0 ? i + 1 : i, d) || g_mpV[n].s <= s)  // what lies behind stays as it was driven
    mpNew(r, i, d, x, y);
  else {
    for (int k = 0; k < n; k++)  // v2.0-test18: they pointed at the old tiles' roads by number: a tunnel's or a bridge's walls behind us went at once
      g_mpV[k].r = (short)r, g_mpV[k].i = g_mpV[n].i;
    mpAhead();
  }
}
// the car turns off our way: the junction close by and the road there that goes as the car does
void mpSteer(int v, u32 now) {
  if (!g_stOk || v < 4 || now - g_stTook < 900) {
    g_stDevT = 0;
    return;
  }
  // v2.0-test12: in a roundabout without a route the way leaves by the straightest way out: with it 1 .. 8 m ahead and the wheel still well to
  // the left (a curve of 45 m or less) the car goes on round: so does the way (it went out and came back)
  if (!g_mpAsk && !g_mpAskRing && g_mpSig != 2 && g_steer * g_stSign > 600)
    for (int k = mpAt(g_mpS) + 1; k + 1 < g_mpNv && g_mpV[k].s < g_mpS + 2048; k++) {
      if (g_mpV[k].s < g_mpS + 256 || !g_mpR[g_mpV[k].r].ring || g_mpR[g_mpV[k + 1].r].ring)
        continue;
      const MpV w = g_mpV[k];
      for (int i = 0; i < g_mpNr; i++) {
        const MpRoad &q = g_mpR[i];
        if (!q.ring || w.x < q.x0 - 100 || w.x > q.x1 + 100 || w.y < q.y0 - 100 || w.y > q.y1 + 100)
          continue;
        for (int j = 0; j + 1 < q.np; j++) {  // a ring goes one way
          const int dx = g_mpX[q.first + j] - w.x, dy = g_mpY[q.first + j] - w.y;
          if (dx > 90 || dx < -90 || dy > 90 || dy < -90)
            continue;
          int cx, cy;
          mpDir(i, j, 1, cx, cy);
          g_mpNv = k + 1, g_mpLaneTo = -1, g_mpKey = -1, g_mpGot = false;
          g_mpFx = cx, g_mpFy = cy;
          mpWalk(g_mpS + 40960, w.s);
          g_mpFx = g_mpFy = 0;
          logLine("nexthud: map: the steering wheel: on round the roundabout");
          return;
        }
      }
      break;
    }
  const int hx = dvSin(g_st0.h) * 4, hy = dvSin(g_st0.h + 1440) * 4;  // x 4096
  int ax, ay, bx, by, px, py, dot = -4096, side = 0;
  for (int o = -1280; o <= 1280; o += 640) {  // our way there and 5 m either side: round a small roundabout 5 m are 25 degrees
    mpOurs(g_mpS + o + 640, ax, ay), mpOurs(g_mpS + o - 640, bx, by);
    mpUnit(ax - bx, ay - by, px, py);
    const int d = (hx * px + hy * py) >> 12;
    if (d > dot)
      dot = d, side = (px * hy - py * hx) >> 12;  // left: more than 0
  }
  const int lim = v > 50 ? 3950 : 3780;  // 15 / 23 degrees off
  if (dot > lim) {
    g_stDevT = 0;
    return;
  }
  if (!g_mpAsk && (g_mpSig == 1 ? g_steer * g_stSign > -300 : g_mpSig == 2 && g_steer * g_stSign < 300))
    for (int o = -5120; o < -1280; o += 640) {
      mpOurs(g_mpS + o + 640, ax, ay), mpOurs(g_mpS + o - 640, bx, by);
      mpUnit(ax - bx, ay - by, px, py);
      if ((hx * px + hy * py) >> 12 > lim) {
        g_stDevT = 0;
        return;
      }
    }
  if (!g_stDevT)
    g_stDevT = now | 1;
  if (now - g_stDevT < 160)
    return;
  // where it is going to: 15 degrees more that way
  const int sn = side > 0 ? -265 : 265, tx = (hx * 989 + hy * sn) >> 10, ty = (hy * 989 - hx * sn) >> 10;
  int best = 0, bk = -1, cx1 = 0, cy1 = 0;
  for (int k = 1; k + 1 < g_mpNv; k++) {
    const MpV &w = g_mpV[k];
    if (w.s < g_mpS - 5120 || w.s > g_mpS + 2800)
      continue;
    int nx, ny;  // our way on from there
    mpUnit(g_mpV[k + 1].x - w.x, g_mpV[k + 1].y - w.y, nx, ny);
    const int own = (nx * tx + ny * ty) >> 12, off = w.s - g_mpS;
    int ix, iy;
    mpUnit(w.x - g_mpV[k - 1].x, w.y - g_mpV[k - 1].y, ix, iy);
    for (int i = 0; i < g_mpNr; i++) {
      const MpRoad &q = g_mpR[i];
      if (w.x < q.x0 - 100 || w.x > q.x1 + 100 || w.y < q.y0 - 100 || w.y > q.y1 + 100)
        continue;
      for (int j = 0; j < q.np; j++) {
        const int dx = g_mpX[q.first + j] - w.x, dy = g_mpY[q.first + j] - w.y;
        if (dx > 90 || dx < -90 || dy > 90 || dy < -90)
          continue;
        for (int d = 1; d >= -1; d -= 2) {
          if (j + d < 0 || j + d >= q.np || (q.ow && d < 0))
            continue;
          int cx, cy;
          mpDir(i, j, d, cx, cy);
          const int c = (cx * tx + cy * ty) >> 12;
          if (c < 2600 || c < own + 500 || (cx * nx + cy * ny) >> 12 > 4020 || (cx * ix + cy * iy) >> 12 < -3700)
            continue;
          const int sc = c - (off < 0 ? -off : off) / 6 - (q.c >= 5 && q.c <= 7 ? 250 : 0);
          if (sc > best)
            best = sc, bk = k, cx1 = cx, cy1 = cy;
        }
      }
    }
  }
  if (bk < 0)
    return;
  g_mpNv = bk + 1, g_mpLaneTo = -1, g_mpKey = -1, g_mpGot = g_mpAsk = g_mpAskRing = false;
  g_mpFx = cx1, g_mpFy = cy1;
  mpWalk(g_mpS + 40960, g_mpV[bk].s);
  g_mpFx = g_mpFy = 0;
  g_stTook = now, g_stDevT = 0, g_mpBad = g_mpSwitch = 0, g_mpPull = 0;
  logLine("nexthud: map: the steering wheel: another road taken");
#ifdef NEXTHUD_SIM
  {
    alignas(8) char q[160];
    snprintf(q, sizeof q, "TK h %d side %d dot %d wheel %d chosen %d,%d at %d", g_st0.h / 16, side, dot, g_steer, cx1, cy1, g_mpV[bk].s - g_mpS);
    logLine(q);
  }
#endif
}
// v1.8-test37: no fix, and our road is a tunnel on the map (or one begins within 60 m): on along it by the speed, to its end and 400 m
// beyond (the first fix may take that long). The tiles are followed too: a long one leaves those round its entrance
extern bool g_tunSure, g_tunRun;
void tunStep(const State &st, bool own, u32 now) {
  alignas(8) static u32 tNo = 0;
  alignas(8) static int out = 0, was = 0;
  const int v = g_carSpeed >= 0 ? g_carSpeed : st.speed > 0 ? st.speed / 10 : 0;
  // the iPhone told of no fix; or no iPhone asks and the car's own place stands still at speed
  const bool none = st.gps > 0 ? !(st.lat && st.lon) : (g_posT && v >= 15 && now - g_mpFixT > 2500);
  if (!none)
    tNo = 0;
  else if (!tNo)
    tNo = now | 1;
  if (!g_mpOn || g_mpNv < 2) {
    g_tunRun = g_tunSure = false;
    return;
  }
  const int k = mpAt(g_mpS);
  const bool in = g_mpR[g_mpV[k + 1].r].ly < 0;
  bool near = in;
  for (int i = k + 1; i + 1 < g_mpNv && !near && g_mpV[i].s < g_mpS + 15360; i++)
    near = g_mpR[g_mpV[i + 1].r].ly < 0;
  const bool lost = tNo && (int)(now - tNo) > 800;
  if (!lost) {
    if (g_tunRun)
      logLine("nexthud: map: a fix again after the tunnel");
    g_tunRun = false;
    if (!in)
      g_tunSure = false;
    return;
  }
  if (!g_tunRun) {
    if (!near || v < 5)
      return;
    g_tunRun = g_tunSure = true, out = 0, was = g_mpS;
    logLine("nexthud: map: no fix, a tunnel on the map: on by the speed");
  }
  const int go = g_mpS - was;
  was = g_mpS;
  out = near ? 0 : out + (go > 0 && go < 25600 ? go : 0);
  if (own && now - g_mpFixT < 2500)  // the car itself still knows its place
    out = 0;
  if (out > 102400) {
    g_tunRun = g_tunSure = false;
    logLine("nexthud: map: 400 m beyond the tunnel without a fix: the drawn road");
    return;
  }
  g_mpGoodT = now;
  int x, y, lat, q = k;
  mpPlace(g_mpS, x, y, lat, q);
  const int w = 1000 * g_mpKx >> 7;
  if (x < -12800 || y < -12800 || x > w + 12800 || y > 284000 + 12800) {
    const int ty = g_mpTy + (y < 0 ? -1 : y > 284000 ? 1 : 0), tx = g_mpTx + (x < 0 ? -1 : x > w ? 1 : 0);
    if (ty >= 0 && tx >= 0 && ty < g_mpNy && tx < g_mpNx)
      mpLoad(ty, tx), was = g_mpS;
  }
}
// roads that begin at ours and leave it at a side, going our way: passed within the last 300 m? (x, y the car, ux, uy its way x 4096)
void mpForks(int x, int y, int ux, int uy, int v, u32 now) {
  const u32 dt = g_mpForkT && now - g_mpForkT < 5000 ? now - g_mpForkT : 0;
  g_mpForkT = now;
  const int on = (int)hud::udiv((u32)(v > 0 ? v : 0) * dt, 36u);
  for (int k = 0; k < 2; k++)
    if (g_mpFork[k] < 1 << 27)
      g_mpFork[k] += on;
  const int ly = g_mpR[g_mpV[mpAt(g_mpS) + 1].r].ly;
  for (int q = 0; q < g_mpNr; q++) {
    const MpRoad &w = g_mpR[q];
    if (w.np < 2 || w.ly != ly || x < w.x0 - 8000 || x > w.x1 + 8000 || y < w.y0 - 8000 || y > w.y1 + 8000)
      continue;
    for (int e = 0; e < (w.ow ? 1 : 2); e++) {
      const int a = e ? w.first + w.np - 1 : w.first, st = e ? -1 : 1;
      const int px = g_mpX[a] - x, py = g_mpY[a] - y;
      if (px > 8000 || px < -8000 || py > 8000 || py < -8000)
        continue;
      const int al = (px * (ux >> 2) + py * (uy >> 2)) >> 10, lat = (px * (uy >> 2) - py * (ux >> 2)) >> 10;
      if (al > 7680 || al < -7680 || lat > 1152 || lat < -1152)
        continue;
      int b = a;
      for (int k = 1; k < w.np; k++) {  // 40 m on, or its end
        b = a + k * st;
        const int gx = g_mpX[b] - g_mpX[a], gy = g_mpY[b] - g_mpY[a];
        if (gx > 10240 || gx < -10240 || gy > 10240 || gy < -10240)
          break;
      }
      int gx = g_mpX[b] - g_mpX[a], gy = g_mpY[b] - g_mpY[a];
      gx = gx > 120000 ? 120000 : gx < -120000 ? -120000 : gx, gy = gy > 120000 ? 120000 : gy < -120000 ? -120000 : gy;
      const int fw = (gx * (ux >> 2) + gy * (uy >> 2)) >> 10, sd = (gx * (uy >> 2) - gy * (ux >> 2)) >> 10;
      if (fw < 2048 || (sd < 512 && sd > -512) || (sd < 0 ? -sd : sd) > fw)
        continue;
      bool ours = false;
      for (int k = 0; k < g_mpNv && !ours; k++)
        ours = g_mpV[k].r == q;
      if (!ours)
        g_mpFork[sd > 0] = 0;
    }
  }
}
// where the car is now: each new fix, the speed in between. true: on a road of the map
extern bool g_dvFade;
void mpForks(int x, int y, int ux, int uy, int v, u32 now);
void mpWidenAgain();
alignas(8) bool g_mpJump = false;  // v2.0-test20: found on another road or 40 m off: the new picture straight, faded in over the old one
// v2.0.3-test63 (the driver: "tell the turn a little earlier"): on a route the whole picture runs ahead of where we are: 9 m and 0.2 s of the way. Our place itself
// (the roads found, the steering wheel) stays the true one: put on for the drawing alone, off again before anything is worked out
alignas(8) int g_mpLead = 0, g_mpLeadOn = 0;  // how far now; what g_mpS has of it now
void mpTrue() { g_mpS -= g_mpLeadOn, g_mpLeadOn = 0; }
void mpLeadStep(bool route) {  // it grows and goes with the way driven: a quarter of it, no jump
  alignas(8) static int was = 0;
  const int go = g_mpS - was, want = route ? 2304 + (g_carSpeed > 0 ? g_carSpeed * 14 : 0) : 0;
  was = g_mpS;
  if (go <= 0 || go > 12800)
    return;
  const int most = (go >> 2) + 1, d = want - g_mpLead;
  g_mpLead += d > most ? most : d < -most ? -most : d;
}
bool mpMove(const State &st, u32 now) {
  mpTrue();
  if (!mpOpen(now))
    return false;
  const u32 dt = g_mpT ? (now - g_mpT > 1000 ? 1000 : now - g_mpT) : 0;
  g_mpT = now;
  const int v = g_carSpeed >= 0 ? g_carSpeed : st.speed > 0 ? st.speed / 10 : 0;
  {
    alignas(8) static int acc = 0;
    acc += v * (int)dt * 16;
    const int go = acc / 225;
    acc -= go * 225;
    stGo(go, now);
  }
  if (g_lnEase) {
    const int e = g_lnEase * (int)dt / 380;
    g_lnEase -= e ? e : g_lnEase > 0 ? 1 : -1;
    g_fastUntil = now + 300;
  }
  if (g_mpOn) {
    g_mpAcc += v * (int)dt * 16;  // km/h x ms x 256 / 3600
    const int go = g_mpAcc / 225;
    g_mpAcc -= go * 225;
    int pull = g_mpPull * (int)dt / 900;
    pull = !pull && g_mpPull ? (g_mpPull > 0 ? 1 : -1) : pull;
    if (pull < -(go * 3 >> 2))  // never backwards: only slower
      pull = -(go * 3 >> 2);
    // v1.8-test19: what was still to correct when it stopped (6 m on 2026-12-27) goes on for 2.5 s, forward only
    alignas(8) static u32 tMoved = 0;
    if (v)
      tMoved = now | 1;
    else
      pull = g_mpPull > 0 && now - tMoved < 2500 ? (g_mpPull * (int)dt / 700 + 1) : 0;
    if (v && pull > go + 64)
      pull = go + 64;
    g_mpPull -= pull;
    g_mpS += go + pull;
    if (v > 0)
      g_fastUntil = now + 300, g_heavy = true;
    mpSteer(v, now);
  }
  // v1.8-test29: the car's own place and way before the iPhone's: it comes without a navigation too, and 0.7 s sooner (2026-12-27, 103 places
  // side by side: 0.1 m across, nine of ten within 7.6 m)
  const bool own = g_posT && g_posLa && ((int)(now - g_posT) < 3000 || v < 4);
  const int la = own ? g_posLa : st.lat, lo = own ? g_posLo : st.lon, crs = own && g_carWay >= 0 && g_carWay < 360 ? g_carWay : st.course;
  // v2.0-test14 (the driver: "the map is late"): how old a place is when it comes, by the way driven between two places against the speed
  // (the drives of 2026-12-27: the car's 215 pairs: 0.8 s, its heading in ten turns the same; the iPhone's 71: 1.3 s). It was taken for 0.1 and 0.7: 15 m behind at 77 km/h
  const int lag = own ? 800 : 1300;
  const bool fix = la && lo && (la != g_mpFixLa || lo != g_mpFixLo);
  const bool fix2 = la && lo && !g_mpOn && now - g_mpFixT > 2000;  // v1.8-test27: standing: the same place again
  if ((fix && now - g_mpFixT >= 700) || fix2) {
    g_mpFixT = now, g_mpFixLa = la, g_mpFixLo = lo, g_mpFixes++;
    const int ty = (int)hud::udiv((u32)la, 1000u) - g_mpLa0, tx = (int)hud::udiv((u32)lo, 1000u) - g_mpLo0;
    if (ty >= 0 && tx >= 0 && ty < g_mpNy && tx < g_mpNx && (ty != g_mpTy || tx != g_mpTx)) {
      // near the old tile's edge: only once well inside the new one
      int x = 0, y = 0;
      bool go = g_mpTy < 0 || !g_mpOn;
      if (!go) {
        mpXy(la, lo, x, y);
        const int w = 1000 * g_mpKx >> 7;
        go = x < -12800 || y < -12800 || x > w + 12800 || y > 284000 + 12800;
      }
      if (go)
        mpLoad(ty, tx);
    }
    int x, y, ux = 0, uy = 0;
    mpXy(la, lo, x, y);
    stFix(crs, v, now);
    // v1.8-test27 (the driver: "in ordinary driving the lanes too"): standing at the first fix the course is not known: the way the car points
    const bool stand = v < 8 && !g_mpOn && g_carWay >= 0 && g_carWay < 360;
    const bool dir = (crs >= 0 && v >= 8) || stand;
    if (stand)
      ux = hud::isin(g_carWay) * 4, uy = hud::isin((g_carWay + 90) % 360) * 4;
    else if (dir && g_stOk) {  // on by what the wheel says it has come since
      const StH &p = stAt(now - (u32)lag);
      ux = dvSin(g_st0.h) * 4, uy = dvSin(g_st0.h + 1440) * 4;
      x += g_st0.x - p.x, y += g_st0.y - p.y;
    } else if (dir) {  // without the wheel: straight on
      ux = hud::isin(crs) * 4, uy = hud::isin(crs + 90) * 4;
      const int on = v * lag / 14;
      x += on * ux >> 12, y += on * uy >> 12;
    }
    if (dir)  // v1.8-test19 (the driver: "the junction a little farther than it is"): the aerial is on the roof's back; 3 m to the bumper
x += 1792 * ux >> 12, y += 1792 * uy >> 12;  // v2.0.3-test63: 7 m, as until test59: 13 and 16 m (test60, 62) had us past a junction before the wheel turned: without a
       // route the picture went straight on for 2 s, or took another road (the drive of 2026-12-30 16:46). A route's turn comes earlier by g_mpLead
       // v2.0.2-test48: 4 m more (the drive of 2026-12-30: still 6 .. 9 m behind at a turn)
    int err = 0, off = -1, r = -1, i = 0, d = 1, sc = -1;
    if (g_mpOn && dir)
      mpForks(x, y, ux, uy, v, now);
    if (g_mpOn && dir && now - g_stTook > 1500) {
      // onto our own way first: within 60 m of where we think we are
      int best = 0x7fffffff, bs = 0, side = 0, along = 0;  // side: the fix to the right of our way
      for (int k = 0; k + 1 < g_mpNv; k++) {
        const MpV &a = g_mpV[k], &b = g_mpV[k + 1];
        if (b.s < g_mpS - 15360 || a.s > g_mpS + 15360 || b.s <= a.s)
          continue;
        int hx, hy;
        mpUnit(b.x - a.x, b.y - a.y, hx, hy);
        const int px = x - a.x, py = y - a.y;
        int t = (px >> 2) * hx + (py >> 2) * hy >> 10;
        t = t < 0 ? 0 : t > b.s - a.s ? b.s - a.s : t;
        const int qx = px - (t * hx >> 12), qy = py - (t * hy >> 12), c = (hx * ux + hy * uy) >> 12;
        const int e = mpLen(qx, qy) + (c > 0 ? (4096 - (c > 4096 ? 4096 : c)) * 6 : 40000);
        if (e < best)
          best = e, bs = a.s + t, off = mpLen(qx, qy), along = c, side = ((px >> 2) * hy - (py >> 2) * hx) >> 10;
      }
      err = bs - g_mpS;
      const int mine = g_mpV[mpAt(g_mpS) + 1].r, ly = g_mpR[mine].ly;
      // v2.0-test27: on the road beside the main one: a place on the main one's side, up to 25 m, is ours moved over by the BMW navigation. Until six
      // in a row are on our way itself, or it turns off
      alignas(8) static u32 tHold = 0;
      alignas(8) static int fits = 0, seen = 0;
      if (g_mpHold) {
        fits = off < 1100 ? fits + 1 : 0;
        if (fits >= 6 || along < 3700 || now - tHold > 240000)
          g_mpHold = 0;
        else if (side * g_mpHold < 0 && off < 6400)
          best -= off, off = 0;
      }
      if (g_mpExit && !g_mpHold && g_mpFork[g_mpExit > 0] > 30000) {
        logLine("LANE no road leaves ours there: a lane more, not the road beside");
        g_mpExit = seen = 0;
      }
      if (g_mpExit && now - g_mpExitT < 9000 && !g_mpHold) {
        int o1 = 5632, r1 = -1, i1 = 0, d1 = 1, x1 = 0, y1 = 0;
        for (int q = 0; q < g_mpNr; q++) {
          const MpRoad &w = g_mpR[q];
          if (q == mine || w.ly != ly || x < w.x0 - 6000 || x > w.x1 + 6000 || y < w.y0 - 6000 || y > w.y1 + 6000)
            continue;
          for (int k = 0; k + 1 < w.np; k++) {
            const int a = w.first + k, px = x - g_mpX[a], py = y - g_mpY[a];
            int hx, hy;
            mpUnit(g_mpX[a + 1] - g_mpX[a], g_mpY[a + 1] - g_mpY[a], hx, hy);
            const int t = (px >> 2) * hx + (py >> 2) * hy >> 10, cc = (hx * ux + hy * uy) >> 12;
            if (t < 0 || t > mpLen(g_mpX[a + 1] - g_mpX[a], g_mpY[a + 1] - g_mpY[a]) || (cc < 3700 && cc > -3700) || (cc < 0 && w.ow))
              continue;
            const int o = (((px >> 2) * hy - (py >> 2) * hx) >> 10) * (cc < 0 ? -1 : 1), beside = -o * g_mpExit;  // how far it lies beside us, to that side
            if (beside > 512 && beside < o1)
              o1 = beside, r1 = q, i1 = k, d1 = cc < 0 ? -1 : 1, x1 = g_mpX[a] + (t * hx >> 12), y1 = g_mpY[a] + (t * hy >> 12);
          }
        }
        seen = r1 >= 0 ? seen + 1 : 0;
        if (seen >= 2) {
          logLine("LANE onto the road beside");
          mpNew(r1, i1, d1, x1, y1);
          g_dvFade = g_mpJump = true;
          g_mpHold = g_mpExit, g_mpHoldDash = 0, tHold = now, fits = 0;
          g_mpExit = seen = 0, g_mpOff = 0, g_mpBad = g_mpSwitch = 0, g_mpGoodT = now;
          best = off = 0, err = 0;
        }
      } else if (g_mpExit)
        g_mpExit = seen = 0;
      sc = mpFind(x, y, ux, uy, ly, r, i, d, 7680);
      if (best < 6400) {
        g_mpGoodT = now, g_mpBad = 0;
        if (err > 10240 || err < -10240)
          g_mpS = bs, g_mpPull = 0, g_dvFade = g_mpJump = true;
        else
          g_mpPull = err * 3 >> 3;
      } else
        g_mpBad++;
      g_mpOff = off;
      // another road fits clearly better, three times in a row (or ours not at all, twice)
      // v1.8-test33: 6 m and more off ours, any better one is enough (2026-12-27 16:53:37: 12 s on the slip road when already on the motorway)
      g_mpSwitch = r >= 0 && (sc + 2048 < best || (off > 1536 && sc + 256 < best)) ? g_mpSwitch + 1 : 0;
      if (r >= 0 && sc < 6400 && (g_mpSwitch >= 3 || g_mpBad >= 2 || (g_mpSwitch && best > 12800))) {
        mpNew(r, i, d, x, y);
        g_dvFade = g_mpJump = true;
        g_mpOff = 0;
        g_mpBad = g_mpSwitch = 0, g_mpGoodT = now;
      }
      if (g_mpBad >= 5)
        g_mpOn = false;
    } else if (!g_mpOn && dir && g_mpTy >= 0) {
      sc = mpFind(x, y, ux, uy, 0, r, i, d, 7680);
      if (r >= 0 && sc < 5120) {
        g_mpBad = g_mpSwitch = 0, g_mpGoodT = now, g_mpOff = 0;
        mpNew(r, i, d, x, y);
        g_mpOn = g_mpNv > 1;
      }
    }
  }
  tunStep(st, own, now);
  // v2.0: setting off after a stop of over 8 s: no fix is looked at while standing, so the first ones on the move come first (it dropped the
  // road and the lane for a second at 13 of 16 starts tried)
  alignas(8) static u32 tSlow = 0;
  if (v < 8)
    tSlow = now | 1;
  if (g_mpOn && v >= 8 && now - g_mpGoodT > 8000 && now - tSlow > 8000)
    g_mpOn = false;  // no fix fits any more
  if (g_mpOn && (g_mpNv < 2 || g_mpV[g_mpNv - 1].s < g_mpS + 2560)) {  // at the way's end
    mpAgain();
    if (g_mpNv < 2 || g_mpV[g_mpNv - 1].s < g_mpS + 512)
      g_mpOn = false;
  } else if (g_mpOn && g_mpV[g_mpNv - 1].s < g_mpS + 35840)
    mpAgain();
  else if (g_mpOn && g_wide && !g_mpAsk && g_mpV[g_mpNv - 1].s < g_mpS + 168000) {  // test54: for the map beside: at most every 60 m
    alignas(8) static int at = 0;
    if (g_mpS < at || g_mpS > at + 15360)
      at = g_mpS, mpAgain(), at = g_mpS;
  }
  alignas(8) static int wy = -1, wx = -1;
  if (wy != g_mpTy || wx != g_mpTx)
    wy = g_mpTy, wx = g_mpTx, mpWidenAgain();
  return g_mpOn;
}
// ---- the picture -----------------------------------------------------------------------------------------------------------------
struct MpView {
  int x, y, hx, hy;  // the car, its heading x 4096
};
alignas(8) MpView g_mpW;
void mpTo(int x, int y, int &vx, int &vz) {  // to the right, ahead (half: the picture's way is shorter)
  const int dx = x - g_mpW.x, dy = y - g_mpW.y;
  vx = (dx * g_mpW.hy >> 12) - (dy * g_mpW.hx >> 12), vz = (dx * g_mpW.hx >> 13) + (dy * g_mpW.hy >> 13);
}
void mpBar(int x0, int y0, int x1, int y1, int o0, int o1, Rgb c, int more = 0) {  // from o0 to o1 to the right of the line
  int ux, uy;
  mpUnit(x1 - x0, y1 - y0, ux, uy);
  if (more)
    x1 += more * ux >> 12, y1 += more * uy >> 12;
  const int rx = uy, ry = -ux;
  int vx[4], vz[4];
  mpTo(x0 + (o0 * rx >> 12), y0 + (o0 * ry >> 12), vx[0], vz[0]);
  mpTo(x0 + (o1 * rx >> 12), y0 + (o1 * ry >> 12), vx[1], vz[1]);
  mpTo(x1 + (o1 * rx >> 12), y1 + (o1 * ry >> 12), vx[2], vz[2]);
  mpTo(x1 + (o0 * rx >> 12), y1 + (o0 * ry >> 12), vx[3], vz[3]);
  mpPoly(vx, vz, 4, c);
}
// a piece of a strip whose ends lie on the bends' middle lines (nx, ny: to the right there, x 4096), so that the pieces share them; its far
// end goes on by `more` under the next one
void mpRib(int x0, int y0, int nx0, int ny0, int x1, int y1, int nx1, int ny1, int o0, int o1, Rgb c, int more) {
  int vx[4], vz[4];
  mpTo(x0 + (o0 * nx0 >> 12), y0 + (o0 * ny0 >> 12), vx[0], vz[0]);
  mpTo(x0 + (o1 * nx0 >> 12), y0 + (o1 * ny0 >> 12), vx[1], vz[1]);
  x1 -= more * ny1 >> 12, y1 += more * nx1 >> 12;
  mpTo(x1 + (o1 * nx1 >> 12), y1 + (o1 * ny1 >> 12), vx[2], vz[2]);
  mpTo(x1 + (o0 * nx1 >> 12), y1 + (o0 * ny1 >> 12), vx[3], vz[3]);
  mpPoly(vx, vz, 4, c);
}
// to the right at a bend between two directions; false: too sharp for one line
bool mpMid(int ux, int uy, int wx, int wy, int &nx, int &ny) {
  if ((ux * wx + uy * wy) >> 12 < 2400)
    return false;
  int mx, my;
  mpUnit(ux + wx, uy + wy, mx, my);
  const int c = (mx * ux + my * uy) >> 12;  // the half bend's cosine
  nx = my * (int)hud::udiv(4096u << 12, (u32)c) >> 12, ny = -mx * (int)hud::udiv(4096u << 12, (u32)c) >> 12;
  return true;
}
void mpDisc(int cx, int cz, int r, Rgb c) {  // in the view
  int vx[18], vz[18];
  if (cz < -1500 - r || cz > 11000 || cx > 12000 || cx < -12000)
    return;
  const int n = r > 1000 ? 18 : 12, by = r > 1000 ? 20 : 30;
  for (int i = 0; i < n; i++)
    vx[i] = cx + (r * hud::isin(i * by) >> 10), vz[i] = cz + (r * hud::isin(i * by + 90) >> 11);
  mpPoly(vx, vz, n, c);
}
// the roads of one picture in the view, once for all that is drawn on them: their points with the way to the right there (the bends' middle
// line), near bends in finer pieces; only what can be seen
struct MpN {
  int x, z, l;      // the piece from here on: its length (1/256 m), 0: none
  int s;            // how far along the road (from its dashes' phase)
  short nx, nz;     // to the right x 4096
};
const int kMpN = 7000;
alignas(8) MpN g_mpQ[kMpN];
alignas(8) int g_mpQn = 0;
alignas(8) short g_mpH[kMpN];  // half their road's width
alignas(8) int g_mpHn = 0;
void mpNode(int x, int z, int nx, int nz, int l, int s) {
  g_mpH[g_mpQn] = (short)g_mpHn;
  MpN &q = g_mpQ[g_mpQn++];
  q.x = x, q.z = z >> 1, q.nx = (short)nx, q.nz = (short)(nz >> 1), q.l = l, q.s = s;
}
void mpNodes(const MpRoad &r, int h, bool marks) {
  alignas(8) static int X[256], Z[256], ux[256], uz[256];
  alignas(8) static u8 see[256], unit[256];
  const int n = r.np, g = h + (h >> 2) + 200;
  const int zf = (g_hiW && g_hiJ * 2 + 12000 > 48000 ? g_hiJ * 2 + 12000 : 48000) + g;
  bool any = false;
  for (int k = 0; k < n; k++) {
    const int dx = g_mpX[r.first + k] - g_mpW.x, dy = g_mpY[r.first + k] - g_mpW.y;
    X[k] = (dx * g_mpW.hy >> 12) - (dy * g_mpW.hx >> 12), Z[k] = (dx * g_mpW.hx >> 12) + (dy * g_mpW.hy >> 12);
  }
  for (int k = 0; k + 1 < n; k++) {  // both ends beyond one side of what is seen: not
    const int w0 = dvHalf(g_dvD0 + (Z[k] >> 1)) + g, w1 = dvHalf(g_dvD0 + (Z[k + 1] >> 1)) + g;
    see[k] = !((Z[k] < -2400 - g && Z[k + 1] < -2400 - g) || (Z[k] > zf && Z[k + 1] > zf) || (X[k] > w0 && X[k + 1] > w1) || (X[k] < -w0 && X[k + 1] < -w1));
    unit[k] = 0;
    any |= see[k] != 0;
  }
  if (!any)
    return;
  auto dir = [&](int k) {
    if (!unit[k])
      mpUnit(X[k + 1] - X[k], Z[k + 1] - Z[k], ux[k], uz[k]), unit[k] = 1;
  };
  int s = r.ph * 8, nx0 = 0, nz0 = 0;
  bool on = false;  // the last piece ended here with nx0, nz0
  for (int k = 0; k + 1 < n && g_mpQn < kMpN - 8; k++) {
    if (!see[k]) {
      on = false;
      if (marks)
        s += mpLen(X[k + 1] - X[k], Z[k + 1] - Z[k]);
      continue;
    }
    dir(k);
    const int l = mpLen(X[k + 1] - X[k], Z[k + 1] - Z[k]);
    if (!on) {
      nx0 = uz[k], nz0 = -ux[k];
      if (k) {
        dir(k - 1);
        mpMid(ux[k - 1], uz[k - 1], ux[k], uz[k], nx0, nz0);
      }
    }
    int nx1 = uz[k], nz1 = -ux[k];
    bool soft = false;
    if (k + 2 < n) {
      dir(k + 1);
      soft = mpMid(ux[k], uz[k], ux[k + 1], uz[k + 1], nx1, nz1);
    }
    // near, short and bent at its ends: a curve through them (its ways there across the bends' middle lines)
    const int c0 = (nx0 * ux[k] + nz0 * uz[k]) >> 12, c1 = (nx1 * ux[k] + nz1 * uz[k]) >> 12;
    if (l > 500 && l < 5120 && (Z[k] < 11000 || Z[k + 1] < 11000) && (c0 > 170 || c0 < -170 || c1 > 170 || c1 < -170)) {
      alignas(8) static const short kH[3][4] = { { 864, 144, 160, -48 }, { 512, 128, 512, -128 }, { 160, 48, 864, -144 } };
      alignas(8) static const short kD[3][3] = { { 1152, 192, -320 }, { 1536, -256, -256 }, { 1152, -320, 192 } };
      const int ax = -nz0 * l >> 12, az = nx0 * l >> 12, bx = -nz1 * l >> 12, bz = nx1 * l >> 12, dx = X[k + 1] - X[k], dz = Z[k + 1] - Z[k];
      int px = X[k], pz = Z[k], pnx = nx0, pnz = nz0;
      for (int i = 0; i < 3; i++) {
        const short *w = kH[i], *d = kD[i];
        const int x = X[k] + ((dx * w[2] + ax * w[1] + bx * w[3]) >> 10), z = Z[k] + ((dz * w[2] + az * w[1] + bz * w[3]) >> 10);
        int tx, tz;
        mpUnit((dx * d[0] + ax * d[1] + bx * d[2]) >> 10, (dz * d[0] + az * d[1] + bz * d[2]) >> 10, tx, tz);
        const int q = mpLen(x - px, z - pz);
        mpNode(px, pz, pnx, pnz, q, s);
        s += q, px = x, pz = z, pnx = tz, pnz = -tx;
      }
      const int q = mpLen(X[k + 1] - px, Z[k + 1] - pz);
      mpNode(px, pz, pnx, pnz, q, s);
      s += q;
    } else {
      mpNode(X[k], Z[k], nx0, nz0, l, s);
      s += l;
    }
    on = soft;
    nx0 = nx1, nz0 = nz1;
    if (!soft || k + 2 >= n || !see[k + 1])
      mpNode(X[k + 1], Z[k + 1], nx1, nz1, k + 2 < n && !soft ? -1 : 0, s);  // -1: a corner, rounded by a disc
  }
}
void mpStrip(int a, int b, int h, Rgb c) {  // the pieces of a road, h to either side
  for (int i = a; i < b; i++) {
    const MpN &q = g_mpQ[i];
    if (q.l < 0)
      mpDisc(q.x, q.z, h, c);
    if (q.l <= 0)
      continue;
    const MpN &e = g_mpQ[i + 1];
    const int more = e.l > 0 ? 60 + (e.z <= 0 ? 0 : g_hiW && e.z > 6400 ? 400 : e.z >> 4) : 0;  // on under the next one
    const int ex = e.x - (more * e.nz >> 11), ez = e.z + (more * e.nx >> 13);
    const int vx[4] = { q.x - (h * q.nx >> 12), q.x + (h * q.nx >> 12), ex + (h * e.nx >> 12), ex - (h * e.nx >> 12) };
    const int vz[4] = { q.z - (h * q.nz >> 12), q.z + (h * q.nz >> 12), ez + (h * e.nz >> 12), ez - (h * e.nz >> 12) };
    mpPoly(vx, vz, 4, c);
  }
}
const int kMpG = 580;  // our way every 2 m, from 40 m behind to 1.1 km ahead (108 until v2.0-test15)
alignas(8) int g_mpGxs[kMpG], g_mpGys[kMpG], g_mpG0 = 0;
// a sharp bend of the way (a junction): from our lane onto the lane we go on in, by one curve from s1 to s2 (the road's middle runs to the
// crossing of the two roads' middles; the lanes meet before it on a right turn, beyond it on a left one: no hook at the crossing)
struct MpBend {
  int s1, s2, x1, y1, xm, ym, x2, y2;
};
alignas(8) MpBend g_mpB[64];
alignas(8) int g_mpNb = 0;
void mpLane(int s, int &x, int &y, int &k) {  // our lane beside the road's middle, no curve at the bends
  int lat, ux, uy;
  mpPlace(s, x, y, lat, k);
  mpUnit(g_mpV[k + 1].x - g_mpV[k].x, g_mpV[k + 1].y - g_mpV[k].y, ux, uy);
  x += lat * uy >> 12, y -= lat * ux >> 12;
}
void mpBends(int from, int to) {
  g_mpNb = 0;
  for (int k = 1; k + 1 < g_mpNv && g_mpNb < 64; k++) {
    const MpV &v = g_mpV[k];
    if (v.s < from || v.s > to)
      continue;
    int ax, ay, bx, by;
    mpUnit(v.x - g_mpV[k - 1].x, v.y - g_mpV[k - 1].y, ax, ay), mpUnit(g_mpV[k + 1].x - v.x, g_mpV[k + 1].y - v.y, bx, by);
    if ((ax * bx + ay * by) >> 12 > 3890)  // less than 18 degrees
      continue;
    // the ways in and out over 5 m
    int i = k, j = k, q, x, y, lat;
    while (i > 0 && g_mpV[i].s > v.s - 1280)
      i--;
    q = i, mpPlace(v.s - 1280 < g_mpV[0].s ? g_mpV[0].s : v.s - 1280, x, y, lat, q);
    mpUnit(v.x - x, v.y - y, ax, ay);
    q = j, mpPlace(v.s + 1280, x, y, lat, q);
    mpUnit(x - v.x, y - v.y, bx, by);
    const int la = v.lat, lb = g_mpV[k + 1].lat, c = (ax * by - ay * bx) >> 12, ac = c < 0 ? -c : c;
    if (ac < 900)
      continue;
    // the two lanes' lines meet a along the way in, b along the way out from the crossing
    const int dx = (lb * by - la * ay) >> 12, dy = (-lb * bx + la * ax) >> 12;
    const int na = (dx * by - dy * bx) >> 12, nb = (dx * ay - dy * ax) >> 12;
    int a = (int)hud::udiv((u32)(na < 0 ? -na : na) << 12, (u32)ac), b = (int)hud::udiv((u32)(nb < 0 ? -nb : nb) << 12, (u32)ac);
    a = (na < 0) != (c < 0) ? -a : a, b = (nb < 0) != (c < 0) ? -b : b;
    a = a > 3000 ? 3000 : a < -3000 ? -3000 : a, b = b > 3000 ? 3000 : b < -3000 ? -3000 : b;
    MpBend &m = g_mpB[g_mpNb];
    m.xm = v.x + ((la * ay + a * ax) >> 12), m.ym = v.y + ((-la * ax + a * ay) >> 12);
    const bool ring = g_mpR[g_mpV[k].r].ring || g_mpR[g_mpV[k + 1].r].ring;
    int rr = ring ? 2500 : ac > 3000 ? (c > 0 ? 2700 : 1950) : 2400;  // from where they meet; v2.0-test10: 7.5 m to the right (was 6), 10.5 m to the left, a gentle bend 9.5 m
    if (b - a + 2 * rr < 700)
      rr = (700 - b + a) / 2;
    m.s1 = v.s + a - rr, m.s2 = v.s + b + rr;
    if (g_mpNb && m.s1 < g_mpB[g_mpNb - 1].s2) {  // two close together: they share what is between them
      const int mid = (m.s1 + g_mpB[g_mpNb - 1].s2) / 2;
      if (mid <= g_mpB[g_mpNb - 1].s1 + 200 || mid >= m.s2 - 200)
        continue;
      m.s1 = mid, g_mpB[g_mpNb - 1].s2 = mid;
      int z = 0;
      mpLane(mid, x, y, z);
      const int hx = (x + (g_mpB[g_mpNb - 1].xm + m.xm) / 2) / 2, hy = (y + (g_mpB[g_mpNb - 1].ym + m.ym) / 2) / 2;
      g_mpB[g_mpNb - 1].x2 = m.x1 = hx, g_mpB[g_mpNb - 1].y2 = m.y1 = hy;
    } else {
      int z = 0;
      mpLane(m.s1 < g_mpV[0].s ? g_mpV[0].s : m.s1, m.x1, m.y1, z);
    }
    int z = 0;
    mpLane(m.s2, m.x2, m.y2, z);
    g_mpNb++;
  }
}
void mpGrid() {
  alignas(8) static int rx[kMpG + 8], ry[kMpG + 8];
  const int s0 = ((g_mpS >> 9) - 20) * 512;
  mpBends(s0 - 6000, s0 + kMpG * 512 + 2000);
  int k = 0, bn = 0;
  alignas(8) static const int kW[9] = { 1, 4, 10, 16, 18, 16, 10, 4, 1 };  // of 80
  for (int i = 0; i < kMpG + 8; i++) {
    int s = s0 + (i - 4) * 512;
    s = s < g_mpV[0].s ? g_mpV[0].s : s;
    while (bn < g_mpNb && g_mpB[bn].s2 <= s)
      bn++;
    if (bn < g_mpNb && s > g_mpB[bn].s1) {
      const MpBend &m = g_mpB[bn];
      const int t = (int)hud::udiv((u32)(s - m.s1) << 10, (u32)(m.s2 - m.s1)), u = 1024 - t, a = u * u >> 10, b = 2 * u * t >> 10, c = 1024 - a - b;
      rx[i] = m.xm + ((m.x1 - m.xm) * a >> 10) + ((m.x2 - m.xm) * c >> 10), ry[i] = m.ym + ((m.y1 - m.ym) * a >> 10) + ((m.y2 - m.ym) * c >> 10);
    } else
      mpLane(s, rx[i], ry[i], k);
  }
  for (int i = 0; i < kMpG; i++) {
    int x = 0, y = 0;
    for (int j = 0; j < 9; j++)
      x += (rx[i + j] - rx[i + 4]) * kW[j], y += (ry[i + j] - ry[i + 4]) * kW[j];
    g_mpGxs[i] = rx[i + 4] + x / 80, g_mpGys[i] = ry[i + 4] + y / 80;
  }
  g_mpG0 = s0;
}
void mpOurs(int s, int &x, int &y) {  // our way at s: a curve through its places every 2 m
  int i = (s - g_mpG0) >> 9;
  i = i < 1 ? 1 : i > kMpG - 3 ? kMpG - 3 : i;
  int t = (s - g_mpG0 - i * 512) * 2;  // of 1024
  t = t < -1024 ? -1024 : t > 2048 ? 2048 : t;
  if (t < 0 || t > 1024) {
    x = g_mpGxs[i] + ((g_mpGxs[i + 1] - g_mpGxs[i]) * t >> 10), y = g_mpGys[i] + ((g_mpGys[i + 1] - g_mpGys[i]) * t >> 10);
    return;
  }
  const int t2 = t * t >> 10, t3 = t2 * t >> 10;
  const int a = -t3 + 2 * t2 - t, c = -3 * t3 + 4 * t2 + t, d = t3 - t2;  // x 2048; the place itself has the rest
  x = g_mpGxs[i] + (((g_mpGxs[i - 1] - g_mpGxs[i]) * a + (g_mpGxs[i + 1] - g_mpGxs[i]) * c + (g_mpGxs[i + 2] - g_mpGxs[i]) * d) >> 11);
  y = g_mpGys[i] + (((g_mpGys[i - 1] - g_mpGys[i]) * a + (g_mpGys[i + 1] - g_mpGys[i]) * c + (g_mpGys[i + 2] - g_mpGys[i]) * d) >> 11);
}
void mpAcross(int s, int &nx, int &ny) {  // to the right of our way at s
  int ax, ay, bx, by, ux, uy;
  mpOurs(s - 400, ax, ay), mpOurs(s + 400, bx, by);
  mpUnit(bx - ax, by - ay, ux, uy);
  nx = uy, ny = -ux;
}
int mpOver(int s) {  // v1.8-test20: how far the way to take lies from our lane at s: over from 8 m ahead on, in 36 m; at the junction there
  if (!g_lnShift)
    return 0;
  int to = 9216;
  if (g_mpGot && g_mpGs > g_mpS && g_mpGs - g_mpS < 13312)
    to = g_mpGs - g_mpS - 4096;
  to = to < 1024 ? 1024 : to;
  int u = s - g_mpS - 2048;
  u = u <= 0 ? 0 : u >= to ? 256 : (int)hud::udiv((u32)u << 8, (u32)to);
  u = u * u * (768 - 2 * u) >> 16;
  if (g_mpGot && s > g_mpGs) {  // round the corner: the way's own lane
    const int w = s - g_mpGs;
    u = w > 4096 ? 0 : u * (4096 - w) >> 12;
  }
  return g_lnShift * u >> 8;
}
// v2.0-test26 (the driver's photo, 46 m before a left turn, 2026-12-29: "a left turn has to show for sure"): the usual, low camera near a turn: the way's
// light grew weaker from our car on and was all but gone round the turn. 256 within 80 m of it, 0 from 150 m on: bright and thick to 30 m round it
int mpNearW() {
  const int l = g_mpGs - g_mpS;
  return !g_mpGot || l < -2560 || l > 38400 ? 0 : l < 20480 ? 256 : (38400 - l) / 70;
}
void mpFollow(int o0, int o1, int s0, int s1, Rgb c, bool band, u32 now) {  // a strip along our way
  int nx0, ny0;
  mpAcross(s0, nx0, ny0);
  for (int s = s0 & ~511, step = 0; s < s1; s += step) {
    int x0, y0, x1, y1, nx1, ny1;
    step = s > g_mpS + 32768 ? (s - g_mpS) >> 5 : g_hiW && s > g_mpGs - 4000 && s < g_mpGs + 8000 ? 256 : s > g_mpS + 12800 ? 1024 : s > g_mpS + 3072 ? 512 : 256;
    const int e = s + step;
    mpOurs(s < s0 ? s0 : s, x0, y0), mpOurs(e, x1, y1), mpAcross(e, nx1, ny1);
    Rgb cc = c;
    if (band && g_lnShift) {
      const int h0 = mpOver(s), h1 = mpOver(e);
      x0 += h0 * nx0 >> 12, y0 += h0 * ny0 >> 12, x1 += h1 * nx1 >> 12, y1 += h1 * ny1 >> 12;
    }
    if (band) {
      const int nw = mpNearW(), fw = nw > g_hiW ? nw : g_hiW, f0 = fw && g_mpGs + 2560 > s0 ? s0 + ((g_mpGs + 2560 + 20 * nw - s0) * fw >> 8) : s0;  // v2.0-test15: bright as far as round the turn
      const int l = s1 - f0, u = (int)hud::udiv((u32)(s - f0 < 0 ? 0 : s - f0) << 8, (u32)(l < 1 ? 1 : l));
      int k = 256 - (u * u * (768 - 2 * u) >> 16);
      cc = dvBandCol((s - g_mpS) >> 1, now);
      cc = { (u8)((cc.r * k + c.r * (256 - k)) >> 8), (u8)((cc.g * k + c.g * (256 - k)) >> 8), (u8)((cc.b * k + c.b * (256 - k)) >> 8) };
    }
    mpRib(x0, y0, nx0, ny0, x1, y1, nx1, ny1, o0, o1, cc, g_hiW && s > g_mpS + 6400 ? 200 : 120 + ((s - g_mpS) >> 5 > 0 ? (s - g_mpS) >> 5 : 0));
    nx0 = nx1, ny0 = ny1;
  }
}
void mpFine(int s0, int s1, u32 now) {  // v2.0-test16: round a turn far off a road is a hair's breadth deep: the way's light there at least 3 px
  int x, y, vx, vz;
  s0 = s0 < g_mpS + 2048 ? g_mpS + 2048 : s0;
  mpOurs(s0, x, y), mpTo(x, y, vx, vz);
  P8 a = dvP(vx, vz);
  const int nw = mpNearW(), fw = nw > g_hiW ? nw : g_hiW, on = 2560 + 20 * nw;
  int out = 8960 + (g_hiJ >> 1);
  if (s1 - g_mpGs - on > 1500 && s1 - g_mpGs - on < out)  // v2.0-test20: gone softly at its end always
    out = s1 - g_mpGs - on;
  for (int s = s0 + 384, st = 384; s < s1; s += st) {
    st = s - g_mpS > 49152 ? (s - g_mpS) >> 7 : 384;
    if (mpOurs(s, x, y), mpTo(x, y, vx, vz), vz < 1500)
      break;
    const P8 b = dvP(vx, vz);
    int ux, uy;
    if (mpLen(b.x - a.x, b.y - a.y) < 6)
      continue;
    mpUnit((b.x - a.x) * 16, (b.y - a.y) * 16, ux, uy);
    const int h = (13 * fw + 7 * nw) >> 8, px = uy * h >> 12, py = -ux * h >> 12, ex = ux * 4 >> 12, ey = uy * 4 >> 12, u = s - g_mpGs;
    int k = u < on ? 256 : u > on + out ? 0 : (int)hud::udiv((u32)(on + out - u) << 8, (u32)out);
    if (nw && b.x < 62 * 8)  // softly gone before the gear at the left
      k = b.x < 42 * 8 ? 0 : k * (b.x - 42 * 8) / 160;
    const Rgb c = dvBandCol((s - g_mpS) >> 1, now), g = Rgb{ 0, 0, 0 };
    const P8 q[4] = { { a.x - px, a.y - py }, { a.x + px, a.y + py }, { b.x + px + ex, b.y + py + ey }, { b.x - px + ex, b.y - py + ey } };
    if (k > 8 && h > 2)
      mpFill(q, 4, Rgb{ (u8)((c.r * k + g.r * (256 - k)) >> 8), (u8)((c.g * k + g.g * (256 - k)) >> 8), (u8)((c.b * k + g.b * (256 - k)) >> 8) });
    a = b;
  }
}
// the light spreading over the road beside our way: strips over each other, clearer towards its middle; it begins softly beside the car
void mpGlow(int s0, int s1, Rgb c) {
  memset(g_glow, 0, sizeof g_glow);
  for (int g = 0; g < 8; g++) {
    const int o = 800 - g * 80, top = (8 + g * g * 3 + g * 6) * 3 >> 2;
    int nx0, ny0, s = s0 & ~511;
    mpAcross(s, nx0, ny0);
    while (s < s1) {
      const int step = s > g_mpS + 32768 ? (s - g_mpS) >> 4 : g_hiW && s > g_mpGs - 4000 && s < g_mpGs + 8000 ? 512 : s > g_mpS + 6000 ? 1024 : s > g_mpS ? 512 : 256, e = s + step, u = (s + e) / 2 - s0, w = s1 - s;
      int x0, y0, x1, y1, nx1, ny1;
      mpOurs(s, x0, y0), mpOurs(e, x1, y1), mpAcross(e, nx1, ny1);
      if (g_lnShift) {
        const int h0 = mpOver(s), h1 = mpOver(e);
        x0 += h0 * nx0 >> 12, y0 += h0 * ny0 >> 12, x1 += h1 * nx1 >> 12, y1 += h1 * ny1 >> 12;
      }
      int k = u > 5600 ? 256 : u < 0 ? 0 : u * 256 / 5600;
      k = w < 9000 ? k * w / 9000 : k;
      g_fillA = top * k >> 8;
      if (g_fillA > 0)
        mpRib(x0, y0, nx0, ny0, x1, y1, nx1, ny1, -o, o, c, g_hiW && s > g_mpS + 6400 ? 120 : 60 + (s > g_mpS ? (s - g_mpS) >> 5 : 0));
      nx0 = nx1, ny0 = ny1, s = e;
    }
  }
  g_fillA = 0;
  MpPx *q = (MpPx *)g_hud;
  const u32 f = (u32)c.b | (u32)c.g << 8 | (u32)c.r << 16;
  for (int y = (g_dvHz >> 3) + 4; y < 147; y++)
    for (int x = 2; x < W - 2; x++) {
      const u8 *t = g_glow + y * W + x;
      const u32 v = (u32)(t[0] * 2 + t[-1] + t[1] + t[-2] + t[2] + t[-W] + t[W] + 4) >> 3;  // the pieces' steps smoothed
      if (!v)
        continue;
      u32 &o = q[y * W + x];
      const u32 w = 256 - v;
      o = (((o & 0xff00ff) * w + (f & 0xff00ff) * v + 0x800080) >> 8 & 0xff00ff) | (((o & 0xff00) * w + (f & 0xff00) * v + 0x8000) >> 8 & 0xff00);
    }
}
// the lines of a road: the middle yellow (both ways), the lanes' dashes; open where larger roads meet
// more, d: the navigation's lanes on it (0: none) and which way we go: their lines too
void mpMarks(const MpRoad &r, int a, int b, int more, int d) {
  if (r.c == 5 || r.c == 6 || r.c == 7 || (r.n < 2 && more < 2) || a == b)
    return;
  int l0 = 1, l1 = r.n;
  if (more > 0) {
    const int md = (r.n + 1) / 2;  // the yellow one
    if (r.ow && g_mpTurn < 0)
      l0 = r.n - more + 1 < 1 ? r.n - more + 1 : 1;
    else if (r.ow)
      l1 = more > r.n ? more : r.n;
    else if (d > 0)
      l1 = md + more > r.n ? md + more : r.n;
    else
      l0 = md - more + 1 < 1 ? md - more + 1 : 1;
  }
  const Rgb white = lk().white, yel = lk().yel;
  int jx[12], jz[12], jr[12], nj = 0;
  if (!r.ring)
    for (int k = 0; k < r.np && nj < 12; k++)
      if (g_mpJ[r.first + k]) {
        mpTo(g_mpX[r.first + k], g_mpY[r.first + k], jx[nj], jz[nj]);
        jr[nj++] = g_mpJ[r.first + k] == 2 ? 2300 : 1300;
      }
  for (int i = a; i < b; i++) {
    const MpN &q = g_mpQ[i];
    if (q.l < 16)
      continue;
    const MpN &e = g_mpQ[i + 1];
    const u32 inv = hud::udiv(1u << 24, (u32)q.l);
    auto at = [&](int t, int o, int &x, int &z) {
      const int f = (int)((u32)t * inv >> 12);  // of 4096
      const int nx = q.nx + ((e.nx - q.nx) * f >> 12), nz = q.nz + ((e.nz - q.nz) * f >> 12);
      x = q.x + ((e.x - q.x) * (f >> 1) >> 11) + (o * nx >> 12), z = q.z + ((e.z - q.z) * (f >> 1) >> 11) + (o * nz >> 12);
    };
    for (int t = -(q.s & 2047); t < q.l; t += 1024) {  // half dashes: 4 m of the middle line, 3.4 m of 8 of the lanes'
      const bool dash = !((t + (q.s & 2047)) & 1024);
      const int t0 = t < 0 ? 0 : t, t1 = t + 1024 > q.l ? q.l : t + 1024, t2 = t + 870 < q.l ? t + 870 : q.l;
      if (t1 <= t0)
        continue;
      int mx, mz;
      at((t0 + t1) / 2, 0, mx, mz);
      const int side = dvHalf(g_dvD0 + mz) + mpHalf(r);
      const u32 dz = (u32)(mz + g_dvD0 < 400 ? 400 : mz + g_dvD0);
      const bool tight = g_hiW && hud::udiv(hud::udiv((u32)g_dvNum, dz) << 10, dz) < 24;  // the dashes would run into each other: under 3 px
      if (mz < -1700 || mz > (g_mpLite ? 6000 : g_hiW ? 16000 : 11000) || mx > side || mx < -side)
        continue;
      bool open = false;
      for (int j = 0; j < nj && !open; j++)
        open = mpLen(mx - jx[j], (mz - jz[j]) * 2) < jr[j];
      if (open)
        continue;
      for (int l = l0; l < l1; l++) {
        const int o = (2 * l - r.n) * (kLw / 2);
        const bool mid = !r.ow && o == (r.n & 1 ? kLw / 2 : 0);
        const int to = mid || tight ? t1 : t2, w = lk().mw + (mid ? 3 : 0);
        if (!mid && !tight && (!dash || t2 <= t0))
          continue;
        int vx[4], vz[4];
        at(t0, o - w, vx[0], vz[0]), at(t0, o + w, vx[1], vz[1]), at(to, o + w, vx[2], vz[2]), at(to, o - w, vx[3], vz[3]);
        mpPoly(vx, vz, 4, mid ? yel : tight ? Rgb{ (u8)((white.r + lk().road.r) / 2), (u8)((white.g + lk().road.g) / 2), (u8)((white.b + lk().road.b) / 2) } : white);
      }
    }
  }
}
// v2.0-test19: where a road goes on as a bridge or into a tunnel its pavement narrows away over the last 25 m (it ended square, dark pieces beside it)
alignas(8) int g_pvX[2], g_pvZ[2], g_pvN = 0;  // these ends of the road looked at, in the view
void mpPaveEnds(const short *pick, int np, const MpRoad &r) {
  g_pvN = 0;
  for (int e = 0; e < 2; e++) {
    const int k = e ? r.first + r.np - 1 : r.first, x = g_mpX[k], y = g_mpY[k];
    int vx, vz;
    mpTo(x, y, vx, vz);
    if (vz < -5000 || vz > 14000)
      continue;
    for (int q = 0; q < np; q++) {
      const MpRoad &o = g_mpR[pick[q]];
      if (!o.ly)
        continue;
      const int a = o.first, b = o.first + o.np - 1, ax = g_mpX[a] - x, ay = g_mpY[a] - y, bx = g_mpX[b] - x, by = g_mpY[b] - y;
      if ((ax < 64 && ax > -64 && ay < 64 && ay > -64) || (bx < 64 && bx > -64 && by < 64 && by > -64)) {
        g_pvX[g_pvN] = vx, g_pvZ[g_pvN++] = vz;
        break;
      }
    }
  }
}
const int kPvT = 6400;
int mpPaveAt(int x, int z) {  // how much of it is left there, of 256
  int d = kPvT;
  for (int e = 0; e < g_pvN; e++) {
    const int l = mpLen(x - g_pvX[e], (z - g_pvZ[e]) * 2);
    d = l < d ? l : d;
  }
  return d * 256 / kPvT;
}
void mpPave(int a, int b, int h, int w) {
  if (!g_pvN) {
    mpStrip(a, b, h + w, lk().pave);
    return;
  }
  for (int i = a; i < b; i++) {
    const MpN &q = g_mpQ[i];
    if (q.l <= 0)
      continue;
    const MpN &e = g_mpQ[i + 1];
    int near = 0;
    for (int k = 0; k < g_pvN; k++)
      near |= mpLen(q.x - g_pvX[k], (q.z - g_pvZ[k]) * 2) < kPvT + q.l;
    int n = near ? q.l / 768 + 1 : 1;
    n = n > 48 ? 48 : n;
    int x0 = q.x, z0 = q.z, nx0 = q.nx, nz0 = q.nz, h0 = h + (w * mpPaveAt(x0, z0) >> 8);
    for (int j = 1; j <= n; j++) {
      const int f = j == n ? 256 : (int)hud::udiv((u32)j * 256u, (u32)n);
      const int x1 = q.x + ((e.x - q.x) * f >> 8), z1 = q.z + ((e.z - q.z) * f >> 8), nx1 = q.nx + ((e.nx - q.nx) * f >> 8), nz1 = q.nz + ((e.nz - q.nz) * f >> 8), h1 = h + (w * mpPaveAt(x1, z1) >> 8);
      const int more = j < n || e.l > 0 ? 60 + (z1 <= 0 ? 0 : g_hiW && z1 > 6400 ? 400 : z1 >> 4) : 0, ex = x1 - (more * nz1 >> 11), ez = z1 + (more * nx1 >> 13);  // on under the next one
      const int vx[4] = { x0 - (h0 * nx0 >> 12), x0 + (h0 * nx0 >> 12), ex + (h1 * nx1 >> 12), ex - (h1 * nx1 >> 12) };
      const int vz[4] = { z0 - (h0 * nz0 >> 12), z0 + (h0 * nz0 >> 12), ez + (h1 * nz1 >> 12), ez - (h1 * nz1 >> 12) };
      mpPoly(vx, vz, 4, lk().pave);
      x0 = x1, z0 = z1, nx0 = nx1, nz0 = nz1, h0 = h1;
    }
  }
}
// v1.8 (the driver chose it): the roadside of the larger roads: a pavement, trees and street lamps. Not the real ones (the map hardly has any):
// every 16 m, by the road's own length, so they stand still. None on motorways, on bridges, in tunnels
bool mpSide(const MpRoad &r) { return r.c > 0 && r.c < 5 && !r.ly; }
void mpTree(int vx, int vz) {
  const int d = vz + g_dvD0, s = (int)hud::udiv((u32)g_dvF * 160u, (u32)d);  // 1/8 px a metre, 5/8 of its size
  const P8 f = dvP(vx, vz);
  P8 t[4] = { { f.x - s / 7, f.y }, { f.x + s / 7, f.y }, { f.x + s / 10, f.y - s * 2 }, { f.x - s / 10, f.y - s * 2 } };
  mpFill(t, 4, g_look > 0 ? lk().t0 : Rgb{ 46, 42, 38 });
  // a crown of round parts, the light from the upper left
  alignas(8) static const short kB[8][4] = { { 60, 200, 78, 0 }, { -62, 205, 76, 0 }, { 0, 285, 92, 0 }, { -30, 225, 88, 1 }, { 38, 262, 70, 1 }, { -24, 300, 66, 1 }, { -40, 262, 46, 2 }, { 4, 318, 36, 2 } };
  const Rgb c[3] = { lk().t0, lk().t1, lk().t2 };
  const int from = s < 34 ? 2 : 0, step = s < 34 ? 2 : 1;  // far: three parts
  for (int l = from; l < 8; l += step) {
    const int rr = kB[l][2] * s / 100, cx = f.x + kB[l][0] * s / 100, cy = f.y - kB[l][1] * s / 100;
    P8 o[12];
    for (int i = 0; i < 12; i++)
      o[i] = { cx + (rr * hud::isin(i * 30) >> 10), cy + (rr * hud::isin(i * 30 + 90) >> 10) };
    mpFill(o, 12, c[kB[l][3]]);
  }
}
void mpLamp(int vx, int vz, int ax) {  // ax: across to the road, x 4096
  const int d = vz + g_dvD0, s = (int)hud::udiv((u32)g_dvF * 256u, (u32)d);
  const P8 f = dvP(vx, vz);
  const int w = s / 14 < 3 ? 3 : s / 14, h = s * 32 / 10, a = s * ax >> 12;
  const Rgb c = lk().pole;
  P8 t[4] = { { f.x - w, f.y }, { f.x + w, f.y }, { f.x + w, f.y - h }, { f.x - w, f.y - h } };
  mpFill(t, 4, c);
  P8 m[4] = { { f.x, f.y - h - w }, { f.x + a, f.y - h - w * 2 }, { f.x + a, f.y - h }, { f.x, f.y - h + w } };
  mpFill(m, 4, c);
  P8 g[4] = { { f.x + a * 5 / 8, f.y - h }, { f.x + a * 9 / 8, f.y - h }, { f.x + a * 9 / 8, f.y - h + w * 2 }, { f.x + a * 5 / 8, f.y - h + w * 2 } };
  mpFill(g, 4, lk().light);
}
// v1.8-test23 (the driver chose it): a traffic light, unlit and grey, where the map has one on our way: one at each junction, right of our
// road just before the crossing road begins. Its colour is not known (neither the map nor the car's messages tell it): never drawn
struct MpSig {
  int kx, ky, w, x, y, ux, uy;  // its key (the place it is of, our side's width), where it stands, our way there
  bool ok;
};
struct MpSigV {
  int x, z, c;  // in the view; c: how much it faces us, x 4096
};
alignas(8) MpSigV g_sgV[4];
alignas(8) int g_sgN = 0;
void mpSigPlace(MpSig &g, int s0, int right) {
  g.ok = false;
  int x, y, lat, k = 0;
  mpPlace(s0, x, y, lat, k);
  const int ly = g_mpR[g_mpV[k + 1].r].ly;
  alignas(8) static short near[256];
  int n = 0;
  for (int i = 0; i < g_mpNr && n < 256; i++) {
    const MpRoad &r = g_mpR[i];
    if (r.ly == ly && x > r.x0 - 14000 && x < r.x1 + 14000 && y > r.y0 - 14000 && y < r.y1 + 14000)
      near[n++] = (short)i;
  }
  for (int s = s0; s > s0 - 8960; s -= 256) {
    if (s < g_mpV[0].s + 512) {  // our way begins here (just set off): looked for again
      g.w = -1;
      return;
    }
    int x1, y1, x2, y2;
    k = 0, mpPlace(s, x1, y1, lat, k);
    k = 0, mpPlace(s - 512, x2, y2, lat, k);
    mpUnit(x1 - x2, y1 - y2, g.ux, g.uy);
    g.x = x1 + (right * g.uy >> 12), g.y = y1 - (right * g.ux >> 12);
    bool open = false;
    for (int i = 0; i < n && !open; i++) {
      const MpRoad &r = g_mpR[near[i]];
      const int h0 = mpHalf(r) + 160, h = h0 + 900;
      if (g.x < r.x0 - h || g.x > r.x1 + h || g.y < r.y0 - h || g.y > r.y1 + h)
        continue;
      for (int q = r.first; q + 1 < r.first + r.np && !open; q++) {
        int ux, uy;
        const int dx = g_mpX[q + 1] - g_mpX[q], dy = g_mpY[q + 1] - g_mpY[q], px = g.x - g_mpX[q], py = g.y - g_mpY[q], l = mpLen(dx, dy);
        const int lim = l + h;
        if (px > lim || px < -lim || py > lim || py < -lim)
          continue;
        mpUnit(dx, dy, ux, uy);
        const int a = (px >> 3) * ux + (py >> 3) * uy, o = (px >> 3) * uy - (py >> 3) * ux;  // x 512
        const int c = (ux * g.ux >> 12) + (uy * g.uy >> 12), m = c > 3500 || c < -3500 ? h0 : h;  // a crossing road: 3.5 m more, the stop line
        open = o < m * 512 && o > -m * 512 && a > -m * 512 && a < (l + m) * 512;
      }
    }
    if (!open) {
      g.ok = true;
      return;
    }
  }
}
void mpSignals(int right) {  // right: the edge of the lanes laid over the map's, from our road's middle (0: none)
  alignas(8) static MpSig c[8];
  alignas(8) static u32 at = 0;
  alignas(8) static int ty = -1, tx = -1;
  if (ty != g_mpTy || tx != g_mpTx) {
    ty = g_mpTy, tx = g_mpTx;
    for (MpSig &g : c)
      g.w = -1;
  }
  g_sgN = 0;
  int at_[24], nl = 0;  // the lights on our way or at its junctions, in order
  for (int k = 0; k + 1 < g_mpNv; k++) {
    const MpV &v = g_mpV[k], &e = g_mpV[k + 1];
    if (e.s < g_mpS - 12800 || e.s <= v.s)
      continue;
    if (v.s > g_mpS + 25600)
      break;
    int ux, uy;
    mpUnit(e.x - v.x, e.y - v.y, ux, uy);
    const bool j = g_mpJ[g_mpR[v.r].first + v.i] != 0;
    for (int i = 0; i < g_mpNl; i++) {
      const int dx = g_mpLx[i] - v.x, dy = g_mpLy[i] - v.y, far = e.s - v.s + 6400;
      if (dx > far || dx < -far || dy > far || dy < -far)
        continue;
      const int a = ((dx >> 2) * ux + (dy >> 2) * uy) >> 10, o = ((dx >> 2) * uy - (dy >> 2) * ux) >> 10;
      int s;
      if (o < 768 && o > -768 && a >= -64 && a < e.s - v.s)  // on our own road
        s = v.s + a;
      else if (j && dx < 6400 && dx > -6400 && dy < 6400 && dy > -6400 && dx * dx + dy * dy < 6400 * 6400)  // at our junction, on one of its other roads
        s = v.s;
      else
        continue;
      if (s < g_mpS - 12800 || s > g_mpS + 25600 || nl >= 24)
        continue;
      int q = nl++;
      for (; q && at_[q - 1] > s; q--)
        at_[q] = at_[q - 1];
      at_[q] = s;
    }
  }
  int last = -0x7fffffff;
  for (int i = 0; i < nl && g_sgN < 4; i++) {
    const int s = at_[i], k = mpAt(s);
    if (last != -0x7fffffff && s - last < 10240)
      continue;
    last = s;
    // the light behind the junction (the other way's): the junction counts
    int s0 = s;
    for (int q = k; q >= 0 && g_mpV[q].s > s - 6400; q--)
      if (g_mpJ[g_mpR[g_mpV[q].r].first + g_mpV[q].i])
        s0 = g_mpV[q].s < s0 ? g_mpV[q].s : s0;
    int x, y, lat, m = 0;
    mpPlace(s0, x, y, lat, m);
    // the road we come on (at the junction itself the way's piece is already the next one's)
    const int own = mpHalf(g_mpR[g_mpV[mpAt(s0 - 256) + 1].r]), w = (right > own ? right : own) + 300;
    MpSig *g = 0;
    for (MpSig &q : c)
      if (q.w == w && q.kx - x < 512 && x - q.kx < 512 && q.ky - y < 512 && y - q.ky < 512)
        g = &q;
    if (!g) {
      g = &c[at++ & 7u];
      g->kx = x, g->ky = y, g->w = w;
      mpSigPlace(*g, s0, w);
    }
    if (!g->ok)
      continue;
    MpSigV &o = g_sgV[g_sgN];
    mpTo(g->x, g->y, o.x, o.z);
    o.c = (g->ux * g_mpW.hx >> 12) + (g->uy * g_mpW.hy >> 12);
    if (o.z > -900 && o.z < 11000 && o.x < 14000 && o.x > -14000)
      g_sgN++;
  }
}
// v1.8-test24 (the driver: too faint and small to be seen): about twice as large, never under 14 px, light grey, over the mist
void mpSignalsDraw() {
  for (int i = g_sgN - 1; i >= 0; i--) {  // the far ones first
    MpSigV v = g_sgV[i];
    if (v.z < (g_hiW > 60 ? 2600 : 1300))  // not over our own car
      continue;
    const int k = v.z > 9000 ? (11000 - v.z) * 256 / 2000 : 256;
    const int d = v.z + g_dvD0, s = (int)hud::udiv((u32)g_dvF * 256u, (u32)d);
    auto dim = [&](int r, int g, int b) { return Rgb{ (u8)(r * k >> 8), (u8)(g * k >> 8), (u8)(b * k >> 8) }; };
    const Rgb pole = dim(142, 150, 160), box = dim(104, 112, 122), rim = dim(226, 233, 240), lens = dim(16, 18, 22);
    const P8 f = dvP(v.x, v.z);
    const int right = 268 * 8, foot = f.y > 146 * 8 ? 146 * 8 : f.y, c = v.c < 0 ? 0 : v.c, u = s < 52 ? 52 : s;  // the box: at least so large
    const int w = s / 12 < 5 ? 5 : s / 12, hh = u * 40 / 100;
    int y = f.y - s * 40 / 10;
    y = y - hh < 33 * 8 ? 33 * 8 + hh : y;  // under the lines of text
    if (f.x < right && foot > y) {
      P8 t[4] = { { f.x - w, foot }, { f.x + w, foot }, { f.x + w, y - w }, { f.x - w, y - w } };
      mpFill(t, 4, pole);
    }
    if (c < 700)  // from its side
      continue;
    const int b = u * 22 / 10 * c >> 12, a = (s * 26 / 10 * c >> 12) + b / 4, e = w < 7 ? w : 7;
    const int x0 = f.x - a - b / 2, x1 = f.x - a + b / 2, ar = f.x + w < right ? f.x + w : right;
    if (x1 + e > right || y + hh + e > 146 * 8)
      continue;
    P8 m[4] = { { ar, y - w }, { x1, y - w }, { x1, y + w }, { ar, y + w } };
    mpFill(m, 4, pole);
    P8 o[4] = { { x0 - e, y - hh - e }, { x1 + e, y - hh - e }, { x1 + e, y + hh + e }, { x0 - e, y + hh + e } };
    mpFill(o, 4, rim);
    P8 q[4] = { { x0, y - hh }, { x1, y - hh }, { x1, y + hh }, { x0, y + hh } };
    mpFill(q, 4, box);
    for (int l = -1; l < 2; l++) {
      const int cx = f.x - a + l * b * 31 / 100, rr = u * 29 / 100, rx = rr * c >> 12;
      P8 z[12];
      for (int n = 0; n < 12; n++)
        z[n] = { cx + (rx * hud::isin(n * 30) >> 10), y + (rr * hud::isin(n * 30 + 90) >> 10) };
      mpFill(z, 12, lens);
    }
  }
}
alignas(8) signed char g_mpMore[700];  // v2.0-test14: the navigation's lanes beyond the map's on each road picked: at its right (more than 0) or left side
void mpTrees(const short *pick, const int *from, int np) {
  struct T {
    int x, z, a;  // a: 0 a tree, else a lamp's arm
  };
  alignas(8) static T w[48];
  int n = 0;
  for (int q = 0; q < np; q++) {
    const MpRoad &r = g_mpR[pick[q]];
    if (!mpSide(r) || r.ring)
      continue;
    mpPaveEnds(pick, np, r);
    const int o0 = mpHalf(r) + 360, more = g_mpMore[q];
    for (int i = from[q]; i < from[q + 1]; i++) {
      const MpN &p = g_mpQ[i];
      if (p.l < 16 || (p.z > 11000 && g_mpQ[i + 1].z > 11000))
        continue;
      const MpN &e = g_mpQ[i + 1];
      const u32 inv = hud::udiv(1u << 24, (u32)p.l);
      for (int t = 4095 - ((p.s + 4095) & 4095); t < p.l; t += 4096) {
        const int f = (int)((u32)t * inv >> 12), id = (p.s + t) >> 12;
        for (int side = r.ow ? 1 : -1; side < 2; side += 2) {  // one-way: only its right, the left is the middle of a wider road
          const int nx = p.nx * side, nz = p.nz * side, o = o0 + (more * side > 0 ? more * side * kLw : 0);
          const int x = p.x + ((e.x - p.x) * (f >> 1) >> 11) + (o * nx >> 12), z = p.z + ((e.z - p.z) * (f >> 1) >> 11) + (o * nz >> 12);
          const int lim = dvHalf(g_dvD0 + z) + 340;
          if (z < -1000 || z > 11000 || x > lim || x < -lim)
            continue;
          bool open = g_pvN && mpPaveAt(x, z) < 190;  // where the pavement narrows, or on another road
          for (int k = 0; k < g_sgN && !open; k++) {  // nor at a traffic light
            const int gx = x - g_sgV[k].x, gz = z - g_sgV[k].z;
            open = gx < 1100 && gx > -1100 && gz < 600 && gz > -600;
          }
          for (int k = 0; k < g_mpQn && !open; k++) {
            const MpN &a = g_mpQ[k];
            if (a.l <= 0)
              continue;
            const MpN &b = g_mpQ[k + 1];
            const int mx = x - a.x, mz = (z - a.z) * 2, far = a.l + 2800;
            if (mx > far || mx < -far || mz > far || mz < -far)
              continue;
            const int ux = (b.x - a.x) >> 2, uz = (b.z - a.z) >> 1, l = a.l >> 2;  // the piece / 4
            const int along = (mx >> 4) * ux + (mz >> 4) * uz, off = (mx >> 4) * uz - (mz >> 4) * ux, h = g_mpH[k] + 200, lim2 = (h >> 4) * l;
            open = off < lim2 && off > -lim2 && along > -((h >> 4) * l) && along < ((a.l + h) >> 4) * l;
          }
          if (open)
            continue;
          int j;
          if (n < 48)
            j = n++;
          else {  // full: the farthest goes
            if (z >= w[0].z)
              continue;
            for (j = 0; j < 47; j++)
              w[j] = w[j + 1];
          }
          while (j && w[j - 1].z < z)  // the far ones first
            w[j] = w[j - 1], j--;
          w[j] = { x, z, id % 3 ? 0 : (nx > 0 ? -1 : 1) * ((nx < 0 ? -nx : nx) > 800 ? (nx < 0 ? -nx : nx) : 800) };
        }
      }
    }
  }
  g_slN = 0;
  for (int i = 0; i < n; i++)
    if (w[i].a && g_slN < 12)
      g_slX[g_slN] = w[i].x + (w[i].a > 0 ? 420 : -420), g_slZ[g_slN++] = w[i].z;
  for (int i = 0; i < n; i++)
    if (w[i].a)
      mpLamp(w[i].x, w[i].z, w[i].a);
    else
      mpTree(w[i].x, w[i].z);
}
alignas(8) int g_mpSn = 0, g_mpCs = 4096;  // v2.0-test10: how far the car is turned in the view (to the right, x 4096): the camera looks along the car, not the view
void mpReal(int x, int z, int &vx, int &vz) {  // test44: x to the right, z ahead of us: its place in the view (which looks along the road, not as we stand)
  vx = (x * g_mpCs >> 12) + (z * g_mpSn >> 12), vz = (((z * g_mpCs >> 12) - (x * g_mpSn >> 12)) >> 1) + 300;  // the view begins 2.35 m behind the car's place
}
void mpFwd(int x, int y, int &vx, int &vz) { mpTo(x, y, vx, vz); }
int mpTile() { return g_mpTy * 4096 + g_mpTx; }
void mpBack(int vx, int vz, int &x, int &y) {  // a place of the view on the map
  x = g_mpW.x + (vx * g_mpW.hy >> 12) + (vz * g_mpW.hx >> 11), y = g_mpW.y - (vx * g_mpW.hx >> 12) + (vz * g_mpW.hy >> 11);
}
void bpFind();
void bpOver(bool shade);
void bpDraw(u32 now);
alignas(8) u32 g_bpAvg = 0;
extern bool g_bpLite;
// the whole scene; band: the route's light along our way, to its end. The text of the two top lines stays over it
alignas(8) signed char g_mpMine[kMpRoads];  // this picture: our way runs on it from here on (which way), up to the turn: 2 / -2
void mpMark() {
  memset(g_mpMine, 0, sizeof g_mpMine);
  const int k0 = mpAt(g_mpS) + 1, kb = mpAt(g_mpS - 7000);
  for (int k = k0 - 1; k >= kb; k--)  // v2.0-test18: just behind us too: before a tunnel or a bridge the road under our car's back was gone
    g_mpMine[g_mpV[k].r] = g_mpV[k].d;
  for (int k = g_mpNv - 1; k >= k0; k--)
    g_mpMine[g_mpV[k].r] = (signed char)(g_mpGot && g_mpV[k].s > g_mpGs + 64 ? g_mpV[k].d : g_mpV[k].d * 2);
}
void mpDraw(const State &st, u32 now, bool band, int n, const bool *take) {
  const u32 t0 = nowMs();
  const bool v0 = g_carSpeed > 0 || st.speed > 0;
  alignas(8) static u8 keep[kHudW * 72 * 4];
  memcpy(keep, g_hud, sizeof keep);
  memset(g_hud, 0, sizeof g_hud);
  g_roadBottom = 148;
  g_dvMap = true;
  mpGrid();
  {  // the camera comes near before a junction or a roundabout (v1.8-test29; it went back until now)
    bool wide = (g_mpGot && g_mpGs - g_mpS < 14000 && g_mpGs > g_mpS - 3000);  // near a junction
    for (int k = mpAt(g_mpS); k < g_mpNv && !wide && g_mpV[k].s < g_mpS + 12800; k++) {
      const MpRoad &r = g_mpR[g_mpV[k].r];
      wide = g_mpV[k].s > g_mpS - 2560 && (r.ring || g_mpJ[r.first + g_mpV[k].i]);
    }
    dvCam(now, wide);
    bool turn = band && g_mpGot && g_mpAsk && !g_mpAskRing && g_mpGs > g_mpS;
    if (g_wide && !g_dvMode) {  // test54: the turn on the road from 330 m on (further away it is in the map beside: its line lay in the top words)
      alignas(8) static bool was = false;
      turn = turn && g_mpGs - g_mpS < (was ? 86000 : 84480);
      if (turn != was)
        g_dvFade = true;
      was = turn;
    }
    dvHigh(turn ? g_mpGs - g_mpS : -1, now);
    g_hiJ = turn ? (g_mpGs - g_mpS) >> 1 : 0;
  }
  {
    int x, y, ax, ay, bx, by, hx, hy;
    // the car stands with both axles on its way; the view looks along the way a little behind it, so the car turns in the picture first
    // v2.0 (the same drive: the car in front drawn in the next lane): the view's way is the road's, not our path's: after a corrected
    // lane the path runs across the road, and a car that stops on it kept the view turned
    // Only where the road itself is straight there: round a bend, a corner or a roundabout the path as before
    int tx, ty;
    mpOurs(g_mpS, x, y);
    {
      const int s0 = g_mpV[0].s, k0 = mpAt(g_mpS);
      int q0 = k0, q1 = k0, q2 = 0, ll, mx, my, ux, uy, wx, wy;
      while (q2 + 1 < k0 && g_mpV[q2 + 1].s <= g_mpS - 1650)
        q2++;
      mpPlace(g_mpS, mx, my, ll, q0), mpPlace(g_mpS + 1150, ax, ay, ll, q1), mpPlace(g_mpS - 1650 < s0 ? s0 : g_mpS - 1650, bx, by, ll, q2);
      mpUnit(ax - mx, ay - my, ux, uy), mpUnit(mx - bx, my - by, wx, wy);
      const int sn = (ux * wy - uy * wx) >> 12, cs = (ux * wx + uy * wy) >> 12;
      // v2.0-test10: our way leaves the road's line some metres before a corner and is back on it as late: from 6.5 m before to 6.5 m after it is
      // the path's (it changed over in the middle of the curve: the car turned by 22 degrees at once, going in and coming out)
      bool bend = false;
      for (int i = 0; i < g_mpNb && !bend; i++)
        bend = g_mpS > g_mpB[i].s1 - 1660 && g_mpS < g_mpB[i].s2 + 1660;
      if (!bend && g_mpS - s0 > 1024 && cs > 0 && sn < 500 && sn > -500) {  // 7 degrees
        mpUnit(ax - bx, ay - by, hx, hy);
        tx = hx, ty = hy;
      } else {
        mpOurs(g_mpS + 700, ax, ay), mpOurs(g_mpS - 1400, bx, by);  // v2.0-test11: the view follows 1.4 m behind (test10: 4 m: the car turned far out and back again, "as if it gave up the turn")
        mpUnit(ax - bx, ay - by, hx, hy);
        mpOurs(g_mpS + 480, ax, ay), mpOurs(g_mpS - 480, bx, by);
        mpUnit(ax - bx, ay - by, tx, ty);
      }
    }
    alignas(8) static int ox = 0, oy = 0, fx = 0, fy = 0, oty = -1, otx = -1;
    alignas(8) static u32 was = 0;
    // a jump (another road found, a lane changed) eased over about half a second
    alignas(8) static int px = 0, py = 0, phx = 0, phy = 4096;
    if (g_mpJump)
      was = 0, g_mpJump = false;
    const u32 dt = now - was;
    {  // v2.0-test10: the car's own way turns by no more than 100 degrees a second (another road found, a way out of a roundabout): no jerk
      alignas(8) static int qx = 0, qy = 0;
      const int sn = (qx * ty - qy * tx) >> 12, cs = (qx * tx + qy * ty) >> 12, lim = (int)(dt > 100 ? 100 : dt) * 7 + 8, m = sn < 0 ? -sn : sn;
      // v2.0-test20: by more than 90 degrees too (it went over at once: a sharp corner, the way back out of a roundabout); nearly round: over softly
      if (was && dt < 400 && cs < -2896)
        g_dvFade = true;
      else if (was && dt < 400 && (m > lim || cs <= 0)) {
        const int l = sn < 0 ? -lim : lim;
        mpUnit(qx - (qy * l >> 12), qy + (qx * l >> 12), tx, ty);
      }
      qx = tx, qy = ty;
    }
    if (was && dt < 400 && (oty != g_mpTy || otx != g_mpTx) && oty >= 0)  // v1.8-test33: the same place from the new tile's corner: a jump there is eased too
      px -= (g_mpTx - otx) * 1000 * g_mpKx >> 7, py -= (g_mpTy - oty) * 284000, oty = g_mpTy, otx = g_mpTx;
    if (was && dt < 400 && oty == g_mpTy && otx == g_mpTx) {
      const int jx = x + ox - px, jy = y + oy - py, go = mpLen(jx, jy);
      if (go > 700 + (int)dt * 10 && go < 7680)  // more than the car can have come
        ox -= jx - fx, oy -= jy - fy;
      else {
        if (go >= 7680)  // v2.0-test20: another place altogether: over to it softly
          g_dvFade = true;
        fx = jx, fy = jy;
      }
      const int k = dt > 200 ? 160 : (int)dt * 160 / 200;
      ox -= ox * k >> 9, oy -= oy * k >> 9;
      const int go2 = dt > 125 ? 200 : (int)dt * 410 >> 8;  // half the way in 80 ms
      hx = phx + ((hx - phx) * go2 >> 8), hy = phy + ((hy - phy) * go2 >> 8);
      mpUnit(hx * 4, hy * 4, hx, hy);
      // v2.0-test11: nor faster than the car's own way turns (another road found: the view was round before the car, which looked the other way)
      const int vs = (phx * hy - phy * hx) >> 12, vc = (phx * hx + phy * hy) >> 12, vl = (int)(dt > 100 ? 100 : dt) * 7 + 8, vm = vs < 0 ? -vs : vs;
      if (vc > -2896 && (vm > vl || vc <= 0)) {
        const int l = vs < 0 ? -vl : vl;
        mpUnit(phx - (phy * l >> 12), phy + (phx * l >> 12), hx, hy);
      }
    } else
      ox = oy = fx = fy = 0;
    {  // never more than 38 degrees between them (24 until v2.0-test10): the view goes with it then
      const int sn = (hy * tx - hx * ty) >> 12, cs = (hx * tx + hy * ty) >> 12;
      if (cs > 0 && (sn > 2522 || sn < -2522)) {
        const int k = sn > 0 ? 2522 : -2522;  // the car's way turned back by 38 degrees
        hx = (tx * 3228 - ty * k) >> 12, hy = (ty * 3228 + tx * k) >> 12;
      }
    }
    was = now, oty = g_mpTy, otx = g_mpTx, px = x + ox, py = y + oy, phx = hx, phy = hy;
    g_mpSn = (hy * tx - hx * ty) >> 12, g_mpCs = (hx * tx + hy * ty) >> 12;
    // the road turns about the car's middle, 2.35 m before the picture's near line
    g_mpW.x = px - (hx * 600 >> 12), g_mpW.y = py - (hy * 600 >> 12), g_mpW.hx = hx, g_mpW.hy = hy;
    const int lt = g_dvLat + g_lnEase;
    g_mpW.x -= hy * lt >> 12, g_mpW.y += hx * lt >> 12;  // v1.8-test19: where in its lane the car really is
    {  // how far the car is turned, as the road is in the picture: its length ahead is halved, so its bends look twice as steep
      const int sn = (hy * tx - hx * ty) >> 11, cs = (hx * tx + hy * ty) >> 12, a = sn < 0 ? -sn : sn, o = g_dvYaw < 0 ? -g_dvYaw : g_dvYaw;
      int n = 0;
      while (n < 46) {  // steps of 1.3 degrees; one is left only when well past its middle
        const int t = (n + 1) * 330 - 165 + (n + 1 > o ? 50 : -50);  // 1/16 degree x 16
        if (a * (dvSin((t >> 4) + 1440)) < cs * dvSin(t >> 4))
          break;
        n++;
      }
      n = sn < 0 ? -n : n;
      const int d = n - g_dvYaw;
      const int most = 2 + (int)(dt * 20 >> 8);
      g_dvYaw += dt > 400 ? d : d > most ? most : d < -most ? -most : d;
      g_dvYawT = now;
    }
#ifdef NEXTHUD_SIM
    alignas(8) char lb[96];
    snprintf(lb, sizeof lb, "POS %u %d %d %d %d %d", now, (g_mpLa0 + g_mpTy) * 1000 + py / 284, (g_mpLo0 + g_mpTx) * 1000 + (int)((px << 5) / (g_mpKx >> 2)), hx, hy, g_mpS);
    logLine(lb);
#endif
  }
  mpMark();
  // the roads near enough, the small ones first
  alignas(8) static short pick[700];
  int np = 0;
  const int k0 = mpAt(g_mpS), ly = g_mpR[g_mpV[k0 + 1].r].ly;
  const int cx = g_mpW.x + (g_mpW.hx * 14000 >> 12), cy = g_mpW.y + (g_mpW.hy * 14000 >> 12);  // the middle of what is seen: 55 m ahead
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < g_mpNr && np < 700; i++) {
      const MpRoad &r = g_mpR[i];
      const bool small = r.c >= 5 && r.c <= 7;
      if (small == (pass != 0))
        continue;
      if (r.x0 > cx + 30000 || r.x1 < cx - 30000 || r.y0 > cy + 30000 || r.y1 < cy - 30000) {
        // v2.0-test15: far off: our own way to the turn and what meets it there
        if (!g_hiW || (!g_mpMine[i] && (!g_hiJ || r.x0 > g_mpGx + 6000 || r.x1 < g_mpGx - 6000 || r.y0 > g_mpGy + 6000 || r.y1 < g_mpGy - 6000)))
          continue;
      }
      if (small && g_mpLite && mpHalf(r) < 700)
        continue;
      if (r.ly != ly) {  // over or under us: only what our own way runs on
        bool ours = g_mpMine[i] != 0;
        if (!ours && r.ow && r.c < 5 && ly >= 0) {  // v1.8-test29 (the driver: the other way's lanes end as if to turn round): the other carriageway beside ours, on a
          // bridge where ours is not (or the other way round): not left out
          const MpRoad &m = g_mpR[g_mpV[k0 + 1].r];
          int ax, ay, bx, by;
          mpUnit(g_mpX[r.first + r.np - 1] - g_mpX[r.first], g_mpY[r.first + r.np - 1] - g_mpY[r.first], ax, ay);
          mpUnit(g_mpX[m.first + m.np - 1] - g_mpX[m.first], g_mpY[m.first + m.np - 1] - g_mpY[m.first], bx, by);
          const int c = (ax * bx + ay * by) >> 12;
          ours = m.ow && m.c == r.c && (c > 3700 || c < -3700);
        }
        if (!ours)
          continue;
      }
      pick[np++] = (short)i;
    }
  {  // v2.0-test20: into a tunnel or an underpass and out: the roads beside it go and come softly
    alignas(8) static int down = 0;
    const int d = g_mpNv > 1 && g_mpR[g_mpV[mpAt(g_mpS) + 1].r].ly < 0;
    if (d != down)
      g_dvFade = true, down = d;
  }
  // our own way before the junction with as many lanes as the navigation says
  const bool nav = n > 0;
  alignas(8) static int from[701];
  g_mpQn = 0;
  for (int q = 0; q < np; q++) {
    const MpRoad &r = g_mpR[pick[q]];
    from[q] = g_mpQn;
    g_mpHn = mpHalf(r);
    mpNodes(r, g_mpHn, r.c < 5);
  }
  from[np] = g_mpQn;
  if (!g_mpLite)
    for (int q = 0; q < np; q++)  // the pavements, 2 m
      if (mpSide(g_mpR[pick[q]]))
        mpPaveEnds(pick, np, g_mpR[pick[q]]), mpPave(from[q], from[q + 1], mpHalf(g_mpR[pick[q]]), 520);
  for (int pass = 0; pass < 2; pass++)
    for (int q = 0; q < np; q++) {
      if (from[q] == from[q + 1])
        continue;
      const MpRoad &r = g_mpR[pick[q]];
      const bool small = r.c >= 5 && r.c <= 7;
      const int more = pass ? 0 : lk().ew, h = mpHalf(r) + more;
      const Rgb c = pass ? (small ? lk().roadS : lk().road) : (small ? lk().edgeS : lk().edge);
      mpStrip(from[q], from[q + 1], h, c);
      for (int e = 0; e < 2; e++) {
        const int o = e ? r.e1 : r.e0, p = r.first + (e ? r.np - 1 : 0);
        if (!o)
          continue;
        int vx, vz;
        mpTo(g_mpX[p], g_mpY[p], vx, vz);
        mpDisc(vx, vz, o < 0 ? h : o + more, c);
      }
    }
  // the corners rounded: between the corner and a curve from one side to the other; its edge line along the curve
  // v1.8-test33: no line of a corner where another road lies (between the carriageways' links: lines wound over each other)
  alignas(8) static u8 cut[kMpCorners];  // 128 looked at, 1 .. 16 the curve's fifths left out
  alignas(8) static int cutTy = -1, cutTx = -1, cutN = -1, cutW = 0;
  if (cutTy != g_mpTy || cutTx != g_mpTx || cutN != g_mpNc || cutW != g_mpWide)
    memset(cut, 0, sizeof cut), cutTy = g_mpTy, cutTx = g_mpTx, cutN = g_mpNc, cutW = g_mpWide;
  auto covered = [&](int px, int py) {
    for (int q = 0; q < np; q++) {
      const MpRoad &r = g_mpR[pick[q]];
      const int h = mpHalf(r) - 60;
      if (px < r.x0 - h || px > r.x1 + h || py < r.y0 - h || py > r.y1 + h)
        continue;
      for (int k = r.first; k + 1 < r.first + r.np; k++) {
        const int dx = g_mpX[k + 1] - g_mpX[k], dy = g_mpY[k + 1] - g_mpY[k], qx = px - g_mpX[k], qy = py - g_mpY[k];
        if ((qx < -h && qx < dx - h) || (qx > h && qx > dx + h) || (qy < -h && qy < dy - h) || (qy > h && qy > dy + h))
          continue;
        int vx, vy;
        const int l = mpLen(dx, dy);
        if (l < 2)
          continue;
        mpUnit(dx, dy, vx, vy);
        const int t = ((qx >> 2) * vx + (qy >> 2) * vy) >> 10, o = ((qx >> 2) * vy - (qy >> 2) * vx) >> 10;
        if (t > 0 && t < l && o < h && o > -h)
          return true;
      }
    }
    return false;
  };
  for (int i = 0; i < g_mpNc; i++) {
    const MpCorner &c = g_mpC[i];
    int cx1, cz1;
    mpTo(c.x, c.y, cx1, cz1);
    if (cz1 < -3000 || (cz1 > (g_mpLite ? 5000 : 12000) && !(g_hiW && g_hiJ && cz1 < 30000 && cz1 < g_hiJ + 3000 && cz1 > g_hiJ - 3000)) || cx1 > 14000 || cx1 < -14000)
      continue;
    int ax, az, bx, bz;
    mpTo(c.x + c.ax, c.y + c.ay, ax, az), mpTo(c.x + c.bx, c.y + c.by, bx, bz);
    if (!cut[i]) {
      u8 f = 128;
      for (int k = 0; k < 5; k++) {  // 0.9 m beyond the curve
        const int t = k * 205 + 102, u = 1024 - t, a = u * u >> 10, b = t * t >> 10, wx = (c.ax * a + c.bx * b) >> 10, wy = (c.ay * a + c.by * b) >> 10, l = mpLen(wx, wy);
        int vx, vy;
        mpUnit(c.ax + c.bx, c.ay + c.by, vx, vy);  // away from the corner, midway between the two sides
        if (l > 40 && covered(c.x + wx + (vx * 230 >> 12), c.y + wy + (vy * 230 >> 12)))
          f |= 1 << k;
      }
      int many = 0;
      for (int k = 0; k < 5; k++)
        many += f >> k & 1;
      cut[i] = many > 1 ? 159 : f;  // no scraps of a line
    }
    int px = ax, pz = az;
    for (int k = 1; k <= 5; k++) {
      const int t = k * 205 > 1024 || k == 5 ? 1024 : k * 205, u = 1024 - t, a = u * u >> 10, m = 2 * u * t >> 10, b = t * t >> 10;
      const int qx = (ax * a + cx1 * m + bx * b) >> 10, qz = (az * a + cz1 * m + bz * b) >> 10;
      const int fx = k < 5 ? (qx - px) >> 2 : 0, fz = k < 5 ? (qz - pz) >> 2 : 0;  // on under the next one: no seam
      const int vx[3] = { cx1 - (((ax + bx) / 2 - cx1) >> 3), px, qx + fx }, vz[3] = { cz1 - (((az + bz) / 2 - cz1) >> 3), pz, qz + fz };
      mpPoly(vx, vz, 3, c.small ? lk().roadS : lk().road);
      // the line along the curve, 0.22 m wide, on the corner's far side
      int ux, uz;
      mpUnit(qx - px, (qz - pz) * 2, ux, uz);
      const int in = (uz >> 4) * (((ax + bx) / 2 - cx1) >> 4) - (ux >> 4) * (((az + bz) - 2 * cz1) >> 4);
      const int ex = (in > 0 ? uz : -uz) * lk().ew >> 12, ez = (in > 0 ? -ux : ux) * lk().ew >> 13;
      const int lx[4] = { px, qx, qx + ex, px + ex }, lz[4] = { pz, qz, qz + ez, pz + ez };
      if (!(cut[i] >> (k - 1) & 1))
        mpPoly(lx, lz, 4, c.small ? lk().edgeS : lk().edge);
      px = qx, pz = qz;
    }
  }
  const int most = g_hiW && g_hiJ && g_mpGs + 9000 > g_mpS + 38400 ? g_mpGs + 9000 + ((g_mpGs - g_mpS) >> 2) : g_mpS + 38400;
  const int end = g_mpV[g_mpNv - 1].s, far = end < most ? end : most;
  if (nav) {  // the navigation's lanes laid over the map's
    const int li = g_mpLane, left = -(li * kLw + kLw / 2), right = (n - li) * kLw - kLw / 2, to = g_mpGot ? g_mpGs - 2000 : far;
    if (to > g_mpS) {
      mpFollow(left - lk().ew, right + lk().ew, g_mpS - 9000, to, lk().edge, false, now);
      mpFollow(left, right, g_mpS - 9000, to, lk().road, false, now);
    }
  }
  const Rgb lane = dvLaneCol(now);
  if (g_dvPaint || g_ovE)  // v1.8-test29 (the driver): our lane coloured only on a route; the red of a speed warning always
    mpFollow(-385, 385, g_mpS - 9000, far, lane, false, now);
  for (int q = 0; q < np; q++) {
    const int d = nav && (g_mpMine[pick[q]] & 1) == 0 ? g_mpMine[pick[q]] / 2 : 0;
    const MpRoad &r = g_mpR[pick[q]];
    const int over = d ? n - mpWays(r, d) : 0;
    g_mpMore[q] = (signed char)(over <= 0 ? 0 : r.ow ? (g_mpTurn < 0 ? -over : over) : over * d);
    mpMarks(r, from[q], from[q + 1], d ? n : 0, d);
  }
  mpSignals(nav ? (n - g_mpLane) * kLw - kLw / 2 + g_mpV[mpAt(g_mpS) + 1].lat : 0);
  g_slN = 0;
  if (!g_mpLite && !(lk().fx & 2) && g_hiW < 150)
    mpTrees(pick, from, np);
  bpFind(), bpOver(true);  // v1.8-test37: the shadow of a bridge over us
  int fine = 0;
  if (band) {
    int to = g_mpGot ? g_mpGs + 12800 + (g_hiJ >> 1) + 16 * mpNearW() : far;
    to = to > far ? far : to;
    if (to > g_mpS + 1800)
      {
        if (g_look > 0) {  // its glow on the road, then a finer light
          mpGlow(g_mpS - 3200, to, lk().band);
          {  // a soft rim, then the body
            const Rgb b0 = lk().band;
            mpFollow(-236, 236, g_mpS + 1024, to, Rgb{ (u8)((b0.r + lane.r * 2) / 3), (u8)((b0.g + lane.g * 2) / 3), (u8)((b0.b + lane.b * 2) / 3) }, false, now);
          }
          mpFollow(-200, 200, g_mpS + 1024, to, lane, true, now);  // about as wide as the driver chose (B)
          if ((g_hiW && g_hiJ) || mpNearW())
            fine = to;
        }
      }
    g_fastUntil = now + 300, g_heavy = true;
  }
  if (nav) {  // the lanes' arrows, painted on the road: 12 m before the junction and every 36 m before that; the car drives over them
    const int stop = g_mpGot ? g_mpGs : g_mpTs, base = stop > g_mpS - 25600 ? stop - 5600 : g_mpS;
    for (int m = 0; m < 6; m++) {
      const int at = base - m * 9216;
      if (at < g_mpS - 3500 || at > g_mpS + 16000)
        continue;
      int x0, y0, x1, y1, ux, uy;
      mpOurs(at, x0, y0), mpOurs(at + 2600, x1, y1);  // the arrow is 12 m long: its own way across them
      mpUnit(x1 - x0, y1 - y0, ux, uy);
      if ((ux * g_mpW.hx + uy * g_mpW.hy) >> 12 < 3900)  // round a bend: they could not be read
        continue;
      for (int i = 0; i < n; i++) {
        if (band && i == g_mpLane + (g_lnShift ? (g_lnShift > 0 ? g_lnShift + 8 : g_lnShift - 8) / kLw : 0))
          continue;
        const int o = (i - g_mpLane) * kLw;
        int vx, vz;
        mpTo(x0 + (o * uy >> 12), y0 - (o * ux >> 12), vx, vz);
        if (i == g_mpLane && vz > -2600 && vz < 1100)  // v2.0-test20: not out from under our own car
          continue;
        dvArrow(st.lanes[i], vx, vz, (ux * g_mpW.hy >> 12) - (uy * g_mpW.hx >> 12), (ux * g_mpW.hx >> 12) + (uy * g_mpW.hy >> 12), kLw / 2);
      }
    }
  }
  (void)take;
  for (int y = 0; y < 148; y++) {  // clear far away and at the foot; the lines of text back over it
    int f = (y - (g_dvHz >> 3) - 11) * 256 / 28, g = (148 - y) * 256 / 12;
    f = f < 0 ? 0 : f > 256 ? 256 : f, g = g > 256 ? 256 : g;
    if (g_look > 0) {  // mist: gone slowly far away, no hard rim at the sides, a pool of light about the car
      f = y - (g_dvHz >> 3) - 11 + (g_hiW * 5 >> 8), f = f <= 0 ? 0 : (int)hud::udiv((u32)f * 256u, (u32)(56 - (g_hiW * 34 >> 8))), f = f < 0 ? 0 : f > 256 ? 256 : f, f = f * (512 - f) >> 8;
      const int e = g;
      MpPx *w = (MpPx *)(g_hud + y * W * 4);
      for (int i = 0; i < W; i++) {
        const int d = i < 138 ? i : 276 - i, s = d < 30 ? (d < 6 ? 0 : (d - 6) * 11) : 256, dx = i - 138, dy = (y - 112) * 2, p = 330 - ((dx * dx + dy * dy) >> 7);
        const int k = (s > 256 ? 256 : s) * (p < 215 ? 215 : p) >> 8;
        u32 o = w[i], r = 0;
        for (int c = 0; c < 24; c += 8) {
          const int v = (int)(o >> c & 255) * k >> 8;
          r |= (u32)(v > 255 ? 255 : v) << c;
        }
        w[i] = r;
      }
      g = e;
    }
    f = f * g >> 8;
    u8 *q = g_hud + y * W * 4;
    if (!f)
      memcpy(q, keep + y * W * 4, W * 4);
    else {
      MpPx *w = (MpPx *)q;
      if (f < 256)
        for (int i = 0; i < W; i++)
          if (w[i])
            w[i] = ((w[i] & 0xff00ff) * (u32)f >> 8 & 0xff00ff) | ((w[i] & 0xff00) * (u32)f >> 8 & 0xff00);
      if (y < 72) {
        const MpPx *kw = (const MpPx *)(keep + y * W * 4);
        for (int i = 0; i < W; i++)
          if (kw[i])
            for (int j = i * 4; j < i * 4 + 4; j++)
              q[j] = keep[y * W * 4 + j] > q[j] ? keep[y * W * 4 + j] : q[j];
      }
    }
  }
  if (fine)  // over the mist: the turn far off stays bright
    mpFine(g_mpGs - 5120 > g_mpS + 25600 ? g_mpS + 25600 : g_mpGs - 5120, fine, now);
  const u32 tb = nowMs();
  bpDraw(now);  // v1.8-test37: the tunnel, the parapets, the bridge over us
  for (int i = 0; i < W * 72; i++) {  // the lines of text back over it
    const u8 *k = keep + i * 4;
    if (!k[0] && !k[1] && !k[2])
      continue;
    u8 *q = g_hud + i * 4;
    int m = k[0] > k[1] ? k[0] : k[1];
    m = 255 - (m > k[2] ? m : k[2]);
    for (int c = 0; c < 3; c++) {
      const int v = (q[c] * m >> 8) + k[c];
      q[c] = (u8)(v > 255 ? 255 : v);
    }
  }
  const u32 built = nowMs() - tb;
  g_bpAvg = g_bpAvg ? g_bpAvg - (g_bpAvg >> 4) + built : built * 16;
  if (!g_bpLite && g_bpAvg > 25 * 16) {
    g_bpLite = true;
    logLine("nexthud: the tunnel and the bridges take over 25 ms: without the soft lights from here on");
  }
  memset(g_hud + 148 * W * 4, 0, (H - 148) * W * 4);
  mpSignalsDraw();
  if (!g_mpLite && v0) {  // it turns or the camera moves: as many pictures as this head unit draws easily (fastGap: 40, 60 or 80 ms); else 60 or 80
    g_mid = !g_dvYaw && !g_dvZooming;
    g_heavy = false, g_fastUntil = now + 300;
  }
  const u32 took = nowMs() - t0 - built;
  g_mpDrawAvg = g_mpDrawAvg ? g_mpDrawAvg - (g_mpDrawAvg >> 4) + took : took * 16;
  if (!g_mpLite && g_mpDrawAvg > 60 * 16) {
    g_mpLite = true;  // too slow here: without the smallest roads and the far lines
    logLine("nexthud: map: drawing takes over 60 ms: fewer details from here on");
  }
}
void mpLaneAgain() {  // the way walked again; into another lane: over to it, not at once there
  if (g_mpNv < 2)
    return;
  const int a = g_mpV[mpAt(g_mpS) + 1].lat;
  mpAgain();
  const int d = g_mpV[mpAt(g_mpS) + 1].lat - a;
  g_lnEase = d > 2600 || d < -2600 ? 0 : g_lnEase + d;
}
bool mpLoose() {
  if (!g_mpOn || g_mpNv < 2)
    return false;
  const MpRoad &r = g_mpR[g_mpV[mpAt(g_mpS) + 1].r];
  const int h = mpHalf(r) + 1024;
  return r.c == 7 || g_mpOff > (h > 2048 ? h : 2048);
}
int dvLeftM() { return g_dvMap && g_mpOn && g_mpAsk && g_mpGot && g_mpGs >= g_mpS ? (g_mpGs - g_mpS) >> 8 : -1; }
// no route: the roads as they come
bool mpIdle(const State &st, u32 now) {
  const int sig = (g_turnNow == 1 || g_turnNow == 2) && g_carSpeed <= (g_mpSig ? 40 : 34) ? g_turnNow : 0;
  laneNo(st, now);
  alignas(8) static int no = -1, of = 0;
  const bool ln = no != g_lnNo || of != g_lnOf;
  const bool other = g_mpAsk || g_mpSig != sig || g_mpLanes || ln;
  no = g_lnNo, of = g_lnOf, g_lnShift = 0;
  g_mpAsk = g_mpAskRing = false, g_mpLanes = 0, g_mpLane = -1, g_mpSig = sig, g_mpKey = 0;
  if (g_dvPlace || !mpMove(st, now))
    return false;
  if (other)
    g_mpGot = false, mpLaneAgain();
  if (g_openMap)
    return false;
  mpLeadStep(false);
  g_mpS += g_mpLead, g_mpLeadOn = g_mpLead;
  mpDraw(st, now, false, 0, 0);
  return true;
}
// a route: its next turn on the real road. false: not on the map, or its junction not found on it (near): the drawn one instead
alignas(8) int g_leadBy = 0;  // v2.0.3-test63: and by how much it was made less to tell the turn earlier (leadM): not where the junction is looked for
alignas(8) int g_pullM = 0;  // v2.0.2-test48: by how much the distance shown is less than the navigation's
bool mpRoute(const State &st, u32 now, bool known, int turn, int dm, int n, const bool *take, int li, bool ut) {
  const bool ring = !known && (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46));
  if (g_dvPlace)
    return false;
  if (ut && dm < 160) {
    mpMove(st, now);
    return false;
  }
  bool ask = dm >= 0 && dm <= (ring ? 220 : 1050) && ((known && turn) || ring);
  const bool told = ask;
  int t = ring ? (st.type == 19 ? 180 : st.angle) : turn;
  int key = ask ? (st.type * 977 + t * 31 + 1) : 0;
  // v2.0.3-test63: our place runs some 16 m ahead, the navigation some 2 s behind: the turn made (and the road under us taken anew by the wheel), it
  // still told "right, 0 m", its junction was no longer there, and the plain drawn turn came for a second or two after the turn: made is made, until
  // it tells another one or a distance that grows
  alignas(8) static int made = 0, madeDm = 0;
  if (made && (key != made || dm > madeDm + 30))
    made = 0;
  if (made)
    madeDm = dm < madeDm ? dm : madeDm;
  alignas(8) static u32 atIt = 0;  // when its junction was last within 10 m, or behind us
  if (!key || key != g_mpKey)
    atIt = g_mpKey > 0 || !key ? 0 : atIt;
  else if (g_mpGot && g_mpAsk && !g_mpAskRing && dm < 60 && g_mpGs - g_mpS < 2560)
    atIt = now | 1;
  laneNo(st, now);
  // v2.0.2-test48 (the film of 2026-12-30, 16:39 .. 16:41: "the lanes are not recognised"): the navigation told the junction's three and four lanes from
  // 2.4 km on, and the road under us was drawn with them: two there. Its lanes only once near (8 s and 60 m), or where they are as many as the
  // road has; until then the road as it is, and over to the outer lane where only that one goes our way
  alignas(8) static bool wasFar = false;
  int side = 0, ways = 0;
  if (n > 0 && g_mpOn && g_mpNv > 1) {
    const MpV &v = g_mpV[mpAt(g_mpS) + 1];
    ways = mpWays(g_mpR[v.r], v.d);
    if (ways > 0 && ways != n && dm > (wasFar ? 0 : 20) + 60 + (g_carSpeed > 0 ? g_carSpeed * 9 / 4 : 0)) {
      side = turn > 15 && take[n - 1] && !take[0] ? 1 : turn < -15 && take[0] && !take[n - 1] ? -1 : 2;
      n = 0, li = -1;
    }
  }
  if (wasFar && !side)
    g_dvFade = true;
  wasFar = side != 0;
  // the lane we are in, as the camera's lines told it, when the navigation counts as many as the map; the way goes over to the one to take
  const int here = n > 1 && g_lnNo >= 0 && g_lnOf == n ? g_lnNo : -1;
  int own = n > 0 ? li : -1, want = 0;
  if (here >= 0) {
    if (!take[here])
      for (int k = 1, got = 0; k < n && !got; k++)
        for (int m = -1; m <= 1; m += 2)
          if (!got && here + m * k >= 0 && here + m * k < n && take[here + m * k])
            want = m * k * kLw, got = 1;
    own = here;
  }
  if ((side == 1 || side == -1) && dm < 600 && g_lnNo >= 0 && g_lnOf == ways && ways > 1)
    want = ((side > 0 ? ways - 1 : 0) - g_lnNo) * kLw;
  g_lnShift = want;
  alignas(8) static int no = -1, of = 0;
  const bool ln = no != g_lnNo || of != g_lnOf;
  no = g_lnNo, of = g_lnOf;
  g_mpSig = 0;
  const bool on = mpMove(st, now);
  if (!on)
    return false;
  bool gone = g_mpGot && g_mpS > g_mpGs + 1280;
  if (!made && gone && key && dm < 60)
    made = key, madeDm = dm;
  if (made && !g_mpGot)
    ask = false, key = 0, gone = true;
  // v2.0-test14: the navigation's distance is as late as its places are: about a second of the way
  const int ts = g_mpS + ((dm > 0 ? dm + g_pullM : dm) + g_leadBy) * 256 - (g_carSpeed > 0 ? g_carSpeed * 1000 / 14 : 0);
  // asked anew: another turn, other lanes, or its junction still not found and 10 m further
  alignas(8) static int askedS = 0;
  if (key != g_mpKey || (ask && !g_mpGot && (g_mpS > askedS + (dm > 300 ? 7680 : 2560) || g_mpS < askedS)) ||
      // v2.0-test16: found from far away the navigation's distance is rough: looked at again every 60 m until 120 m before it
      (ask && g_mpGot && !gone && dm > 120 && g_mpS > askedS + 15360) ||
      (ask && g_mpGot && !gone && dm > 60 && (g_mpGs > ts + 7680 + dm * 12 || g_mpGs < ts - 7680 - dm * 12) && g_mpS > askedS + 7680)) {
    g_mpKey = key, askedS = g_mpS;
    g_mpAsk = ask, g_mpAskRing = ask && ring, g_mpTurn = t, g_mpTs = ts, g_mpGot = false;
    g_mpLanes = n, g_mpLane = own;
    mpLaneAgain();
  } else if (n != g_mpLanes || own != g_mpLane || ln) {  // other lanes: the junction stays
    g_mpLanes = n, g_mpLane = own;
    mpLaneAgain();
  }
  if (ask && !g_mpGot && !gone && dm < 110) {
    if (!atIt || now - atIt > 6000 || dm >= 60)
      return false;
    made = key, madeDm = dm;
    g_mpAsk = g_mpAskRing = false, g_mpKey = 0;
    mpLaneAgain();
  }
  mpLeadStep(told);
  g_mpS += g_mpLead, g_mpLeadOn = g_mpLead;
  mpDraw(st, now, dm >= 0 && st.have, n, take);  // v1.8-test19 (the driver): the way's light from far too
  return true;
}
