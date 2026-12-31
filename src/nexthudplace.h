// v1.8-test19: where in its lane the car is, from the camera's own lane messages (service d024, 4 times a second to the head unit all the time:
// boot.sh's tcpdump keeps them in /dev/shmem/nexthud.lane, listening only: nothing is asked of the camera), and what kind of place it is
// when the GPS is gone: a tunnel or a car park.
int fx256(u32 f) {  // a float's bits in 1/256, integers only; out of +-250: 0x7fffffff
  const int ex = (int)(f >> 23 & 255), e = ex - 127 + 8 - 23;
  const u32 m = (f & 0x7fffff) | 0x800000;
  if (!(f & 0x7fffffff))
    return 0;
  if (e > -8 || ex == 255)
    return 0x7fffffff;
  const int v = e < -31 ? 0 : (int)(m >> -e);
  return f >> 31 ? -v : v;
}
alignas(8) u32 g_laneT = 0, g_laneAt = 0;  // the last new message; how many are in the file
alignas(8) int g_lkMid = 0, g_lkOut = 0;  // the camera: the road's middle at our left (kinds 3, 9, 11), a further line at our right: 256 a message, an eighth less
alignas(8) int g_laneRaw = 0;              // the lane's middle to our right, as told
const u32 kLaneRec = 416;                  // a record: 16 of the file's, 400 of the packet's
// v1.8-test20: the lines' kinds beside us (2 a dashed one: a lane beyond it; 1, 3, 9, 11 .. not) told for about 2 s, and the lines crossed
alignas(8) int g_lkDash[2], g_lkFull[2];   // left, right: 256 a message, an eighth less each time
alignas(8) int g_lnOver = 0;               // lines crossed since the last look: + to the right
// v1.8-test32: which lane, as two sums over the camera's messages, a 24th less with each: g_ev1 + the first lane (the road's yellow middle at our
// left), - a lane at our left; g_evR + a lane at our right, - none. The lines' kinds alone are often wrong (the yellow told as dashed); the
// length of a dash is only told right for real dashes: at our right 1.7 m or more in 80 of 100 messages in the first lane, 13 in the last one
// (2026-12-27, 11:11 .. 11:22: right in 94 of 100, by the rules of test31 84)
alignas(8) int g_ev1 = 0, g_evR = 0, g_lnRaw[6];  // g_lnRaw: the last message's kinds, places (cm), dashes (cm); kind -1: no line
// v1.8-test34: a road the map gives one lane our way (or says nothing of), white lines at our left for 10 s and more, some of them real dashes, never
// the road's middle: there is a lane at our left: two (2026-12-27 11:14 .. 11:17: 2 km of it)
alignas(8) int g_whiteN = 0, g_whiteD = 0;
alignas(8) int g_vhOn = 0, g_vhL = 0, g_vhR = 0;  // v2.0-test21: the nearest lane against us, the farthest with us at our left, right (from ours)
alignas(8) u32 g_vhOnT = 0, g_vhLT = 0, g_vhRT = 0;
alignas(8) u32 g_seenR = 0, g_seenL = 0, g_seenOn = 0;  // a vehicle beside: our way in the right lane, in the left one; against us in the left one
// v2.0-test21 (after "Ego-lane estimation by modeling lanes and sensor failures", arXiv 2002.01913, and "Probabilistic framework for ego-lane
// determination", hal-03049401; written anew): how likely each lane is, of 65536. The sums above decided by a limit alone, of three lanes and more
// only the outer ones well. Now every sign makes the lanes it fits likelier and the others less, a line crossed moves all of them over, and a
// little of each always stays (the camera may be wrong for a while). The weights are the sums' own: 100 of them make one lane 20 times likelier
alignas(8) int g_lnNew = -1;  // the lane it says
alignas(8) int g_lnP[6] = { 65536, 0, 0, 0, 0, 0 }, g_lnPn = 0;
int lnExp(int x) {  // e to the x * 0.03, x 256: -160 .. 160
  x = x > 160 ? 160 : x < -160 ? -160 : x;
  const int q = x * 11 + 2560, n = (q >> 8) - 10, f = q & 255, v = 256 + (f * 177 >> 8) + (f * f * 79 >> 16);
  return n >= 0 ? v << n : v >> -n;
}
void lnNorm() {
  u32 s = 0;
  for (int i = 0; i < g_lnPn; i++)
    s += (u32)g_lnP[i];
  if (s < 16) {
    for (int i = 0; i < g_lnPn; i++)
      g_lnP[i] = (int)hud::udiv(65536u, (u32)g_lnPn);
    return;
  }
  int sh = 0;
  while (s >> sh >= 65536)
    sh++;
  const u32 k = hud::udiv(0xffffffffu, s >> sh) >> 2;  // 65536 / s, x 16384
  for (int i = 0; i < g_lnPn; i++) {
    const u32 v = s >= 32768 ? ((u32)g_lnP[i] >> sh) * k >> 14 : hud::udiv((u32)g_lnP[i] * 65536u, s);
    g_lnP[i] = v < 40 ? 40 : v > 65535 ? 65535 : (int)v;
  }
}
void lnMix(int k) {  // k of 256 of it spread over all the lanes: less sure
  const int e = g_lnPn > 0 ? (int)hud::udiv((u32)(65536 >> 8) * (u32)k, (u32)g_lnPn) : 0;
  for (int i = 0; i < g_lnPn; i++)
    g_lnP[i] = (g_lnP[i] * (256 - k) >> 8) + e;
}
void lnSay(const int *w) {  // w: for each lane, how much likelier (the sums' weights)
  if (g_lnPn < 2)
    return;
  for (int i = 0; i < g_lnPn; i++)
    g_lnP[i] = (g_lnP[i] >> 4) * lnExp(w[i]) >> 4;  // e to the 4.8 at most: 31000 x 4096
  lnNorm();
}
void lnMove(int over) {  // a line crossed: nine of ten that it was one
  int o[6];
  for (int i = 0; i < g_lnPn; i++) {
    const int f = i - over;
    o[i] = (f >= 0 && f < g_lnPn ? g_lnP[f] * 230 >> 8 : 0) + (g_lnP[i] * 26 >> 8);
  }
  for (int i = 0; i < g_lnPn; i++)
    g_lnP[i] = o[i];
  lnNorm();
}
void lnCount(int n, bool anew) {  // another number of lanes: the new ones at the left (a turning lane) or at the right, as likely; anew: another road
  if (n < 2 || n > 6) {
    g_lnPn = 0;
    return;
  }
  if (anew || g_lnPn < 2) {
    g_lnPn = n, g_lnP[0] = 0, g_lnNew = -1;
    const int each = (int)hud::udiv(19660u, (u32)(n - 1));
    for (int i = 0; i < n; i++)
      g_lnP[i] = i == n - 1 ? 45876 : each;  // most drive in the right one: 0.7
    return;
  }
  if (n == g_lnPn)
    return;
  int o[6];
  const int d = n - g_lnPn;
  for (int i = 0; i < n; i++)
    o[i] = (i < g_lnPn ? g_lnP[i] * 64 >> 8 : 0) + (i - d >= 0 && i - d < g_lnPn ? g_lnP[i - d] * 192 >> 8 : 0);  // mostly at the left
  g_lnPn = n;
  for (int i = 0; i < n; i++)
    g_lnP[i] = o[i];
  lnMix(40), lnNorm();
}
void lnSides(int a, int b) {  // a: + no lane at our left, - one; b: + a lane at our right, - none
  if (g_lnPn < 2 || (!a && !b) || (g_carSpeed == 0 && g_lnNo >= 0))
    return;
  int w[6];
  for (int i = 0; i < g_lnPn; i++)
    w[i] = (i == 0 ? a : 0) + (i < g_lnPn - 1 ? b : 0);
  lnSay(w);
}
// learnt from 979 of the camera's messages on roads of 2 .. 4 lanes (2026-12-27, 10:00 .. 10:10 and 11:10 .. 11:23) by expectation maximisation: how much
// likelier each kind of line is without a lane on that side than with one, a fifth of it (four a second say nearly the same), four tenths of the first guess kept in it. Learnt from
// one drive and tried on the other (the 92 of 100 first seen came from a reference made the same way: not to be trusted; tools: em.py, grid.py of the chat, not in here). By hand it was 100, -17,
// -5 at the left, 18, -20 at the right: a dashed line at our left says next to nothing (the yellow one is told as one too), none dashed at our right less
// than thought, a full one at our left: a lane beyond it. A yellow one at our right is the road's edge
// (his films: no lane beyond it)
int lnKind(int k, bool real) { return k < 0 ? 0 : k == 9 || k == 11 || k == 3 ? 1 : real ? 2 : k == 1 ? 3 : 4; }
alignas(8) const int kLnL[5] = { 0, 25, -4, 1, -6 }, kLnR[5] = { -4, -12, 16, -2, -8 };
void laneEv(int a, int b) {
  if (g_carSpeed == 0 && g_lnNo >= 0)
    return;  // v2.0: standing, the lines say nothing new
  a += g_ev1, b += g_evR;
  g_ev1 = a > 600 ? 600 : a < -600 ? -600 : a, g_evR = b > 600 ? 600 : b < -600 ? -600 : b;
}
alignas(8) int g_lnGo = 0, g_lnSlide = 0;  // v1.8-test31: the last line crossed: 1 to the right, -1 to the left; the vehicles' lanes still to move over
alignas(8) u32 g_lnGoT = 0;
alignas(8) bool g_lnMoved = false;         // the map's lane went with it
// v1.8-test34 (two films of 2026-12-27, 16:59:20 and 17:02:19): the lane changed inside a junction, where there are no lines: not noticed, a minute in
// the wrong lane. How far the car goes across the road is carried on by its heading against the map's road (at 17:02:22 3.7 m to the right, in the
// junction after it 2.2 m to the left, as filmed); its steady error is learned while the lines are seen. When they are seen again: where our
// lane's middle should be now; a lane's width beside it: that many lanes over
alignas(8) int g_ldGo = 0, g_ldBias = 0, g_ldC = 0, g_ldPend = 0, g_ldPendC = 0, g_ldN = 0;  // across since the last lines (1/256 m); 1/4096 x 16; the middle then
alignas(8) u32 g_ldT = 0, g_ldLost = 0, g_ldPendT = 0;
alignas(8) bool g_ldYel = false;  // the last message's left line: the road's middle
alignas(8) int g_ldRest = 0, g_ldSin = 0x7fff, g_ldInfo[3];  // of the last step: how far off, across by the heading, ms without lines
bool ldSkew(int &sn) {  // the sine of our heading against the road's, to the right +, x 4096
  if (!g_mpOn || g_mpNv < 2 || (!g_stOk && (g_carWay < 0 || g_carWay >= 360)))
    return false;
  int ax, ay, bx, by, lat, k = mpAt(g_mpS), q = k, ux, uy;
  mpPlace(g_mpS + 1024, ax, ay, lat, k), mpPlace(g_mpS - 1024 < g_mpV[0].s ? g_mpV[0].s : g_mpS - 1024, bx, by, lat, q);
  mpUnit(ax - bx, ay - by, ux, uy);
  const int h = g_stOk ? g_st0.h : g_carWay * 16, hx = dvSin(h) * 4, hy = dvSin(h + 1440) * 4;
  sn = (hx * uy - hy * ux) >> 12;
  return ((hx * ux + hy * uy) >> 12) > 3700;  // within 25 degrees
}
void laneDrift(u32 now) {  // every picture
  alignas(8) static u32 was = 0;
  const int dt = was ? (int)(now - was) : 0;
  was = now;
  if (dt <= 0 || dt > 1000)
    return;
  int sn;
  if (g_carSpeed <= 0)
    return;
  if (!ldSkew(sn)) {
    g_ldLost += (u32)dt, g_ldSin = 0x7fff;
    return;
  }
  g_ldSin = sn;
  sn -= g_ldBias >> 4;
  const int a = (g_carSpeed * 71 * sn >> 12) * dt + g_ldRest;  // 1/256 m x 1000
  g_ldGo += a / 1000, g_ldRest = a % 1000;
}
// both lines of our lane seen, its middle m to our right, w wide: 0 still in it, else how many lanes over; pend: perhaps, wait for the next message
int laneStep(int m, int w, u32 now, bool &pend) {
  pend = false;
  const int gap = g_ldT ? (int)(now - g_ldT) : 0x7fffffff;
  int n = 0;
  if (gap < 15000 && (gap < 1500 || g_ldLost < 700) && (gap < 3000 || g_carSpeed < 60)) {
    const int e = m - (g_ldC - g_ldGo), h = w * 9 >> 4;
    n = e > w + h || e < -w - h ? 0 : e > h ? 1 : e < -h ? -1 : 0;  // two lanes at once: something else was seen
    if (!n && gap < 1500 && gap > 150 && g_carSpeed >= 10 && g_ldSin != 0x7fff) {  // the same lane: what the heading said against what the lines say
      const int d = e * 4096 / 71, v = (int)hud::udiv((u32)(d < 0 ? -d : d) * 10u, (u32)g_carSpeed * (u32)(gap / 100 + 1));  // the sine it was wrong by
      const int wrong = d < 0 ? v : -v;  // the middle went less to the left than we thought we went right: we did not
      if (wrong < 700 && wrong > -700)
        g_ldBias -= (wrong * 16) * gap / 12000, g_ldBias = g_ldBias > 6400 ? 6400 : g_ldBias < -6400 ? -6400 : g_ldBias;
    }
    {  // the camera's own change must say it: by the heading alone it was wrong as often as right (2026-12-27 10:00 .. 10:08). That only leans the
       // sums below its way, and after a time without lines what was known before counts little: the lines decide within a second or two
      const int own = m - g_ldC;
      if (gap >= 1500 && own < w / 2 && own > -(w / 2)) {
        n = 0;
        g_ev1 /= 4, g_evR /= 4;
        if (e > w * 3 / 8)
          g_ev1 -= 60, lnSides(-14, 0);
        else if (e < -(w * 3 / 8))
          g_ev1 += 60, lnSides(14, 0);
      }
    }
    if (n > 0 && g_ldYel)  // the road's middle at our left: not in from there
      n = 0;
    if (n) {
      const int d = m - g_ldPendC;
      if (n != g_ldPend || (int)(now - g_ldPendT) > 1500 || d > w / 3 || d < -(w / 3)) {  // seen for the first time: the next one must say so too
        g_ldInfo[0] = e, g_ldInfo[1] = g_ldGo, g_ldInfo[2] = gap;
        g_ldPend = n, g_ldPendT = now ? now : 1, g_ldPendC = m, pend = true;
        return 0;
      }
    }
  }
  if (gap >= 15000 || (gap >= 1500 && g_ldLost >= 700))
    g_ev1 /= 4, g_evR /= 4;
  g_ldPend = 0;
  g_ldC = m, g_ldT = now ? now : 1, g_ldGo = 0, g_ldRest = 0, g_ldLost = 0;
  return n;
}
void laneVals(bool l, bool r, int yl, int yr, u32 now);
alignas(8) u32 g_lnRT = 0;  // when the line at our right was seen last
void laneTake(const u8 *b, u32 now) {      // a packet from its Ethernet head on (400 bytes)
  const u8 *p = b + 42;
  if (get32(p) != 0xd0248001 && get32(p += 4) != 0xd0248001)  // with a VLAN tag
    return;
  const int yl = fx256(get32(p + 61)), yr = fx256(get32(p + 114));  // to the left +
  const bool l = get32(p + 43) > 0x3f000000 && get32(p + 43) < 0x40000000 && yl < 5000 && yl > -5000, r = get32(p + 96) > 0x3f000000 && get32(p + 96) < 0x40000000 && yr < 5000 && yr > -5000;
  g_lkMid -= g_lkMid >> 3, g_lkOut -= g_lkOut >> 3;
  if (l && (p[259] == 9 || p[259] == 11 || p[259] == 3))
    g_lkMid += 256;
  const int yo = fx256(get32(p + 220));
  if (get32(p + 202) > 0x3e800000 && get32(p + 202) < 0x40000000 && yo < -820 && yo > -1536)
    g_lkOut += 256;
  bool real[2];
  for (int s = 0; s < 2; s++) {
    const int q = fx256(get32(p + (s ? 305 : 271)));
    real[s] = p[s ? 293 : 259] == 1 && q >= 435 && q < 2304;  // a dash of 1.7 .. 9 m
  }
  alignas(8) static u32 cnt = 0;
  const u32 c = get32(p + 16);
  const bool fresh = c != cnt;
  if (fresh) {  // each comes twice
    cnt = c;
    for (int s = 0; s < 2; s++) {
      const int d = fx256(get32(p + (s ? 305 : 271)));
      g_lnRaw[s * 3] = (s ? r : l) ? p[s ? 293 : 259] : -1, g_lnRaw[s * 3 + 1] = (s ? yr : yl) * 100 >> 8, g_lnRaw[s * 3 + 2] = d > 25600 ? 0 : d * 100 >> 8;
    }
    g_ev1 -= g_ev1 / 24, g_evR -= g_evR / 24, lnMix(2);
    if (l && (p[259] == 9 || p[259] == 11 || p[259] == 3))
      g_whiteN = g_whiteD = 0;
    else if (l && g_whiteN < 1000)
      g_whiteN++, g_whiteD += real[0];
    // v2.0-test22: the lines beyond ours (149 at the left, its kind at 327; 202 at the right), unused until now: a yellow one just outside our left one (a
    // turning lane's or double line: told as a dash): the road's middle, we are in the first. One a lane's width beyond ours: a lane there. One less than
    // 1.6 m beyond our right one: the edge
    {
      const int ol = fx256(get32(p + 167)), nl = p[327];
      const bool ln = l && (p[259] == 9 || p[259] == 11 || p[259] == 3), oy = nl == 9 || nl == 11 || nl == 3;
      if (get32(p + 149) > 0x3e800000 && get32(p + 149) < 0x40000000 && ol > 256 && ol < 1536 && !ln) {
        const int g = ol - yl;
        if (oy && ol < 900)
          laneEv(100, 0), lnSides(50, 0);
        else if (!oy && l && g > 614 && g < 1075)
          laneEv(-20, 0), lnSides(-20, 0);
      }
      if (r && get32(p + 202) > 0x3e800000 && get32(p + 202) < 0x40000000) {
        const int g = yr - yo;
        if (g > 614 && g < 1075)
          laneEv(0, 20), lnSides(0, 20);
        else if (g > 77 && g < 410)
          laneEv(0, -20), lnSides(0, -20);
      }
    }
    // v2.0-test22: a line more than 2.5 m away is not our lane's (2026-12-27 11:11:19: the road's edge a lane away was told as our right line, while our own
    // was between two dashes: "the last lane", in the first one): it says nothing
    const bool ownL = l && yl < 640, ownR = r && yr > -640;
    if (g_mpHold && (g_mpHold > 0 ? ownL && real[0] : ownR && real[1]) && ++g_mpHoldDash >= 6)  // a lane there: still on the main road
      g_mpHold = 0, logLine("LANE dashes at the main road's side: not on the road beside");
    if (ownL || ownR)
      lnSides(ownL ? kLnL[lnKind(p[259], real[0])] : 0, r && !ownR ? 0 : kLnR[lnKind(r ? p[293] : -1, real[1])]);
    laneEv(!ownL ? 0 : p[259] == 9 || p[259] == 11 || p[259] == 3 ? 100 : real[0] ? -17 : -5, !r ? -4 : !ownR ? 0 : real[1] ? 18 : -20);
  }
  for (int s = 0; s < 2; s++) {
    const int k = p[s ? 293 : 259];
    g_lkDash[s] -= g_lkDash[s] >> 3, g_lkFull[s] -= g_lkFull[s] >> 3;
    if (s ? r : l) {
      // v1.8-test29: 1 dashed, 2 full: read the wrong way round until now (only 1 ever comes with the length of the dashes and the gaps)
      if (k == 1)
        g_lkDash[s] += 256;
      else if (k == 2 || k == 3 || k == 9 || k == 11)
        g_lkFull[s] += 256;
    }
  }
  if (r)
    g_lnRT = now ? now : 1;
  g_ldYel = l && (p[259] == 9 || p[259] == 11 || p[259] == 3);
  if (fresh)
    laneVals(l, r, yl, yr, now);
}
void laneVals(bool l, bool r, int yl, int yr, u32 now) {
  if (l && r && yl - yr > 600 && yl - yr < 1200) {
    const int m = -(yl + yr) / 2;
    bool pend;
    const int go = laneStep(m, yl - yr, now, pend);
    if (pend)
      return;  // the picture waits with it
    if (go) {
      g_lnOver += go, g_lnGo = go, g_lnGoT = now ? now : 1, g_lnMoved = false;
      // v1.8-test31 (the driver: "changing lanes goes the other way"): over the line we are at the far side of the new lane: seen from the old one
      // alone the picture went back across. Without the map: the new lane comes in from the side we go to, its line the one just crossed
      if (!g_dvMap)
        g_dvLat += go * (yl - yr), g_lnSlide += go;
      for (int s = 0; s < 2; s++)
        g_lkDash[s] = g_lkFull[s] = 0;
      g_lkMid = g_lkOut = 0, g_ev1 = g_evR = 0;
    }
  }
  alignas(8) static int miss = 0;
  int w = g_laneW ? g_laneW : 820, c = 0x7fffffff;
  if (l && r && yl > 60 && yr < -60 && yl - yr > 600 && yl - yr < 1200)
    w = yl - yr, c = -(yl + yr) / 2;
  else if (l && !r && yl > 60 && yl < 700)
    c = -(yl - w / 2);
  else if (r && !l && yr < -60 && yr > -700)
    c = -(yr + w / 2);
  if (c > 330 || c < -330) {  // none, or changing lanes
    if (++miss > 6)
      g_laneRaw = 0, g_laneW = 0;
    return;
  }
  miss = 0;
  g_laneW = g_laneW ? g_laneW + (w - g_laneW) / 4 : w, g_laneRaw = c;
}
// v1.8-test30 (the driver: 80 km/h; first to be shown that the camera goes on as before): the camera counts its own lane messages, one in 246.9 ms.
// Told every 30 s (asked: 10 s), asked for the vehicles or not, with the speed: how many it made (those our listener missed counted too), in what time, how
// late the latest came. Listening only. One in 238 .. 242 ms by our clock, asked or not, 0 .. 75 km/h (2026-12-27). Asked and its pace 5 % off or a message 0.1 s late, twice in a row: the vehicles end for this start (nexthudcamq.h)
// v2.0.2-test58 (the drive of 2026-12-31, 08:15:47: stopped for nothing): the lane messages are not the camera's pace: they come one in 0.3 .. 0.42 s on some
// roads, asked or not, and its base message (0xd0228002, counted too) kept its 0.247 s all through it. So the base message is judged (boot.sh:
// nexthud.cycle); the lanes only when it is not to be had, or when they come slower than one in 0.5 s
extern u8 g_cqState;
alignas(8) bool g_cwOff = false;
struct CamWork {
  u32 t0, t, c0, c, us, late, heard;
  int v0, v1;
  bool ask, has;
};
alignas(8) CamWork g_cw, g_cy;  // the lanes, the base message
alignas(8) u32 g_cyT = 0;  // the base message last heard
void camWorkEnd(CamWork &w, u32 now) {
  const u32 n = w.c - w.c0, ms = w.t - w.t0;
  if (w.has && n >= 20) {
    const u32 per = hud::udiv(ms * 10, n);  // 0.1 ms
    alignas(8) char m[200];
    snprintf(m, sizeof m, "CAMW %s %s %d..%d km/h: %u made in %u ms, one in %u.%u ms, heard %u, latest %u us late", &w == &g_cy ? "base" : "lanes", w.ask ? "ASKED" : "not asked", w.v0, w.v1, n, ms,
             per / 10, per % 10, w.heard, w.late);
    logLine(m);
    alignas(8) static int bad = 0, badL = 0;
    const bool off = per > 2530 || per < 2290 || w.late > 100000;
    if (w.ask && ms >= 9000) {
      if (&w == &g_cy)
        bad = off ? bad + 1 : 0;
      else
        badL = (g_cyT && now - g_cyT < 3000 ? per > 5000 : off) ? badL + 1 : 0;
      if (bad >= 2 || badL >= 2)
        g_cwOff = true;
    }
  }
  w.has = false;
}
void camWorkAdd(CamWork &w, u32 c, u32 us, u32 now);
void camWork(const u8 *r, u32 now) {  // a record's first 80 bytes
  const u8 *p = r + 16 + 42;
  if (get32(p) != 0xd0248001 && get32(p += 4) != 0xd0248001)
    return;
  camWorkAdd(g_cw, get32(p + 16), (u32)(r[4] | r[5] << 8 | r[6] << 16), now);
}
void camBase(const u8 *r, u32 now) {  // the same of the base message: its counter has 16 bits
  const u8 *p = r + 16 + 42;
  if (get32(p) != 0xd0228002 && get32(p += 4) != 0xd0228002)
    return;
  alignas(8) static u32 all = 0;
  const u32 c16 = (u32)(p[18] << 8 | p[19]);
  all += (c16 - all) & 0xffff;
  g_cyT = now ? now : 1;
  camWorkAdd(g_cy, all, (u32)(r[4] | r[5] << 8 | r[6] << 16), now);
}
void camWorkAdd(CamWork &w, u32 c, u32 us, u32 now) {
  const int v = g_carSpeed > 0 ? g_carSpeed : 0;
  const bool ask = g_cqState == 1;
  if (w.has && (ask != w.ask || c < w.c || c - w.c > 60 || now - w.t0 >= (ask ? 10000u : 30000u)))
    camWorkEnd(w, now);
  if (!w.has) {
    memset(&w, 0, sizeof w);
    w.has = true, w.ask = ask, w.t0 = w.t = now, w.c0 = w.c = c, w.us = us, w.v0 = w.v1 = v, w.heard = 1;
    return;
  }
  if (c == w.c)
    return;  // each comes twice
  // the time between two of them within its second (the unit's clock jumps by whole seconds now and then)
  const u32 want = (c - w.c) * 246858u;
  int d = (int)(us - w.us) - (int)(want % 1000000u);
  while (d > 500000)
    d -= 1000000;
  while (d < -500000)
    d += 1000000;
  const u32 a = (u32)(d < 0 ? -d : d);
  if (a > w.late)
    w.late = a;
  w.c = c, w.us = us, w.t = now, w.heard++;
  if (now == w.t0)
    w.c0 = c, w.heard = 1;  // the first look finds some seconds of them at once: from the newest on
  w.v0 = v < w.v0 ? v : w.v0, w.v1 = v > w.v1 ? v : w.v1;
}
void laneRead(u32 now) {
#ifndef NEXTHUD_SIM
  alignas(8) static u32 next = 0;
  if ((int)(now - next) >= 0) {
    next = now + 120;
    {  // the base message: records of 80 bytes
      alignas(8) static u32 at = 0;
      const u32 kRec = 96;
      const int fb = open("/dev/shmem/nexthud.cycle", 0, 0);
      if (fb >= 0) {
        alignas(8) static u8 b[96];
        const long sz = lseek(fb, 0, 2);
        const u32 n = sz > 24 ? hud::udiv((u32)(sz - 24), kRec) : 0;
        if (n != at) {
          for (u32 i = n < at ? 0 : n - at > 40 ? n - 40 : at; i < n; i++)
            if (lseek(fb, (long)(24 + i * kRec), 0) >= 0 && read(fb, b, kRec) == (long)kRec)
              camBase(b, now);
          at = n;
        }
        close(fb);
      }
    }
    const int fd = open("/dev/shmem/nexthud.lane", 0, 0);
    if (fd >= 0) {
      const long sz = lseek(fd, 0, 2);
      const u32 n = sz > 24 ? hud::udiv((u32)(sz - 24), kLaneRec) : 0;
      if (n && n != g_laneAt) {
        alignas(8) static u8 b[416];
        for (u32 i = n < g_laneAt ? 0 : n - g_laneAt > 40 ? n - 40 : g_laneAt; i < n; i++)
          if (lseek(fd, (long)(24 + i * kLaneRec), 0) >= 0 && read(fd, b, 80) == 80)
            camWork(b, now);
        for (u32 i = n > g_laneAt && n - g_laneAt < 9 ? g_laneAt : n - 1; i + 1 < n; i++)  // v1.8-test31: every one, a line crossed is short
          if (lseek(fd, (long)(24 + i * kLaneRec), 0) >= 0 && read(fd, b, kLaneRec) == (long)kLaneRec)
            laneTake(b + 16, now);
        if (lseek(fd, (long)(24 + (n - 1) * kLaneRec), 0) >= 0 && read(fd, b, kLaneRec) == (long)kLaneRec)
          g_laneAt = n, g_laneT = now ? now : 1, laneTake(b + 16, now);
      }
      close(fd);
    }
  }
  if (g_laneT && (int)(now - g_laneT) > 2000)
    g_laneRaw = 0, g_laneW = 0;
#else
  {  // the simulator's: "a number, left, right" in 1/256 m
    alignas(8) char q[64];
    alignas(8) static int seq = -1;
    const char *e = 0;
    alignas(8) static char k[8192];
    alignas(8) static int ks = -1;
    const int kn = readFile("/dev/shmem/nexthud.lanepkt", k, sizeof k);  // real packets: a number, then 400 bytes each
    if (kn >= 404 && (int)get32((const u8 *)k) != ks) {
      ks = (int)get32((const u8 *)k), g_laneT = now ? now : 1;
      for (int o = 4; o + 400 <= kn; o += 400)
        laneTake((const u8 *)k + o, now);
    }
    if (readFile("/dev/shmem/nexthud.lanevals", q, sizeof q) > 0) {
      const int n = toInt(q, &e), yl = toInt(e + 1, &e), yr = toInt(e + 1, &e);
      if (n != seq) {
        seq = n, g_laneT = now ? now : 1;
        g_ev1 -= g_ev1 / 24, g_evR -= g_evR / 24, lnMix(2);
        if (*e == ' ') {  // what the lines are, as laneTake's sums
          const int a = toInt(e + 1, &e), b = toInt(e + 1, &e);
          laneEv(a, b), lnSides(a / 4, b);
        }
        laneVals(true, true, yl, yr, now);
      }
    }
  }
#endif
  laneDrift(now);
  alignas(8) static u32 was = 0;
  int dt = (int)(now - was);
  dt = dt < 0 || dt > 300 ? 300 : dt, was = now;
  // v2.0-test21 (the driver: "the car in the middle of its lane"): it stood up to 0.6 m beside it, as it really drives. Now in the middle; only on its
  // way over a line (0.9 m off and more) it goes that way
  int to = g_laneRaw > 230 ? (g_laneRaw - 230) * 3 / 2 : g_laneRaw < -230 ? (g_laneRaw + 230) * 3 / 2 : 0;
  // the map's lane did not go with it (none there, as it seems): not across to the other side, only to the middle
  if (g_dvMap && !g_lnMoved && g_lnGoT && (int)(now - g_lnGoT) < 4000 && (g_lnGo > 0 ? to > 0 : to < 0))
    to = 0;
  const int d = to - g_dvLat;
  if (d > 6 || d < -6 || g_carSpeed > 0)  // standing: not moved by the camera's last digits
    g_dvLat += d * dt / 700;
  g_laneC = g_laneRaw;
}
// v1.8-test20: which lane we are in. Told only when the lines say so for sure on a road the map gives two or three lanes our way (left full,
// right dashed: the first; left dashed, right full: the last; both dashed of three: the middle; of two one dashed line is enough); then kept, one on at each line crossed,
// until the road, its number of lanes or our direction is another. Before that: not known, drawn as before
alignas(8) int g_more = 0, g_moreC = -1;
bool mpWiden(int c) {  // true: the road under us too
  bool did = false, here = false;
  const int own = g_mpNv > 1 ? g_mpV[mpAt(g_mpS) + 1].r : -1;
  for (int k = 0; k < g_mpNv; k++) {
    MpRoad &a = g_mpR[g_mpV[k].r];
    if (a.c == c && !a.ring && g_mpV[k].s > g_mpS - 12800 && (a.ow ? a.n < 2 : a.n < 4))
      a.n = a.ow ? 2 : 4, did = true, here |= g_mpV[k].r == own;
  }
  if (did)
    g_mpWide++, mpLaneAgain();
  return here;
}
void mpWidenAgain() {  // v2.0-test20: another tile read: as wide again before it is drawn (it was narrow for a quarter of a second)
  if (g_more && g_mpOn && g_mpNv > 1)
    mpWiden(g_moreC);
}
// v2.0-test27 (the film of 2026-12-29, 08:28:08: off the main road onto the road beside it, and 40 s still "2 of 2" on the main one): the place the car
// gives is laid onto the main road by the BMW navigation (0.4 m off it, driven 12 m beside it): no fix tells. What tells: with the signal on, over the
// outer line of the last lane. Then the road that lies beside there is taken (nexthudmap.h) and kept while the places say the main one
void laneNo(const State &st, u32 now) {
#ifdef NEXTHUD_SIM
  alignas(8) char b[16];
  const char *e = 0;
  if (readFile("/dev/shmem/nexthud.laneno", b, sizeof b) > 0) {
    g_lnNo = toInt(b, &e), g_lnOf = e && *e == ' ' ? toInt(e + 1) : 0;
    return;
  }
#endif
  alignas(8) static u32 tCheck = 0, tTurn = 0;
  alignas(8) static int crs[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }, ci = 0;
  if ((int)(now - tCheck) < 250)
    return;
  alignas(8) static u32 tCrs = 0;
  tCheck = now;
  if (g_carSpeed == 0 && g_lnNo >= 0)
    return;  // v2.0 (the drive of 2026-12-28 08:21: lane 1 became 2 at a red light): a standing car keeps its lane
  const int over = g_lnOver;
  g_lnOver = 0;
  int of = 0;
  auto lately = [now](u32 t) { return t && (int)(now - t) < 500; };
  if (g_mpOn && g_mpNv > 1) {
    const MpV &v = g_mpV[mpAt(g_mpS) + 1];
    of = mpWays(g_mpR[v.r], v.d);
    int &more = g_more, &moreC = g_moreC;  // the class of road it holds for
    const MpRoad &q = g_mpR[v.r];
    if (more && (q.c != moreC || lately(g_seenOn)))
      more = 0;
    if (!more && of == 1 && q.c < 5 && !q.ring && g_whiteN >= 40 && g_whiteD >= 6 && !lately(g_seenOn)) {
      more = 1, moreC = q.c;
      logLine("LANE the map says one lane our way, the camera sees more: two");
    }
    if (more) {
      if (mpWiden(moreC))
        g_dvFade = true;
      of = mpWays(g_mpR[v.r], v.d);
    }
  }
  bool turned = false;
  const int way = g_carWay >= 0 && g_carWay < 360 ? g_carWay : st.course;  // v1.8-test29: the car's own, also without the iPhone's
  if (way >= 0 && (int)(now - tCrs) >= 1000) {  // 40 degrees within 8 s: round a corner
    tCrs = now;
    const int o = crs[ci];
    crs[ci] = way, ci = (ci + 1) & 7;
    if (o >= 0) {
      int d = way - o;
      d = d > 180 ? d - 360 : d < -180 ? d + 360 : d;
      // v2.0-test23 (the film of 2026-12-28, 16:47:49 .. 57): still "round a corner" eight seconds after one, and the lane just found forgotten: only
      // while it still turns: 8 degrees within the last 3 s
      int e = way - crs[(ci + 4) & 7];
      e = e > 180 ? e - 360 : e < -180 ? e + 360 : e;
      if ((d > 40 || d < -40) && (e > 8 || e < -8))
        tTurn = now ? now : 1;
    }
  }
  if (tTurn && (int)(now - tTurn) < 1300)
    turned = true, g_ev1 = g_evR = 0, g_whiteN = g_whiteD = 0;  // another road: its lines anew
  else
    tTurn = 0;
  alignas(8) static u32 tSig[2] = { 0, 0 };
  if (g_turnNow == 1 || g_turnNow == 2)
    tSig[g_turnNow - 1] = now ? now : 1;
  if (over && g_mpHold && over == -g_mpHold && tSig[over > 0 ? 1 : 0] && (int)(now - tSig[over > 0 ? 1 : 0]) < 6000)
    g_mpHold = 0, logLine("LANE back over the line: not on the road beside any more");
  // v2.0.2-test48 (the film of 2026-12-30, 16:38:39): in from a slip road we came over the line at our left into the last lane; the slip road's own lane was
  // taken for the last one, so we were in the first for six seconds
  alignas(8) static u32 tJoin = 0;
  alignas(8) static bool slip = false;
  alignas(8) static u32 tLock = 0;  // in from it: the wide marks beside its end say nothing for 7 s
  if (g_mpOn && g_mpNv > 1) {
    const MpRoad &q = g_mpR[g_mpV[mpAt(g_mpS) + 1].r];
    if (slip && of > 1 && q.c != 8)
      tJoin = now ? now : 1;
    slip = q.c == 8 && of < 2;
  }
  const int was = g_lnNo;
  const char *why = "";
  if (of != g_lnOf || turned || of < 2) {
    if (g_lnNo >= 0)
      why = turned ? "round a corner" : "another number of lanes";
    lnCount(of, turned || of < 2);
    g_lnOf = of, g_lnNo = -1;
  }
  if (over && of > 1) {
    if (!(over < 0 && tJoin && (int)(now - tJoin) < 15000))
      lnMove(over);
    const int from = g_lnNo >= 0 ? g_lnNo : of == 2 ? 1 : (of - 1) / 2, to = from + over;  // not known: from the lane it is drawn in (mpOwn, mpLat)
    why = "a line crossed";
    if (over < 0 && tJoin && (int)(now - tJoin) < 15000) {
      tJoin = 0, g_lnNo = of - 1, tLock = now ? now : 1;
      logLine("LANE in from the slip road: the last lane");
    } else
    if (to >= 0 && to < of)
      g_lnNo = to, g_lnMoved = true;
    else {
      const u32 ts = tSig[over > 0 ? 1 : 0];
      if (g_lnNo >= 0 && ts && (int)(now - ts) < 6000)
        g_mpExit = over, g_mpExitT = now, logLine(over > 0 ? "LANE out over the last lane's outer line" : "LANE out over the first lane's outer line");
      g_lnNo = from;
    }
  }
  // the mirrors' lamps (a vehicle beside and behind, going our way) and the camera's vehicles: there is a lane on that side
  if (g_lamp[0] || lately(g_seenL))
    laneEv(-22, 0), lnSides(-8, 0);
  if (g_lamp[1] || lately(g_seenR))
    laneEv(0, 22), lnSides(0, 8);
  if (lately(g_seenOn))
    laneEv(22, 0), lnSides(8, 0);
  if (g_lnPn > 1 && g_carSpeed > 0) {  // v2.0-test21: the vehicles' lanes from ours: ours must leave room for them. Against us at the k-th at our left: we
    // are in one of the first k; with us at the k-th: there is one
    int w[6];
    bool any = false;
    const MpV &v = g_mpV[mpAt(g_mpS) + 1];
    const bool two = g_mpOn && g_mpNv > 1 && !g_mpR[v.r].ow;
    for (int i = 0; i < g_lnPn; i++) {
      w[i] = 0;
      if (two && g_vhOn < 0 && lately(g_vhOnT) && i > -g_vhOn - 1)
        w[i] -= 12, any = true;
      if (g_vhL < -1 && lately(g_vhLT) && i + g_vhL < 0)
        w[i] -= 10, any = true;
      if (g_vhR > 1 && lately(g_vhRT) && i + g_vhR >= g_lnPn)
        w[i] -= 10, any = true;
    }
    if (any)
      lnSay(w);
  }
  if (of > 1 && of < 6 && !turned && (int)(now - g_laneT) < 3000) {
    const int both = g_ev1 + g_evR;
    int no = g_lnNo, best = 0;
    if (of == 2)
      no = both > 100 ? 0 : both < -100 ? 1 : no;
    else if (g_ev1 > 100)
      no = 0;
    else if (g_evR < -100)
      no = of - 1;
    else if (g_evR > 100 && (g_ev1 < -50 || no == of - 1))
      no = no > 0 && no < of - 1 ? no : of == 3 || no <= 0 ? 1 : of - 2;
    // v2.0-test23: one of the middle lanes of four or more: the sums cannot tell which (the second was said; the film of 2026-12-28 16:48:02 .. 14: the third,
    // as the learnt way had it)
    if (of > 3 && g_lnPn == of && no > 0 && no < of - 1) {
      for (int i = 1; i < of - 1; i++)
        if (g_lnP[i] > g_lnP[no] * (g_lnNo == no ? 2 : 1))
          no = i;
    }
    // v2.0.2-test48: nor over to the second by dashes at our left alone, the line at our right not seen (past a junction, 2026-12-30 16:42:50: five seconds in the
    // wrong lane by the marks of a traffic island)
    // v2.0-test28: two lanes: not from one to the other by the sums where the learnt way is more than three of four sure against it (the film of 2026-12-28 16:49:38:
    // the first one taken for the second beside parked vehicles). A yellow line at our left decides by itself
    if (of == 2 && no >= 0 && no != g_lnNo && g_lnNo >= 0 && g_lnPn == 2 && !(no == 0 && g_ldYel) && (g_lnP[no] < 16000 || (no == 1 && (int)(now - g_lnRT) > 2000)))
      no = g_lnNo;
    // the learnt way beside it, only told and recorded: on the drives of 2026-12-27 as good as the sums (82 and 83 of 100), not clearly better yet
    for (int i = 1; i < g_lnPn; i++)
      best = g_lnP[i] > g_lnP[best] ? i : best;
    if (g_lnPn == of && g_lnP[best] > (g_lnNew < 0 ? 36000 : 44000))
      g_lnNew = best;
    if (tLock && (int)(now - tLock) < 7000)
      no = g_lnNo;
    if (no != g_lnNo)
      g_lnNo = no, why = "the lines";
  }
  if (was != g_lnNo) {
    alignas(8) char m[120];
    snprintf(m, sizeof m, "LANE %d of %d (was %d): %s (%d, %d; lamps %d %d; learnt %d: %d %d %d %d)", g_lnNo + 1, g_lnOf, was + 1, why, g_ev1, g_evR, g_lamp[0], g_lamp[1], g_lnNew + 1, g_lnP[0] >> 8,
             g_lnP[1] >> 8, g_lnP[2] >> 8, g_lnP[3] >> 8);
    logLine(m);
  }
}
// ---- the place without a GPS ------------------------------------------------------------------------------------------------------
alignas(8) int g_dvPlace = 0;  // 0 a road, 1 a tunnel, 2 a car park
alignas(8) bool g_dvPark = false;
// 1 a lane at our left, 2 at our right, as the camera's lines tell (dashed: one beyond it); each only after 1.5 s of another answer
int laneSides(u32 now) {
#ifdef NEXTHUD_SIM
  alignas(8) char b[16];
  if (readFile("/dev/shmem/nexthud.lanesides", b, sizeof b) > 0)
    return b[0] - '0';
#endif
  alignas(8) static int is = 0;
  alignas(8) static u32 t[2] = { 0, 0 }, seen = 0;
  if (g_laneT && (int)(now - g_laneT) < 5000)
    seen = now ? now : 1;
  if (!seen || (int)(now - seen) > 15000)
    return is = 0;
  for (int s = 0; s < 2; s++) {
    const int d = g_lkDash[s], f = g_lkFull[s], bit = 1 << s;
    const int to = s && g_lkOut > 500 ? 1 : d + f < 700 ? -1 : d > f * 3 ? 1 : f > d * 3 ? 0 : -1;
    if (to < 0 || to == ((is & bit) != 0))
      t[s] = 0;
    else if (!t[s])
      t[s] = now ? now : 1;
    else if ((int)(now - t[s]) > 1500)
      is ^= bit, t[s] = 0;
  }
  return is;
}
void bpPlain(bool floor);
extern bool g_tunRun;
int parkStep(const State &st, int v, u32 now);  // nexthudpark.h
extern int g_pkWhy, g_pkLa, g_pkLo, g_pkM;
int pkFar(int la, int lo, int lb, int lc);
void placeStep(const State &st, u32 now) {
  alignas(8) static int la = 0, lo = 0, vWas = 0, big = 0;
  alignas(8) static u32 tFix = 0, tSeen = 0, tBack = 0, t0 = 0;
  if (now == t0)
    return;
  if (!tSeen)
    tSeen = now ? now : 1;
  t0 = now;
  const int v = g_carSpeed > 0 ? g_carSpeed : 0;
  // v1.8-test20: no sentences at all (the iPhone does not ask for the place; gps 0, an older writer -1) say nothing of the GPS: as a road
  const bool told = st.gps > 0;
  const bool fix = st.lat && st.lon, fresh = fix && (st.lat != la || st.lon != lo || v < 4);
  // v1.8-test29: the sentences without a fix for 4 s on end. (Until now also "no new place for 4 s": the iPhone does not always ask for the
  // place without a navigation; when the sentences came again, one picture of a tunnel and the map gone: seven times on 2026-12-27)
  alignas(8) static u32 tNo = 0;
  bool gone = false;
  if (!told || fix)
    tNo = 0;
  else if (!tNo) {
    tNo = now ? now : 1;
    if (tFix && v < 25)
      gone = true;  // v2.0.1-test30: down into a garage: what was a road is none for sure now (it was held until P or R: never a car park there)
  }
  const bool lost = tNo && (int)(now - tNo) > 4000;
  if (fresh) {
    if (!tBack)
      tBack = now ? now : 1;
    tFix = now ? now : 1, la = st.lat, lo = st.lon;
    if (!g_dvPlace) {
      vWas = v, big = 0;
      if (g_mpOn && g_mpNv > 1) {
        const MpRoad &r = g_mpR[g_mpV[mpAt(g_mpS) + 1].r];
        big = r.ly < 0 ? 2 : r.c < 5 || r.c == 8 ? 1 : 0;
      }
    }
  } else if (lost)
    tBack = 0;
  // v1.8-test27: no fix yet, but the camera sees the lines of a lane at 15 km/h or more: a road, no car park (15:44 .. 15:46 on 2026-12-27)
  alignas(8) static bool road = false;
  const bool line = v >= 15 && g_laneW && (int)(now - g_laneT) < 2500;
  road = g_gear == 'P' || g_gear == 'R' || gone ? false : road || line || v >= 25;  // v2.0.1-test30: 25 km/h: a road (97 s a car park on one, 2026-12-28)
  const int see = parkStep(st, v, now);
  alignas(8) static u32 tLine = 0;
  alignas(8) static int ela = 0, elo = 0, odo = 0, lastM = 0;
  odo += g_pkM > lastM ? g_pkM - lastM : 0, lastM = g_pkM;
  if (!line)
    tLine = 0;
  else if (!tLine)
    tLine = now ? now : 1;
  int p = g_dvPlace;
  if (see)
    ela = g_pkLa, elo = g_pkLo, odo = 0;
  const bool held = p == 2 && g_pkWhy;  // by what is seen, not by the GPS alone
  if (held && (v >= 25 || (tLine && (int)(now - tLine) > 1500) || odo > 400 || (ela && g_pkM < 60 && pkFar(ela, elo, g_pkLa, g_pkLo) > 250)))
    p = 0;
  if (p == 2 && !held && road)
    p = 0;
  if (((!lost && tBack && (int)(now - tBack) > 1200) || !told || g_tunRun) && !(p == 2 && held && !g_tunRun))  // v1.8-test37: the map's tunnel goes on
    p = 0;
  else if (lost) {
    if ((tFix && v >= 40) || (big == 2 && v >= 8 && vWas >= 15) || (!p && big && vWas >= 30 && v >= 20))
      p = 1;  // fast, or a larger road it went on along
    else if (!p && v < 25 && !big && !road && now - tSeen > 10000)
      p = 2;
    else if (p == 1 && (g_gear == 'P' || g_gear == 'R'))
      p = 2;
  }
  if (see && !g_tunRun && p != 1 && v < 25 && !line) {
    if (p == 2 && !g_pkWhy)
      g_pkWhy = see;
    else if (!p)
      p = 2, g_pkWhy = see;
  } else if (!p)
    g_pkWhy = 0;
  if (p == 2 && p != g_dvPlace && g_pkWhy) {
    alignas(8) char m[120];
    snprintf(m, sizeof m, "CARPARK by %s (%d km/h)", g_pkWhy == 1 ? "cars side by side" : g_pkWhy == 2 ? "where it was parked before" : "how it is driven", v);
    logLine(m);
    g_dvFade = true, g_dvPlace = p, g_mpOn = false;
  } else if (p != g_dvPlace && g_dvPlace == 2) {
    logLine("CARPARK over: a road");
    g_dvFade = true, g_dvPlace = p, g_mpOn = p ? false : g_mpOn;
  }
  if (p != g_dvPlace) {
    alignas(8) char m[120];
    snprintf(m, sizeof m, "nexthud: the GPS %s: %s (%d km/h, before %d, road %d)", p ? "is gone" : "is back", p == 1 ? "a tunnel" : p == 2 ? "a car park" : "a road", v, vWas, big);
    logLine(m);
    g_dvFade = true;  // v2.0-test20: the tunnel comes and goes softly
    g_dvPlace = p, g_mpOn = p ? false : g_mpOn;
  }
  g_dvPark = p == 2;
}
void dvUp(int x, int z, int hgt, P8 &a) {  // a point hgt (1/256 m) over the road
  a = dvP(x, z);
  const int d = z + g_dvD0 < 300 ? 300 : z + g_dvD0;
  a.y -= (int)hud::udiv((u32)hgt * (u32)g_dvF, (u32)d);
}
void dvWall(int x, int z0, int z1, int h0, int h1, Rgb c) {
  P8 p[4];
  dvUp(x, z0, h0, p[0]), dvUp(x, z1, h0, p[1]), dvUp(x, z1, h1, p[2]), dvUp(x, z0, h1, p[3]);
  mpFill(p, 4, c);
}
void dvFloor(int x0, int x1, int z0, int z1, Rgb c) {
  P8 p[4] = { dvP(x0, z0), dvP(x1, z0), dvP(x1, z1), dvP(x0, z1) };
  mpFill(p, 4, c);
}
Rgb dvFar(Rgb c, int z) {  // darker into the distance
  const int k = z < 1500 ? 256 : z > 8500 ? 0 : (8500 - z) * 256 / 7000;
  return Rgb{ (u8)(c.r * k >> 8), (u8)(c.g * k >> 8), (u8)(c.b * k >> 8) };
}
void dvPlaceDraw(u32 now) {  // over the drawn road, under the cars
  (void)now;
  if (!g_dvPlace)
    return;
  if (g_dvPlace == 1) {  // v1.8-test37: a vault with a line of light at both sides
    bpPlain(false);
    return;
  }
  for (int s = -1; s <= 1; s += 2) {  // a car park: bays at both sides, a pillar every 16 m
    const int x = s * 620;
    for (int i = 16; i >= 0; i--) {
      const int z = i * 512 - (g_dvDist & 511) - 600;
      if (z > 7600)
        continue;
      const Rgb c = dvFar(Rgb{ 150, 160, 172 }, z);
      dvFloor(s > 0 ? x : x - 1280, s > 0 ? x + 1280 : x, z, z + 26, c);
    }
    for (int i = 4; i >= 0; i--) {
      const int z = i * 2048 - g_dvDist + 100;
      if (z < -300 || z > 7600)
        continue;
      const int a = s > 0 ? x + 60 : x - 160;
      P8 p[4];
      dvUp(a, z, 0, p[0]), dvUp(a + 100, z, 0, p[1]), dvUp(a + 100, z, 700, p[2]), dvUp(a, z, 700, p[3]);
      mpFill(p, 4, dvFar(Rgb{ 66, 74, 84 }, z));
      dvUp(a, z, 180, p[0]), dvUp(a + 100, z, 180, p[1]), dvUp(a + 100, z, 270, p[2]), dvUp(a, z, 270, p[3]);
      mpFill(p, 4, dvFar(Rgb{ 226, 176, 40 }, z));
    }
  }
}
