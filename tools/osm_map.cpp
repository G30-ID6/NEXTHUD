// roads.bin, places.bin (osm_map.py) -> nexthud.map: tiles of 0.01 degree, each road piece in one tile only.
// Bends are drawn as curves through the map's points (it keeps straight pieces between them); the corners where roads meet are rounded.
// A tile: u16 roads, u16 points; a road: class | one-way 16 | ring 32 | its lanes known 64, lanes | (level + 3) << 4, phase of its dashes
// (1/32 m), points; a point: x * 2 + junction, y * 2 + wide junction (i16, dm); the next ones: i8 dx, dy from the one before, or -128 and a
// whole point. Then u16 n, n places: x * 2 + traffic light (else a
// pedestrian crossing), y * 2. Then u16 n, n corners: x * 2 + between small roads, y * 2, and from it to where the rounding begins on
// either road (4 x i8, 1/8 m).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
typedef int64_t i64;
struct V { double x, y; };
struct Pt { int id; };                       // an index into the places
struct Way { int c, n, ly; bool ow, rb, known; vector<int> p; };
int LA0 = 3300, LO0 = 12450, NY = 570, NX = 660;  // the area in 1/100 degree: from the south, from the west, how many (Korea's; osm_map.py gives another)
const double RAD = M_PI / 180;
vector<double> la, lo;
vector<Way> w;
double half_(int c, int n) { return c == 7 ? 2.1 : (c == 5 || c == 6) && n <= 2 ? 2.8 : n * 1.65; }
bool small_(int c) { return c >= 5 && c <= 7; }
V vec(int a, int b) { return { (lo[b] - lo[a]) * 111320 * cos(la[a] * RAD), (la[b] - la[a]) * 110950 }; }
double len(V v) { return hypot(v.x, v.y); }
struct Arm { int to, way; };
vector<vector<Arm>> adj;
vector<int> uses, bigs; vector<float> wide;
int beyond(const Way &q, int k, int step) {  // the point after a road's end, on the road that goes straight on
  const int e = q.p[k], b = q.p[k - step];
  V u = vec(b, e);
  const double l = len(u);
  double best = .8;
  int r = -1;
  if (l < .01) return -1;
  for (const Arm &a : adj[e]) {
    if (a.to == b) continue;
    V v = vec(e, a.to);
    const double m = len(v);
    if (m < .01) continue;
    const double c = (u.x * v.x + u.y * v.y) / l / m;
    if (c > best) best = c, r = a.to;
  }
  return r;
}
struct Q { double x, y; int id; };  // m from the way's first point; id -1: between the map's points
void curve(const Way &q, vector<Q> &out) {
  const vector<int> &P = q.p;
  const int n = (int)P.size();
  const double la0 = la[P[0]], lo0 = lo[P[0]], c = 111320 * cos(la0 * RAD);
  auto f = [&](int i) { return V{ (lo[i] - lo0) * c, (la[i] - la0) * 110950 }; };
  int pre = beyond(q, 0, -1), post = beyond(q, n - 1, 1);
  if (P[0] == P[n - 1]) pre = P[n - 2], post = P[1];
  vector<V> E(n + 2);
  for (int i = 0; i < n; i++) E[i + 1] = f(P[i]);
  E[0] = pre >= 0 ? f(pre) : V{ 2 * E[1].x - E[2].x, 2 * E[1].y - E[2].y };
  E[n + 1] = post >= 0 ? f(post) : V{ 2 * E[n].x - E[n - 1].x, 2 * E[n].y - E[n - 1].y };
  vector<double> turn(n + 2, 0.);
  for (int i = 1; i <= n; i++) {
    const V a = E[i - 1], b = E[i], d = E[i + 1];
    turn[i] = fabs(atan2((b.x - a.x) * (d.y - b.y) - (b.y - a.y) * (d.x - b.x), (b.x - a.x) * (d.x - b.x) + (b.y - a.y) * (d.y - b.y))) / RAD;
  }
  out.clear();
  for (int i = 1; i < n; i++) {
    const V p0 = E[i - 1], p1 = E[i], p2 = E[i + 1], p3 = E[i + 2];
    out.push_back({ p1.x, p1.y, P[i - 1] });
    const double l = hypot(p2.x - p1.x, p2.y - p1.y), t1 = turn[i], t2 = turn[i + 1], t = max(t1, t2);
    if (l < 2.5 || t < (small_(q.c) ? 7 : 3)) continue;
    const V d = { (p2.x - p1.x) / l, (p2.y - p1.y) / l };
    auto tan_ = [&](V a, V b, V e, double tt) {  // a gentle bend: the circle's tangent; a sharp corner stays one
      if (tt > 62) return d;
      V u = { b.x - a.x, b.y - a.y }, v = { e.x - b.x, e.y - b.y };
      const double lu = len(u), lv = len(v);
      if (lu < .01 || lv < .01) return d;
      V g = { u.x / lu * lv + v.x / lv * lu, u.y / lu * lv + v.y / lv * lu };
      const double m = len(g);
      return m > 1e-6 ? V{ g.x / m, g.y / m } : d;
    };
    const V g1 = tan_(p0, p1, p2, t1), g2 = tan_(p1, p2, p3, t2);
    const double k = min(l, 60.) * .36;
    // a long piece: only its ends bend, 30 m each
    const int m = min(14, max(4, (int)(t / 4) + 3));
    for (int j = 1; j < m; j++) {
      const double s = (double)j / m, u = 1 - s;
      double x, y;
      if (l <= 60) {
        const V c1 = { p1.x + g1.x * k, p1.y + g1.y * k }, c2 = { p2.x - g2.x * k, p2.y - g2.y * k };
        x = u * u * u * p1.x + 3 * u * u * s * c1.x + 3 * u * s * s * c2.x + s * s * s * p2.x;
        y = u * u * u * p1.y + 3 * u * u * s * c1.y + 3 * u * s * s * c2.y + s * s * s * p2.y;
      } else {  // off the straight line by a cubic that is gone after 30 m
        const double at = s < .5 ? s * 60 : l - (1 - s) * 60, a = s < .5 ? at : l - at, z = a / 30, h = a * (1 - z) * (1 - z);
        const V g = s < .5 ? g1 : g2;
        const double side = (d.x * g.y - d.y * g.x) * (s < .5 ? 1 : -1);
        x = p1.x + d.x * at - d.y * side * h, y = p1.y + d.y * at + d.x * side * h;
      }
      out.push_back({ x, y, -1 });
    }
  }
  out.push_back({ E[n].x, E[n].y, P[n - 1] });
}
void dp(const vector<Q> &p, vector<int> &ids, double e) {
  const int n = (int)p.size();
  vector<char> k(n, 0);
  vector<pair<int, int>> st;
  int was = 0;
  k[0] = 1;
  for (int i = 1; i < n; i++)
    if (i == n - 1 || (p[i].id >= 0 && uses[p[i].id] >= 3)) k[i] = 1, st.push_back({ was, i }), was = i;
  while (!st.empty()) {
    auto [a, b] = st.back();
    st.pop_back();
    const double dx = p[b].x - p[a].x, dy = p[b].y - p[a].y, l = hypot(dx, dy);
    double best = e;
    int at = -1;
    for (int i = a + 1; i < b; i++) {
      const double x = p[i].x - p[a].x, y = p[i].y - p[a].y, d = l > 1e-6 ? fabs(x * dy - y * dx) / l : hypot(x, y);
      if (d > best) best = d, at = i;
    }
    if (at >= 0) k[at] = 1, st.push_back({ a, at }), st.push_back({ at, b });
  }
  ids.clear();
  for (int i = 0; i < n; i++)
    if (k[i]) ids.push_back(i);
}
struct Tile { vector<pair<int, string>> roads; int pts = 0; string places, corners; int np = 0, nc = 0; };
void i16(string &s, long v) { v = max(-32768l, min(32767l, v)); s += (char)(v & 255), s += (char)(v >> 8 & 255); }
int main(int ac, char **av) {
  if (ac > 5) LA0 = atoi(av[2]), LO0 = atoi(av[3]), NY = atoi(av[4]), NX = atoi(av[5]);
  FILE *f = fopen("roads.bin", "rb");
  unordered_map<i64, int> at;
  at.reserve(8000000);
  i64 h[2];
  vector<i64> b;
  while (fread(h, 8, 2, f) == 2) {
    Way q;
    q.c = h[0] & 15, q.ow = h[0] >> 4 & 1, q.rb = h[0] >> 5 & 1, q.known = h[0] >> 6 & 1, q.n = h[0] >> 8 & 15, q.ly = (int)(h[0] >> 16 & 7) - 3;
    b.resize(h[1] * 3);
    if (fread(b.data(), 24, h[1], f) != (size_t)h[1]) return 1;
    for (int i = 0; i < h[1]; i++) {
      auto r = at.emplace(b[i * 3], (int)la.size());
      if (r.second) la.push_back(b[i * 3 + 1] / 1e7), lo.push_back(b[i * 3 + 2] / 1e7);
      q.p.push_back(r.first->second);
    }
    w.push_back(move(q));
  }
  fclose(f);
  at.clear();
  const int N = (int)la.size();
  adj.resize(N), uses.assign(N, 0), bigs.assign(N, 0), wide.assign(N, 0.f);
  for (int i = 0; i < (int)w.size(); i++) {
    const Way &q = w[i];
    const int n = (int)q.p.size();
    for (int k = 0; k < n; k++) {
      const int e = q.p[k], u = (k > 0) + (k + 1 < n);
      uses[e] += u;
      if (!small_(q.c)) bigs[e] += u, wide[e] = max(wide[e], (float)half_(q.c, q.n));
      if (k) adj[e].push_back({ q.p[k - 1], i });
      if (k + 1 < n) adj[e].push_back({ q.p[k + 1], i });
    }
  }
  map<pair<int, int>, Tile> T;
  auto tile = [&](double a, double o) { return make_pair((int)floor(a * 100) - LA0, (int)floor(o * 100) - LO0); };
  auto local = [&](pair<int, int> t, double a, double o, double &x, double &y) {
    const double a0 = (LA0 + t.first) / 100., o0 = (LO0 + t.second) / 100.;
    x = (o - o0) * 111320 * cos(a0 * RAD) * 10, y = (a - a0) * 1109500;
  };
  long npt = 0, nc = 0;
  // the corners between two neighbouring arms 35 .. 150 degrees apart
  for (int e = 0; e < N; e++) {
    if (uses[e] < 3) continue;
    struct A { double g, l, h; int c, ly; bool ring; };
    vector<A> m;
    for (const Arm &q : adj[e]) {
      V v = vec(e, q.to);
      const double l = len(v);
      if (l > .5) m.push_back({ atan2(v.y, v.x), l, half_(w[q.way].c, w[q.way].n), w[q.way].c, w[q.way].ly, (bool)w[q.way].rb });
    }
    if (m.size() < 3) continue;
    sort(m.begin(), m.end(), [](const A &a, const A &b) { return a.g < b.g; });
    for (size_t i = 0; i < m.size(); i++) {
      const A &a = m[i], &b = m[(i + 1) % m.size()];
      const double g = fmod(b.g - a.g + 4 * M_PI, 2 * M_PI), s = sin(g);
      if (g < .6 || g > 2.65 || a.ly != b.ly) continue;
      if (a.ring && b.ring) continue;  // a roundabout's own inside
      const double ta = (b.h + a.h * cos(g)) / s, tb = (a.h + b.h * cos(g)) / s;
      const bool sm = small_(a.c) || small_(b.c), both = small_(a.c) && small_(b.c);
      const double r = min({ both ? 3.5 : sm ? 5. : 9., a.l * 1.5 - ta, b.l * 1.5 - tb, 15.5 });
      if (r < 1) continue;
      const double cx = ta * cos(a.g) - a.h * sin(a.g), cy = ta * sin(a.g) + a.h * cos(a.g);
      auto t = tile(la[e], lo[e]);
      double x, y;
      local(t, la[e] + cy / 110950, lo[e] + cx / (111320 * cos(la[e] * RAD)), x, y);
      Tile &q = T[t];
      i16(q.corners, lround(x) * 2 + both), i16(q.corners, lround(y) * 2);
      for (double z : { r * cos(a.g), r * sin(a.g), r * cos(b.g), r * sin(b.g) }) q.corners += (char)(int8_t)max(-127., min(127., round(z * 8)));
      q.nc++, nc++;
    }
  }
  vector<Q> cv;
  vector<int> ids;
  for (const Way &q : w) {
    curve(q, cv);
    dp(cv, ids, small_(q.c) ? .24 : .16);
    const double la0 = la[q.p[0]], lo0 = lo[q.p[0]], c = 111320 * cos(la0 * RAD);
    struct Z { double a, o; int id; };
    vector<Z> z;
    for (size_t i = 0; i + 1 < ids.size(); i++) {  // at most 200 m a piece
      const Q &p = cv[ids[i]], &r = cv[ids[i + 1]];
      const int m = max(1, (int)ceil(hypot(r.x - p.x, r.y - p.y) / 200));
      for (int u = 0; u < m; u++) z.push_back({ la0 + (p.y + (r.y - p.y) * u / m) / 110950, lo0 + (p.x + (r.x - p.x) * u / m) / c, u ? -1 : p.id });
    }
    z.push_back({ la0 + cv.back().y / 110950, lo0 + cv.back().x / c, cv.back().id });
    double s = 0;
    for (size_t i = 0; i + 1 < z.size();) {
      const auto t = tile((z[i].a + z[i + 1].a) / 2, (z[i].o + z[i + 1].o) / 2);
      size_t j = i + 1;
      while (j + 1 < z.size() && j - i < 250 && tile((z[j].a + z[j + 1].a) / 2, (z[j].o + z[j + 1].o) / 2) == t) j++;
      string o;
      o += (char)(q.c | q.ow << 4 | q.rb << 5 | q.known << 6), o += (char)(q.n | (q.ly + 3) << 4), o += (char)((int)(fmod(s, 8) * 32) & 255), o += (char)(j - i + 1);
      long wx = 0, wy = 0;
      for (size_t k = i; k <= j; k++) {
        double x, y;
        local(t, z[k].a, z[k].o, x, y);
        const bool jn = z[k].id >= 0 && bigs[z[k].id] >= 3;
        const long X = lround(x), Y = lround(y);
        if (k > i && !jn && labs(X - wx) < 127 && labs(Y - wy) < 127)
          o += (char)(X - wx), o += (char)(Y - wy);
        else {
          if (k > i) o += (char)-128;
          i16(o, X * 2 + jn), i16(o, Y * 2 + (jn && wide[z[k].id] > 5));
        }
        wx = X, wy = Y;
        if (k > i) s += hypot((z[k].o - z[k - 1].o) * c, (z[k].a - z[k - 1].a) * 110950);
      }
      Tile &g = T[t];
      g.pts += (int)(j - i + 1), npt += j - i + 1;
      g.roads.push_back({ -q.c, move(o) });
      i = j;
    }
  }
  f = fopen("places.bin", "rb");
  i64 p3[3];
  long np = 0;
  while (fread(p3, 8, 3, f) == 3) {
    const double a = p3[0] / 1e7, o = p3[1] / 1e7;
    auto t = tile(a, o);
    double x, y;
    local(t, a, o, x, y);
    Tile &q = T[t];
    i16(q.places, lround(x) * 2 + p3[2]), i16(q.places, lround(y) * 2), q.np++, np++;
  }
  fclose(f);
  vector<uint32_t> idx(NY * NX * 2, 0);
  string out;
  const uint32_t base = 32 + NY * 2 + NY * NX * 8;
  uint32_t mx = 0;
  long cut = 0;
  for (auto &[t, g] : T) {
    if (t.first < 0 || t.second < 0 || t.first >= NY || t.second >= NX) continue;
    stable_sort(g.roads.begin(), g.roads.end(), [](auto &a, auto &b) { return a.first < b.first; });
    string o;
    // the patch reads at most 32 KB a tile: where a city's has more, its smallest roads are left out
    size_t z = 8 + g.places.size() + g.corners.size();
    for (auto &r : g.roads) z += r.second.size();
    for (int c = 7; c >= 4 && z > 32768; c--)
      for (size_t i = g.roads.size(); i-- > 0 && z > 32768;)
        if (g.roads[i].first == -c) z -= g.roads[i].second.size(), g.pts -= (unsigned char)g.roads[i].second[3], g.roads.erase(g.roads.begin() + i), cut++;
    i16(o, (int16_t)g.roads.size()), i16(o, (int16_t)g.pts);
    for (auto &r : g.roads) o += r.second;
    i16(o, g.np), o += g.places, i16(o, g.nc), o += g.corners;
    idx[(t.first * NX + t.second) * 2] = base + (uint32_t)out.size(), idx[(t.first * NX + t.second) * 2 + 1] = (uint32_t)o.size();
    mx = max(mx, (uint32_t)o.size());
    out += o;
  }
  if (mx > 32768 || base + out.size() > 0x7fffffffu) return fprintf(stderr, "too much for one map: ask for a smaller part\n"), 1;
  if (cut) printf("%ld small roads left out in full tiles\n", cut);
  const uint32_t all = base + (uint32_t)out.size(), hd[8] = { 0x324d484e, (uint32_t)LA0, (uint32_t)LO0, (uint32_t)NY, (uint32_t)NX, (uint32_t)atoi(av[1]), mx, all };
  f = fopen("nexthud.map", "wb");
  fwrite(hd, 4, 8, f);
  for (int y = 0; y < NY; y++) {
    const uint16_t k = (uint16_t)lround(1.1132 * cos((LA0 + y) / 100. * RAD) * 256 * 128);
    fwrite(&k, 2, 1, f);
  }
  fwrite(idx.data(), 4, idx.size(), f);
  fwrite(out.data(), 1, out.size(), f);
  fclose(f);
  f = fopen("nexthud.map.txt", "w");
  fprintf(f, "%s %u\n", av[1], all);
  fclose(f);
  printf("tiles %zu, points %ld, places %ld, corners %ld, largest tile %u, %.1f MB\n", T.size(), npt, np, nc, mx, all / 1e6);
}
