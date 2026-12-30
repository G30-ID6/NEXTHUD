// v1.8-test19: the vehicles ahead from the front camera (160.48.199.93), service d007: a list of up to 16, 16 times a second (logs and a photo
// of 2026-12-27). The camera belongs to the emergency braking, so: one service, one event group, TTL 3 s, renewed every 2 s, ended by TTL 0,
// nothing else ever sent to it, no diagnosis. v1.8-test22 (the driver): only while "the vehicles around" is on in the menu (nexthud.camrun, in
// the memory: off again at every start); off: at once ended, none drawn. On: STANDING in P or D (1 s of 0 km/h, the GPS says so too, the HMI's
// values alive: the engine speed's count goes on), given up the moment one of them ends; and, as a test for an empty place, while the car
// moves: up to 50 km/h, 10 minutes in all, and only while the camera's own lane messages come (nexthudplace.h). v1.8-test26: 5 s without them, not
// 1.2: our listener itself misses up to 4 s of them (138 times over 1.2 s in the 2026-12-27 drive, all of the camera's messages at once and nothing
// asked): it ended the driving part within the first seconds, for the whole start. Now a pause until they come again; the third time: the end. Not for public roads: nothing yet shows that the braking is as good with it.
const int kCqMaxV = 80;  // v1.8-test32 (the driver; 50 until now): the camera's own pace the same asked and not (CAMW, nexthudplace.h), watched on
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
  short mate, bay;   // v2.0.2: the one that stands beside it as in bays (nexthudpark.h), the way its bay goes x 16 (-1 not known), and when seen so last
  u32 tMate;
  bool on, sure, along, past;  // sure: its way known from its movement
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
      if (m[0] != 2 || z == 0x7fffffff || y == 0x7fffffff || z < 256)
        continue;
      if (g_cqClsT == stamp) {  // the first five: cars and lorries as far as known; not a person drawn as a car
        const u8 *k = g_cqCls + 35 + i * 10;
        if (k[0] + k[1] + k[2] + k[3] + k[4] < 30)
          continue;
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
          if (!there && dx < 435 && dx > -435 && dz < 1800 && dz > -1800 && e < best)
            best = e, t = &q;
        }
        if (t)
          t->id = m[5], t->px = mx, t->pz = z, t->seen = now, t->past = false;
      }
      if (!t) {
        t = old;
        memset(t, 0, sizeof *t);
        t->cls = 255, t->mate = t->bay = -1;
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
      t->seen = now;
      if (t->n < 200)
        t->n++;
      if (t->n >= 6 && !t->on) {  // six lists, 0.4 s: not the ones that come and go
        // v1.8-test29 (the driver: "a car comes turning"): and only once its direction has held for 0.25 s (0.8 s at most): not turned into it while seen
        if (!t->tCand)
          t->tCand = now ? now : 1;
        const bool moves = t->sure;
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
  for (int i = 0; i < 24; i++) {
    CqCar &q = g_cqCar[i];
    if (!q.n)
      continue;
    const int age = (int)(now - q.seen);
    // v1.8-test26 (the driver: nothing beside and behind us): one in the next lane that falls back out of the camera's sight (it sees 26 degrees
    // to either side: beside us from about 7 m ahead) goes on past us to 7 m behind by the speed it had, at most 4 s: not seen any more
    if (age < 450)
      q.gv = q.vz + own;
    const bool pass = age >= 450 && age < 4000 && q.on && q.along && (q.lane == 1 || q.lane == -1) && q.pz < 3600 && q.gv < own - 60 && q.z > -1850 && !(dvSideOn(q.lane > 0) && q.z < 0);
    if (pass) {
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
    const bool gone = (age > 450 && !pass) || q.id == 0xffff;
    if (gone || q.on)
      q.a += gone ? -dt : q.a < 256 ? dt : 0, q.a = q.a > 256 ? 256 : q.a;
    if (gone && q.a <= 0) {
      q.n = 0, q.on = false;
      continue;
    }
    const int lim = pass ? 4000 : 900, late = age < 0 ? 0 : age > lim ? lim : age;  // v1.8-test24: out of the camera's sight: on as it went while it fades
    const int rvx = q.vx - (q.pz * yaw >> 10), rvz = q.vz + (q.px * yaw >> 10);  // as it comes against us, our own turning in it
    const int tx = q.px + rvx * late / 1000, tz = pass ? q.z + q.vz * (dt > 200 ? 200 : dt) / 1000 : q.pz + rvz * late / 1000;
    const int c = dt > 200 ? 200 : dt;
    if (!q.on) {
      q.x = tx, q.z = tz;
      q.ho = 0;
    } else {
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
      const int sx = age < lim ? rvx * dt / 1000 : 0, sz = age < lim ? rvz * dt / 1000 : 0;
      q.x += sx + (tx - q.x - sx) * c / 260, q.z += sz + (tz - q.z - sz) * c / 260;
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
      const bool dirT = told && (q.cls == 4 || q.cls == 5 || (q.cls == 0 && q.sure));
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
          const bool flip = q.tFlip && (int)(now - q.tFlip) > 400;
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
    if (g_dvPark && q.tMate && (!q.sure || (q.cls == 0 && fast < 700))) {  // v2.0.2: in a bay: across the two, away from us, both the same way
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
      g_dvObj[k++] = DvObj{ x, q.z, q.along ? 50 : 99, q.along ? (ad > 90 ? 180 : 0) : g_dvMap && g_mpOn ? ((q.deg >> 4) + cqDeg(g_mpCs, -g_mpSn)) % 360 : q.deg >> 4, q.a, i };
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
      if (dx >= 490 || dz >= (ga != gb ? 2800 : 1400))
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
          cqSay(g_us ? "주변 차량 보기 켜짐|50mph 이하 · 시험 중\n" : "주변 차량 보기 켜짐|80km/h 이하 · 시험 중\n", now);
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
  const bool run = !g_cqDone && g_laneT && (int)(now - g_laneT) < (g_cqState == 1 ? 6000 : 1500) && now - g_cqAlive < 1500 && g_carSpeed >= 0 && g_carSpeed <= kCqMaxV && gps <= kCqMaxV + 3 && g_gear != 'R' && g_gear != '-';
  const bool may = still || run;
  if (g_cqState != 1) {
    if (!may) {
      g_cqStill = 0;
      if (g_cqFail < 3 && g_cqAll < 1200000)  // 20 minutes in all a start
        g_cqState = 0;
      cqShow(now);
      return;
    }
    cqShow(now);
    if (g_cqState == 2 && !(run && g_cqFail < 3 && now - g_cqLast > 3000 && g_cqAll < 1200000))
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
  if (g_carSpeed > 0 && g_laneT && (int)(now - g_laneT) > 5000) {
    alignas(8) static int gaps = 0;
    g_cqDone = ++gaps >= 3;
    cqEnd(g_cqDone ? "the camera's lanes stopped for the third time: the driving part is over" : "the camera's lanes stopped while driving: a pause", now);
    if (g_cqDone)
      cqSay("주변 차량 주행 표시 중단|멈췄을 때만 보입니다\n", now, 4000);
    return;
  }
  if (g_cwOff) {  // v1.8-test30: the camera's own pace is not what it was: nothing asked any more until the next start
    g_cqDone = true, g_cqAll = 1200001;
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
  if (g_cqRunMs > 600000 && !g_cqDone) {
    g_cqDone = true;
    cqSay("주변 차량 주행 표시 끝|멈췄을 때만 보입니다\n", now, 4000);
    if (!still) {
      cqEnd("10 minutes of driving", now);
      return;
    }
  }
  if (g_cqAll > 1200000) {
    cqEnd("20 minutes in all", now);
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
