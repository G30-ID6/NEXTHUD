// the Sport screen's gauges for the M light theme: two fine smooth rings as on a watch, the torque in silver, the engine speed in the M
// colours with the gear in it. Integers only; the angles and distances from tables (nexthudmsportart.h).
#pragma once
#include "nexthudmsportart.h"
alignas(8) static const Rgb kMsSky = { 58, 176, 255 }, kMsBlue = { 70, 92, 255 }, kMsRed = { 255, 42, 50 }, kMsGrey = { 128, 136, 150 };
inline Rgb msMix(Rgb a, Rgb b, int k) {
  k = k < 0 ? 0 : k > 256 ? 256 : k;
  return { (u8)(a.r + ((b.r - a.r) * k >> 8)), (u8)(a.g + ((b.g - a.g) * k >> 8)), (u8)(a.b + ((b.b - a.b) * k >> 8)) };
}
Rgb msRpmCol(int a) {  // 0 .. 240 of the scale (0 .. 7000 rpm): sky, blue from 2000, red from 5000
  return a < 110 ? msMix(kMsSky, kMsBlue, (a - 56) * 5) : msMix(kMsBlue, kMsRed, (a - 142) * 8);
}
Rgb msSilver(int a) {
  return msMix({ 168, 182, 206 }, { 250, 252, 255 }, a * 256 / 240);
}
void msLabel(const unsigned char *g, int w, int cx, int y, Rgb c) {
  for (int j = 0; j < 14; j++)
    for (int i = 0; i < w; i++)
      if (g[j * w + i])
        blend256(cx - w / 2 + i, y + j, c, (u32)g[j * w + i] * 17);
}
// one fine ring: its track, its scale (ten parts), the lit arc brighter to its end, a point of light there
void msRing(int cx, int cy, int lit, bool rpm, bool shift, bool flash) {
  const int R = 96;  // 24 px: its top clear of the beams' feet
  for (int j = 0; j < 59; j++)
    for (int i = 0; i < 59; i++) {
      int d = kMsD[j * 59 + i], a = kMsA[j * 59 + i];
      if (d < 66 || d > 115 || a > 240)
        continue;
      int x = cx - 29 + i, y = cy - 29 + j, e = d - R;
      e = e < 0 ? -e : e;
      int c = (6 - e) * 64;  // the line 2 px, smooth
      c = c < 0 ? 0 : c > 256 ? 256 : c;
      Rgb k = flash ? kWhite : shift ? kMsRed : rpm ? msRpmCol(a) : msSilver(a);
      int on = (lit - a) * 128 + 128;
      on = lit <= 0 || on < 0 ? 0 : on > 256 ? 256 : on;
      if (c)
        blend256(x, y, kMsGrey, (u32)(c * 60 >> 8));
      if (on) {
        int near = lit - a, tail = rpm ? 256 : near > 160 ? 170 : 256 - near * 86 / 160;
        if (e < 18)
          blend256(x, y, k, (u32)((18 - e) * (18 - e) * on >> 10));  // its light
        if (c)
          blend256(x, y, k, (u32)((c * on >> 8) * tail >> 8));
        if (near < 7 && c)
          blend256(x, y, kWhite, (u32)(c * (7 - near) >> 3));
      }
      // the scale: inside the ring, a fine tick every tenth (the torque's: none beside its figures)
      if (d >= 76 && d <= 87 && (rpm || (a > 60 && a < 180))) {
        int m = a % 24;
        m = m > 12 ? 24 - m : m;
        if (m <= 1)
          blend256(x, y, a <= lit ? k : kMsGrey, m ? 70u : 170u);
      }
    }
}
void msLine(int y, int half, int lit, bool shift, bool flash) {  // a hairline across, lit from its left end in the M colours; lit 0 .. 240
  for (int x = W / 2 - half; x <= W / 2 + half; x++) {
    int a = (int)hud::udiv((u32)(x - W / 2 + half) * 240, (u32)half * 2), near = lit - a;
    Rgb k = flash ? kWhite : shift ? kMsRed : msRpmCol(a);
    bool on = lit > 0 && near >= 0;
    blend256(x, y, on ? k : kMsGrey, on ? 256u : 64u);
    blend256(x, y + 1, on ? k : kMsGrey, on ? 256u : 40u);
    if (on) {
      blend256(x, y - 1, k, 80), blend256(x, y + 2, k, 80);
      blend256(x, y - 2, k, 30), blend256(x, y + 3, k, 30);
      if (near < 6)
        blend256(x, y, kWhite, (u32)(6 - near) * 42), blend256(x, y + 1, kWhite, (u32)(6 - near) * 42);
    }
  }
}
void msPanel() {
  extern int g_rpm, g_torque;
  extern bool g_torqueOk;
  bool shift = rpmEq(g_rpmShown) >= 6000, flash = shift && ((nowMs() / 100) & 1);
  int rr = rr2(g_rpmShown), rl = rr * 240 / 7000, tq = g_torque < 0 ? 0 : g_torque > 500 ? 500 : g_torque, tl = tq * 240 / 500;
  alignas(8) static int tls = 0;  // the torque eased as the engine speed is
  tls += (tl * 16 - tls) * 96 >> 8;
  tl = tls >> 4;
  alignas(8) char ts[8], rs[8], gs[4] = { 0, 0, 0, 0 };
  snprintf(ts, sizeof ts, "%d", tqShown(g_torque > 9999 ? 9999 : g_torque < -999 ? -999 : g_torque));
  if (g_rpm >= 0)
    snprintf(rs, sizeof rs, "%d", (g_rpmShown + 5) / 10 * 10);  // by tens: the last figure does not flicker
  else
    snprintf(rs, sizeof rs, "-");
  if (g_gear != '-') {
    bool dn = g_gear >= '1' && g_gear <= '8';
    gs[0] = gearLetter(), gs[1] = dn ? g_gear : 0;
  }
  const Rgb rc = shift ? (flash ? kWhite : kMsRed) : kWhite;
  textCentre(kMid, W / 2, 87, rs, rc, 110);
  msLabel(kMsLRpm, kMsLRpmW, W / 2, 124, shift ? kMsRed : kMsGrey);
  if (g_torqueOk) {
    msRing(36, 122, tl, false, false, false);
    textCentre(kSmall, 36, 100, ts, kWhite, 40);
    if (g_us) {
      g_tz = 10;
      textCentre(kSmall, 36, 127, tqUnit(), kMsGrey, 40);
      g_tz = 16;
    } else
      msLabel(kMsLNm, kMsLNmW, 36, 131, kMsGrey);
  }
  msRing(W - 36, 122, rl, true, shift, flash);
  if (gs[0])
    textCentre(gs[1] ? kSmall : kMid, W - 36, gs[1] ? 102 : 98, gs, kWhite, 40);
  msLine(143, 40, rl, shift, flash);
}
