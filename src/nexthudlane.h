// v2.0.4: the instruments' own lane row, under the car's speed line (the driver's photo of it with the CarPlay arrows),
// together with our picture. The factory's captured route has both in one maneuver (frame 83: a picture element and three lane models). What goes: the lane
// model 0x1B (kombi.h encodeLaneModel, seen in this car with G30-3.2), maneuver 0's description again (frame 29: our picture) with that model in its
// list, and the position. Nothing of the picture's own frames changes. The BMW navigation writes the position -1 all the time (its own value without a
// route), our route start 4132: the lanes' section reaches from -181 to 4232, so both lie in it, 180 m or more before its end.
// Refused once: no lanes until the next start, the picture as before.
// test65 (the driver: "an option"): only with its tick in the menu (nexthud_lane_row), at once either way; off and on again also tries again after a refusal.
alignas(8) bool g_lrowWant = false;
#ifndef NEXTHUD_SIM
alignas(8) kombi::Lanes g_lrowGo, g_lrowCand;  // the row on show; the one to come
alignas(8) bool g_lrowOn = false, g_lrowOff = false;
alignas(8) u32 g_lrowCandT = 0, g_lrowSentT = 0, g_lrowFeedT = 0, g_lrowLogs = 0;

bool lrowRefs(u8 *b, u32 &n) {  // maneuver 0's description: with our lanes while they show
  const u32 id = kombi::kLaneModel0;
  return !g_lrowOn || kombi::withLaneRefs(b, n, &id, 1);
}
void lrowMake(const State &st, kombi::Lanes &l) {
  memset(&l, 0, sizeof l);
  if (!st.have || !st.known || st.laneOwn == 2 || st.nl < 2 || st.nl > 8)
    return;
  bool any = false;
  for (int i = 0; i < st.nl; i++) {
    const Lane &ln = st.lanes[i];
    alignas(8) int w[8];
    const u32 n = laneWays(ln, w);
    if (!n)
      return;
    any = any || ln.status;
    l.kind[i] = ln.status ? kombi::kLaneTake : kombi::kLaneOther;
    l.arrow[i] = (u8)kombi::laneArrow(w[0]);
    alignas(8) int a[8];
    u32 k = 0;
    for (u32 q = 0; q < n && k < 4; q++) {
      // a lighter turn to the same side as the lane's own is left out (G30-info13: the pair was drawn as the wrong one)
      const int aw = w[q] < 0 ? -w[q] : w[q], aa = w[0] < 0 ? -w[0] : w[0];
      if (q && aw > 20 && aw < aa && aa - aw <= 60 && (w[q] < 0) == (w[0] < 0))
        continue;
      bool dup = false;
      for (u32 j = 0; j < k; j++)
        dup = dup || kombi::laneArrow(a[j]) == kombi::laneArrow(w[q]);
      if (dup)
        continue;
      u32 j = k++;
      for (; j && a[j - 1] > w[q]; j--)
        a[j] = a[j - 1];
      a[j] = w[q];
    }
    l.na[i] = (u8)k;
    for (u32 q = 0; q < k; q++)
      l.more[i][q] = (u8)kombi::laneArrow(a[q]);
  }
  if (any)
    l.n = (u32)st.nl;
}
bool lrowPos() {  // the position, the BMW navigation's own value: the instruments look at the lanes again
  alignas(8) static u8 b[512];
  u32 n = 0;
  u16 m;
  if (!graphFrame(4, g_ss.handle, b, n, m) || n < 30)
    return false;
  kombi::iToF64(b + 22, -1);
  return g_ss.call(m, b, n);
}
bool lrowSend(const kombi::Lanes &l) {
  alignas(8) static const u8 kF[3] = { 29, 93, 96 };
  alignas(8) static u8 b[512];
  if (l.n) {
    const u32 n = kombi::encodeLaneModel(b, g_ss.handle, l, 4232, 4413, true);
    if (!g_ss.call(0x0010, b, n))
      return false;
  }
  g_lrowOn = l.n != 0;
  for (u32 i = 0; i < 3; i++) {
    u32 n = 0;
    u16 m;
    alive(nowMs());
    if (!graphFrame(kF[i], g_ss.handle, b, n, m) || (kF[i] == 29 && !lrowRefs(b, n)) || !g_ss.call(m, b, n))
      return false;
  }
  return lrowPos();
}
void lrowGone() { g_lrowOn = false, g_lrowGo.n = 0, g_lrowSentT = 0; }  // the route start again (or a new session): without lanes
// four times a second while the picture is up. A new row once it has been the same for 1 s, at most every 3 s (TMAP's rows change at every junction);
// not under the car's warning (its words go over maneuver 0; coverRoute keeps the row that shows)
void lrowStep(const State &st, bool warn, u32 now) {
  if (!g_lrowWant)
    g_lrowOff = false;
  if (g_lrowOff || g_ss.broken || (!g_lrowWant && !g_lrowOn))
    return;
  alignas(8) static kombi::Lanes l;
  lrowMake(st, l);
  if (!g_lrowWant)
    l.n = 0;
  if (l.n != g_lrowCand.n || (l.n && !kombi::sameLanes(l, g_lrowCand)))
    g_lrowCand = l, g_lrowCandT = now;
  const bool same = l.n == g_lrowGo.n && (!l.n || kombi::sameLanes(l, g_lrowGo));
  bool ok = true;
  if (!same && !warn && now - g_lrowCandT >= 1000 && (!g_lrowSentT || now - g_lrowSentT >= 3000)) {
    ok = lrowSend(l);
    g_lrowGo = l, g_lrowSentT = g_lrowFeedT = now ? now : 1;
    if (g_lrowLogs < 300) {
      g_lrowLogs++;
      alignas(8) char s[200];
      int k = snprintf(s, sizeof s, "nexthud: the lanes under the line: %u lanes%s:", l.n, ok ? "" : " REFUSED");
      for (u32 i = 0; i < l.n && k < 180; i++)
        k += snprintf(s + k, sizeof s - (u32)k, " %u%s", l.arrow[i], l.kind[i] == kombi::kLaneTake ? "*" : "");
      logLine(s);
    }
  } else if (g_lrowOn && !warn && now - g_lrowFeedT >= 1000) {
    g_lrowFeedT = now;
    ok = lrowPos();
  }
  if (!ok) {
    g_lrowOff = true, lrowGone();
    logLine("nexthud: the lanes under the line: the instruments refused: none until the next start or its tick off and on");
    if (!g_ss.broken)
      coverRoute(true);
  }
}
#else
void lrowStep(const State &, bool, u32) {}
void lrowGone() {}
bool lrowRefs(u8 *, u32 &) { return true; }
#endif
