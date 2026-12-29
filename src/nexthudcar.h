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
void rpDraw(const Rp &p, int dx, int dy, u32 k = 256, int yMax = H) {  // at its own place, moved by dx, dy
  if (!k)
    return;
  k = k > 256 ? 256 : k;
  const u8 *d = p.d;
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
        rpPx(p.x + dx + x, p.y + dy + y, p.pal + i * 4, k);
      if (++x == p.w)
        x = 0, y++;
    }
  }
}
void rpDrawM(const Rp &p, u32 k = 256) {  // at its own place, the whole screen mirrored left to right
  const u8 *d = p.d;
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
        rpPx(W - 1 - (p.x + x), p.y + y, p.pal + i * 4, k);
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
  const u8 *o = rpOpen(p, slot);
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
          const u8 *c = p.pal + o[v * p.w + u] * 4;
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
  rpSize(kC_T, 0, cx - dw / 2, bottom - dh, dw, dh, false, k);
  if (sig & 1)
    rpSize(kC_TL, 1, cx - dw / 2, bottom - dh, dw, dh, false, g_blinkE);
  if (sig & 2)
    rpSize(kC_TR, 2, cx - dw / 2, bottom - dh, dw, dh, false, g_blinkE);
}
void realSide(int step, int cx, int foot, bool left) {  // left: driving to the left
  const Rp &p = *kCS[step & 3];
  if (left)
    rpSize(p, 1, cx - p.w / 2, foot - p.h, p.w, p.h, true);
  else
    rpDraw(p, cx - p.w / 2 - p.x, foot - p.h - p.y);
}
