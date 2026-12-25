// The M light theme (menu HUD 테마 > M 라이트; nexthud_theme 10). Included from nexthud.h (inside namespace nexthud) after nexthudmtv.h.
// Idle: three beams or stripes of light (light blue, blue, red) fill one after another with the engine speed; over the limit all three
// turn red (mtvOverStep); the brake a red line under them. Intro: up one after another, then down to the engine speed.
// Integer only, no division by a variable; the light's maps are made beforehand (nexthudmbeam.h).
alignas(8) static const Rgb kMbCol[3] = { { 52, 168, 255 }, { 44, 66, 255 }, { 255, 34, 44 } };
// ---- the beams alone (nexthud_theme 10): the engine speed in three parts, one after another: light blue, blue, red
#include "nexthudmbeam.h"
alignas(8) static const short kMbRpm[2][4] = { { 0, 1000, 2000, 4000 }, { 0, 750, 1500, 3000 } };  // each beam's part: petrol (v1.7.1, the driver: his drives stay under 3600: the red was never seen), diesel
const int kMbTop = 5, kMbFoot = 82;  // the beams' rows; v1.7: they end above the brake's red line (rows 87 .. 91; they ran over it)
// len: each beam's lit part 0 .. 256; on: each beam 0 .. 256 (the intro); amber: how far amber (a turn signal on its side) 0 .. 256
alignas(8) int g_mbBar = 0;  // the stripes' width (nexthud_mbeam): 0 thin, 1 thick (round beams), 2 the M mark's width apart, 3 side by side
void mbBeams(const int *len, const int *on, const int *amber, int bright, int over, int brake) {
  alignas(8) static int acc[W * 3];
  const int th = g_mbBar ? 34 : 20, in0 = g_mbBar ? 12 : 4;
  for (int y = 0; y < 97; y++) {
    memset(acc, 0, sizeof acc);
    int fy = y < 12 ? y * 21 : y > kMbFoot ? (86 - y) * 64 : 256;
    fy = fy < 0 ? 0 : fy;
    fy = fy > 256 ? 256 : fy;
    for (int i = 0; i < 3; i++) {
      if (!on[i])
        continue;
      Rgb k = kMbCol[i];
      int r = k.r + ((255 - k.r) * over >> 8), g = k.g + ((30 - k.g) * over >> 8), b = k.b + ((26 - k.b) * over >> 8);
      r += (255 - r) * amber[i] >> 8, g += (134 - g) * amber[i] >> 8, b += (12 - b) * amber[i] >> 8;
      int f = fy * on[i] >> 8, tip = kMbFoot - ((kMbFoot - kMbTop) * len[i] >> 8), xo = (g_carDx ? 152 + (i - 1) * 56 : 138 + (i - 1) * 72) * 8;
      int xc = xo + (46 - y) * 27 / 8, xt = (xo + (46 - tip) * 27 / 8 + 4) >> 3, dy = tip - y, lit = f * bright >> 8;
      for (int x = 7; x < 270; x++) {
        int d = x * 8 - xc;
        d = d < 0 ? -d : d;
        int l = 0, w = 0;
        if (d < th) {  // the beam's middle: about 7 px (thin: 4), lit nearly white, its edges in its colour
          int c = d > th - 8 ? (th - d) * 32 : 256, hw = d > 10 ? 256 - (d - 10) * 7 : 256, o = 256;
          if (dy > 0)  // its tip rounded: a half circle 4 px high
            o = dy > 4 ? 0 : ((th - 3) * (th - 3) - d * d - dy * dy * 64) * 2;
          o = o < 0 || !len[i] ? 0 : o > 256 ? 256 : o;
          int un = c * f >> 10, li = c * lit >> 8;
          w = (li * hw >> 9) * o >> 8, l = ((li * 3 >> 2) * o + un * (256 - o)) >> 8;
        }
        int dg = d > in0 ? d - in0 : 0;  // the light round it begins at the thicker middle
        if (d < 200)
          l += kMbGlow[dg] * f >> 11;  // the whole beam's faint light: the three colours always there
        if (len[i]) {
          if (dy <= 0)
            l += d < 640 ? kMbGlow[dg] * lit >> 8 : 0;
          else if (dy < 64) {
            int e = x - xt;
            e = (e < 0 ? -e : e) * 2 - 3 < 0 ? 0 : ((e < 0 ? -e : e) * 2 - 3) >> 1;
            l += e < 80 ? kMbTip[dy * 80 + e] * lit >> 8 : 0;
          }
        }
        int *a = acc + x * 3;
        a[0] += (b * l >> 8) + w, a[1] += (g * l >> 8) + w, a[2] += (r * l >> 8) + w;
      }
    }
    int fl = brake && y >= 76 ? kMbFloor[y - 76] * brake >> 8 : 0;
    const int fx0 = g_carDx ? 46 : 7;  // the brake's line: clear of the gear column
    for (int x = 7; x < 270; x++) {
      int *a = acc + x * 3, e = x < fx0 + 33 ? (x < fx0 ? 0 : (x - fx0) * 7) : x > 236 ? (269 - x) * 7 : 231;
      if (fl)
        a[2] += fl * e >> 8, a[1] += fl * e >> 12, a[0] += fl * e >> 12;
      u8 *q = g_hud + (y * W + x) * 4;
      for (int j = 0; j < 3; j++)
        q[j] = (u8)(a[j] > 255 ? 255 : a[j]);
    }
  }
}
// the beams as wide as the M mark's stripes (the driver): the M TrackView intro's own stripes, 15 of 44 rows wide, here 84 rows high: 28 px
void mbStripes(const int *len, const int *on, const int *amber, int bright, int over, int brake) {
  alignas(8) static int acc[W * 3];
  const int hw = 112, pitch = g_mbBar == 3 ? 33 : g_carDx ? 46 : 56, mid = g_carDx ? (g_mbBar == 3 ? 152 : 154) : 138;  // half the width in 1/8 px; beside the gear column moved right
  for (int y = 0; y < 97; y++) {
    memset(acc, 0, sizeof acc);
    int fy = y < kMbTop || y > kMbFoot ? 0 : 256, gy = y < kMbTop ? (kMbTop - y) * 8 : y > kMbFoot ? (y - kMbFoot) * 8 : 0;
    for (int i = 0; i < 3; i++) {
      if (!on[i])
        continue;
      Rgb k = kMbCol[i];
      int r = k.r + ((255 - k.r) * over >> 8), g = k.g + ((30 - k.g) * over >> 8), b = k.b + ((26 - k.b) * over >> 8);
      r += (255 - r) * amber[i] >> 8, g += (134 - g) * amber[i] >> 8, b += (12 - b) * amber[i] >> 8;
      int tip = kMbFoot + 1 - ((kMbFoot + 1 - kMbTop) * len[i] >> 8), xc = (mid + (i - 1) * pitch) * 8 + (46 - y) * 27 / 8;
      bool full = y >= tip && len[i];
      int lit = on[i] * bright >> 8;
      // down the stripe a little darker; its lit end a bright edge
      int sh = 276 - ((y - kMbTop) * 3 >> 2), edge = full && y - tip < 4 ? 150 - (y - tip) * 36 : 0;
      int mc = mid * 8 + (46 - y) * 27 / 8;  // the three together: no light of one over another
      for (int x = 7; x < 270; x++) {
        int d = x * 8 - xc;
        d = d < 0 ? -d : d;
        int l = 0, w = 0, o = d - hw;
        if (o < 8 && fy) {
          int c = o > 0 ? (8 - o) * 32 : 256;  // its edge smooth
          int mid = 256 - (d * d >> 7);  // full colour, a little deeper to its edges
          if (full)
            l = (sh * mid >> 8) * lit >> 8, w = (edge + (d < 72 ? (72 - d) * 3 >> 3 : 0)) * lit >> 8;
          else
            l = 42 * on[i] >> 8;
          l = l * c >> 8, w = w * c >> 8;
        }
        int q = (o > 0 ? o : 0) + gy;  // the light round the lit part
        int md = x * 8 - mc;
        md = md < 0 ? -md : md;
        bool group = g_mbBar == 3 && o > 0 && md < pitch * 8 + hw && !gy;
        if (len[i] && !group && y < 86 && (o > 0 || gy || !full)) {  // no light on the brake's line
          int up = y < tip ? (tip - y) * 8 : 0;
          q += up;
          if (q > 0 && q < 640)
            l += (kMbGlow[q] * lit * (full || o > 0 || gy ? 5 : 2) >> 11) * (full && fy && o > 0 && o < 8 ? o : 8) >> 3;  // not twice at its smooth edge
        }
        if (!l && !w)
          continue;
        int *a = acc + x * 3;
        a[0] += (b * l >> 8) + w, a[1] += (g * l >> 8) + w, a[2] += (r * l >> 8) + w;
      }
    }
    int fl = brake && y >= 76 ? kMbFloor[y - 76] * brake >> 8 : 0;
    const int fx0 = g_carDx ? 46 : 7;  // the brake's line: clear of the gear column
    for (int x = 7; x < 270; x++) {
      int *a = acc + x * 3, e = x < fx0 + 33 ? (x < fx0 ? 0 : (x - fx0) * 7) : x > 236 ? (269 - x) * 7 : 231, fz = fl * e >> 8;
      u8 *q = g_hud + (y * W + x) * 4;
      for (int j = 0; j < 3; j++) {
        int v = (a[j] > 255 ? 255 : a[j]) * (256 - fz) >> 8;  // the brake's line over the stripes
        v += j == 2 ? fz : fz >> 4;
        q[j] = (u8)(v > 255 ? 255 : v);
      }
    }
  }
}
void mbParts(int rpm, int *len) {  // the engine speed over the three parts
  for (int i = 0; i < 3; i++) {
    const short *p = kMbRpm[g_diesel ? 1 : 0];
    int a = rpm - p[i], n = p[i + 1] - p[i];
    len[i] = a <= 0 ? 0 : a >= n ? 256 : (int)hud::udiv((u32)a * 256, (u32)n);
  }
}
alignas(8) int g_mbRpm = 0;
void mbeamIdle(const State &st, u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? g_rpm > 9999 ? 9999 : g_rpm : 0, was = g_mbRpm;
  g_mbRpm += (target - g_mbRpm) * 96 >> 8;
  if (target - g_mbRpm < 20 && g_mbRpm - target < 20)
    g_mbRpm = target;
  if (g_mbRpm != was)
    g_fastUntil = now + 200;
  mtvOverStep(mtvSpeeding(st.speed), now);
  int len[3], on[3] = { 256, 256, 256 }, amber[3] = { 0, 0, 0 };
  mbParts(g_mbRpm, len);
  for (int i = 0; i < 3; i++)
    len[i] += (256 - len[i]) * g_mtvOver >> 8;  // over the limit: all three, whole and red
  int lv = 206 + (st.speed > 0 ? (st.speed > 1200 ? 1200 : st.speed) * 50 / 1200 : 0);
  lv = g_mtvOver ? lv + ((g_mtvOverLv - lv) * g_mtvOver >> 8) : lv;
  (g_mbBar > 1 ? mbStripes : mbBeams)(len, on, amber, lv, g_mtvOver, (int)g_brakeE);
}
void playMbeamIntro(u32 &seq) {
  extern int g_rpm;
  int end[3];
  g_mbRpm = g_rpm > 0 ? g_rpm > 9999 ? 9999 : g_rpm : 750;
  mbParts(g_mbRpm, end);
  bool ok = true;
  for (int f = 0; f < 52 && ok; f++) {
    clear();
    int len[3], on[3], amber[3] = { 0, 0, 0 };
    for (int i = 0; i < 3; i++) {
      int k = f - 2 - i * 7;  // up one after another, held, then down to the engine speed
      on[i] = k < 0 ? 0 : k > 6 ? 256 : k * 42;
      int u = k < 0 ? 0 : k > 13 ? 256 : 256 - (13 - k) * (13 - k) * 256 / 169;
      int t = f < 34 ? 0 : (f - 33) * 15;
      t = t > 256 ? 256 : t;
      t = 256 - ((256 - t) * (256 - t) >> 8);
      len[i] = u + ((end[i] - u) * t >> 8);
    }
    (g_mbBar > 1 ? mbStripes : mbBeams)(len, on, amber, 220, 0, 0);
    ok = g_out.presentRaw(g_hud, ++seq);
    alive(nowMs());
    sleepMs(40);
  }
}
