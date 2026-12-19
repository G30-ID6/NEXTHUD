"""1.5.9 (st1ng issue #46, MINI F56 with the 6WB digital cluster, no windscreen HUD, drawing on HUDTerminal 82/00): on a bench that
sent a new picture every 100 ms for 20 minutes the cluster went blank four times for about 1.6 s ("COLD", then "OK"), just after the
lane pictures, which have about twice the polygons of the others. The cause is not known; 1.5.9 makes the plugin's traffic on the
bus gentler without changing a picture:
  * paceAfter: once the terminal drawn on has answered anything, each call waits for its answer (at most 150 ms) instead of going
    20 ms after the last whatever happened; a terminal that answers at once still gets one call every 20 ms; one that never
    answered (issue #45's silent F56) is never waited for; three late answers in a row turn the wait off until it answers again;
    switch hud_ack_wait 0: as before;
  * 1.6.3 (the v1.6.2 bench report from the same F56: the wait went off and on in 467 of 480 pictures, about three calls of each
    not answered within 150 ms): answers are counted per function, a call waits for its own function's answer, and only the
    function that is not answered stops being waited for (until one of its answers comes; for good after three times);
  * showRound: another street alone sends the street text, not the whole picture (Korean apps rename a junction every few seconds);
    after a picture the worker rests as long as it took before the next one (the texts still go); a picture put off is drawn later.
src/hud.h built for the computer with the DSI stream stubbed: a fake terminal answers at once, after a delay, never, or stops;
usleep is counted (and moves the fake clock) instead of sleeping."""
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
static unsigned short g_lastFkt, g_pendFkt[256], g_deaf;  // the calls' functions (answers carry them); g_deaf: never answered
static unsigned g_pendDue[256], g_pendHead, g_late;  // g_late: g_deaf's answers come late instead (after g_delay ms) when set
static void flushPending();
namespace hud { extern unsigned g_fakeMs; }
extern "C" int usleep(unsigned us) { g_slept += us; g_since += us / 1000; hud::g_fakeMs += us / 1000; flushPending(); return 0; }
#include "src/hud.h"
using namespace hud;
static unsigned g_id;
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
static void answer(unsigned short fkt) { const unsigned char a[2] = { 0, 1 }; inject(g_lastInst, 0x0101, g_self, fkt, 0xD, a, 2); }
static void flushPending() {
  while (g_pending && (int)(hud::g_fakeMs - g_pendDue[g_pendHead & 255]) >= 0) {
    g_pending--;
    answer(g_pendFkt[g_pendHead++ & 255]);
  }
}
static void sCtor(void *, void *, void *, int, unsigned, unsigned, unsigned id, const void *, const void *, int) { g_id = id; }
static void sWrite(void *, const void *pv, unsigned n) {
  const unsigned char *p = (const unsigned char *)pv;
  if (g_id != kReqProcessMessage || n < 36) return;
  unsigned short fkt = p[22] | p[23] << 8;
  g_lastInst = p[21];
  g_lastFkt = fkt;
  g_calls++;
  if (fkt == kAddPolygon) t_adds++;
  if (fkt == 0x210) g_texts++;
  bool late = g_mode == 2 || (g_deaf && fkt == g_deaf && g_late);
  if (g_deaf && fkt == g_deaf && !g_late) return;
  if (g_mode == 0 && !late) answer(fkt);
  else if (late) {
    unsigned k = (g_pendHead + g_pending++) & 255;
    g_pendFkt[k] = fkt;
    g_pendDue[k] = hud::g_fakeMs + g_delay;
  }
}
static int sSend(void *, int) { return 0; }
static void sDtor(void *) {}
static void logLine(const char *m) { printf("# %s\n", m); }
static Guide guide(unsigned type, unsigned index, int angle, unsigned nl, unsigned ways, const char *road) {
  Guide g;
  memset(&g, 0, sizeof g);
  g.active = true; g.type = type; g.index = index; g.angle = angle; g.dist = 300; g.step = 800; g.units = 0; g.side = 0;
  strcpy(g.distS, "300 m");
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
    else if (!strcmp(cmd, "idle")) usleep(a * 1000);
    else if (!strcmp(cmd, "deaf")) { g_deaf = (unsigned short)a; g_late = b; if (c) g_delay = c; }  // fkt, late (1) or never (0)
    else if (!strcmp(cmd, "callf")) {  // one call of function a: the ms it took
      g_slept = 0;
      const unsigned char d[3] = { 0, 1, 1 };
      call((unsigned short)a, d, 3);
      printf("TOOK %lu\n", g_slept / 1000);
    }
    else if (!strcmp(cmd, "pacing")) g_pacing = a;
    else if (!strcmp(cmd, "switches")) { readLineWidths(); printf("PACING %d\n", g_pacing); }
    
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


class HudIssue46(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang++'):
            raise unittest.SkipTest('clang++ not found')
        cls.tmp = tempfile.TemporaryDirectory(prefix='hud-46-')
        cls.dir = Path(cls.tmp.name)
        (cls.dir / 'h.cpp').write_text(HARNESS)
        cls.exe = cls.dir / 'h'
        subprocess.run(['clang++', '-std=c++11', '-w', '-DHUD_FAKE_CLOCK', '-DHUD_SWITCHES="%s/sw/"' % cls.dir,
                        '-DHUD_PPS="%s/rg"' % cls.dir, '-I', str(ROOT), '-I', str(ROOT / 'src'), '-o', str(cls.exe),
                        str(cls.dir / 'h.cpp')], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def setUp(self):
        sw = self.dir / 'sw'
        if sw.exists():
            shutil.rmtree(sw)
        sw.mkdir()

    def run_h(self, *cmds):
        r = subprocess.run([str(self.exe)], input='\n'.join(cmds) + '\n', capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout.splitlines()

    @staticmethod
    def took(out):
        return [int(l.split()[1]) for l in out if l.startswith('TOOK')]

    @staticmethod
    def rounds(out):
        res = []
        for l in out:
            if l.startswith('ROUND'):
                p = l.split()
                res.append({p[i]: int(p[i + 1]) for i in range(1, len(p) - 1, 2)})
        return res

    def test_prompt_terminal_keeps_20_ms(self):
        self.assertEqual(self.took(self.run_h('mode 0', *['call'] * 5)), [20] * 5)

    def test_silent_terminal_never_waited_for(self):
        # issue #45's F56 answered nothing: no wait, as before
        self.assertEqual(self.took(self.run_h('mode 1', *['call'] * 5)), [20] * 5)

    def test_slow_terminal_paced_by_its_answers(self):
        out = self.run_h('call', 'mode 2 60', 'call', 'call', 'mode 2 5', 'call')
        self.assertEqual(self.took(out), [20, 60, 60, 20])  # 60 ms answers: 60 ms a call; 5 ms ones: the 20 ms gap

    def test_wait_capped_then_off_then_on_again(self):
        out = self.run_h('call', 'mode 1', 'call', 'call', 'call', 'call', 'call', 'mode 0', 'call', 'mode 2 60', 'call')
        self.assertEqual(self.took(out), [20, 150, 150, 150, 20, 20, 20, 60])
        self.assertEqual(len([l for l in out if 'not answered within 150 ms 3 times in a row' in l]), 1)  # 1.6.3: that function
        self.assertEqual(len([l for l in out if 'answers again' in l]), 1)

    def test_only_the_unanswered_function_stops_waiting(self):
        # 1.6.3: the F56 answered most calls at once but about three of every picture never; the one wait for all calls went off
        # and on in every picture. Now only that function stops being waited for, after 3 misses, and the others still wait
        cmds = ['callf 513']  # 0x201 answered: the terminal answers
        cmds += ['deaf 528 0']  # 0x210 is never answered
        for _ in range(4):
            cmds += ['callf 528', 'callf 528', 'callf 528', 'mode 2 60', 'callf 513', 'mode 0']
        out = self.run_h(*cmds)
        t = self.took(out)
        self.assertEqual(t[0], 20)
        self.assertEqual(t[1:5], [150, 150, 150, 60])  # three misses of 0x210, 0x201 still paced by its 60 ms answer
        for k in range(1, 4):
            self.assertEqual(t[1 + 4 * k:5 + 4 * k], [20, 20, 20, 60])  # 0x210 no longer waited for; 0x201 still is
        self.assertEqual(len([l for l in out if 'function 210 not answered within 150 ms' in l]), 1)
        self.assertFalse([l for l in out if 'function 201' in l])
        self.assertFalse([l for l in out if 'answers again' in l])

    def test_late_function_quiet_for_good_after_three_times(self):
        # a function whose answers do come, but always long after 150 ms: waited for again after each late answer, at most 3
        # times, then not for the rest of the session; at most 3 lines for it
        cmds = ['callf 513', 'deaf 528 1 2000']
        for _ in range(3):
            cmds += ['callf 528'] * 3 + ['callf 513', 'idle 2500']
        cmds += ['callf 528'] * 6
        out = self.run_h(*cmds)
        t = self.took(out)
        self.assertEqual(t[1:5], [150, 150, 150, 20])
        lines = [l for l in out if 'function 210' in l]
        self.assertLessEqual(len(lines), 3)
        self.assertTrue([l for l in lines if 'again and again' in l], lines)
        self.assertEqual(t[-6:], [20] * 6)

    def test_switch_hud_ack_wait_0(self):
        (self.dir / 'sw' / 'hud_ack_wait').write_text('0\n')
        out = self.run_h('switches', 'call', 'mode 2 60', 'call', 'call')
        self.assertIn('PACING 0', out)
        self.assertEqual(self.took(out), [20, 20, 20])
        self.assertTrue([l for l in out if 'switch hud_ack_wait 0' in l])

    def test_street_change_sends_only_the_street(self):
        r = self.rounds(self.run_h('clock 1000', 'round 2 1 4 2 Alpha', 'round 2 1 4 2 Beta', 'round 2 1 4 2 Beta'))
        self.assertGreater(r[0]['polys'], 0)
        self.assertEqual((r[1]['polys'], r[1]['texts'], r[1]['calls']), (0, 1, 1))  # the street line alone
        self.assertEqual(r[2]['calls'], 0)

    def test_rest_after_a_picture(self):
        out = self.run_h('clock 1000', 'round 2 1 4 2 Main', 'round 3 2 4 2 Main', 'round 3 2 4 2 Main', 'clock 9000',
                         'round 3 2 4 2 Main', 'round 3 2 4 2 Main')
        r = self.rounds(out)
        self.assertEqual(r[0]['free'], r[0]['calls'] * 20)  # the rest: as long as the picture took
        self.assertEqual((r[1]['calls'], r[2]['calls']), (0, 0))  # the next maneuver waits out the rest
        self.assertGreater(r[3]['polys'], 0)  # then drawn
        self.assertEqual(r[4]['calls'], 0)

    def test_rest_at_most_2_s(self):
        # a terminal answering after 120 ms: a picture of 21 calls takes 2.5 s, the rest 2 s
        r = self.rounds(self.run_h('call', 'mode 2 120', 'clock 1000', 'round 2 1 4 2 Main'))
        self.assertGreater(r[0]['calls'] * 120, 2000)
        self.assertEqual(r[0]['free'], 2000)

    def test_picture_line(self):
        # the terminal answered once, then stops: the picture's first six calls come late (1.6.3: six in a row of any functions,
        # then no call waits), logged without the debug log too
        out = self.run_h('call', 'mode 1', 'clock 1000', 'round 2 1 4 2 Main')
        line = [l for l in out if 'HUD: picture ' in l]
        self.assertEqual(len(line), 1, out)
        self.assertRegex(line[0],
                         r'picture \d+ polygons, \d+ calls, \d+ bytes, \d+ ms, 6 answers late \(maneuver 1 type 2, 4 lanes\)')
        self.assertEqual(len([l for l in out if '6 calls in a row not answered within 150 ms' in l]), 1)

    def test_dead_terminal_costs_six_waits_then_answers_again(self):
        out = self.run_h('call', 'mode 1', *['call'] * 2, *['callf 528'] * 2, *['callf 529'] * 4, 'mode 0', 'callf 530',
                         'mode 2 60', 'callf 530')
        self.assertEqual(self.took(out), [20, 150, 150, 150, 150, 150, 150, 20, 20, 20, 60])
        self.assertEqual(len([l for l in out if 'the terminal answers again' in l]), 1)


if __name__ == '__main__':
    unittest.main()
