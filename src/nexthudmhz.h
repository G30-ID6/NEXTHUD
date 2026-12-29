// v2.1 (GitHub issue #31, the driver: "all three to choose from"): the M line theme (menu HUD 테마 > M 라인; nexthud_theme 12). The M
// light's family (g_mbLight: its letters, its turn signals, its sport gauges, its blind spot places), its own gauge: one light in the
// three M colours just over the info lines, filled from the left by the engine speed (mbParts), the screen above it left dark.
// Its shape (nexthud_mhz): 0 a curve, the light rising from it, 1 a thin line, 2 bars cut aslant as the M mark. The brake: all of it red.
// Over the limit: only the warning's words (the red is the brake's). With the lights on (nightTone): amber, orange, red, the letters orange.
// Included from nexthudmback.h. Integer only, no division by a variable but udiv, once a picture.
#pragma once
alignas(8) int g_mhShape = 0;
alignas(8) bool g_mHz = false;
alignas(8) static const Rgb kMhDay[3] = { { 52, 168, 255 }, { 50, 76, 255 }, { 255, 34, 44 } };
alignas(8) static const Rgb kMhNight[3] = { { 255, 184, 64 }, { 255, 98, 22 }, { 255, 22, 30 } };
int mhX0() { return (g_carDx ? 50 : 0) + (g_carDx ? 0 : g_mhShape == 1 ? 30 : g_mhShape == 2 ? 24 : 16); }  // beside the gear column: right of it
int mhX1() { return g_mhShape == 1 ? 247 : g_mhShape == 2 ? 253 : 261; }
alignas(8) static u8 s_mhGlow[4][512];  // the light by its distance squared (1/16 px2): 0 .. 1023 by fours, then by 256s; [3] the bright end
void mhTables() {
  alignas(8) static const int kA[4] = { 102, 77, 102, 192 }, kW[4] = { 34 * 16, 7 * 16, 20 * 16, 5 * 16 };
  for (int t = 0; t < 4; t++)
    for (int i = 0; i < 512; i++) {
      const int r = i < 256 ? i * 4 + 2 : (i - 256) * 256 + 128;
      int v = hud::udiv(kA[t] * kW[t], kW[t] + r);
      if (t == 3)
        v = r >= 4096 ? 0 : v * (4096 - r) >> 12;
      s_mhGlow[t][i] = (u8)v;
    }
}
inline int mhLight(int t, int r) { return r < 1024 ? s_mhGlow[t][r < 0 ? 0 : r >> 2] : r < 65536 ? s_mhGlow[t][256 + (r >> 8)] : 0; }
inline int mhLim(int v) { return v < 0 ? 0 : v > 256 ? 256 : v; }
void mhDraw(const int *len, int lv, int brake, int night) {
  alignas(8) static bool made = false;
  if (!made)
    mhTables(), made = true;
  const int shape = g_mhShape, x0 = mhX0(), x1 = mhX1(), w = x1 - x0, red = mhLim(brake * 41 >> 5);
  int p = len[0] + len[1] + len[2];  // of 768
  p += (768 - p) * red >> 8;
  const int seg = w * 16 * 21846 >> 16, tip = x0 * 16 + (w * 16 * p * 341 >> 18), th = shape == 1 ? 21 : shape == 2 ? 67 : 19;
  alignas(8) int c[3][3];
  for (int i = 0; i < 3; i++) {
    const Rgb &a = kMhDay[i], &b = kMhNight[i];
    int v[3] = { a.b + ((b.b - a.b) * night >> 8), a.g + ((b.g - a.g) * night >> 8), a.r + ((b.r - a.r) * night >> 8) };
    alignas(8) static const int kRed[3] = { 34, 30, 255 };
    for (int j = 0; j < 3; j++)
      c[i][j] = (v[j] + ((kRed[j] - v[j]) * red >> 8)) * lv >> 8;
  }
  // each column's own: the curve's row (1/16 px), its colour (one flowing into the next), its fading ends, the picture's edges
  alignas(8) static short row[W], end[W], edge[W];
  alignas(8) static int col[W][3];
  const int bend = hud::udiv(416 << 16, (w + 3) * (w + 3));
  for (int x = 7; x < 270; x++) {
    const int u = (x - x0) * 16, q = 2 * x - x0 - x1;
    row[x] = (short)(shape == 0 ? 992 + (int)((u32)(q * q) * (u32)bend >> 16) : shape == 1 ? 82 * 16 : 79 * 16);
    end[x] = (short)(shape == 0 ? mhLim(u * 15 >> 5) * mhLim((x1 - x) * 15 >> 1) >> 8 : 256);
    const int e = (x - 7) * 18, f = (269 - x) * 18;
    edge[x] = (short)mhLim(e < f ? e : f);
    if (shape)
      continue;
    int m = 0, r = u - seg / 2;  // from one part's middle to the next one's
    if (r >= seg)
      m = 1, r -= seg;
    if (m == 1 && r >= seg)
      m = 2, r = 0;
    r = mhLim(((r < 0 ? 0 : r) * hud::udiv(65536, seg) >> 8) * 5 / 3 - 85);
    r = r * r * (768 - 2 * r) >> 16;
    for (int j = 0; j < 3; j++)
      col[x][j] = c[m][j] + ((c[m < 2 ? m + 1 : 2][j] - c[m][j]) * r >> 8);
  }
  const int hi = 320 + (544 * p * 341 >> 18), inv = hud::udiv(65536, hi), up = 87 + (43 * red >> 8);  // the light over the curve: 20 .. 54 px high
  const bool lit = p > 3, dot = shape != 1 && lit && p < 765;
  for (int y = 4; y < 97; y++) {
    const int fy = y > 87 ? (97 - y) * 28 : 256, lean = shape == 2 ? (y - 80) * 8 : 0;
    for (int x = 7; x < 270; x++) {
      const int u = x * 16 + lean, s = u - x0 * 16, dy = y * 16 - row[x], d = dy < 0 ? -dy : dy;
      if (shape && d > 420)
        continue;
      const int k = s < seg ? 0 : s < seg * 2 ? 1 : 2;
      int core = mhLim((th - d + 8) * 16);
      if (core) {
        if (shape) {
          const int in = s - k * seg, o = (k + 1) * seg - s, half = shape == 1 ? 19 : 38;
          const int n = in < o ? (k ? in - half : in) : (k < 2 ? o - half : o);
          core = core * mhLim((n + 8) * 16) >> 8;
        } else
          core = core * end[x] >> 8;
      }
      const int on = mhLim((tip - u + 8) * 16);
      int a = core * (43 + (213 * on >> 8)) >> 8, wh = core * on >> 8;
      wh = shape == 2 ? wh * 77 * mhLim(256 - ((dy + 19 < 0 ? -dy - 19 : dy + 19) * 853 >> 7)) >> 16 : wh * 72 >> 8;
      if (lit) {
        const int dx = u > tip ? u - tip : s < 0 ? -s : 0, dd = d > th ? d - th : 0;
        int g = dx > 1020 ? 0 : mhLight(shape, (dd * dd + dx * dx) >> 4) * edge[x] >> 8;
        if (!shape)
          g = g * end[x] >> 8;
        if (d <= th && u <= tip)
          g = g * 77 >> 8;
        if (dot && u - tip < 260 && tip - u < 260) {  // the bright end
          const int t = (u - tip) * (u - tip) + (shape == 2 ? dy * dy * 90 >> 8 : dy * dy);
          wh += mhLight(3, t >> 4);
        }
        if (!shape && dy < 0 && u < tip + 224) {  // the light rising from the curve
          const int r = 256 - (d * inv >> 8);
          if (r > 0)
            g += (up * (r * r >> 8) >> 8) * (end[x] * mhLim((tip + 224 - u) * 102 >> 8) >> 8) >> 8;
        }
        a += g * fy >> 8;
      }
      if (!a && !wh)
        continue;
      wh = wh * lv >> 8;
      const int *cc = shape ? c[k] : col[x];
      u8 *q = g_hud + (y * W + x) * 4;
      for (int j = 0; j < 3; j++) {
        const int v = (cc[j] * a >> 8) + wh;
        q[j] = (u8)(v > 255 ? 255 : v);
      }
    }
  }
}
void mhIdle(const State &st, const int *len, u32 now) {
  alignas(8) static int night = 0;
  alignas(8) static u32 last = 0;
  const u32 dt = now - last;
  last = now;
  const int was = night, to = nightOn() ? 256 : 0;  // over as nightTone's letters; another screen was on meanwhile: at once
  night = dt > 1000u ? to : mhLim(night + (to ? (int)(dt * 2 / 5) : -(int)(dt * 2 / 5)));
  if (night != was)
    g_fastUntil = now + 200;
  // the drive mode's name stands where the curve does (the driver: "check what overlaps"): the curve goes meanwhile, then comes again
  alignas(8) static int show = 256;
  const bool ban = !g_mhShape && g_banUntil && (int)(now - g_banUntil) < 0;
  const int had = show;
  show = dt > 1000u ? (ban ? 0 : 256) : mhLim(show + (ban ? -(int)dt : (int)(dt * 2 / 3)));
  if (show != had)
    g_fastUntil = now + 200;
  if (!show)
    return;
  mhDraw(len, (206 + (st.speed > 0 ? (st.speed > 1200 ? 1200 : st.speed) * 50 / 1200 : 0)) * show >> 8, (int)g_brakeE, night);
}
