// v1.8: the real car (nexthudcarart.h: the driver's own pictures of his G30) in every place of the drawn one. Included from nexthud.h
// (inside namespace nexthud). A picture is runs of clear and of palette pixels, each colour already times its cover: one pass, no
// division, most pixels written as they are.
#include "nexthudcarart.h"
#include "nexthudcaryaw.h"
extern int g_driveMode;
inline void rpPx(int x, int y, const u8 *c, u32 k) {  // c: b g r cover; k of 256
  if (x < 0 || x >= W || y < 0 || y >= H || x < g_clipL || x >= g_clipR)
    return;
  u8 *q = g_hud + (y * W + x) * 4;
  if (c[3] == 255 && k >= 256) {
    q[0] = c[0], q[1] = c[1], q[2] = c[2];
    return;
  }
  const u32 keep = 256 - ((c[3] + (c[3] >> 7)) * k >> 8);
  for (int i = 0; i < 3; i++) {
    const u32 v = (q[i] * keep >> 8) + (c[i] * k >> 8);
    q[i] = v > 255 ? 255 : (u8)v;
  }
}
// v2.0.2-test54 (the driver: "the G30's colours"; of them white and black): the car's paint. The pictures are of a white car: the
// light, colourless entries of a picture's palette are its paint, the glass, the grille, the tyres are darker, the lamps coloured or whiter than any
// paint: those stay. A tone's shadow, middle and light each its own, brighter than the paint is: black is nothing in a HUD
alignas(8) int g_carCol = 0;  // nexthud_black_car: 0 white, 1 black
alignas(8) bool g_carKeep = true;  // the whitest stays white (the headlamps in the front pictures); not where it is a roof in the sun
const u8 *carPal(const u8 *pal) {
  if (!g_carCol)
    return pal;
  alignas(8) static const u8 kTone[3][3] = { { 38, 38, 41 }, { 50, 51, 55 }, { 108, 110, 113 } };  // r g b
  const int kN = 12;
  alignas(8) static u8 out[kN][1024];
  alignas(8) static const u8 *was[kN] = {};
  alignas(8) static int col[kN] = {}, next = 0;
  for (int i = 0; i < kN; i++)
    if (was[i] == pal && col[i] == g_carCol * 2 + g_carKeep)
      return out[i];
  const int at = next;
  next = next + 1 < kN ? next + 1 : 0;
  was[at] = pal, col[at] = g_carCol * 2 + g_carKeep;
  u8 *o = out[at];
  for (int i = 0; i < 256; i++) {
    const u8 *c = pal + i * 4;
    u8 *q = o + i * 4;
    q[0] = c[0], q[1] = c[1], q[2] = c[2], q[3] = c[3];
    const int a = c[3];
    if (a < 6)
      continue;
    const int hi = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]), lo = c[0] < c[1] ? (c[0] < c[2] ? c[0] : c[2]) : (c[1] < c[2] ? c[1] : c[2]);
    int l = (int)hud::udiv((u32)hi * 255u, (u32)a), sat = (int)hud::udiv((u32)(hi - lo) * 255u, (u32)a);
    l = l > 255 ? 255 : l;
    const int g0 = g_carKeep ? 66 : 98;  // the glass seen from above is lighter
    int w = l < g0 ? 0 : l < g0 + 40 ? (l - g0) * 32 / 5 : 256;  // of 256: how much of it is paint
    w = sat > 44 ? 0 : sat > 26 ? w * (44 - sat) / 18 : w;
    if (g_carKeep)
      w = l > 251 ? 0 : l > 247 ? w * (251 - l) / 4 : w;
    if (!w)
      continue;
    const int k = l < 176 ? (l < 70 ? 0 : l - 70) * 256 / 106 : (l - 176) * 256 / 72;
    const u8 *s = kTone[l < 176 ? 0 : 1], *e = kTone[l < 176 ? 1 : 2];
    for (int n = 0; n < 3; n++) {  // n: b g r
      const int t = s[2 - n] + ((e[2 - n] - s[2 - n]) * (k > 256 ? 256 : k) >> 8), v = t * (a + (a >> 7)) >> 8;
      q[n] = (u8)(c[n] + ((v - c[n]) * w >> 8));
    }
  }
  return o;
}
void rpDraw(const Rp &p, int dx, int dy, u32 k = 256, int yMax = H) {  // at its own place, moved by dx, dy
  if (!k)
    return;
  k = k > 256 ? 256 : k;
  const u8 *d = p.d, *pal = carPal(p.pal);
  int x = 0, y = 0;
  while (y < p.h) {
    int n = *d++;
    if (n < 128) {
      x += n + 1;
      while (x >= p.w)
        x -= p.w, y++;
      continue;
    }
    for (n -= 127; n; n--) {
      const u32 i = *d++;
      if (i && p.y + dy + y < yMax)
        rpPx(p.x + dx + x, p.y + dy + y, pal + i * 4, k);
      if (++x == p.w)
        x = 0, y++;
    }
  }
}
void rpDrawM(const Rp &p, u32 k = 256) {  // at its own place, the whole screen mirrored left to right
  const u8 *d = p.d, *pal = carPal(p.pal);
  int x = 0, y = 0;
  while (y < p.h) {
    int n = *d++;
    if (n < 128) {
      x += n + 1;
      while (x >= p.w)
        x -= p.w, y++;
      continue;
    }
    for (n -= 127; n; n--) {
      const u32 i = *d++;
      if (i)
        rpPx(W - 1 - (p.x + x), p.y + y, pal + i * 4, k);
      if (++x == p.w)
        x = 0, y++;
    }
  }
}
// a picture taken apart into bytes, for drawing it at another size or the other way round
alignas(8) u8 g_rpBuf[3][32768];
const u8 *rpOpen(const Rp &p, int slot) {
  alignas(8) static const Rp *was[3] = { 0, 0, 0 };
  u8 *o = g_rpBuf[slot];
  if (was[slot] == &p)
    return o;
  was[slot] = &p;
  const u8 *d = p.d;
  const u32 all = (u32)p.w * p.h;
  for (u32 i = 0; i < all && i < sizeof g_rpBuf[0];) {
    int n = *d++;
    if (n < 128)
      for (n++; n && i < sizeof g_rpBuf[0]; n--)
        o[i++] = 0;
    else
      for (n -= 127; n && i < sizeof g_rpBuf[0]; n--)
        o[i++] = *d++;
  }
  return o;
}
void rpSize(const Rp &p, int slot, int x0, int y0, int dw, int dh, bool mirror, u32 k = 256) {  // dw x dh, each pixel the mean of 4 x 4 places in it
  const u8 *o = rpOpen(p, slot), *pal = carPal(p.pal);
  const int sx = (int)hud::udiv((u32)p.w << 14, (u32)dw), sy = (int)hud::udiv((u32)p.h << 14, (u32)dh);
  for (int y = 0; y < dh; y++) {
    if (y0 + y < 0 || y0 + y >= H)
      continue;
    for (int x = 0; x < dw; x++) {
      u32 t[4] = { 0, 0, 0, 0 };
      for (int j = 0; j < 4; j++) {
        const int v = (y * sy + (sy * (2 * j + 1) >> 3)) >> 14;
        for (int i = 0; i < 4; i++) {
          int u = (x * sx + (sx * (2 * i + 1) >> 3)) >> 14;
          u = mirror ? p.w - 1 - u : u;
          if (v >= p.h || (u32)u >= (u32)p.w)
            continue;
          const u8 *c = pal + o[v * p.w + u] * 4;
          t[0] += c[0], t[1] += c[1], t[2] += c[2], t[3] += c[3];
        }
      }
      if (t[0] | t[1] | t[2] | t[3]) {
        const u8 c[4] = { (u8)(t[0] >> 4), (u8)(t[1] >> 4), (u8)(t[2] >> 4), (u8)(t[3] >= 4000 ? 255 : t[3] >> 4) };
        rpPx(x0 + x, y0 + y, c, k);
      }
    }
  }
}
// ---- the car's places. z: 0 the basic theme's size, 1 the close-up's --------------------------------------------------------------
enum { kSpL, kSpR, kSpFlash, kSpRed, kSpBlue };
void realFront(int z, int sig, u32 flash, int dx) {
  rpDraw(*kCF[z], dx, 0);
  if (g_lampWarn)  // a speed camera's warning: the lamps in its colour, blinking
    rpDraw(*kCFs[z * 5 + (g_lampGreen ? kSpBlue : kSpRed)], dx, 0, g_lampRed);
  else if (flash)
    rpDraw(*kCFs[z * 5 + kSpFlash], dx, 0, flash);
  if (sig & 1)
    rpDraw(*kCFs[z * 5 + kSpL], dx, 0, g_blinkE);
  if (sig & 2)
    rpDraw(*kCFs[z * 5 + kSpR], dx, 0, g_blinkE);
}
void realRear(int z, int sig, int dx, u32 k = 256) {
  rpDraw(*kCR[z], dx, 0, k);
  if (g_brakeE)
    rpDraw(*kCRs[z * 3 + 2], dx, 0, g_brakeE * k >> 8);
  if (sig & 1)
    rpDraw(*kCRs[z * 3], dx, 0, g_blinkE * k >> 8);
  if (sig & 2)
    rpDraw(*kCRs[z * 3 + 1], dx, 0, g_blinkE * k >> 8);
}
void realTop(int cx, int bottom, int dh, int sig, u32 k = 256) {  // from above, dh rows high
  const int dw = (int)hud::udiv((u32)(kC_T.w * dh), (u32)kC_T.h);
  g_carKeep = false;
  rpSize(kC_T, 0, cx - dw / 2, bottom - dh, dw, dh, false, k);
  if (sig & 1)
    rpSize(kC_TL, 1, cx - dw / 2, bottom - dh, dw, dh, false, g_blinkE);
  if (sig & 2)
    rpSize(kC_TR, 2, cx - dw / 2, bottom - dh, dw, dh, false, g_blinkE);
  g_carKeep = true;
}
void realSide(int step, int cx, int foot, bool left) {  // left: driving to the left
  const Rp &p = *kCS[step & 3];
  g_carKeep = false;
  if (left)
    rpSize(p, 1, cx - p.w / 2, foot - p.h, p.w, p.h, true);
  else
    rpDraw(p, cx - p.w / 2 - p.x, foot - p.h - p.y);
  g_carKeep = true;
}
