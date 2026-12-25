// v1.7: a car in the blind spot: the door mirrors' lamps (g_lamp, nexthudcds.h) as amber light down the HUD's edge on that side, over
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

void drawBlind(u32 now) {
  alignas(8) static const u8 kFall[26] = { 128, 117, 107, 98, 89, 80, 72, 64, 57, 50, 44, 38, 33, 28, 23, 19, 16, 12, 10, 7, 5, 3, 2, 1, 0, 0 };  // the glow inwards, k / 256
  alignas(8) static u32 tOn[2];
  alignas(8) static int was[2];
  const Rgb c = { 255, 158, 20 };
  for (int s = 0; s < 2; s++) {
    const int v = now - g_lampBeatMs < 2000 ? g_lamp[s] : 0;  // the values' writer (the HMI) stopped: never an old lamp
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
    for (int y = 22; y < 126; y++) {
      int e = y - 22 < 125 - y ? y - 22 : 125 - y;
      e = e >= 31 ? 256 : (e + 1) * 8;
      const int a = e * k >> 8;
      for (int i = 0; i < 26; i++)
        lightAdd(s ? 269 - i : 7 + i, y, c, (i < 3 ? 256 : i == 3 ? 170 : kFall[i]) * a >> 8);
    }
  }
}
