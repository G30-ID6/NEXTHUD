// v1.8-test19: the vehicles ahead from the front camera (160.48.199.93), service d007: a list of up to 16, 16 times a second (logs and a photo
// of 2026-12-27). The camera belongs to the emergency braking, so: one service, one event group, TTL 3 s, renewed every 2 s, ended by TTL 0,
// nothing else ever sent to it, no diagnosis. v1.8-test22 (the driver): only while "the vehicles around" is on in the menu (nexthud.camrun, in
// the memory: off again at every start); off: at once ended, none drawn. On: STANDING in P or D (1 s of 0 km/h, the GPS says so too, the HMI's
// values alive: the engine speed's count goes on), given up the moment one of them ends; and, as a test for an empty place, while the car
// moves: up to 50 km/h, 10 minutes in all, and only while the camera's own lane messages come (nexthudplace.h). v1.8-test26: 5 s without them, not
// 1.2: our listener itself misses up to 4 s of them (138 times over 1.2 s in the 2026-12-27 drive, all of the camera's messages at once and nothing
// asked): it ended the driving part within the first seconds, for the whole start. Now a pause until they come again; the third time: the end. Not for public roads: nothing yet shows that the braking is as good with it.
const int kCqMaxV = 80;  // v1.8-test32: the camera's own pace the same asked and not (CAMW, nexthudplace.h), watched on
const u32 kCqRunMax = 1800000, kCqAllMs = 3600000;  // v2.0.3: 30 minutes of driving, 60 in all a start (10 and 20 until then)
alignas(8) u8 g_cqState = 0;  // 0 waiting, 1 asking, 2 given up for this standstill
alignas(8) int g_cqFd = -1, g_cqFail = 0;
alignas(8) u32 g_cqT0 = 0, g_cqSent = 0, g_cqStill = 0, g_cqLast = 0, g_cqAll = 0, g_cqMsgs = 0, g_cqNote = 0;
alignas(8) u16 g_cqPort = 0, g_cqSess = 1;
alignas(8) int g_cqRun = 0;        // the menu's switch
alignas(8) bool g_cqDone = false;  // the driving part ended itself: not again this start
alignas(8) u32 g_cqRunMs = 0, g_cqLanes = 0, g_cqLaneT = 0, g_cqGapMax = 0;
extern int g_rpmN;  // nexthudcds.h: how many engine speeds came
struct CqCar {
  int back;          // v2.0.2: how surely its back is to us (0 .. 12): the camera's mark 3 (2026-12-28/30: on 86 of 100 seen from behind, 7 from the front, 0 from the side)
  // test35 (the driver: "a wall taken for cars"): its last place; how unsteady it lies (1/256 m x 16); where it was 0.6 s back and its pace since;
  // how much another one lies in it; since when it has this number; it stands there for sure
  int lx, lz, jit, ax, az, mv, ov;
  u32 at, badT, tNo;
  bool set;
  int vs;        // test59: how surely the camera has seen it as a vehicle (its rear, its front), counted down when it no longer does
  u32 tBare;     // since when it does not
  int st, kx, kz, dg, wl;  // test37: it stands and stays when we pass it; what is left of its steps; how surely it is a wall's piece by the side sensors
  int x, z;          // where it is drawn (1/256 m, x to the right)
  int px, pz, vx, vz;  // where it is and how it moves against us (1/256 m, a second), smoothed over the camera's lists
  int l16, lv;       // that place finer (lanes x 4096) and how fast it changes
  int lane, l4;      // its lane from ours; where it is drawn between them (lanes x 256)
  int cand, ho;      // the direction a new one seems to go in; ms left of taking over the one drawn beside us (the mirror's lamp)
  u32 tCand, tRot;   // since when; since when it goes another way than drawn
  bool rot;          // it turns
  int hid;           // v1.8-test32: seen as another one's double: 0 shown .. 256 not
  u32 dup;           // since when it last was
  int x0, z0;        // v2.0-test17: where it was first seen
  u32 t0, tFlip;     // when; since when it seems to go the other way along the road
  int gv;            // how fast it goes over the ground, as last seen
  int deg, a, f;     // where it goes x 16 (0 as we do, 90 to the left), its strength, 0 in its lane .. 256 by its own place
  u32 seen, off, turn;  // the last list with it; since when it is off its lane's middle, off the road's way
  u16 id;
  u8 n;              // in how many lists
  u8 cls, clsN;      // v2.0-test21: what the camera itself says it does (0 stands, 4 against us, 5 as we do, 7 across, 255 not yet), lists on end
  bool lead;         // it says: the one ahead of us in our lane
  short mate, bay;   // v2.0.1-test30: the one that stands beside it as in bays (nexthudpark.h), the way its bay goes x 16 (-1 not known), and when seen so last
  u32 tMate;
  bool on, sure, along, past;  // sure: its way known from its movement
  // as it is drawn (the driver: vehicles went sideways like crabs): where, 1/16 of its speed over the ground there, its picture's way x 16
  int ox, oz, wvx, wvz, fd;
  int un, uvx, uvz;   // test47: how much its told speed changes from list to list (1/256 m/s, smoothed); the last one
  int fr;             // test44: its place by where it really is, not along our way, of 256
  int hold;           // and how much it is kept on our way, of 256: it was before us and turns as we shall
  int rk, lc, rx, rz, rw;  // test45: how much it is kept in a lane of the map's road it is on; that lane; how far over; the way it goes
  int hx, hz, hd, sd;  // how far over to it, the way it goes there; the way its picture was turned last (x 16)
  u32 tSd;
  u32 tHold;
  bool mine;          // was in our lane before the turn
  u32 tOn, tCr, tOk;  // drawn on end since; its picture does not fit how it goes since; fits again since
  bool cr, rel;       // its picture by the way it goes; on its way back to the road's
};
alignas(8) CqCar g_cqCar[24];
alignas(8) u8 g_cqMeta[192], g_cqCls[280], g_cqVel[640];  // d007 / 8001, 8007, 8003: the list's numbers, kinds, speeds
alignas(8) u32 g_cqMetaT = 0, g_cqClsT = 0, g_cqVelT = 0;
alignas(8) int g_cqShown = 0;
alignas(8) int g_clsYes = 0, g_clsNo = 0;  // v2.0-test21: how often what it says and how it moves agree while we drive (seen until now only standing)
bool cqCls(const CqCar &q) { return q.clsN >= 2 && q.cls != 255 && (g_clsNo < 8 || g_clsYes > g_clsNo * 4); }
alignas(8) int g_cqNoteMs = 3000;
void cqSay(const char *t, u32 now, int ms = 3000) {  // on the HUD for 3 s, 4 s when it stops by itself (the driver: 7 s was too long)
  g_cqNoteMs = ms;
  writeFile("/dev/shmem/nexthud.note", t);
  g_cqNote = now ? now : 1;
}
int cqDeg(int f, int l) {  // forward, to the left -> degrees, 0 .. 359
  int best = 0, bs = -0x7fffffff;
  while (f > 30000 || f < -30000 || l > 30000 || l < -30000)
    f >>= 1, l >>= 1;
  for (int a = 0; a < 360; a += 15) {
    const int s = f * hud::isin((a + 90) % 360) + l * hud::isin(a);
    if (s > bs)
      bs = s, best = a;
  }
  const int m = best;
  for (int a = m - 7; a <= m + 7; a++) {
    const int s = f * hud::isin((a + 450) % 360) + l * hud::isin((a + 360) % 360);
    if (s > bs)
      bs = s, best = a;
  }
  return best < 0 ? best + 360 : best >= 360 ? best - 360 : best;
}
int cqTurn(int a) { return a > 180 ? a - 360 : a <= -180 ? a + 360 : a; }
// the road ahead at z on the map: how far its (our lane's) middle lies to our right there, which way it goes
// v1.8-test23: false where our way bends away before z (we turn there): what is on it does not go as our way does
bool cqRoad(int z, int &x, int &deg) {
  x = deg = 0;
  if (!g_dvMap || !g_mpOn)
    return true;
  int ax, ay, bx, by, ux, uz, wx, wz;
  mpOurs(g_mpS + z, ax, ay), mpOurs(g_mpS + z + 700, bx, by);
  mpTo(ax, ay, ux, uz), mpTo(bx, by, wx, wz);
  const int d = cqTurn(cqDeg((wz - uz) * 2, ux - wx));
  if ((d > 35 || d < -35) && g_mpGot && g_mpGs > g_mpS - 2560 && g_mpGs < g_mpS + z + 2560)  // not a bend of the road itself
    return false;
  x = (ux * g_mpCs >> 12) - (uz * g_mpSn >> 11) - g_dvLat, deg = cqTurn(d - cqTurn(cqDeg(g_mpCs, -g_mpSn)));
  return true;
}
// v2.0.2-test44: at x (right), z (ahead), going the way deg (in the car's frame): our way within 7 m of it that goes as it does? how far over
// to it. The one before us that turns as we shall stays on our way, wherever the map and the satellites think we are to a few metres
bool cqOnWay(int x, int z, int deg, bool was, int &ex, int &ez, int &wd) {
  int tx, tz, best = 1 << 30, bs = 0, bx = 0, bz = 0;
  mpReal(x, z, tx, tz);
  for (int s = 1024; s < 12800; s += 384) {
    int ax, ay, ux, uz;
    mpOurs(g_mpS + s, ax, ay), mpTo(ax, ay, ux, uz);
    const int dx = (ux - tx) / 8, dz = (uz - tz) / 4, d = dx * dx + dz * dz;
    if (dx < 1000 && dx > -1000 && dz < 1000 && dz > -1000 && d < best)
      best = d, bs = s, bx = ux, bz = uz;
  }
  if (best > (was ? 288 * 288 : 224 * 224))
    return false;
  int ax, ay, wx, wz;
  mpOurs(g_mpS + bs + 512, ax, ay), mpTo(ax, ay, wx, wz);
  wd = cqTurn(cqDeg((wz - bz) * 2, bx - wx) - cqTurn(cqDeg(g_mpCs, -g_mpSn)));
  const int e = cqTurn(wd - deg);
  const int le = was ? 65 : 50;
  if (deg >= 0 && (e > le || e < -le))
    return false;
  const int dx = bx - tx, dz = (bz - tz) * 2;
  ex = (dx * g_mpCs >> 12) - (dz * g_mpSn >> 12), ez = (dx * g_mpSn >> 12) + (dz * g_mpCs >> 12);
  return true;
}
// v2.0.2-test45 (the driver: "it comes aslant, to and fro, not along its lane"): at x (right), z (ahead), going the way deg: the map's road it is
// on, whichever that is, and the lane of it. lc: that lane's middle to the right of the road's, kept from one look to the next (kNoLane: none
// yet). How far over to it, the way the road goes there. Our own turning and place are never known to a few degrees and metres: far
// ahead it swayed across the lanes by that
const int kNoLane = 1 << 20;
bool cqOnRoad(int x, int z, int deg, int dt, int &lc, int &ex, int &ez, int &wd) {
  int vx, vz, wx, wy, ux, uy, br, bi, bd;
  mpReal(x, z, vx, vz), mpBack(vx, vz, wx, wy);
  const int fx = (g_mpW.hx * g_mpCs + g_mpW.hy * g_mpSn) >> 12, fy = (g_mpW.hy * g_mpCs - g_mpW.hx * g_mpSn) >> 12;  // the way the car points
  const int cs = hud::isin((deg + 90) % 360), sn = hud::isin(deg % 360);
  int hx, hy;
  mpUnit((fx * (cs >> 2) - fy * (sn >> 2)) >> 10, (fy * (cs >> 2) + fx * (sn >> 2)) >> 10, hx, hy);
  if (mpFind(wx, wy, hx, hy, 0, br, bi, bd, 3584) > 6000 || br < 0)
    return false;
  const MpRoad &r = g_mpR[br];
  const int a = r.first + bi;
  mpUnit((g_mpX[a + 1] - g_mpX[a]) * bd, (g_mpY[a + 1] - g_mpY[a]) * bd, ux, uy);
  if ((ux >> 3) * (hx >> 3) + (uy >> 3) * (hy >> 3) < 209000)  // more than 37 degrees off: it turns
    return false;
  const int lat = ((wx - g_mpX[a]) * (uy >> 2) - (wy - g_mpY[a]) * (ux >> 2)) >> 10, n = mpWays(r, bd);
  const int at = lc != kNoLane && lat - lc < kLw * 3 / 4 && lc - lat < kLw * 3 / 4 ? lc : lat;
  int to = 0, bs = 1 << 30;
  for (int k = 0; k < (n < 1 ? 1 : n); k++) {
    const int m = mpLat(r, bd, n, k), e = m > at ? m - at : at - m;
    if (e < bs)
      bs = e, to = m;
  }
  const bool none = bs > 640;  // no lane of the map there (wider at a junction than it knows): as far from the middle as it is, slowly after it
  if (none)
    to = lat;
  const int st = (none ? dt / 4 : dt * 5 / 8) + 1;  // over to another lane at 2.4 m a second
  lc = lc == kNoLane || lc - to > 1700 || to - lc > 1700 ? to : lc < to - st ? lc + st : lc > to + st ? lc - st : to;
  const int o = lc - lat, dx = o * uy >> 12, dy = -(o * ux >> 12);
  ex = (dx * fy >> 12) - (dy * fx >> 12), ez = (dx * fx >> 12) + (dy * fy >> 12);
  wd = (cqDeg((ux * fx >> 12) + (uy * fy >> 12), (uy * fx >> 12) - (ux * fy >> 12)) + 360) % 360;
  return true;
}
// v2.0.2-test45 (the driver: "the car in front goes to and fro, not along its lane", after the turn): the one before us was out of the camera's
// sight in the turn and found again as a new one: beside our way, aslant, by how far we were turned. When one was before us and none is now
alignas(8) u32 g_cqMine = 0;  // when one was last kept on our way
alignas(8) int g_cqMineI = -1;
alignas(8) u32 g_cqTurnT = 0;  // when we turned last (over 6 degrees a second)
// v1.8-test24 (the driver: in its lane a car is not turned, at a junction at once): is x (right), z (ahead) at a junction of the map? 1 yes,
// 0 no, -1 not known (no map). The map's junctions within 100 m are gathered once for every 4 m of our way
alignas(8) int g_cqJx[200], g_cqJy[200], g_cqJr[200];
alignas(8) int g_cqJn = 0;
int cqCross(int x, int z) {
  if (!g_dvMap || !g_mpOn || g_mpNv < 2)
    return -1;
  alignas(8) static int s = -0x7fffffff, ty = -1, tx = -1, nr = -1;
  int ox, oy;
  mpOurs(g_mpS, ox, oy);
  if (s >> 10 != g_mpS >> 10 || ty != g_mpTy || tx != g_mpTx || nr != g_mpNr) {
    s = g_mpS, ty = g_mpTy, tx = g_mpTx, nr = g_mpNr, g_cqJn = 0;
    auto add = [&](int px, int py, int rr) {
      const int dx = px - ox, dy = py - oy;
      if (dx > 25600 || dx < -25600 || dy > 25600 || dy < -25600 || g_cqJn >= 200)
        return;
      for (int i = 0; i < g_cqJn; i++)
        if (g_cqJx[i] - px < 512 && px - g_cqJx[i] < 512 && g_cqJy[i] - py < 512 && py - g_cqJy[i] < 512)
          return;
      g_cqJx[g_cqJn] = px, g_cqJy[g_cqJn] = py, g_cqJr[g_cqJn++] = rr;
    };
    for (int i = 0; i < g_mpNr; i++) {
      const MpRoad &r = g_mpR[i];
      if (r.x0 > ox + 25600 || r.x1 < ox - 25600 || r.y0 > oy + 25600 || r.y1 < oy - 25600)
        continue;
      for (int k = r.first; k < r.first + r.np; k++)
        if (g_mpJ[k])
          add(g_mpX[k], g_mpY[k], g_mpJ[k] == 2 ? 5120 : 4096);  // 20 m, 16 m about its middle
    }
    for (int i = 0; i < g_mpNc; i++)
      add(g_mpC[i].x, g_mpC[i].y, 2560);  // where two roads' sides meet: 10 m
  }
  const int fx = (g_mpW.hx * g_mpCs + g_mpW.hy * g_mpSn) >> 12, fy = (g_mpW.hy * g_mpCs - g_mpW.hx * g_mpSn) >> 12;  // the way the car points
  const int px = ox + ((z >> 2) * fx >> 10) + ((x >> 2) * fy >> 10), py = oy + ((z >> 2) * fy >> 10) - ((x >> 2) * fx >> 10);
  for (int i = 0; i < g_cqJn; i++) {
    const int dx = px - g_cqJx[i], dy = py - g_cqJy[i], rr = g_cqJr[i];
    if (dx < rr && dx > -rr && dy < rr && dy > -rr && dx * dx + dy * dy < rr * rr)
      return 1;
  }
  return 0;
}
// our own turning (1/1024 rad a second, to the right), from the steering wheel: what stands seems to move sideways by it
int cqYaw(int own, u32 now) {
  if (own <= 0 || !g_stSeen || (int)(now - g_stSeen) > 2500)
    return 0;
  return -(g_steer * g_stSign * (own >> 3)) / 853;
}
alignas(8) int g_cqYw = 0;
inline bool sdWall(int, u32, int &) { return false; }
int cqLaneOf(int x) {  // the lane x (to our right) lies in, from ours
  const int w = g_laneW ? g_laneW : 820, o = x - g_laneC, h = o < 0 ? -o : o;
  const int k = (int)hud::udiv((u32)(h + w / 2), (u32)w);
  return o < 0 ? -k : k;
}
void cqTake(const u8 *b, u32 n, u32 now) {  // one message of d007
  const u32 id = get32(b);
  if (n < 48 || id >> 16 != 0xd007)
    return;
  const u32 stamp = get32(b + 30);
  if (id == 0xd0078001 && n >= 104) {
    memcpy(g_cqMeta, b, n < sizeof g_cqMeta ? n : sizeof g_cqMeta), g_cqMetaT = stamp;
  } else if (id == 0xd0078007 && n >= 168) {
    memcpy(g_cqCls, b, n < sizeof g_cqCls ? n : sizeof g_cqCls), g_cqClsT = stamp;
  } else if (id == 0xd0078003 && n >= 286) {
    memcpy(g_cqVel, b, n < sizeof g_cqVel ? n : sizeof g_cqVel), g_cqVelT = stamp;
  } else if (id == 0xd0078002) {
    u32 c = b[34];
    const int yw = cqYaw(g_carSpeed > 0 ? g_carSpeed * 71 : 0, now);
    if (stamp != g_cqMetaT || c != g_cqMeta[43] || n < 35 + c * 14)
      return;  // its numbers did not come: the next one
    c = c > 24 ? 24 : c;  // v2.0-test17: a list of more than ten was dropped whole (a busy road's other side)
    for (u32 i = 0; i < c; i++) {
      const u8 *r = b + 35 + i * 14, *m = g_cqMeta + 44 + i * 6;
      const int z = fx256(get32(r + 2)), y = fx256(get32(r + 6));
      if (z == 0x7fffffff || y == 0x7fffffff || z < 256)
        continue;
      // v2.0.1-test33 (the driver: the vehicles better): 2 measured; 3 .. 5: out of its sight for a moment (behind another one, going out at the
      // side): the camera's own guess, 3 cm (90 of 100: under 1 m) off where it was measured again after (2026-12-28/29). It was thrown away:
      // now for one we have already. A new one begins measured only
      if (m[0] != 2) {
        bool have = false;
        if (m[0] >= 3 && m[0] <= 5)
          for (const CqCar &q : g_cqCar)
            have = have || (q.n >= 4 && q.id == m[5] && (int)(now - q.seen) < 900);
        for (u32 j = 0; j < c && have; j++) {  // where one is measured in the same list: that is it, not two of them
          const int zz = fx256(get32(b + 35 + j * 14 + 2)), yy = fx256(get32(b + 35 + j * 14 + 6));
          if (j != i && g_cqMeta[44 + j * 6] == 2 && zz != 0x7fffffff && yy != 0x7fffffff && zz - z < 1100 && z - zz < 1100 && yy - y < 400 && y - yy < 400)
            have = false;
        }
        if (!have)
          continue;
      }
      int kind = 0;
      if (g_cqClsT == stamp && m[0] == 2) {  // the first five: cars and lorries as far as known; not a person drawn as a car
        const u8 *k = g_cqCls + 35 + i * 10;
        if (k[0] + k[1] + k[2] + k[3] + k[4] < 30)
          continue;
        for (int j = 0; j < 5; j++)
          kind = k[j] > kind ? k[j] : kind;
      }
      const int mx = -y;
      CqCar *t = 0, *old = g_cqCar;
      for (CqCar &q : g_cqCar) {
        if (q.n && q.id == m[5] && (int)(now - q.seen) < 900)
          t = &q;
        if (!q.n || (old->n && (int)(q.seen - old->seen) < 0))
          old = &q;
      }
      const int ms = t ? (int)(now - t->seen) : 0;
      if (t) {  // too far from where it must be: another vehicle under its number: a new one, the old one fades where it is
        const int ex = mx - (t->px + (t->vx - (t->pz * yw >> 10)) * ms / 1000), ez = z - (t->pz + (t->vz + (t->px * yw >> 10)) * ms / 1000), far = 900 + ms;
        if (ex > far || ex < -far || ez > far * 2 || ez < -far * 2)
          t->id = 0xffff, t = 0;
      }
      if (!t) {
        // v1.8-test32 (the driver: "one car often looks like two"): a new number where one has just gone out of sight (or is on past us unseen):
        // the same vehicle, on in its place
        int best = 0x7fffffff;
        for (CqCar &q : g_cqCar) {
          const int age = (int)(now - q.seen);
          if (!q.n || !q.on || q.id == 0xffff || age < 90 || age > 4000)
            continue;
          bool there = false;  // still in this list under its own number
          for (u32 j = 0; j < c; j++)
            there = there || g_cqMeta[44 + j * 6 + 5] == q.id;
          const int late = age > 900 ? 900 : age;
          const int dx = mx - (q.past ? q.x : q.px + (q.vx - (q.pz * yw >> 10)) * late / 1000), dz = z - (q.past ? q.z : q.pz + q.vz * late / 1000), e = (dx < 0 ? -dx : dx) * 3 + (dz < 0 ? -dz : dz);
          if (q.st && age > 450 && (dz > 330 || dz < -330))  // test37: a parked one we pass: not the next one of the row
            continue;
          if (!there && dx < 435 && dx > -435 && dz < 1800 && dz > -1800 && e < best)
            best = e, t = &q;
        }
        if (t)
          t->tNo = now, t->id = m[5], t->px = mx, t->pz = z, t->seen = now, t->past = false;
      }
      if (!t) {
        t = old;
        memset(t, 0, sizeof *t);
        t->cls = 255, t->mate = t->bay = -1, t->tNo = now;
        int rx, rd;
        cqRoad(z, rx, rd);
        t->x = t->px = mx, t->z = t->pz = z, t->id = m[5], t->lane = cqLaneOf(mx - rx), t->l4 = t->lane * 256, t->l16 = t->lane * 4096, t->along = true;
        t->x0 = mx, t->z0 = z, t->t0 = now ? now : 1;
      }
      int vf = 0, vl = 0;
      const bool vel = g_cqVelT == stamp;
      if (vel) {
        vf = fx256(get32(g_cqVel + 36 + i * 25)), vl = fx256(get32(g_cqVel + 40 + i * 25));
        vf = vf == 0x7fffffff ? 0 : vf, vl = vl == 0x7fffffff ? 0 : vl;
      }
      const int fast = (vf < 0 ? -vf : vf) + (vl < 0 ? -vl : vl);
      if (m[1] != t->cls)
        t->cls = m[1], t->clsN = 0;
      t->clsN = t->clsN < 200 ? t->clsN + 1 : 200, t->lead = m[4] == 1 && m[2] == 3;
      if (m[0] == 2)
        t->back = m[2] == 3 ? (t->back < 12 ? t->back + 1 : 12) : t->back > 0 ? t->back - 1 : 0;
      // v2.0.2-test59 (the driver: "a wall or a guardrail is taken for cars far too often"; the drives of 30 and 31 Dec): what it sees as a vehicle has its
      // rear (3) or front (4) told from the very first list; a guardrail, a wall, a post never: 8, and nothing of a picture. At 30 km/h and more
      // 83 of 94 were such on the drive of 13:43. Not drawn, but for what is close before us in our lane, or stands in a row as parked ones do
      if (m[0] == 2)
        t->vs = m[2] != 8 ? (t->vs > 54 ? 60 : t->vs + 6) : t->vs > 0 ? t->vs - 1 : 0;
      const int ol = mx - g_laneC;
      const bool bare = t->vs <= 0 && !(ol < 333 && ol > -333 && z < 6400) && !(g_carSpeed < 30 && t->tMate && (int)(now - t->tMate) < 3000);
      if (!bare)
        t->tBare = 0;
      else if (!t->tBare)
        t->tBare = now ? now : 1;
      const bool still = g_carSpeed <= 0;
      if (t->n && ms > 0 && t->seen != now) {
        {  // v2.0-test21: round with our own turning first, then on as it goes: what is left is its own movement
          const int ax = t->vx - (t->pz * yw >> 10), az = t->vz + (t->px * yw >> 10);
          t->px += ax * ms / 1000, t->pz += az * ms / 1000;
        }
        const int ex = mx - t->px, ez = z - t->pz;
        if (still && vel && fast < 128 && ex < 100 && ex > -100 && ez < 180 && ez > -180)  // it stands: the camera's own unrest is not shown
          t->vx = t->vz = 0;
        else {
          t->px += ex * 90 >> 8, t->pz += ez * 90 >> 8;
          if (still && vel)  // the camera's speeds (standing they are the ground's: checked with the 2026-12-27 lists)
            t->vx += (-vl - t->vx) / 3, t->vz += (vf - t->vz) / 3;
          else {  // driving: from its places alone: against us for sure
            const int g = (int)hud::udiv(81920u, (u32)(ms < 40 ? 40 : ms));  // 80 / ms, x 1024
            t->vx += ex * g >> 10, t->vz += ez * g >> 10;
            // v2.0-test17 (the driver: "the cars of the other side still come turning"): it began at our own speed and took a second to be against
            // us: shown meanwhile it turned round. At first by the way from where it was first seen
            const int all = (int)(now - t->t0);
            if (t->n < 14 && all >= 120 && all < 1500) {
              const int fx = (int)hud::udiv((u32)(mx < t->x0 ? t->x0 - mx : mx - t->x0) * 1000u, (u32)all), fz = (int)hud::udiv((u32)(z < t->z0 ? t->z0 - z : z - t->z0) * 1000u, (u32)all);
              t->vx = (mx < t->x0 ? -fx : fx) + (z * yw >> 10), t->vz = (z < t->z0 ? -fz : fz) - (mx * yw >> 10);
              t->px = mx, t->pz = z;
            }
          }
        }
      } else if (still && vel)
        t->vx = -vl, t->vz = vf;
      {
        const int dx = mx - t->lx, dz = z - t->lz, d = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz);
        if (!t->n)
          t->jit = 640, t->ax = mx, t->az = z, t->at = now, t->mv = 0;
        else
          t->jit += (d * 16 - t->jit) / 8;
        t->lx = mx, t->lz = z;
        const int el = (int)(now - t->at);
        if (el >= 600) {
          const int ex = mx - t->ax, ez = z - t->az;
          t->mv = (int)hud::udiv((u32)((ex < 0 ? -ex : ex) + (ez < 0 ? -ez : ez)) * 1000u, (u32)el), t->ax = mx, t->az = z, t->at = now;
        }
      }
      // test35: a fence, a wall in pieces (2026-12-30 08:23:05: four "cars" 1 .. 1.5 m from each other): two nearer than a car is wide are none
      if (m[0] == 2 && z < 6400) {
        bool by = false;
        for (u32 j = 0; j < c && !by; j++) {
          const int s2 = g_cqMeta[44 + j * 6], zz = fx256(get32(b + 35 + j * 14 + 2)), yy = fx256(get32(b + 35 + j * 14 + 6));
          if (j == i || s2 < 2 || s2 > 5 || zz == 0x7fffffff || yy == 0x7fffffff)
            continue;
          const int ex = (yy - y) >> 1, ez = (zz - z) >> 1;
          by = ex < 220 && ex > -220 && ez < 220 && ez > -220 && ex * ex + ez * ez < 218 * 218;  // 1.7 m
        }
        t->ov += by ? 256 : -40;
        t->ov = t->ov > 1536 ? 1536 : t->ov < 0 ? 0 : t->ov;
      }
      if (t->back < 3 && t->ov >= 512) {
        if (t->on)
          t->id = 0xffff;
        t->n = t->n > 3 ? 3 : t->n;
        t->seen = now;
        continue;
      }
      // test37: the side sensors tell a wall there (6 m on end, even): what stands unsteadily in it is a piece of it
      {
        int wx = 0;
        const int s1 = mx > 0 ? 1 : 0, ax = mx < 0 ? -mx : mx;
        const bool in = z < 4600 && g_carSpeed >= 0 && g_carSpeed <= 15 && t->back < 3 && !t->tMate && t->gv < 400 && t->gv > -400 && sdWall(s1, now, wx) && ax > wx - 130 && ax < wx + 300;
        t->wl += in ? 256 : -128;
        t->wl = t->wl > 2048 ? 2048 : t->wl < 0 ? 0 : t->wl;
        if (in && t->wl >= 1024) {
          if (t->on)
            t->id = 0xffff;
          t->n = t->n > 3 ? 3 : t->n;
          t->seen = now;
          continue;
        }
      }
      // and while we stand: what stands lies still (4 cm between two lists; the wall 15) and keeps its number; what goes, goes
      alignas(8) static u32 stillT = 0;
      if (g_carSpeed > 0)
        stillT = 0;
      else if (!stillT)
        stillT = now ? now : 1;
      const bool rest = stillT && (int)(now - stillT) > 700;
      const int calm = z < 4096 ? 23 * 16 : (z >> 4) * 23 >> 4;  // rougher farther off
      if (!rest)
        t->set = t->on && t->n > 30 && (int)(now - t->tNo) > 1500;  // shown while we came nearer: kept
      else if ((int)(now - t->tNo) > 1500 && t->jit < calm * 5 / 2)
        t->set = true;
      const bool firm = !rest || t->back >= 3 || t->mv > 640 || t->jit < calm || t->set || z > 7680;
      if (firm)
        t->badT = 0;
      else if (!t->badT)
        t->badT = now ? now : 1;
      else if (t->on && (int)(now - t->badT) > 600) {
        t->id = 0xffff;
        continue;
      }
      t->seen = now;
      {
        const int dx = t->vx - t->uvx, dz = t->vz - t->uvz, d = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz);
        t->un = t->n < 2 ? 500 : t->un + (d - t->un) / 4, t->uvx = t->vx, t->uvz = t->vz;
      }
      if (t->on && t->tBare && (int)(now - t->tBare) > 700) {
        t->id = 0xffff;
        continue;
      }
      if (t->n < 200)
        t->n++;
      // v2.0.1-test33: four are enough where the camera is sure what it is and how it goes (6 of 100 of them go again at once; of all after six: 13)
      if ((t->n >= 6 || (t->n >= 4 && kind >= 60 && t->clsN >= 2 && (t->cls == 0 || t->cls == 4 || t->cls == 5))) && !t->on && firm && !bare) {  // six lists, 0.4 s: not the ones that come and go
        // v1.8-test29 (the driver: "a car comes turning"): and only once its direction has held for 0.25 s (0.8 s at most): not turned into it while seen
        if (!t->tCand)
          t->tCand = now ? now : 1;
        const bool moves = t->sure;
        // v2.0.2-test47: far ahead (over 25 m) the camera sees some for a second or two that are none, or not where it says: their speed is another
        // one in every list, and they slid about. Not before it is steady; a real one is within a few lists
        if (z > 6400 && t->un > 150 && (int)(now - t->tCand) < 1200)
          continue;
        if (!moves || g_carSpeed > 15 || (int)(now - t->tRot) > 250 || (int)(now - t->tCand) > 800)
          t->on = true;
      }
    }
  }
}
bool cqAgainst(int lane) {  // a lane of the other way, as far as the map and our own lane tell
  if (!g_dvMap || !g_mpOn || g_mpNv < 2)
    return false;
  const MpV &v = g_mpV[mpAt(g_mpS) + 1];
  const MpRoad &r = g_mpR[v.r];
  const int n = mpWays(r, v.d), no = g_lnNo >= 0 && g_lnOf == n ? g_lnNo : n <= 1 ? 0 : -1;
  return !r.ow && no >= 0 && lane < -no;
}
// A vehicle's picture must fit the way it is seen to go: its place's own way over the ground (over 0.3 s), not the road's alone.
// More than 28 degrees off for 0.2 s (the other way round: 0.45 s) at 14 km/h and more: its picture turns to the way it goes, and stays by that
// until the road's way fits again for 0.4 s. true: q.fd is its picture's way, false: as before (face)
bool cqCrab(CqCar &q, int x, int face, int own, int yaw, int dt, bool told, u32 now) {
  const int dx = x - q.ox, dz = q.z - q.oz;
  const bool on = q.tOn && dt > 0 && dt <= 250 && dx < 700 && dx > -700 && dz < 1500 && dz > -1500;
  q.ox = x, q.oz = q.z;
  if (!on) {
    q.tOn = now ? now : 1, q.tCr = q.tOk = 0, q.cr = q.rel = false;
    q.wvx = q.vx * 16, q.wvz = (q.vz + own) * 16, q.fd = face * 16;
    return false;
  }
  const int gx = dx * 1000 + (q.z * yaw >> 10) * dt, gz = dz * 1000 + (own - (x * yaw >> 10)) * dt;  // its way over the ground in dt, x 1000
  const int rx = (q.wvz >> 6) * yaw / 125 * dt / 128, rz = (q.wvx >> 6) * yaw / 125 * dt / 128;   // our turning
  q.wvx += gx * 2 / 35 - q.wvx * dt / 280 - rx, q.wvz += gz * 2 / 35 - q.wvz * dt / 280 + rz;             // (16 / 280 ms)
  const int vx = q.wvx / 16, vz = q.wvz / 16, ax = vx < 0 ? -vx : vx, az = vz < 0 ? -vz : vz, v = ax > az ? ax + az / 3 : az + ax / 3;
  const int gv = q.vz + own, gs = (gv < 0 ? -gv : gv) + (q.vx < 0 ? -q.vx : q.vx);
  const bool still = told && q.cls == 0 && (v < 1000 || gs < 900 || now - q.seen > 300);  // test46: "it stands", yet it surely moves: as it moves
  const int lo = told && q.cls != 255 ? 600 : 1000;  // the camera says it moves: from 8 km/h on
  int want = face;
  if ((int)(now - q.tOn) > 300 && v > (q.cr ? lo * 2 / 3 : lo) && !still) {
    const int go = cqDeg(vz, -vx), e = cqTurn(go - face), a = e < 0 ? -e : e;
    if (!q.cr) {
      if (a > 28) {
        if (!q.tCr)
          q.tCr = now ? now : 1;
        if ((int)(now - q.tCr) > (a > 120 && v < 1300 ? 350 : 150))
          q.cr = true, q.tOk = 0;
      } else
        q.tCr = 0;
    } else if (a < 14) {
      if (!q.tOk)
        q.tOk = now ? now : 1;
      if ((int)(now - q.tOk) > 400)
        q.cr = false, q.tCr = 0;
    } else
      q.tOk = 0;
    if (q.cr)
      want = go;
  } else if (q.cr)
    want = v > 300 || still ? q.fd >> 4 : face;  // it stops: as it stood last
  int e = cqTurn(want - ((q.fd >> 4) % 360));
  if (q.cr && v <= lo && (own > 1100 || still) && !q.tOk)
    q.tOk = now ? now : 1;
  if (q.cr && q.tOk && v <= lo && (int)(now - q.tOk) > 1500)
    q.cr = false, q.tCr = 0;
  q.rel = q.cr || (q.rel && (e >= 4 || e <= -4));
  if (!q.rel) {
    q.fd = face * 16;
    return false;
  }
  if (e > 120 || e < -120)  // the other way round: at once, never spinning
    q.fd = want * 16;
  else {
    int st = e * 16 * dt / 160;
    const int lim = dt * 4;  // 250 degrees a second
    st = st > lim ? lim : st < -lim ? -lim : st;
    st = st ? st : e > 0 ? 1 : -1;
    q.fd += st;
  }
  q.fd = q.fd < 0 ? q.fd + 5760 : q.fd >= 5760 ? q.fd - 5760 : q.fd;
  g_fastUntil = now + 200;
  return true;
}
void cqShow(u32 now) {  // the drive view's vehicles ahead, moving on between the lists as they go
  alignas(8) static u32 was = 0;
  int dt = (int)(now - was);
  was = now;
  dt = dt < 0 || dt > 250 ? 250 : dt;
  int k = 0;
  bool go = false;
  if (g_lnSlide) {  // v1.8-test31: we crossed a line and the drawn lanes with it: what was in the lane beside us is in ours now
    for (CqCar &q : g_cqCar)
      q.lane -= g_lnSlide, q.l16 -= g_lnSlide * 4096, q.l4 -= g_lnSlide * 256, q.off = 0;
    g_lnSlide = 0;
  }
  const int own = g_carSpeed > 0 ? g_carSpeed * 71 : 0, lw = g_dvMap ? 845 : 947;  // 1/256 m a second; a drawn lane
  const int yaw = cqYaw(own, now);
  g_cqYw = yaw;
  if (yaw > 107 || yaw < -107)
    g_cqTurnT = now;
  alignas(8) static u32 inP = 0;  // test35 (the driver: a wall before the parked car): in P for a second none is drawn
  if (g_gear != 'P')
    inP = 0;
  else if (!inP)
    inP = now ? now : 1;
  const bool parked = inP && (int)(now - inP) > 1000;
  for (int i = 0; i < 24; i++) {
    CqCar &q = g_cqCar[i];
    if (!q.n)
      continue;
    const int age = (int)(now - q.seen);
    // v1.8-test26 (the driver: nothing beside and behind us): one in the next lane that falls back out of the camera's sight (it sees 26 degrees
    // to either side: beside us from about 7 m ahead) goes on past us to 7 m behind by the speed it had, at most 4 s: not seen any more
    if (age < 450)
      q.gv = q.vz + own;
    // v2.0.1-test33: from 20 m on where it went out at the side (over 11 degrees), and what stands or comes against us two lanes over: gone there before
    const int px = q.px < 0 ? -q.px : q.px;
    const bool next = q.lane == 1 || q.lane == -1, wide = (q.lane == 2 || q.lane == -2) && px < 1920 && q.gv < 512 && q.vx < 300 && q.vx > -300 && (q.cls == 0 || q.cls == 4);  // (not one that crosses)
    // v2.0.2-test37 (the parked ones were gone once beside us): slowly past what stands: it stays where it is until 7 m behind, as long as we stand too
    if (age < 450)
      q.st = q.on && q.n > 20 && own <= 1100 && q.gv < 300 && q.gv > -300 && q.vx < 260 && q.vx > -260 && (q.set || q.tMate || q.back >= 3) ? 1 : 0;
    const bool stay = age >= 450 && age < 60000 && q.on && q.st && own <= 1500 && g_gear != 'R' && q.id != 0xffff && px * 5 > q.pz && px > 330 && px < 1800 && q.pz < 3600 && q.z > -1850;
    const bool pass = !stay && age >= 450 && age < 4000 && q.on && q.along && (next || wide) && (q.pz < 3600 || (q.pz < 5200 && px * 5 > q.pz)) && q.gv < own - 60 && q.z > -1850 && !(dvSideOn(q.lane > 0) && q.z < 0);
    if (pass) {
      if (next)
        dvSidePast(q.lane > 0, now);
      q.past = true;
      q.vz = q.gv - own;
    } else if (age < 450)
      q.past = false;
    if (q.on && q.along && age < 300 && q.n > 5 && q.pz < 10240) {  // v1.8-test32: which lanes there are beside ours
      if (q.lane == 1 && q.gv > 768)
        g_seenR = now ? now : 1;
      else if (q.lane == -1 && q.gv > 768)
        g_seenL = now ? now : 1;
      else if (q.lane == -1 && q.gv < -768)
        g_seenOn = now ? now : 1;
      if (q.gv < -768 && q.lane < 0) {
        if (g_vhOn >= 0 || q.lane >= g_vhOn || (int)(now - g_vhOnT) > 600)
          g_vhOn = q.lane, g_vhOnT = now ? now : 1;
      } else if (q.gv > 768 && q.lane < 0) {
        if (q.lane <= g_vhL || (int)(now - g_vhLT) > 600)
          g_vhL = q.lane, g_vhLT = now ? now : 1;
      } else if (q.gv > 768 && q.lane > 0 && (q.lane >= g_vhR || (int)(now - g_vhRT) > 600))
        g_vhR = q.lane, g_vhRT = now ? now : 1;
    }
    bool two = false;  // v2.0.1-test33: past us already and another one there after it, nearer than a car is long: the same one
    if (pass && q.z < 1024)
      for (int j = 0; j < 24 && !two; j++) {
        const CqCar &p = g_cqCar[j];
        two = j != i && p.n && p.on && p.seen != q.seen && (int)(p.seen - q.seen) > 0 && p.z - q.z < 1100 && q.z - p.z < 1100 && p.x - q.x < 400 && q.x - p.x < 400;
      }
    const bool gone = (age > 450 && !pass && !stay) || q.id == 0xffff || two || parked;  // test35: parked: none
    if (gone || q.on)
      q.a += gone ? -dt : q.a < 256 ? dt : 0, q.a = q.a > 256 ? 256 : q.a;
    if (gone && q.a <= 0) {
      q.n = 0, q.on = false;
      continue;
    }
    const int lim = pass ? 4000 : 900, late = age < 0 ? 0 : age > lim ? lim : age;  // v1.8-test24: out of the camera's sight: on as it went while it fades
    const int rvx = (pass ? 0 : q.vx) - ((pass ? q.z : q.pz) * yaw >> 10), rvz = q.vz + (q.px * yaw >> 10);  // as it comes against us, our own turning in it
    if (stay) {  // moved by our own way alone
      const int d = dt > 200 ? 200 : dt;
      q.kx += -(q.z * yaw >> 10) * d, q.kz += ((q.x * yaw >> 10) - own) * d;
      const int ix = q.kx / 1000, iz = q.kz / 1000;
      q.kx -= ix * 1000, q.kz -= iz * 1000;
      q.x += ix, q.z += iz, q.px = q.x, q.pz = q.z, q.vx = 0, q.vz = -own;
      q.dg += yaw * d;
      const int w = q.dg / 1117;  // 1/1024 rad a second x ms: 1/16 degree
      q.dg -= w * 1117;
      if (!q.along && w) {
        q.deg = q.deg + w < 0 ? q.deg + w + 5760 : q.deg + w >= 5760 ? q.deg + w - 5760 : q.deg + w;
        if (q.bay >= 0)
          q.bay = (short)(q.bay + w < 0 ? q.bay + w + 5760 : q.bay + w >= 5760 ? q.bay + w - 5760 : q.bay + w);
      }
      if (own)
        go = true;
    }
    const int tx = stay ? q.x : pass ? q.x - (q.z * yaw >> 10) * (dt > 200 ? 200 : dt) / 1000 : q.px + rvx * late / 1000, tz = stay ? q.z : pass ? q.z + q.vz * (dt > 200 ? 200 : dt) / 1000 : q.pz + rvz * late / 1000;
    const int c = dt > 200 ? 200 : dt;
    if (!q.on) {
      q.x = tx, q.z = tz;
      q.ho = 0;
    } else if (!stay) {
      if (q.a <= 250 && !q.ho) {  // v1.8-test29 (the driver): the one the mirror's lamp showed beside us comes into the camera's sight: the same one, on from there
        const int side = q.lane == 1 ? 1 : q.lane == -1 ? 0 : -1;
        if (side >= 0 && q.along && tz < 7680 && q.vz > -300 && dvSideTake(side, q.z))
          q.ho = 1600, q.a = 200;
      }
      if (q.ho > 0) {
        q.ho -= dt;
        const int sz = rvz * dt / 1000;
        q.x = tx, q.z += sz + (tz - q.z - sz) * c * (q.ho > 800 ? 9 : 14) / 6300;
        if (q.ho < 1)
          q.ho = -1;
      } else {
      if (age >= lim) {  // test46: it stood still beside us, drawn along by us, while it faded: on as it goes over the ground
        q.x += rvx * c / 1000, q.z += (q.gv - own + (q.x * yaw >> 10)) * c / 1000;
      } else {
      const int sx = rvx * dt / 1000, sz = rvz * dt / 1000;
      q.x += sx + (tx - q.x - sx) * c / 260, q.z += sz + (tz - q.z - sz) * c / 260;
      }
      }
    }
    int rx, rd;
    const bool road = cqRoad(q.z, rx, rd);
    const int cross = cqCross(q.x, q.z);
    // where it goes: from its speed over the ground; slower than 2 m/s: as before
    const int gz = q.vz + own, gx = q.vx, fast = (gz < 0 ? -gz : gz) + (gx < 0 ? -gx : gx);
    const bool told = cqCls(q);
    if (own > 1100 && q.n > 12 && age < 200 && q.clsN >= 6 && (q.cls == 4 || q.cls == 5) && (gz > 1280 || gz < -1280)) {  // does it fit how it moves?
      ((q.cls == 4) == (gz < 0) ? g_clsYes : g_clsNo) += 1;
      if (g_clsYes + g_clsNo > 4000)
        g_clsYes >>= 1, g_clsNo >>= 1;
    }
    // v2.0-test17: while we drive a vehicle goes along the road, our way or against it, and changes that only when it surely does for 0.4 s: its
    // own direction is too rough then (the car's own turning, 60 m ahead). Turned freely only at a junction near by, slowly
    const bool free = own <= 1100 || (cross == 1 && own < 2900 && q.z < 9000 && (gx > 640 || gx < -640) && (int)(now - q.t0) > 500) || (told && q.cls == 7 && own < 2900 && fast > 1100);
    if (!free) {
      const bool dirT = told && (q.cls == 4 || q.cls == 5 || (q.cls == 0 && q.sure && gz < 1000 && gz > -1000));
      if ((int)(now - q.t0) >= 250 || dirT) {
        // v2.0-test21: the camera itself says whether it comes against us, within 0.1 s: that before what its places say
        const bool ag = !dirT ? gz < 0 : q.cls == 4 ? true : q.cls == 5 ? false : cqTurn((q.deg >> 4) - rd) > 90 || cqTurn((q.deg >> 4) - rd) < -90;
        const int sp = dirT ? 2048 : gz < 0 ? -gz : gz;
        if (!q.sure) {
          if (sp > 512)
            q.deg = (((ag ? 180 : 0) + rd + 360) % 360) * 16, q.sure = true, q.cand = q.deg >> 4, q.tRot = 0;
        } else {
          const int now0 = cqTurn((q.deg >> 4) - rd);
          const bool was2 = now0 > 90 || now0 < -90;
          if (was2 != ag && sp > 1024) {
            if (!q.tFlip)
              q.tFlip = now ? now : 1;
          } else
            q.tFlip = 0;
          const bool flip = q.tFlip && (int)(now - q.tFlip) > (told && (q.cls == 4 || q.cls == 5) ? 150 : 400);  // test47: the camera itself says so: sooner
          q.deg = ((((was2 != flip) ? 180 : 0) + rd + 360) % 360) * 16;
          if (flip)
            q.tFlip = 0;
        }
        q.rot = false;
      }
    } else if (fast > (own ? 560 : 440) && !(told && q.cls == 0)) {  // v2.0-test20: we stand: from 1.7 m/s on (one rolling across a yard was seen from behind)
      const int to = cqDeg(gz, -gx), e = cqTurn(to - (q.deg >> 4));
      if (!q.sure || !q.on) {
        const int k = cqTurn(to - q.cand);
        if (!q.sure || k > 10 || k < -10)
          q.cand = to, q.tRot = now ? now : 1;
        q.deg = to * 16, q.sure = true, q.rot = false;
      } else {
        // v1.8-test29: turned only when it goes another way for 0.15 s (12 degrees; far away, where the camera is less sure, more), then until it is there
        const int lim0 = 12 + (q.z > 7680 ? (q.z - 7680) / 512 : 0);
        if (e > lim0 || e < -lim0) {
          if (!q.rot && !q.tRot)
            q.tRot = now ? now : 1;
          q.rot = q.rot || (int)(now - q.tRot) > 150;
        } else {
          q.tRot = 0;
          if (e < 3 && e > -3)
            q.rot = false;
        }
        if (q.rot) {
          const int lim = dt * 16 * 150 / 1000 + 1;  // 150 degrees a second
          int s = e * 16 * c * (cross == 1 ? 5 : 4) / 1000;  // (one constant to divide by: no __aeabi_idiv)
          s = s > lim ? lim : s < -lim ? -lim : s;
          q.deg += s, q.deg = q.deg < 0 ? q.deg + 5760 : q.deg >= 5760 ? q.deg - 5760 : q.deg;
          go = true;
        }
      }
    }
    // v2.0.2 (the driver's film, 2026-12-30 08:19: the one before us at the lights, its back to us, drawn with its headlights on): seen from behind
    // it goes our way, whatever its places say
    if (q.back >= 6 && q.sure) {
      const int b = cqTurn((q.deg >> 4) - rd);
      if (b > 60 || b < -60 || fast < 512)
        q.deg = ((rd + 360) % 360) * 16, q.cand = q.deg >> 4, q.tFlip = 0, q.tRot = 0, q.rot = false;
    }
    const int w = g_laneW ? g_laneW : 820, l = q.lead && tx - rx - g_laneC < w && tx - rx - g_laneC > -w ? 0 : cqLaneOf(tx - rx);  // v2.0-test21: the one ahead of us: in our lane
    if (!q.sure)  // it has stood since we saw it: as its lane goes
      q.deg = ((cqAgainst(l) ? 180 : 0) + rd + 360) % 360 * 16;
    if (g_dvPark && q.tMate && (!q.sure || (q.cls == 0 && fast < 700))) {  // v2.0.1-test30: in a bay: across the two, away from us, both the same way
      if (q.mate >= 0 && q.mate < 24 && g_cqCar[q.mate].n && (int)(now - q.tMate) < 300) {
        const CqCar &m = g_cqCar[q.mate];
        int nx = m.pz - q.pz, nz = q.px - m.px;
        if (nx * ((q.px + m.px) >> 1) + nz * ((q.pz + m.pz) >> 1) < 0)
          nx = -nx, nz = -nz;
        const int to = cqDeg(nz, -nx) * 16;
        int e = to - (q.bay < 0 ? to : q.bay);
        e = e > 2880 ? e - 5760 : e < -2880 ? e + 5760 : e;
        const int b = (q.bay < 0 ? to : q.bay) + e * dt / 700;
        q.bay = (short)(b < 0 ? b + 5760 : b >= 5760 ? b - 5760 : b);
      }
      if (q.bay >= 0)
        q.deg = q.bay, q.along = false;
    }
    // along the road, or turning off it. v1.8-test23 (the driver: a car ahead that turned slid sideways: it was held in its lane, its picture
    // straight, until 40 degrees and 0.3 s). v1.8-test24 (the driver): in its lane it is not turned, a lane change neither; at a junction at
    // once. Away from one only what clearly leaves the road (45 degrees for 0.3 s: into a yard). Without the map as in test23
    const int d = cqTurn((q.deg >> 4) - rd), ad = d < 0 ? -d : d, off = ad > 90 ? 180 - ad : ad;
    const int go1 = cross == 1 ? (fast > 1024 ? 14 : 18) : cross == 0 ? 45 : fast > 1024 ? 20 : 26, t1 = cross == 1 ? 40 : cross == 0 ? 300 : 120;
    const int back = cross == 1 ? 8 : cross == 0 ? 25 : 12, t0 = cross == 0 ? 150 : 400;
    if ((!road || !g_dvRoad) && q.sure)  // no road drawn: each by its own way and place
      q.along = false, q.turn = 0;
    else if (q.along ? off > go1 : off < back) {
      if (!q.turn)
        q.turn = now ? now : 1;
      else if ((int)(now - q.turn) > (q.along ? t1 : t0) || !q.on)
        q.along = !q.along, q.turn = 0;
    } else
      q.turn = 0;
    const bool in = g_dvRoad && q.along && l >= -3 && l <= 3;
    // in its lane's middle; another lane only after 0.4 s well in it, then over to it in 0.8 s
    if (l != q.lane) {
      const int o = tx - rx - g_laneC - l * w;
      if (o > w / 3 || o < -(w / 3))
        q.off = 0;
      else if (!q.off)
        q.off = now ? now : 1;
      else if ((int)(now - q.off) > 400)
        q.lane = l, q.off = 0;
    } else
      q.off = 0;
    // v1.8-test24: over to the next lane as a car goes: softly off, softly there (about 1 s)
    int e = q.lane * 4096 - q.l16;
    if (e || q.lv) {
      for (int t = dt; t > 0; t -= 20) {
        const int h = t > 20 ? 20 : t;
        q.lv += ((q.lane * 4096 - q.l16) * 30 - q.lv * 11) * h / 1000;
        q.l16 += q.lv * h / 1000;
      }
      e = q.lane * 4096 - q.l16;
      if (e < 40 && e > -40 && q.lv < 200 && q.lv > -200)
        q.l16 = q.lane * 4096, q.lv = 0, e = 0;
      q.l4 = q.l16 >> 4;
    }
    if (!q.on)
      q.l4 = q.lane * 256, q.l16 = q.lane * 4096, q.lv = 0, q.f = in ? 0 : 256;
    const int fe = (in ? 0 : 256) - q.f, fs = dt * 256 / 900 + 1;  // from its lane to its own place in 0.9 s, softly begun and ended
    q.f += fe > fs ? fs : fe < -fs ? -fs : fe;
    const int fk = q.f * q.f * (768 - 2 * q.f) >> 16;
    if (e || fe || fast > 100 || (q.a > 0 && q.a < 256))
      go = true;
    if (q.on && k < 16) {
      const int lx = g_dvLat + (q.l16 * lw >> 12), x = lx + ((q.x - rx - lx) * fk >> 8);
      const int face = q.along ? ((ad > 90 ? 180 : 0) + rd + 720) % 360 : (q.deg >> 4) % 360;
      {  // our way turns off or bends before it: more and more by its real place
        const int ar = rd < 0 ? -rd : rd, w = !g_dvMap || !g_mpOn ? 0 : !road ? 256 : ar <= 4 ? 0 : ar >= 12 ? 256 : (ar - 4) * 256 / (12 - 4), st = dt * 3 / 5 + 1;
        q.fr = !q.tOn ? w : w > q.fr + st ? q.fr + st : w < q.fr - st ? q.fr - st : w;
      }
      const bool real = q.fr > 16;
      const bool own1 = cqCrab(q, q.x, face, own, yaw, dt, told, now);
      const int turned = g_dvMap && g_mpOn ? cqDeg(g_mpCs, -g_mpSn) : 0;
      DvObj o = { x, q.z, 99, ((own1 ? q.fd >> 4 : real ? face : q.deg >> 4) + turned) % 360, q.a, i };
      if (!own1 && !real && q.along)
        o.k = 50, o.deg = ad > 90 ? 180 : 0;
      o.px = q.x, o.pz = q.z, o.fr = q.fr;
      const int gx = q.wvx / 16, gz = q.wvz / 16;
      const bool goes = q.tOn && (int)(now - q.tOn) > 300 && (gx > 600 || gx < -600 || gz > 600 || gz < -600);
      const int go2 = goes ? cqDeg(gz, -gx) : own1 ? q.fd >> 4 : q.deg >> 4;
      if (!q.fr)
        q.mine = q.along && q.lane == 0, q.hold = 0, q.rk = 0, q.lc = kNoLane;
      else if (!q.mine && !q.tSd && now - g_cqMine < 5000 && now - g_cqTurnT < 1500 && !(told && q.cls == 0) && (g_cqMineI == i || g_cqMineI < 0 || now - g_cqMine > 200))
        q.mine = true;
      if (q.fr && q.mine) {
        int ex = 0, ez = 0, wd = 0;
        const int st = dt * 3 / 5 + 1;
        if (!(told && q.cls == 0 && own > 700) && cqOnWay(q.x, q.z, goes ? go2 : -1, q.hold > 100, ex, ez, wd))
          q.hold = !q.tSd ? 256 : q.hold + st > 256 ? 256 : q.hold + st, q.hx = ex, q.hz = ez, q.hd = (wd + 360) % 360;
        else
          q.hold = q.hold > st ? q.hold - st : 0;
        if (q.hold > 100)
          q.tHold = g_cqMine = now ? now : 1, g_cqMineI = i;
        o.px += q.hx * q.hold >> 8, o.pz += q.hz * q.hold >> 8;
      }
      if (q.fr) {
        int ex = 0, ez = 0, wd = 0;
        const int st = dt * 3 / 5 + 1;
        if (cqOnRoad(q.x, q.z, go2, dt, q.lc, ex, ez, wd))
          q.rk = !q.tSd ? 256 : q.rk + st > 256 ? 256 : q.rk + st, q.rx = ex, q.rz = ez, q.rw = wd;
        else {
          q.rk = q.rk > st ? q.rk - st : 0;
          if (!q.rk)
            q.lc = kNoLane;
        }
        o.px += (q.rx * q.rk >> 8) * (256 - q.hold) >> 8, o.pz += (q.rz * q.rk >> 8) * (256 - q.hold) >> 8;
      }
      {  // the picture never jumps from one source of its way to another: 250 degrees a second at most, over 120 at once
        const int to = q.hold > 100 ? q.hd : q.rk > 100 ? q.rw : own1 ? q.fd >> 4 : real && goes && q.along ? (face + cqTurn(go2 - face) * q.fr / 256 + 720) % 360 : real || q.along ? face : (q.deg >> 4) % 360, e1 = cqTurn(to - (q.sd >> 4) % 360) * 16, lim = dt * 4;
        q.sd = q.tSd != 0 && (int)(now - q.tSd) < 300 && q.fr && e1 < 1920 && e1 > -1920 ? q.sd + (e1 > lim ? lim : e1 < -lim ? -lim : e1) : to * 16;
        q.sd = q.sd < 0 ? q.sd + 5760 : q.sd >= 5760 ? q.sd - 5760 : q.sd, q.tSd = now ? now : 1;
        if (o.k == 99)
          o.deg = ((q.sd >> 4) + turned) % 360;
      }
      if (!q.fr && q.tHold) {  // our way is straight again: on in our lane, as it was; after two seconds by what the camera tells
        if (now - q.tHold < 2000) {
          q.along = true, q.turn = 0, q.lane = 0, q.l16 = q.l4 = q.lv = 0, q.f = 0, q.off = 0, q.cr = q.rel = false, q.tCr = 0;
          o.k = 50, o.deg = 0, o.x = g_dvLat, g_cqMine = now, g_cqMineI = i;
        } else
          q.tHold = 0;
      }
      g_dvObj[k++] = o;
    }
  }
  // two in one place: one vehicle seen twice. The one seen now before the one only carried on, then the one known longer; the other fades away and
  // comes back only when it has been on its own for half a second (until v1.8-test31 the nearer stayed: they took turns)
  for (int i = 0; i < k; i++)
    for (int j = i + 1; j < k; j++) {
      const DvObj &p = g_dvObj[i], &q = g_dvObj[j];
      CqCar &a = g_cqCar[p.id], &b = g_cqCar[q.id];
      const int dx = p.x > q.x ? p.x - q.x : q.x - p.x, dz = p.z > q.z ? p.z - q.z : q.z - p.z;
      const bool ga = now - a.seen >= 450, gb = now - b.seen >= 450;
      const bool row = (a.st && ga) || (b.st && gb) || (g_dvPark && a.tMate && b.tMate);  // test37: parked ones side by side are no doubles
      if (dx >= (row ? 330 : 490) || dz >= (row ? 400 : ga != gb ? 2800 : 1400))
        continue;
      CqCar &l = ga != gb ? (ga ? a : b) : a.n != b.n ? (a.n < b.n ? a : b) : p.z > q.z ? a : b;
      l.dup = now ? now : 1;
    }
  for (int i = 0; i < k; i++) {
    CqCar &q = g_cqCar[g_dvObj[i].id];
    const bool two = q.dup && (int)(now - q.dup) < 500;
    if (two && q.n && now - q.seen >= 450)
      q.id = 0xffff;  // only carried on: gone
    q.hid += two ? dt * 2 : -dt, q.hid = q.hid < 0 ? 0 : q.hid > 256 ? 256 : q.hid;
    if (q.hid && q.hid < 256)
      go = true;
    if (q.hid)
      g_dvObj[i].a = g_dvObj[i].a * (256 - q.hid) >> 8;
  }
  for (int i = 0; i < k; i++)
    if (g_dvObj[i].a <= 0) {
      for (int n = i; n < k - 1; n++)
        g_dvObj[n] = g_dvObj[n + 1];
      k--, i--;
    }
  g_dvObjN = k;
  if (go)
    g_fastUntil = now + 300;
  if (k > g_cqShown)
    g_cqShown = k;
}
void cqClear() {  // no more lists: they fade (cqShow) unless the view goes
  g_cqMetaT = g_cqClsT = g_cqVelT = 0;
}
#ifndef NEXTHUD_SIM
void cqSend(u32 ttl) {
  alignas(8) static const u8 kTo[4] = { 160, 48, 199, 93 };
  alignas(8) static u8 p[16 + 8 + 16 + 4 + 12];
  memset(p, 0, sizeof p);
  put16(p, 0xffff), put16(p + 2, 0x8100), put32(p + 4, sizeof p - 8), put16(p + 10, g_cqSess++);
  p[12] = p[13] = 1, p[14] = 2, p[16] = 0xc0;
  put32(p + 20, 16);
  u8 *e = p + 24;
  e[0] = 6, e[3] = 0x10;
  put16(e + 4, 0xd007), put16(e + 6, 1), put16(e + 14, 1);
  e[8] = 1, e[11] = (u8)ttl;
  u8 *o = p + 40;
  put32(o, 12), put16(o + 4, 9), o[6] = 4;
  memcpy(o + 8, g_ss.endpointIp, 4);
  o[13] = 17, put16(o + 14, g_cqPort);
  Addr d;
  d.set(kTo, 30490);
  g_ss.s.sendto_(g_cqFd, p, sizeof p, 0, &d, sizeof d);
}
void cqEnd(const char *why, u32 now) {
  cqSend(0);
  close(g_cqFd);
  g_cqFd = -1, g_cqState = 2;
  cqClear();
  alignas(8) char m[260];
  snprintf(m, sizeof m, "CAMQ ended (%s) after %u ms: %u messages, %d vehicles at most; the lanes: %u, longest gap %u ms; its kinds fit %d, not %d", why, now - g_cqT0, g_cqMsgs, g_cqShown, g_cqLanes, g_cqGapMax,
           g_clsYes, g_clsNo);
  logLine(m);
}
bool cqBegin(u32 now) {
  g_cqState = 2;
  if (!g_ss.s.ok || !g_ss.endpointIp[0])
    return false;
  Addr a;
  a.set(g_ss.endpointIp, 0);
  g_cqFd = g_ss.s.socket_(kAfInet, kSockDgram, 0);
  if (g_cqFd < 0) {
    g_cqFail++, logLine("CAMQ not begun: no socket");
    return false;
  }
  const int bd = g_ss.s.bind_(g_cqFd, &a, sizeof a);
  alignas(8) unsigned l = sizeof a;
  if (bd < 0 || g_ss.s.getsockname_(g_cqFd, &a, &l) < 0 || !(g_cqPort = (u16)(a.port[0] << 8 | a.port[1]))) {
    close(g_cqFd), g_cqFd = -1;
    g_cqFail++, logLine("CAMQ not begun: no port");
    return false;
  }
  g_cqState = 1, g_cqT0 = g_cqLast = now, g_cqSent = 0, g_cqMsgs = 0, g_cqShown = 0, g_cqLanes = 0, g_cqGapMax = 0, g_cqLaneT = g_laneT;
  cqClear();
  alignas(8) char m[96];
  snprintf(m, sizeof m, "CAMQ in %c at %d km/h%s: the camera's vehicles asked for", g_gear, g_carSpeed, g_cqRun == 1 ? g_carSpeed ? " (driving)" : "" : "");
  logLine(m);
  return true;
}
#endif
alignas(8) u32 g_cqAlive = 0;  // the HMI's last engine speed
bool cqStanding(u32 now) {
  alignas(8) static int rn = -1;
  if (g_rpmN != rn)
    rn = g_rpmN, g_cqAlive = now;
  const bool gear = g_gear == 'P' || g_gear == 'D' || (g_gear >= '1' && g_gear <= '8');
  return gear && g_carSpeed == 0 && (now - g_cqAlive < 1500 || g_rpm == 0) &&  // the engine's automatic stop: no new values, nothing moves
          !(g_st.lat && g_st.speed > 20);
}
void camAsk(u32 now) {  // every turn of the loop while the HUD is ours
#ifndef NEXTHUD_SIM
  if (g_cqNote && (int)(now - g_cqNote) > g_cqNoteMs) {
    alignas(8) char t[80];
    if (readNote(t, sizeof t) && startsWith(t, "주변 차량"))
      unlink("/dev/shmem/nexthud.note");
    g_cqNote = 0;
  }
  const bool still = cqStanding(now);
  alignas(8) char q[96];
  {  // the menu's switch
    alignas(8) static u32 look = 0;
    if (now - look >= 500) {
      look = now;
      const bool want = readFile("/dev/shmem/nexthud.camrun", q, sizeof q) > 0;
      if (want != (g_cqRun == 1)) {
        g_cqRun = want ? 1 : 0;
        if (want)
          cqSay(g_us ? "주변 차량 보기 켜짐|50mph 이하 · 시험 중\n" : "주변 차량 보기 켜짐|80km/h 이하 · 시험 중\n", now, startsWith(q, "auto") ? 1800 : 3000);
        else {
          if (g_cqState == 1)
            cqEnd("switched off", now);
          for (CqCar &c : g_cqCar)
            c.id = 0xffff;  // they fade at once
          g_cqState = 0;
          cqSay("주변 차량 보기 꺼짐|\n", now);
        }
        logLine(want ? "CAMQ the vehicles around: on" : "CAMQ the vehicles around: off");
      }
    }
  }
  if (g_cqRun != 1) {
    cqShow(now);
    return;
  }
  const int gps = g_st.lat && g_st.speed >= 0 ? g_st.speed / 10 : 0;
  const bool base = g_cyT && (int)(now - g_cyT) < 3000;  // v2.0.2-test58: the camera itself is there, whatever its lanes do
  const bool run = !g_cqDone && (base || (g_laneT && (int)(now - g_laneT) < (g_cqState == 1 ? 6000 : 1500))) && now - g_cqAlive < 1500 && g_carSpeed >= 0 && g_carSpeed <= kCqMaxV && gps <= kCqMaxV + 3 && g_gear != 'R' && g_gear != '-';
  const bool may = still || run;
  if (g_cqState != 1) {
    if (!may) {
      g_cqStill = 0;
      if (g_cqFail < 3 && g_cqAll < kCqAllMs)
        g_cqState = 0;
      cqShow(now);
      return;
    }
    cqShow(now);
    if (g_cqState == 2 && !(run && g_cqFail < 3 && now - g_cqLast > 3000 && g_cqAll < kCqAllMs))
      return;
    if (!g_cqStill)
      g_cqStill = now ? now : 1;
    if ((int)(now - g_cqStill) < 1000)
      return;
    if (readFile("/dev/shmem/nexthud.up", q, sizeof q) <= 0) {
      g_cqStill = now ? now : 1;
      return;
    }
    if (!cqBegin(now))
      return;
  }
  if (g_carSpeed > 0 && !base && (g_cyT || g_laneT) && (int)(now - (g_cyT ? g_cyT : g_laneT)) > 5000) {
    alignas(8) static int gaps = 0;
    g_cqDone = ++gaps >= 3;
    cqEnd(g_cqDone ? "the camera's messages stopped for the third time: the driving part is over" : "the camera's messages stopped while driving: a pause", now);
    if (g_cqDone)
      cqSay("주변 차량 주행 표시 중단|멈췄을 때만 보입니다\n", now, 4000);
    return;
  }
  if (g_cwOff) {  // v1.8-test30: the camera's own pace is not what it was: nothing asked any more until the next start
    g_cqDone = true, g_cqAll = kCqAllMs + 1;
    cqEnd("the camera's own pace changed: over for this start", now);
    cqSay("주변 차량 보기 중단|카메라 신호 간격이 달라졌습니다\n", now, 4000);
    return;
  }
  if (!may) {  // before anything else
    cqEnd(g_carSpeed > kCqMaxV ? "too fast" : g_carSpeed != 0 ? "the car moves" : "no longer surely standing", now);
    return;
  }
  // the camera's own work: its lane messages, four a second
  if (g_laneT != g_cqLaneT) {
    const u32 gap = g_laneT - g_cqLaneT;
    if (g_cqLanes++ && gap > g_cqGapMax)
      g_cqGapMax = gap;
    g_cqLaneT = g_laneT;
  }
  alignas(8) static u8 b[1600];
  for (int i = 0; i < 300; i++) {
    const long n = g_ss.s.recv_(g_cqFd, b, sizeof b, kMsgDontwait);
    if (n < 16)
      break;
    if (get32(b) >> 16 == 0xd007)
      g_cqLast = now, g_cqMsgs++;
    cqTake(b, (u32)n, now);
  }
  cqShow(now);
  if ((int)(now - g_cqLast) > 6000) {
    g_cqFail++;
    cqEnd("nothing came for 6 s", now);
    return;
  }
  alignas(8) static u32 tick = 0;
  if (now - tick < 1000) {
    g_cqAll += now - tick;
    if (g_carSpeed > 0)
      g_cqRunMs += now - tick;
  }
  tick = now;
  if (g_cqRunMs > kCqRunMax && !g_cqDone) {
    g_cqDone = true;
    cqSay("주변 차량 주행 표시 끝|멈췄을 때만 보입니다\n", now, 4000);
    if (!still) {
      cqEnd("30 minutes of driving", now);
      return;
    }
  }
  if (g_cqAll > kCqAllMs) {
    cqEnd("60 minutes in all", now);
    return;
  }
  if (!g_cqSent || (int)(now - g_cqSent) >= 2000)
    g_cqSent = now ? now : 1, cqSend(3);
#else
  alignas(8) static char f[65536];
  alignas(8) static int seq = -1;
  const int n = readFile("/dev/shmem/nexthud.camraw", f, sizeof f);
  if (n >= 4) {  // the simulator's: a number, then (length, message)
    const u8 *b = (const u8 *)f;
    const int q = (int)get32(b);
    g_simCam = true;
    if (q != seq)
      for (int o = 4; o + 4 <= n;) {
        const int l = (int)get32(b + o);
        if (l < 16 || o + 4 + l > n)
          break;
        cqTake(b + o + 4, (u32)l, now), o += 4 + l;
      }
    seq = q;
    cqShow(now);
  }
#endif
}
