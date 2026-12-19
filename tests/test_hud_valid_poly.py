"""1.6.2 (st1ng issue #46, MINI F56 with the 6WB digital cluster, no windscreen HUD, 82/00): the cluster went blank and restarted on
the bench's first lane picture (IMG-1221) even with 5 s between pictures, with 1.5.5 and 1.6.0 alike: the picture, not the traffic.
Lane arrows are a few pixels in the MINI's box; halving them (toMiniPoly) and the 6WB's 5/4 stretch (toWidePoly) rounded outlines into
ones that cross themselves, have no area, double back on a line or pinch into two lobes at one pixel, none of which the pictures
without lanes had. hud.h now sends rounded outlines through validPoly (hudshapes.h) and sendSplit. src/hud.h built for the computer
with the DSI stream stubbed; every AddPolygon is checked as sent."""
import random
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
int open(const char *, int, ...);
long read(int, void *, unsigned long);
long write(int, const void *, unsigned long);
int close(int);
int unlink(const char *);
}
static unsigned long g_slept;      // us asked of usleep
static unsigned g_mode;            // 0 answers at once, 1 never, 2 after g_delay ms, 3 stops answering
static unsigned g_delay = 60, g_since, g_pending, t_adds, g_calls, g_texts;
static void flushPending();
namespace hud { extern unsigned g_fakeMs; }
extern "C" int usleep(unsigned us) { g_slept += us; g_since += us / 1000; hud::g_fakeMs += us / 1000; flushPending(); return 0; }
#include "src/hud.h"
using namespace hud;
static unsigned g_id;
static hud::Lane t_lanes[8];
static unsigned char g_lastInst;
static void inject(unsigned char inst, unsigned short src, unsigned short dst, unsigned short fkt, unsigned char op,
                   const unsigned char *d, unsigned n) {
  static unsigned char m[400];
  memset(m, 0, sizeof m);
  m[4] = 2;
  m[12] = (unsigned char)dst; m[13] = (unsigned char)(dst >> 8);
  m[14] = (unsigned char)src; m[15] = (unsigned char)(src >> 8);
  m[16] = 0x82; m[17] = inst; m[18] = (unsigned char)fkt; m[19] = (unsigned char)(fkt >> 8); m[20] = op;
  m[28] = (unsigned char)n;
  memcpy(m + 32, d, n);
  static char is[0x50];
  memset(is, 0, sizeof is);
  *(unsigned *)(is + 0x48) = kInfoMessage;
  *(unsigned *)(is + 0x08) = 32 + n;
  *(const unsigned char **)(is + 0x10) = m;
  onData(0, is);
}
static void answer() { const unsigned char a[2] = { 0, 1 }; inject(g_lastInst, 0x0101, g_self, 0x20B, 0xD, a, 2); }
static void flushPending() {
  if (g_mode == 2 && g_pending && g_since >= g_delay) { g_pending--; answer(); }
}
static void sCtor(void *, void *, void *, int, unsigned, unsigned, unsigned id, const void *, const void *, int) { g_id = id; }
static void sWrite(void *, const void *pv, unsigned n) {
  const unsigned char *p = (const unsigned char *)pv;
  if (g_id != kReqProcessMessage || n < 36) return;
  unsigned short fkt = p[22] | p[23] << 8;
  g_lastInst = p[21];
  g_calls++;
  if (fkt == kAddPolygon) {
    t_adds++;
    if (getenv("DUMP")) {  // the AddPolygon payload as sent
      printf("ADD");
      for (unsigned i = 36; i < n; i++) printf(" %02x", p[i]);
      printf("\n");
    }
  }
  if (fkt == 0x210) g_texts++;
  if (g_mode == 0) answer();
  else if (g_mode == 2) { g_pending++; g_since = 0; }
}
static int sSend(void *, int) { return 0; }
static void sDtor(void *) {}
static void logLine(const char *m) { printf("# %s\n", m); }
static Guide guide(unsigned type, unsigned index, int angle, unsigned nl, unsigned ways, const char *road) {
  Guide g;
  memset(&g, 0, sizeof g);
  g.active = true; g.type = type; g.index = index; g.angle = angle; g.dist = 300; g.step = 800; g.units = 0; g.side = 0;
  strcpy(g.distS, "300 m");
  if (getenv("JT") && getenv("NA")) { g.jtype = atoi(getenv("JT")); g.nang = atoi(getenv("NA")); const int r[8] = { -135, -90, -45, 45, 90, 135, 160, -160 }; for (unsigned i = 0; i < g.nang; i++) g.ang[i] = r[i]; }
  strcpy(g.road, road);
  g.nl = nl;
  for (unsigned i = 0; i < nl; i++) {
    Lane &L = g.lanes[i];
    L.status = i % 3 == 0 ? 2 : 1; L.hl = i % 2 ? 1000 : 0; L.na = ways;
    const int a[4] = { 0, -90, 90, -45 };
    for (unsigned j = 0; j < ways; j++) L.ang[j] = a[j];
  }
  return g;
}
int main() {
  g_log = logLine;
  S.streamCtor = sCtor; S.streamWrite = sWrite; S.streamSend = sSend; S.streamDtor = sDtor;
  static char cli[0x400];
  g_cli = cli; g_attached = 1; g_registered = 1; g_client = 7; g_self = 0x205b; g_host = 0x0101; g_hostOf[0] = 0x0101;
  g_concave = true;
  char line[200];
  while (fgets(line, sizeof line, stdin)) {
    line[strcspn(line, "\n")] = 0;
    char cmd[24] = ""; unsigned a = 0, b = 0, c = 0, d = 0, e = 0; char road[64] = "";
    sscanf(line, "%23s %u %u %u %u", cmd, &a, &b, &c, &d);
    if (!strcmp(cmd, "round")) sscanf(line, "%23s %u %u %u %u %63s %u", cmd, &a, &b, &c, &d, road, &e);
    else sscanf(line, "%23s %u %u %u %u %u", cmd, &a, &b, &c, &d, &e);
    if (!strcmp(cmd, "mode")) { g_mode = a; if (b) g_delay = b; }
    else if (!strcmp(cmd, "pacing")) g_pacing = a;
    else if (!strcmp(cmd, "pic")) {  // type angle side nl level, lanes from "lane" lines
      Guide g = guide(a, 1, (int)b, 0, 0, "Main");
      g.side = c; g.nl = d;
      for (unsigned i = 0; i < d; i++) g.lanes[i] = t_lanes[i];
      printf("BEGIN\n");
      drawPicture(hBufA, g, e, false);
      printf("END %u\n", g_picPolys);
    }
    else if (!strcmp(cmd, "lane")) {  // i status hl na a0 a1 a2 (ints, may be negative)
      int v[8] = {0}; sscanf(line, "%*s %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6]);
      Lane &L = t_lanes[v[0]]; L.status = v[1]; L.hl = v[2]; L.na = v[3]; L.ang[0] = v[4]; L.ang[1] = v[5]; L.ang[2] = v[6];
    }
    else if (!strcmp(cmd, "box6wa")) { g_boxMode = kBox6wa; g_6wb = a; }
    else if (!strcmp(cmd, "mini6wb")) { g_boxMode = kBoxMini; g_6wb = a; }
    else if (!strcmp(cmd, "switches")) { readLineWidths(); printf("PACING %d\n", g_pacing); }
    
    else if (!strcmp(cmd, "6wb")) g_6wb = a;
    else if (!strcmp(cmd, "clock")) g_fakeMs = a;
    else if (!strcmp(cmd, "call")) {  // one drawing call: the ms it took
      g_slept = 0;
      callHB(kSetVisibility, hFrame, 1);
      printf("TOOK %lu\n", g_slept / 1000);
    } else if (!strcmp(cmd, "picture")) {  // type angle lanes ways: one picture into the hidden buffer
      Guide g = guide(a, 1, (int)b, c, d, "Main");
      t_adds = 0;
      drawPicture(hBufA, g, e, false);
      printf("PICTURE polys %u calls %u\n", g_picPolys, t_adds);
    } else if (!strcmp(cmd, "round")) {  // type index lanes ways road: one round of the worker
      Guide g = guide(a, b, 0, c, d, road[0] ? road : "Main");
      if (e) g.dist = e;
      t_adds = g_texts = g_calls = 0;
      showRound(g);
      printf("ROUND polys %u texts %u calls %u free %d\n", t_adds, g_texts, g_calls, (int)(g_picFree - g_fakeMs));
    }
    fflush(stdout);
  }
}
'''
ANG = [-180, -135, -90, -45, 0, 45, 90, 135, 180]


def area2(r):
    n = len(r)
    return sum(r[i][0] * r[(i + 1) % n][1] - r[(i + 1) % n][0] * r[i][1] for i in range(n))


def crosses(a, b, c, d):
    def o(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    d1, d2, d3, d4 = o(c, d, a), o(c, d, b), o(a, b, c), o(a, b, d)
    return bool(d1 and d2 and d3 and d4 and (d1 > 0) != (d2 > 0) and (d3 > 0) != (d4 > 0))


def defects(ring):
    """what a renderer that triangulates the outline may fail on"""
    f = set()
    n = len(ring)
    if n < 3:
        f.add('fewer than 3 points')
        return f
    if abs(area2(ring)) < 2:
        f.add('no area')
    for i in range(n):
        a, b, c = ring[i - 1], ring[i], ring[(i + 1) % n]
        if a == b:
            f.add('repeated point')
        if (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]) == 0:
            f.add('point on a line (or doubling back)')
    for i in range(n):
        for j in range(i + 2, n):
            if not (i == 0 and j == n - 1) and crosses(ring[i], ring[(i + 1) % n], ring[j], ring[(j + 1) % n]):
                f.add('crosses itself')
    seen = {}
    for j, p in enumerate(ring):
        if p in seen:
            i = seen[p]
            a, b, w = area2(ring[i:j]), area2(ring[j:] + ring[:i]), area2(ring)
            if (a > 0) == (w > 0) and (b > 0) == (w > 0):
                f.add('two lobes at one point')   # a hole's slit (the other way round) is how rings are drawn: allowed
        seen[p] = j
    return f


class ValidPolygons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang++'):
            raise unittest.SkipTest('clang++ not found')
        cls.tmp = tempfile.TemporaryDirectory(prefix='hud-poly-')
        d = Path(cls.tmp.name)
        (d / 'h.cpp').write_text(HARNESS)
        (d / 'sw').mkdir()
        cls.exe = d / 'h'
        subprocess.run(['clang++', '-std=c++11', '-w', '-DHUD_FAKE_CLOCK', '-DHUD_SWITCHES="%s/sw/"' % d, '-DHUD_PPS="%s/rg"' % d,
                        '-I', str(ROOT), '-I', str(ROOT / 'src'), '-o', str(cls.exe), str(d / 'h.cpp')], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def pictures(self, mode, jobs):
        """jobs: (type, angle, side, level, lanes [(status, hl, ways)]) -> per picture: [(item, kind, points)]"""
        cmds = [mode]
        for typ, ang, side, lvl, lanes in jobs:
            for i, (st, hl, ways) in enumerate(lanes):
                w = list(ways) + [0] * (3 - len(ways))
                cmds.append('lane %d %d %d %d %d %d %d' % (i, st, hl, len(ways), *w))
            cmds.append('pic %d %d %d %d %d' % (typ, ang, side, len(lanes), lvl))
        out = subprocess.run([str(self.exe)], input='\n'.join(cmds) + '\n', capture_output=True, text=True, timeout=300,
                             env={'DUMP': '1'}).stdout
        pics, cur = [], None
        for l in out.splitlines():
            if l == 'BEGIN':
                cur = []
            elif l.startswith('ADD') and cur is not None:
                b = bytes(int(x, 16) for x in l.split()[1:])
                k = b[5]
                pts = [(int.from_bytes(b[6 + 4 * i:8 + 4 * i], 'big'), int.from_bytes(b[8 + 4 * i:10 + 4 * i], 'big'))
                       for i in range(k)]
                cur.append((int.from_bytes(b[2:4], 'big'), b[4], pts))
            elif l.startswith('END'):
                pics.append(cur)
                cur = None
        self.assertEqual(len(pics), len(jobs))
        return pics

    @staticmethod
    def jobs(seed, n):
        rnd = random.Random(seed)
        out = [(34, -90, 0, 0, [(1, -90, (-90, 0)), (1, 0, (0,)), (1, 0, (0,)), (2, 90, (90, 0)), (0, 1000, (45,)),
                                 (2, -180, (-180, -90)), (1, -45, (-45, 45, 0)), (1, 135, (135, 90))])]  # 8 lanes at type 34, -90
        for _ in range(n):
            lanes = []
            for _ in range(rnd.randint(1, 8)):
                ways = rnd.sample(ANG, rnd.choice([1, 1, 2, 2, 3]))
                lanes.append((rnd.choice([0, 1, 2]), rnd.choice(ways + [1000]), tuple(ways)))
            out.append((rnd.randrange(54), rnd.choice([-180, -135, -90, -45, 0, 45, 90, 135]), rnd.choice([0, 1]),
                        rnd.choice([0, 0, 4, 8]), lanes))
        return out

    def check(self, mode, seed, n):
        for p, (job, pic) in enumerate(zip(self.jobs(seed, n), self.pictures(mode, self.jobs(seed, n)))):
            items = [it for it, kind, _ in pic]
            with self.subTest(mode=mode, picture=p, job=job[:4]):
                self.assertEqual(len(items), len(set(items)))                     # every item once
                self.assertTrue(all(it < 0x200 for it in items), items)           # parts at 192..255 (+0x100 outlined)
                for it, kind, pts in pic:
                    ring = pts[:-1] if kind == 2 else pts                         # the 6WB's outline repeats its first point
                    self.assertEqual(defects(ring), set(), (it, kind, ring))

    def test_mini_6wb(self):
        self.check('mini6wb 1', 46, 400)

    def test_mini(self):
        self.check('mini6wb 0', 47, 300)

    def test_full_size_6wa_untouched(self):
        # the 6WA box is not rounded: its outlines go as before (no validPoly); this only checks it still draws
        pics = self.pictures('box6wa 0', self.jobs(48, 20))
        self.assertTrue(all(pics))


if __name__ == '__main__':
    unittest.main()
