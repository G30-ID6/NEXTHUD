alignas(8) extern int g_dvNight;
// v1.8-test19: the other vehicles of the drive view (the driver's picture of a plain car, nine directions: nexthudotherart.h). Those ahead
// come from the front camera (nexthudcamq.h), those behind at a side from the rear corners' parking sensors (near, with a distance) or the
// door mirrors' lamps (a place of their own, no distance). One that goes along the road stands in the middle of its lane, drawn from behind
// or from the front and leaning as the lane does there on the screen; another by the way it moves. Placed to a sixteenth of a pixel.
#include "nexthudotherart.h"
void mpOurs(int s, int &x, int &y);
void mpTo(int x, int y, int &vx, int &vz);
void mpUnit(int x, int y, int &ux, int &uy);
extern int g_mpS;
alignas(8) bool g_dvMap = false;   // this picture's road is the map's
alignas(8) int g_dvLat = 0;        // how far the lane's middle lies to our right (1/256 m), eased; g_dvLat0: added to the drawn road's places
alignas(8) int g_laneC = 0, g_laneW = 0;  // from the camera's lanes (nexthudlane.h): its middle to the right of us, its width; 0 not known
struct DvCar1 {
  int k, x, z;   // its lane from ours (+ right), 50: along the road at x, 99: not along it; to the right, ahead (1/256 m of the real road)
  int deg;       // where it goes: 0 as we do, 90 to the left, 180 towards us
  int a;         // its strength, of 256
  bool red;
  int id;        // whose picture is remembered, -1 none
  // v2.0.2-test44 (the driver: "they still go sideways"): a place "so far along our way" bends with it: one going straight on beyond the junction
  // where we turn lay on our turning and slid along it as we came near. There by where it really is from us
  int px = 0, pz = 0, fr = 0;  // to the right, ahead; how much by that, of 256
};
alignas(8) DvCar1 g_dvCars[24];
alignas(8) int g_dvCarN = 0;
int dvPart(int a, int b) {  // a * 256 / b, signs kept
  const u32 q = hud::udiv((u32)(a < 0 ? -a : a) << 8, (u32)(b < 0 ? -b : b ? b : 1));
  return (a < 0) != (b < 0) ? -(int)q : (int)q;
}
// a view's place: to the right, ahead (the real length; the picture's is half); on the map along its way
void dvAt(int k, int x, int z, int &vx, int &vz) {
  if (g_dvMap) {
    int px, py, qx, qy, ux, uy;
    mpOurs(g_mpS + z, px, py), mpOurs(g_mpS + z + 300, qx, qy);
    mpUnit(qx - px, qy - py, ux, uy);
    const int o = k < 50 ? k * 845 : x - g_dvLat;
    mpTo(px + (o * uy >> 12), py - (o * ux >> 12), vx, vz);
    return;
  }
  vx = k < 50 ? k * 947 : x - g_dvLat, vz = z >> 1;
}
// one picture: its foot at cx, fy (1/16 px), sc px of the screen a px of the picture (x 4096), lean (x to y, of 256; about its middle or,
// for a car seen from behind, only above its foot)
void otDraw(const OtPic &p, bool mirror, int cx, int fy, int sc, int lean, bool foot, int al, bool red, int wf = 256) {  // wf: its width, x 256
  if (sc < 160 || al < 8)
    return;
  const int inv = (int)hud::udiv(4096u * 4096u, (u32)sc);  // px of the picture a px of the screen, x 4096
  const int inx = wf == 256 ? inv : (int)hud::udiv((u32)inv * 256u, (u32)wf);
  const int dh = (p.h * sc >> 12) + 2, up = lean < 0 ? -lean : lean, dw = ((p.w * sc >> 12) * wf >> 8) + 4 + (dh * up >> 8);
  const int x0 = (cx >> 4) - dw / 2 - 1, x1 = (cx >> 4) + dw / 2 + 2, y1 = (fy >> 4) + 1, y0 = y1 - dh - 1;
  const int n = inv < 9000 ? 2 : inv < 14000 ? 3 : 4;
  const u32 per = n == 2 ? 16384u : n == 3 ? 7282u : 4096u;  // 65536 / (n x n)
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < 148; y++) {
    int e = al * (y > 136 ? (148 - y) * 256 / 12 : 256) >> 8;
    for (int x = x0 < 7 ? 7 : x0; x <= x1 && x < 270; x++) {
      u32 L = 0, A = 0;
      for (int j = 0; j < n; j++) {
        const int ys = y * 16 + (n == 2 ? 4 + 8 * j : n == 3 ? 3 + 5 * j : 2 + 4 * j);
        const int hgt = fy - ys;  // over its foot, 1/16 px
        const int v = p.h - 1 - ((hgt * (inv >> 4)) >> 12);
        if (hgt < 0 || (u32)v >= (u32)p.h)
          continue;
        const int all = p.h * sc >> 8, part = foot ? hgt - (all * 51 >> 8) : hgt - (all >> 1);  // 1/16 px
        const int shift = foot && part < 0 ? 0 : lean * part >> 8;
        for (int i = 0; i < n; i++) {
          const int xs = x * 16 + (n == 2 ? 4 + 8 * i : n == 3 ? 3 + 5 * i : 2 + 4 * i);
          int u = ((xs - cx + shift) * (inx >> 4) >> 12) + (p.w >> 1);
          if (mirror)
            u = p.w - 1 - u;
          if ((u32)u >= (u32)p.w)
            continue;
          const u8 *c = p.d + (v * p.w + u) * 2;
          L += c[0] * c[1], A += c[1];
        }
      }
      if (!A)
        continue;
      const u32 l = hud::udiv(L, A), a = (A * per >> 16) * (u32)e >> 8;  // 0 .. 255
      int r = l * kOtR >> 8, g = l * kOtG >> 8, b = l * kOtB >> 8;
      if (red)
        r = l > 220 ? 255 : (int)(l * 296 >> 8), g = l * 96 >> 8, b = l * 88 >> 8, r = r > 255 ? 255 : r;
      u8 *q = g_hud + (y * W + x) * 4;
      q[0] = (u8)(q[0] + ((b - q[0]) * (int)a >> 8)), q[1] = (u8)(q[1] + ((g - q[1]) * (int)a >> 8)), q[2] = (u8)(q[2] + ((r - q[2]) * (int)a >> 8));
    }
  }
}
void mpReal(int x, int z, int &vx, int &vz);
void mpBack(int vx, int vz, int &x, int &y);
void mpFwd(int x, int y, int &vx, int &vz);
int mpTile();
void mpUnit(int x, int y, int &ux, int &uy);
// v2.0.2-test46: a vehicle rolls on its wheels: ahead or back, across only as it rolls (up to 17 degrees aside of the way it points), whatever the
// camera's distance and our own place correct meanwhile. Its place on the map is kept and goes after the told one like that; too far off: at once
void dvRoll(const DvCar1 &c, int &vx, int &vz) {
  struct Roll {
    u32 t;
    int x, y, tile;  // x 16
  };
  alignas(8) static Roll g_roll[28];
  Roll &r = g_roll[c.id];
  int wx, wy;
  mpBack(vx, vz, wx, wy);
  int hx, hz;  // the way it points, in the view
  if (c.k != 99) {
    int ax, az, bx, bz;
    dvAt(c.k, c.x, c.z, ax, az), dvAt(c.k, c.x, c.z + 700, bx, bz);
    hx = bx - ax, hz = (bz - az) * 2;
    if (c.deg > 90 && c.deg < 270)  // against us
      hx = -hx, hz = -hz;
  } else
    hx = -hud::isin(c.deg % 360) >> 3, hz = hud::isin((c.deg + 90) % 360) >> 3;
  int ox, oy, ux, uy;
  mpBack(0, 0, ox, oy), mpBack(hx, hz >> 1, ux, uy);
  mpUnit(ux - ox, uy - oy, ux, uy);
  const int dt = (int)(g_dvT - r.t), tile = mpTile();
  int ex = wx - (r.x >> 4), ey = wy - (r.y >> 4);
  const bool on = r.t && dt >= 0 && dt < 400 && r.tile == tile && ex < 1800 && ex > -1800 && ey < 1800 && ey > -1800;
  if (!on)
    r.x = wx * 16, r.y = wy * 16;
  else if (dt) {
    int al = (ex * ux + ey * uy) >> 12;
    const int bk = -(al < -1000 ? dt * 3 / 2 : dt * 3 / 4);  // backwards at most 3 m a second (6 from 4 m off): its distance was told too large before
    al = al < bk ? bk : al;
    const int ac = (ex * uy - ey * ux) >> 12, m = al < 0 ? -al : al, b = ac < 0 ? -ac : ac;
    const int by = m * 77 / 256 * 16 + dt * (b > 700 ? 6 : 1);  // across at most, x 16: 0.24 m a second besides, 1.5 when more than 2.7 m off
    const int go = ac * 16 * dt / 250, g2 = go > by ? by : go < -by ? -by : go;
    r.x += (al * 16 * (ux >> 2) >> 10) + (g2 * (uy >> 2) >> 10), r.y += (al * 16 * (uy >> 2) >> 10) - (g2 * (ux >> 2) >> 10);
  }
  r.t = g_dvT, r.tile = tile;
  const int tx = vx;
  mpFwd(r.x >> 4, r.y >> 4, vx, vz);
  // beside us it never touches us (2.5 m aside at least where it is told beside us, as large as the pictures are): from 25 m ahead on, more and more; hardly aside of us: only where it would touch, it may stand before us
  const int at = tx < 0 ? -tx : tx, far1 = at > 420 ? 3500 : 1412, nr = vz > far1 ? 0 : at > 420 ? (vz < 1500 ? 256 : (3500 - vz) >> 3) : (vz < 900 ? 256 : (1412 - vz) >> 1), need = 660 * nr >> 8, is = tx < 0 ? -vx : vx;
  if (nr && at > 220 && is < need) {
    const int st = on && dt < 400 ? dt * 5 / 4 : 2000, to = is + st < need ? is + st : need;  // over at 5 m a second at most
    vx = tx < 0 ? -to : to;
    mpBack(vx, vz, wx, wy);
    r.x = wx * 16, r.y = wy * 16;
  }
}
void dvCarAt(const DvCar1 &c) {
  int vx, vz;
  dvAt(c.k, c.x, c.z, vx, vz);
  if (c.fr && g_dvMap) {
    int tx, tz;
    mpReal(c.px, c.pz, tx, tz);
    vx += (tx - vx) * c.fr >> 8, vz += (tz - vz) * c.fr >> 8;
  }
  int rox = -vx, roz = -vz;
  if (g_dvMap && c.id >= 0 && c.id < 28)
    dvRoll(c, vx, vz);
  rox += vx, roz += vz;  // how far from the told place it is drawn
  const int vz0 = vz;
  const int d = vz + g_dvD0;
  if (d < 700 || vz0 > 11000)
    return;
  // the foot's place to 1/16 px (dvP gives eighths: the distance's own steps showed)
  const int lat = g_dvMap ? 0 : g_dvLat;
  auto at = [&](int x, int z, int &sx, int &sy) {
    const int dd = z + g_dvD0 < 300 ? 300 : z + g_dvD0;
    x += lat;
    const int q = (int)hud::udiv((u32)(x < 0 ? -x : x) * 2u * (u32)g_dvF, (u32)dd);
    sx = 2216 + (x < 0 ? -q : q), sy = g_dvHz * 2 + (int)hud::udiv((u32)g_dvNum * 2u, (u32)dd);
  };
  int sx, sy;
  at(vx, vz, sx, sy);
  // its size: as ours at our place (29 px of the picture a metre; ours is four fifths of its pictures); behind us no larger
  const int dn = d < g_dvD0 ? g_dvD0 : d;
  int sc = (int)hud::udiv(44800u * 4096u / 29u * 10u / 16u, (u32)dn);
  if (g_hiW)  // v2.0-test16: as much larger than life as ours
    sc = (int)((u32)sc * (u32)(g_dvF * (256 + (g_hiW * 150 >> 8)) / 1400) >> 8);
  int al = c.a;
  if (vz0 > 8000)
    al = al * (11000 - vz0) / 3000;
  int deg = c.deg;
  deg = deg > 180 ? deg - 360 : deg;
  const bool along = c.k != 99;
  // v1.8-test21: which picture: kept until another fits clearly better (9 degrees; along the road: the lean well over its limit), then one
  // into the other in 0.2 s: no flicker between two of them
  struct Was {
    u32 seen, t;
    signed char pic, old;
    bool mir, oldMir, along;
    int wd;  // v1.8-test24: how wide it is drawn (px of its pictures x 16): from one picture's width to the next's as it turns, not in steps
  };
  alignas(8) static Was g_was[28];
  const u32 now = g_dvT;
  Was none = { 0, 0, -1, -1, false, false, false, 0 };
  Was &w = c.id >= 0 && c.id < 28 ? g_was[c.id] : none;
  if (&w == &none || !w.seen || now - w.seen > 700)
    w.pic = w.old = -1, w.wd = 0;
  const int since = w.wd ? (int)(now - w.seen) : 0;
  w.seen = now ? now : 1;
  int lean = 0, pic, wide = 0;
  bool mir;
  if (along) {
    int wx, wz, tx, ty;
    dvAt(c.k, c.x, c.z + 700, wx, wz);
    at(wx + rox, wz + roz, tx, ty);
    lean = sy - ty > 3 ? dvPart(sx - tx, sy - ty) : 0;  // x to y going down, towards us
    if (!g_dvMap && deg < 90 && deg > -90) {  // v2.0-test20: without the map we look from nearer: the lanes lean more, the cars looked turned
      lean = lean * 5 >> 3;
      lean = lean > 230 ? 230 : lean < -230 ? -230 : lean;
    }
    lean = lean > 400 ? 400 : lean < -400 ? -400 : lean;
    const bool back = deg < 90 && deg > -90, half = w.pic == 1 || w.pic == 7;
    const int ab = lean < 0 ? -lean : lean, side = back ? 1 : 7;
    pic = ab > (half && w.along ? 115 : w.pic < 0 ? 133 : 150) ? side : back ? 0 : 8;  // half turned, or straight
    mir = pic == side && (back ? lean < 0 : lean > 0);
  } else {
    // by the way it goes on the drawn road (its length is half: the angle as it shows), seen from where we stand
    const int f = hud::isin((deg + 450) % 360) >> 1, l = hud::isin((deg + 360) % 360);
    int show = 0, bs = -0x7fffffff;
    for (int a = -180; a < 180; a += 5) {
      const int q = f * hud::isin((a + 450) % 360) + l * hud::isin((a + 360) % 360);
      if (q > bs)
        bs = q, show = a;
    }
    int see = show + dvPart(vx * 28, d) / 256;
    see = see > 180 ? see - 360 : see < -180 ? see + 360 : see;
    const int as = see < 0 ? -see : see;
    for (int i = 0; i < 8; i++)
      if (as >= kOt[i].deg && as <= kOt[i + 1].deg)
        wide = kOt[i].w * 16 + (kOt[i + 1].w - kOt[i].w) * (int)hud::udiv((u32)(as - kOt[i].deg) * 256u, (u32)(kOt[i + 1].deg - kOt[i].deg)) / 16;
    auto off = [&](int i) { return kOt[i].deg > as ? kOt[i].deg - as : as - kOt[i].deg; };
    pic = 0;
    for (int i = 1; i < 9; i++)
      if (off(i) < off(pic))
        pic = i;
    if (w.pic >= 0 && !w.along && off(w.pic) < off(pic) + 9)
      pic = w.pic;
    mir = w.pic >= 0 && (as < 6 || as > 174) ? w.mir : see < 0;
  }
  if (w.pic < 0)
    w.pic = (signed char)pic, w.mir = mir;
  else if (pic != w.pic || (mir != w.mir && pic != 0 && pic != 8)) {
    w.old = w.pic, w.oldMir = w.mir, w.t = now;
    w.pic = (signed char)pic, w.mir = mir;
  }
  w.along = along;
  if (along)
    w.wd = kOt[pic].w * 16;
  else {
    const int c = since > 150 ? 150 : since < 0 ? 0 : since, e = wide - w.wd;
    w.wd = w.wd ? w.wd + (e > 8 || e < -8 ? e * c / 150 : e) : wide;
    if (e > 24 || e < -24)
      g_fastUntil = now + 200;
  }
  auto widthOf = [&](int i) {
    const int f = (int)hud::udiv((u32)w.wd * 16u, (u32)kOt[i].w);
    return f < 140 ? 140 : f > 420 ? 420 : f;
  };
  auto draw = [&](int i, bool m, int a) {
    if (a <= 8)
      return;
    if (!along)
      otDraw(kOt[i], m, sx, sy, sc, 0, false, a, c.red, widthOf(i));
    else if (i == 0 || i == 8)
      otDraw(kOt[i], false, sx, sy, sc, lean * 7 >> 3, true, a, c.red);
    else {
      const int nat = i == 1 ? (m ? -195 : 195) : i == 7 ? (m ? 256 : -256) : 0;
      otDraw(kOt[i], m, sx, sy, sc, i == 1 || i == 7 ? lean - nat : 0, false, a, c.red);
    }
  };
  const int t = w.old >= 0 ? (int)(now - w.t) * 256 / 200 : 256;
  if (t < 256) {
    draw(w.old, w.oldMir, t < 128 ? al : al * (256 - t) >> 7);
    g_fastUntil = now + 100;
  } else
    w.old = -1;
  draw(w.pic, w.mir, t < 128 ? al * t >> 7 : al);
  const int offA = lean < 0 ? -lean : lean, offD = deg < 0 ? -deg : deg, offB = offD > 90 ? 180 - offD : offD, offL = offA > 120 || offB > 16 ? 0 : (120 - offA) * (16 - offB) >> 1;
  if (g_dvNight > 0 && along && (pic == 0 || pic == 8) && !c.red && offL > 0) {  // v2.0-test21: at night their lamps: red ahead of us, white against us, their light on the road
    const bool back = pic < 4;
    const int wp = (int)((u32)kOt[back ? 0 : 8].w * (u32)sc >> 12), hp = (int)((u32)kOt[back ? 0 : 8].h * (u32)sc >> 12), y0 = (sy >> 4) - hp * (back ? 46 : 38) / 100, mx = (sx >> 4) - (lean * hp * 2 / 5 >> 8);
    const int rr = wp < 8 ? 2 : wp / 4, in = (al * g_dvNight >> 8) * (offL > 256 ? 256 : offL) >> 8, R = back ? rr : rr * 3 / 2;
    const u32 iv = hud::udiv(65536u, (u32)(R * R + 1));
    for (int s = -1; s <= 1; s += 2)
      for (int y = -R; y <= R; y++)
        for (int x = -R; x <= R; x++) {
          const int e = 256 - (int)((u32)(x * x + y * y) * iv >> 8);
          if (e > 0)
            lightAdd(mx + s * wp * 36 / 100 + x, y0 + y, back ? Rgb{ 255, 26, 18 } : Rgb{ 235, 242, 255 }, (e * e >> 8) * in * (back ? 5 : 6) >> 11);
        }
  }
}
// a vehicle behind at a side: s 0 left, 1 right. How near: the rear corner's sensor (cm), only slowly and on a road; else the mirror's lamp
struct DvSide {
  u32 goT;  // since when it goes on after the lamp
  u32 seen, first, lampT, lit0, past;  // lit0: since when the lamp is lit; past: a car last fell back beside us there
  int w, rz, tk;                       // test60: how fast it comes, 1/256 m a second; its place finer (x 1000); how long the lamp was lit
  int cm, z, a, go;                    // go: after the lamp: 1 on ahead, -1 back
  bool mute;                           // the camera has it: not from this lighting of the lamp again
};
alignas(8) DvSide g_dvSide[2];
extern int g_pdcR[6];
extern bool g_dvPark;
bool dvSideOn(int s) { return g_dvSide[s].a > 40; }  // one is drawn there: the mirror's lamp, the rear corner's sensor
// v1.8-test29: the camera has it now: where it was drawn; not drawn from the lamp any more
bool dvSideTake(int s, int &z) {
  DvSide &v = g_dvSide[s];
  if (v.a < 30 || v.go < 0)
    return false;
  z = v.z, v.a = 0, v.go = 0, v.lampT = 0, v.lit0 = 0, v.mute = true;
  return true;
}
void dvSidePast(int s, u32 now) { g_dvSide[s].past = now ? now : 1; }
bool dvSideRed(int s) { return g_dvSide[s].a > 40 && (g_turnNow == s + 1); }
extern int g_cqRun;  // nexthudcamq.h: the menu's "vehicles around"
bool dvPicked(int s, int z) {  // v2.0.2-test37: one is drawn on that side of us at z
  for (int i = 0; i < g_dvObjN; i++) {
    const DvObj &o = g_dvObj[i];
    const int x = s ? o.x : -o.x, d = o.z - z;
    if (x > 200 && x < 1700 && o.a > 60 && d < 700 && d > -700)
      return true;
  }
  return false;
}
void dvSides(u32 now) {
  alignas(8) static u32 was = 0;
  int dt = (int)(now - was);
  dt = dt < 0 || dt > 250 ? 250 : dt, was = now;
  alignas(8) static int carZ[2] = { 0, 0 };  // v1.8-test32: the camera's vehicle beside us on that side: where, when: not two for one
  alignas(8) static u32 carT[2] = { 0, 0 };
  for (int s = 0; s < 2; s++) {
    DvSide &v = g_dvSide[s];
    bool there = false;
    for (int i = 0; i < g_dvObjN; i++) {
      const DvObj &o = g_dvObj[i];
      const int x = s ? o.x : -o.x;
      if (x > 400 && x < 1400 && o.z < 2300 && o.a > 60) {
        there = there || o.z > -200;
        if (now - carT[s] > 50 || !carT[s] || o.z < carZ[s])
          carZ[s] = o.z;
        carT[s] = now ? now : 1;
      }
    }
    const int c = g_pdcR[s ? 5 : 0];
    const bool slow = g_carSpeed >= 0 && g_carSpeed <= 50 && g_gear != 'R' && g_gear != 'P' && !g_dvPark;  // v1.8-test27: also without the map (it was never on in the 2026-12-27 15:44 drive: nothing beside us at all)
#ifdef NEXTHUD_SIM
    const bool all = true;
#else
    const bool all = g_cqRun == 1;  // off: only the blind spot's lamp, as in every theme
#endif
    if (all && slow && c >= 40 && c <= 250) {
      if (now - v.seen > 2600)
        v.first = now, v.cm = c;
      v.seen = now ? now : 1, v.cm += (c - v.cm) * dt / 500;
    }
    const bool near = all && v.seen && now - v.seen < 2600 && now - v.first > 200,  // the sensors' values come and go every 1 .. 2 s
                lamp = blindLamp(s, now) != 0;
    if (!lamp)
      v.mute = false;
    if (lamp && !v.mute)
      v.lampT = now ? now : 1;
    const bool lit = v.lampT && now - v.lampT < 600;
    // v1.8-test29 (the driver: known, but it does not move, then another one ahead): from 7 m behind to beside us within a second, then slowly on
    // while the lamp is lit (how far it really is nobody tells: only the lamp's light); after it on ahead until the camera sees it (dvSideTake),
    // or back, if it is one we have just passed
    if (lit && !v.lit0)
      v.lit0 = now ? now : 1, v.go = 0;
    if (!lit && v.lit0) {
      v.go = v.past && (int)(v.lit0 - v.past) < 5000 ? -1 : 1, v.goT = now ? now : 1;
      v.tk = (int)(now - v.lit0);
      v.lit0 = 0, v.lampT = 0;
    }
    if (near)
      v.go = 0;
    int to = there ? 0 : near ? 256 : lit ? 200 : v.go ? v.a : 0, tz;
    if (there)
      v.go = 0;
    if (near)
      tz = -(v.cm - 40) * 256 / 52 - 256;  // 1 m .. 5 m behind our near line
    else if (lit) {
      const int t = (int)(now - v.lit0);
      tz = v.past && (int)(v.lit0 - v.past) < 5000 ? -500 - (t * 85 >> 10) : t < 1000 ? -1100 : -1100 + ((t - 1000) * 171 >> 10);
      tz = tz > -150 ? -150 : tz < -1500 ? -1500 : tz;
    } else
      tz = v.go > 0 ? 3000 : -1900;
    if (!g_dvMap && tz < -800 && to)
      tz = -800;  // v1.8-test27: the road drawn without the map is seen from nearer: still on the picture
    if (!v.a && to) {
      v.z = g_dvMap ? -1900 : -1000;
      if (carT[s] && now - carT[s] < 700)  // the one just carried on past us: on from there
        v.z = carZ[s], v.a = 200;
      v.w = 420, v.rz = v.z * 1000;
    }
    // v2.0.2-test60 (the driver: "let it keep moving; now it stands and then darts off"): nothing tells how fast it comes. While the lamp is lit it
    // comes up on us without ever standing, slower the nearer; after it on past us by how long the lamp was lit: about 28 m in that time
    // (14 cars of 30 and 31 Dec found again by the camera 17 m ahead: 4 s: 7 .. 15 m/s faster, 7 s: 3 .. 5), eased
    const bool come = !near && !there && to && ((lit && !(v.past && (int)(v.lit0 - v.past) < 5000)) || (!lit && v.go > 0));
    if (come) {
      int want = v.z < -1100 ? 460 : v.z < -600 ? 290 : v.z < -150 ? 150 : v.z < 300 ? 60 : 20;
      if (!lit) {
        const int t = v.tk < 1500 ? 1500 : v.tk > 12000 ? 12000 : v.tk;
        want = (int)hud::udiv(7168000u, (u32)t);
        want = want > 2600 ? 2600 : want < 640 ? 640 : want;
        want = v.z > 4000 ? 120 : want;
      }
      v.w += (want - v.w) * dt / 450;
      if (v.rz / 1000 - v.z > 60 || v.z - v.rz / 1000 > 60)
        v.rz = v.z * 1000;
      v.rz += v.w * dt, v.z = v.rz / 1000;
      if (!g_dvMap && v.z < -800)
        v.z = -800, v.rz = -800000;
      tz = v.z;
      g_fastUntil = now + 200;
    }
    if (!near && !lit && v.go) {  // steadily, fading at the end
      // v2.0-test21 (a film of 2026-12-28 13:32: a car passed us slowly at our left, ours had run on ahead of it and was gone): on ahead at 2 m/s, and beside
      // our front until the camera sees it, 5 s at most
      v.z += v.go > 0 ? 0 : -dt * 7 / 4;
      if (v.go > 0 ? (int)(now - v.goT) > 5000 : v.z < -1200)
        to = 0;
      if (v.a < 8 && !to)
        v.go = 0;
      g_fastUntil = now + 300;
    }
    const int da = (to - v.a) * dt / 260, dz = v.go ? 0 : (tz - v.z) * dt / 420;
    v.a = to - v.a < 6 && v.a - to < 6 ? to : v.a + (da ? da : to > v.a ? 1 : -1);
    v.z += dz;
    if (to != v.a || tz - v.z > 20 || v.z - tz > 20)
      g_fastUntil = now + 300;
    if (v.a > 0 && g_dvCarN < 24)
      g_dvCars[g_dvCarN++] = DvCar1{ s ? 1 : -1, 0, v.z, 0, v.a, dvSideRed(s), 26 + s };
  }
}
void dvOthers(u32 now) {  // far ones first
  g_dvCarN = 0;
  for (int i = 0; i < g_dvObjN; i++) {
    const DvObj &o = g_dvObj[i];
    g_dvCars[g_dvCarN++] = DvCar1{ o.k, o.x, o.z, o.deg, o.a, false, o.id, o.px, o.pz, o.fr };
  }
  if (g_blKind == kBlDrive)
    dvSides(now);
  alignas(8) int ord[24];
  for (int i = 0; i < g_dvCarN; i++) {
    int j = i;
    for (; j > 0 && g_dvCars[ord[j - 1]].z < g_dvCars[i].z; j--)
      ord[j] = ord[j - 1];
    ord[j] = i;
  }
  for (int i = 0; i < g_dvCarN; i++)
    dvCarAt(g_dvCars[ord[i]]);
}
