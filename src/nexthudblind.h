// v1.7.3: chosen in the menu: a triangle, a car (blindPicture), or the light. v1.7: a car in the blind spot: the door mirrors' lamps (g_lamp, nexthudcds.h) as amber light down the HUD's edge on that side, over
// every screen but reverse: lit while the lamp is, flashing while it flashes (the turn signal on towards the car), gone 1.2 s at the
// latest after the car stops telling. An addition to the mirrors, never a word that the side is clear. Whole numbers only.
#pragma once
inline void lightAdd(int x, int y, Rgb c, int k) {  // light added, k / 256
  if (x < 7 || x > 269 || y < 4 || y > 148 || k <= 0)
    return;
  u8 *p = g_hud + (y * W + x) * 4;
  int b = p[0] + (c.b * k >> 8), g = p[1] + (c.g * k >> 8), r = p[2] + (c.r * k >> 8);
  p[0] = (u8)(b > 255 ? 255 : b);
  p[1] = (u8)(g > 255 ? 255 : g);
  p[2] = (u8)(r > 255 ? 255 : r);
}

#include "nexthudblindpic.h"
int blindLamp(int s, u32 now) { return now - g_lampBeatMs < 2000 ? g_lamp[s] : 0; }  // the values' writer (the HMI) stopped: never an old lamp
// v1.7.3 (issue #15, the driver: "as a picture, where nothing else is"): the picture's place on the screen about to be drawn. Bottom corners
// (the lines there made narrower); with the sport gauges beside the car, or between them where the car fills the width; M TrackView between
// its gauge and its turn signal. The cards, the arrival and a warning's own screen: the light at the edge as before
void blindPlace(const Info &in, bool route, bool none, bool light, u32 now) {
  g_rg = route && g_routeArrow != 2 ? in.rg : 0;
  g_blSides = none ? 0 : (blindLamp(0, now) ? 1 : 0) | (blindLamp(1, now) ? 2 : 0);
  g_blKind = g_blLight ? kBlLight : (route ? g_routeArrow == 3 : g_dvOn) && !light ? kBlDrive : route ? (g_rg == kRgSport ? kBlSgA : g_rg == kRgMtv ? kBlSgC : kBlRoute) : light ? kBlLight : g_mtv ? (in.mtvBottom ? kBlMtvLow : kBlMtv) : !gaugesOn(in) ? kBlCorner : g_mbLight || g_closeOn ? kBlGap : kBlBeside;
}
// v1.7.3-test3 (the driver's photo, 2026-12-26: the picture's outer lower part missing): the car's own speed line covers our corners
// slantwise: at x 11 to row 135 is seen, at 23 to 143, from about 35 all the way down (the right side alike). So in the corners not under
// row 127, and in the bottom row 36 px in from the side. v1.7.4: with a route's gauges: in the ring's place on that side, or beside the
// small band. v1.7.6 (the driver: "too near the edge the HUD covers it"): never nearer the side than 18 px: the turn signal's tip was not
// seen at 11 and is at 17 (v3.60), a unit ending at 270 was cut and is whole at 256 (v3.35); it stood at 9 in four of the places
void blindPicture(int s, int k) {  // k: its light / 256
  alignas(8) static const short kAt[9][2] = { { 0, 0 }, { 18, 96 }, { 36, 118 }, { 18, 47 }, { 71, 103 }, { 18, 87 }, { 18, 38 }, { 32, 109 }, { 18, 98 } };  // x from the side, y
  alignas(8) static const short kAtT[9][2] = { { 0, 0 }, { 21, 103 }, { 38, 125 }, { 24, 52 }, { 74, 108 }, { 21, 94 }, { 21, 43 }, { 35, 114 }, { 21, 104 } };  // the triangle's
  const short *at = g_blTri ? kAtT[g_blKind] : kAt[g_blKind];
  const BlindPic &p = g_blTri ? kBlindTri : kBlindPic;
  const Rgb amber = { 255, 158, 20 };
  const int x0 = s ? 277 - at[0] - p.w : at[0], y0 = at[1] + (g_blKind == kBlRoute ? 1 : 0);  // v1.7.6: a row off the road's end
  for (int y = 0; y < p.h; y++)
    for (int x = 0; x < p.w; x++) {
      const int i = y * p.w + (s ? p.w - 1 - x : x);
      const u32 a = p.px[i >> 1] >> (i & 1 ? 0 : 4) & 15;
      if (a)
        blend256(x0 + x, y0 + y, amber, a * 17 * (u32)k >> 8);
    }
}
void drawBlind(u32 now) {
  alignas(8) static const u8 kFall[26] = { 128, 117, 107, 98, 89, 80, 72, 64, 57, 50, 44, 38, 33, 28, 23, 19, 16, 12, 10, 7, 5, 3, 2, 1, 0, 0 };  // the glow inwards, k / 256
  alignas(8) static u32 tOn[2];
  alignas(8) static int was[2];
  const Rgb c = { 255, 158, 20 };
  for (int s = 0; s < 2; s++) {
    const int v = blindLamp(s, now);
    if (v != was[s]) {
      if (!was[s] || (v >= 2) != (was[s] >= 2))
        tOn[s] = now;
      was[s] = v;
    }
    if (!v)
      continue;
    u32 t = now - tOn[s];
    int k = 256;
    if (v >= 2) {  // 200 ms on, 200 ms nearly off
      u32 r = t;
      if (r >= 400000)
        tOn[s] = now, r = 0;
      while (r >= 4000)
        r -= 4000;
      while (r >= 400)
        r -= 400;
      k = r < 200 ? 256 : 30;
      g_fastUntil = now + 250;
    } else if (t < 160) {
      k = (int)(t * 256 / 160);
      g_fastUntil = now + 250;
    }
    if (g_blKind == kBlDrive)
      continue;  // v1.8: the car beside is in the picture
    if (g_blKind != kBlLight) {
      blindPicture(s, k < 60 ? 60 : k);
      continue;
    }
    for (int y = 22; y < 126; y++) {
      int e = y - 22 < 125 - y ? y - 22 : 125 - y;
      e = e >= 31 ? 256 : (e + 1) * 8;
      const int a = e * k >> 8;
      for (int i = 0; i < 26; i++)
        lightAdd(s ? 269 - i : 7 + i, y, c, (i < 3 ? 256 : i == 3 ? 170 : kFall[i]) * a >> 8);
    }
  }
}
