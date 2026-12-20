// v1.1 beta: the M TrackView theme (menu HUD 테마 > M TrackView). Included from nexthud.h (inside namespace nexthud), after the
// drawing helpers it uses (blend, text, banDraw, the lane marks' mk* pieces, mkDraw).
//
// - Idle: the driver's rev band (nexthudart.h kMtvBand: his unlit and lit pictures, each pixel's rpm) lit up to the engine speed with
//   a soft edge, the gear under the band's 8 at the right: D (M in manual, light blue) and the gear number in the large figures.
// - Intro: the three stripes fly in one by one with a little overshoot and a trail, a light sweeps over them, they leave to the
//   right (red first), then the band sweeps 0 -> 8 -> the engine speed.
// - Route: as the route style chosen in the menu (the driver: "M TrackView's guidance the basic one"; its own road went).

alignas(8) const Rgb kMtvLight = { 110, 185, 255 };

// ---- idle: the rev band and the gear ---------------------------------------------------------------------------------------------
alignas(8) int g_mtvRpm = 0;
// the band lit to rpm (0 .. 9999), faded by a256 (0 .. 256), its top-left at (10, y0)
void mtvBand(int rpm, int y0, u32 a256) {
  const MtvBand &b = kMtvBand;
  int r8 = rpm * 131 >> 12;  // rpm / 31.25: the map's scale (32 = 1000 rpm)
  for (int dy = 0; dy < (int)b.h; dy++) {
    int y = y0 + dy;
    if (y < 0 || y > 148)
      continue;
    const u8 *bp = b.base + (u32)dy * b.w * 3, *lp = b.lit + (u32)dy * b.w * 3, *rp = b.rpm + (u32)dy * b.w;
    for (int dx = 0; dx < (int)b.w; dx++) {
      int x = 10 + dx;
      if (x < 7 || x > 269)
        continue;
      int al = (r8 - (int)rp[dx]) * 57 + 128;  // a soft edge 0.14 of 1000 rpm wide where the light ends
      al = al < 0 ? 0 : al > 256 ? 256 : al;
      u8 *q = g_hud + (y * W + x) * 4;
      for (int c = 0; c < 3; c++) {
        int v = bp[dx * 3 + c] + (((int)lp[dx * 3 + c] - (int)bp[dx * 3 + c]) * al >> 8);
        v = v * (int)a256 >> 8;
        u8 &o = q[2 - c];  // BGRA
        o = (u8)(v > o ? v : o);
      }
    }
  }
}
// the gear under the band's 8, right-aligned at x 258: D (or M, light blue, in manual) and the gear's number as large; P / N alone
void mtvGear() {
  alignas(8) char l[2] = { 0, 0 }, g[2] = { 0, 0 };
  bool digit = g_gear >= '1' && g_gear <= '8';
  if (digit)
    l[0] = g_manual ? 'M' : 'D', g[0] = g_gear;
  else if (g_gear == 'D' || g_gear == 'P' || g_gear == 'N')
    l[0] = g_manual && g_gear == 'D' ? 'M' : g_gear;
  else
    return;
  int w1 = textWidth(kBig, l), w2 = g[0] ? textWidth(kBig, g) : 0;
  int x = 258 - w1 - (g[0] ? 2 + w2 : 0);
  Rgb lc = l[0] == 'M' ? kMtvLight : Rgb{ 200, 204, 212 };
  text(kBig, x, 62, l, lc);
  if (g[0])
    text(kBig, x + w1 + 2, 62, g, kWhite);
}
void mtvIdle(u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  int was = g_mtvRpm;
  g_mtvRpm += (target - g_mtvRpm) * 96 >> 8;
  if (target - g_mtvRpm < 20 && g_mtvRpm - target < 20)
    g_mtvRpm = target;
  if (g_mtvRpm != was)
    g_fastUntil = now + 200;  // 40 ms frames while the needle moves
  mtvBand(g_mtvRpm, 20, 256);
  mtvGear();
}

// ---- intro -------------------------------------------------------------------------------------------------------------------------
// the eased steps (x1000), tools: an overshoot in (ease back, s 1.25), t^2.4 out, the band's sweep up (sin) and down (1 - (1-t)^2)
alignas(8) static const short kMtvEaseIn[7] = { 501, 818, 988, 1052, 1050, 1019, 1000 };
alignas(8) static const short kMtvEaseOut[7] = { 9, 49, 131, 261, 446, 691, 1000 };
alignas(8) static const short kMtvUp[14] = { 112, 223, 330, 434, 532, 623, 707, 782, 847, 901, 944, 975, 994, 1000 };
alignas(8) static const short kMtvDown[14] = { 138, 265, 383, 490, 587, 673, 750, 816, 872, 918, 954, 980, 995, 1000 };
const int kMtvBarG = 6;  // the bars' glow margin (nexthudart.h kMtvBar*)
// one bar at x (its shape's left, before the glow margin), a16, a trail of n copies behind it (to the left), a sweep at sx (screen)
void mtvBar(int i, int x, u32 a16, int trail, int sx = kNoSweep) {
  const BanPic &b = *kMtvBars[i];
  int x0 = x - kMtvBarG, y0 = 80 - (int)b.h / 2;
  for (int k = trail; k >= 1; k--) {
    u32 ta = a16 * (u32)(trail + 1 - k) * 9 >> 4;  // fading behind it, 0.55 at most
    ta = hud::udiv((int)ta, trail + 1);
    if (ta)
      banDraw(b, x0 - k, y0, ta, kNoSweep, false);
  }
  banDraw(b, x0, y0, a16, sx == kNoSweep ? kNoSweep : sx - x0, false);
}
void playMtvIntro(u32 &seq) {
  alignas(8) static const int kHome[3] = { 104, 124, 144 };
  bool ok = true;
  int shown = 0;
  auto post = [&](u32 ms) {
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    sleepMs(ms);
    shown++;
  };
  // in: one at a time, 0.28 s each, starting 0.16 s apart
  for (int f = 0; f < 17 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++) {
      int k = f - 4 * i;
      if (k < 0)
        continue;
      int s = k > 6 ? 6 : k;
      int x = -60 + (kHome[i] + 60) * kMtvEaseIn[s] / 1000;
      mtvBar(i, x, 16, k < 6 ? 22 * (6 - k) / 7 : 0);
    }
    post(40);
  }
  // settled: a light sweep left to right, then held
  for (int f = 0; f < 20 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++)
      mtvBar(i, kHome[i], 16, 0, f < 13 ? 70 + f * 11 : kNoSweep);
    post(40);
  }
  // out: one after another (red first), off to the right with a streak, fading
  for (int f = 0; f < 12 && ok; f++) {
    clear();
    for (int i = 0; i < 3; i++) {
      int k = f - (4 - 2 * i);
      if (k < 0) {
        mtvBar(i, kHome[i], 16, 0);
        continue;
      }
      if (k >= 6)
        continue;
      int x = kHome[i] + 190 * kMtvEaseOut[k] / 1000;
      mtvBar(i, x, (u32)(16 - 14 * (k + 1) / 7), 18 * (k + 1) / 7);
    }
    post(40);
  }
  // the band comes up: swept to 8000 and down to the engine speed, the gear with it
  extern int g_rpm;
  int end = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 750;
  for (int f = 0; f < 28 && ok; f++) {
    clear();
    int rpm = f < 14 ? 8000 * kMtvUp[f] / 1000 : 8000 - (8000 - end) * kMtvDown[f - 14] / 1000;
    u32 a = f < 7 ? (u32)(f + 1) * 256 / 7 : 256;
    mtvBand(rpm, 20, a);
    if (f >= 3)
      mtvGear();
    post(40);
  }
  g_mtvRpm = end;
  alignas(8) char b[80];
  snprintf(b, sizeof b, "nexthud: intro (M TrackView): %d of 77 frames%s", shown, ok ? "" : " (a post refused: stopped)");
  logLine(b);
}
