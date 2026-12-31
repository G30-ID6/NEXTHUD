// v2.0.1-test30 (the driver: "cars standing side by side: that is a car park"): a car park also under the open sky. Until now only a lost GPS told
// one. By what is seen, the surest first:
// 1 two standing vehicles 1.7 .. 2.9 m from each other: bays (2.2 m seen on 2026-12-29 08:29:58); in lanes they are 3 m and more apart, one behind
//   the other 5 m and more. Only while "the vehicles around" is on
// 2 where the car was parked before, twice, or once in a car park (nexthud_parks in the settings folder: in the car only, gone with the patch)
// 3 slow for 8 s, no lines, the wheel far round twice, or once and something near at the parking sensors
// None of them where the map has us surely on a road (1: on a small one only after 2 s). Over at 25 km/h, at lines seen from 15 km/h on, or
// 250 m from where the last sign was
struct PkSpot {
  int la, lo, n;
};
const int kPkMax = 24;
alignas(8) PkSpot g_pkSpot[kPkMax];
alignas(8) int g_pkN = 0, g_pkWhy = 0, g_pkLast = 0;  // g_pkLast: the first of the list is where it was parked last
alignas(8) bool g_pkRead = false;
alignas(8) int g_pkLa = 0, g_pkLo = 0, g_pkM = 0;  // our place, and the metres driven since it was known
alignas(8) u32 g_pkT = 0;
int pkFar(int la, int lo, int lb, int lc) {  // metres between two places (1e-5 degrees), the longer of both ways and half the other
  int a = la - lb, b = lo - lc;
  a = a < 0 ? -a : a, b = b < 0 ? -b : b;
  if (a > 100000 || b > 100000)
    return 99999;
  a = a * 111 / 100, b = b * 89 / 100;
  return a > b ? a + b / 2 : b + a / 2;
}
void pkPath(char *p, u32 cap) { snprintf(p, cap, "%s/nexthud_parks", kCfgDirs[0]); }
void pkLoad() {
  g_pkRead = true;
  alignas(8) static char b[1200], p[128];
  pkPath(p, sizeof p);
  const int n = readFile(p, b, sizeof b);
  int v[3] = { 0, 0, 0 }, k = 0, line = 0;
  bool neg = false, any = false;
  for (int i = 0; i < n; i++) {
    const char c = b[i];
    if (c >= '0' && c <= '9') {
      if (k < 3 && v[k] < 100000000)
        v[k] = v[k] * 10 + (c - '0');
      any = true;
    } else {
      if (any && k < 3) {
        v[k] = neg ? -v[k] : v[k];
        k++;
      }
      any = false, neg = c == '-';
    }
    if (c == '\n') {
      if (!line++)
        g_pkLast = k == 1 && v[0] == 1;
      else if (k == 3 && g_pkN < kPkMax)
        g_pkSpot[g_pkN++] = PkSpot{ v[0], v[1], v[2] };
      v[0] = v[1] = v[2] = 0, k = 0, any = neg = false;
    }
  }
}
void pkSave() {
  alignas(8) static char b[1200], p[128];
  int n = snprintf(b, sizeof b, "%d\n", g_pkLast);
  for (int i = 0; i < g_pkN && n < 1140; i++)
    n += snprintf(b + n, sizeof b - (u32)n, "%d %d %d\n", g_pkSpot[i].la, g_pkSpot[i].lo, g_pkSpot[i].n);
  pkPath(p, sizeof p);
  writeFile(p, b);
}
void pkParked(bool lot, bool firm) {  // P for 3 s, once
  int at = -1;
  const bool known = g_pkLa && g_pkM < 200;
  if (known)
    for (int i = 0; i < g_pkN && at < 0; i++)
      if (pkFar(g_pkLa, g_pkLo, g_pkSpot[i].la, g_pkSpot[i].lo) < 40)
        at = i;
  if (!known || (firm && !lot)) {  // at a road's side, or nobody knows where: not kept
    if (g_pkLast)
      g_pkLast = 0, pkSave();
    return;
  }
  PkSpot s = { g_pkLa, g_pkLo, 0 };
  if (at >= 0)
    s = g_pkSpot[at];
  else if (g_pkN < kPkMax)
    at = g_pkN++;
  else
    at = kPkMax - 1;  // the one not used for the longest time
  s.n = s.n < 99 ? s.n + 1 : 99;
  if (lot && s.n < 2)
    s.n = 2;
  for (int i = at; i > 0; i--)
    g_pkSpot[i] = g_pkSpot[i - 1];
  g_pkSpot[0] = s, g_pkLast = 1;
  pkSave();
  alignas(8) char m[96];
  snprintf(m, sizeof m, "CARPARK parked here %d times (%d places kept)", s.n, g_pkN);
  logLine(m);
}
// 0 nothing, 1 .. 3 as above. Called once a turn of the drive view (placeStep)
int parkStep(const State &st, int v, u32 now) {
  alignas(8) static u32 was = 0, tNear = 0, tP = 0, tBegin = 0, tFast = 0;
  alignas(8) static u32 tW[2] = { 0, 0 };
  alignas(8) static int pair = 0, slow = 0, acc = 0, fixLa = 0, fixLo = 0;
  alignas(8) static bool round = false, kept = false;
  if (!g_pkRead)
    pkLoad();
  if (!tBegin)
    tBegin = now ? now : 1;
  int dt = was ? (int)(now - was) : 0;
  was = now;
  dt = dt < 0 || dt > 250 ? 250 : dt;
  {  // the wheel: the map's step reads it, but not without a map nor once this is a car park
    alignas(8) static u32 tR = 0;
    if ((g_mpFd < 0 || g_dvPlace) && now - tR >= 100)
      tR = now, stRead(now);
  }
  acc += v * dt;  // km/h x ms: 3600 a metre
  const int go = acc / 3600;
  acc -= go * 3600, g_pkM = g_pkM > 100000 ? g_pkM : g_pkM + go;
  const bool own = g_posT && g_posLa && ((int)(now - g_posT) < 3000 || v < 4);
  const int la = own ? g_posLa : st.lat, lo = own ? g_posLo : st.lon;
  if (la && lo && (la != fixLa || lo != fixLo || v < 1))
    g_pkLa = fixLa = la, g_pkLo = fixLo = lo, g_pkM = 0, g_pkT = now ? now : 1;
  // the map: surely on a road
  int cls = -1;
  if (g_mpOn && g_mpNv > 1 && !mpLoose())
    cls = g_mpR[g_mpV[mpAt(g_mpS) + 1].r].c;
  const bool firm = cls >= 0 && cls != 7, large = firm && (cls <= 4 || cls == 8);
  // 1: side by side
  int best = 0;
  if (v < 20)
    for (int i = 0; i < 24; i++) {
      CqCar &a = g_cqCar[i];
      if (!a.n || a.n < 4 || a.id == 0xffff || a.cls != 0 || a.clsN < 4 || now - a.seen > 250 || a.pz < 512 || a.pz > 11520 || a.px > 3584 || a.px < -3584)
        continue;
      for (int j = i + 1; j < 24; j++) {
        CqCar &b = g_cqCar[j];
        if (!b.n || b.n < 4 || b.id == 0xffff || b.cls != 0 || b.clsN < 4 || now - b.seen > 250 || b.pz < 512 || b.pz > 11520)
          continue;
        const int dx = b.px - a.px, dz = b.pz - a.pz;
        if (dx > 800 || dx < -800 || dz > 800 || dz < -800)
          continue;
        const int d2 = dx * dx + dz * dz;
        if (d2 < 435 * 435 || d2 > 742 * 742)
          continue;
        best++;
        a.mate = (short)j, b.mate = (short)i, a.tMate = b.tMate = now ? now : 1;
      }
    }
  pair += best ? dt : -(dt / 8 + (dt ? 1 : 0));
  pair = pair < 0 ? 0 : pair > 3000 ? 3000 : pair;
  const bool cars = !large && pair > (firm ? 2000 : 600);
  // 2: parked here before
  bool here = false;
  if (!firm && v < 15) {
    if (g_pkT && g_pkM < 60) {
      for (int i = 0; i < g_pkN; i++)
        here = here || (g_pkSpot[i].n >= 2 && pkFar(g_pkLa, g_pkLo, g_pkSpot[i].la, g_pkSpot[i].lo) < 40);
    } else if (!g_pkT)  // just started and no place yet: where it was left
      here = g_pkLast && g_pkN && g_pkSpot[0].n >= 2 && g_pkM < 60 && (int)(now - tBegin) > 1000;
  }
  // 3: how it is driven
  slow = v > 20 || firm || g_openLines ? 0 : v > 0 ? slow + dt : slow;
  slow = slow > 60000 ? 60000 : slow;
  const int sa = g_steer < 0 ? -g_steer : g_steer;
  if (v > 20 || firm)
    tW[0] = tW[1] = 0;
  else if (!round && sa > 2500)
    round = true, tW[1] = tW[0], tW[0] = now ? now : 1;
  if (sa < 1000)
    round = false;
  if (v > 0)
    for (int i = 0; i < 6; i++)
      if ((g_pdcF[i] >= 0 && g_pdcF[i] < 200) || (g_pdcR[i] >= 0 && g_pdcR[i] < 200))
        tNear = now ? now : 1;
  const bool one = tW[0] && (int)(now - tW[0]) < 40000, two = one && tW[1] && (int)(now - tW[1]) < 60000, near = tNear && (int)(now - tNear) < 15000;
  const bool way = slow >= 8000 && (g_mpFd >= 0 ? two || (one && near) : two && near);
  // parked: kept once
  if (g_gear == 'P' && !v) {
    if (!tP)
      tP = now ? now : 1;
    if (!kept && (int)(now - tP) > 3000)
      kept = true, pkParked(g_dvPlace == 2, firm);
  } else {
    tP = 0;
    if (v > 5)
      kept = false;
  }
  if (v >= 25)
    tFast = now ? now : 1, pair = 0;
  if (tFast && (int)(now - tFast) < 5000)
    return 0;
  return cars ? 1 : here ? 2 : way ? 3 : 0;
}
// the lines between two that stand side by side, and beyond each: only where they are seen
void dvBays(u32 now) {
  for (int i = 0; i < 24; i++) {
    const CqCar &a = g_cqCar[i];
    if (!a.n || !a.on || !a.tMate || (int)(now - a.tMate) > 1500 || a.mate < i || a.mate > 23)
      continue;
    const CqCar &b = g_cqCar[a.mate];
    if (!b.n || !b.on || b.mate != i)
      continue;
    const int al = (a.a < b.a ? a.a : b.a) * (256 - (a.hid > b.hid ? a.hid : b.hid)) >> 8, dx = b.x - a.x, dz = b.z - a.z;
    if (al < 16 || a.bay < 0)
      continue;
    const int dg = a.bay >> 4, sn = hud::isin(dg), cs = hud::isin((dg + 90) % 360);  // the bay's own way, away from us (90: to the left)
    for (int k = -1; k <= 1; k++) {
      const int mx = (a.x + b.x) / 2 + dx * k - g_dvLat, mz = (a.z + b.z) / 2 + dz * k;
      // as the vehicles without the map: the way ahead at half its length (dvAt)
      const int x0 = mx + (sn * 130 >> 10), z0 = (mz - (cs * 130 >> 10)) >> 1, x1 = mx - (sn * 1280 >> 10), z1 = (mz + (cs * 1280 >> 10)) >> 1;
      const int wx = cs * 16 >> 10, wz = sn * 16 >> 10;
      if (z0 < 100 || z1 < 100 || z0 > 6000)
        continue;
      const Rgb c = dvFar(Rgb{ 150, 160, 172 }, z0 > z1 ? z0 : z1);
      P8 p[4] = { dvP(x0 - wx, z0 - wz), dvP(x0 + wx, z0 + wz), dvP(x1 + wx, z1 + wz), dvP(x1 - wx, z1 - wz) };
      mpFill(p, 4, Rgb{ (u8)(c.r * al >> 8), (u8)(c.g * al >> 8), (u8)(c.b * al >> 8) });
    }
  }
}
