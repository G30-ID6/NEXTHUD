"""librghook-kombi.so's KOMBI sender (src/rgkombi.cpp with rghook.c built with RGHOOK_KOMBI), built for the Mac and fed iAP2 route-guidance messages as the iPhone
sends them; its worker thread talks to a fake KOMBI on 127.0.0.1 (RGHOOK_KOMBI). End to end: the first maneuver = the route graph with
the iPhone's direction, street and distance, a distance change = one frame, the end of the route = the factory cancel, "CarPlay
directions in HUD" switched off = cancel, Loading / Locating keeps the arrow, the marker for the watcher (pid while an arrow is
shown), an earlier session's left-over arrow cleared first, and the yield to a BMW navigation route seen in the system log (a file
here instead of sloginfo). (MOST cars get the plain librghook.so: tests/test_rghook_lanes.py.)"""
import os
import shutil
import struct
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_kombi import FakeKombi  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#define read rg_read_hook
#define write rg_write_hook
#include "rghook.c"
#undef read
#undef write
extern int open(const char *, int, ...); extern int close(int); extern long write(int, const void *, unsigned long);
extern long read(int, void *, unsigned long); extern int unlink(const char *); extern int rename(const char *, const char *);
extern long strtol(const char *, char **, int); extern char *fgets(char *, int, void *);
#ifdef __APPLE__
extern void *__stdinp, *__stdoutp;
#define H_IN __stdinp
#define H_OUT __stdoutp
#else
extern void *stdin, *stdout;
#define H_IN stdin
#define H_OUT stdout
#endif

extern int strncmp(const char *, const char *, unsigned long);
extern int usleep(unsigned); extern int fflush(void *); extern int printf(const char *, ...);
#ifdef __APPLE__
#define HOST_WCT 0x601 /* O_WRONLY|O_CREAT|O_TRUNC on the Mac */
#define HOST_WCA 0x209 /* O_WRONLY|O_CREAT|O_APPEND on the Mac (G30-1.1) */
#else
#define HOST_WCT 0x241 /* ... on Linux */
#define HOST_WCA 0x441 /* ... on Linux */
#endif
static int mac_open(const char *p, int f, ...) { return f == 0x109 ? open(p, HOST_WCA, 0644) : f ? open(p, HOST_WCT, 0644) : open(p, 0); }
static long mac_write(int fd, const void *b, size_t n) { return write(fd, b, n); }
static long mac_read(int fd, void *b, size_t n) { return read(fd, b, n); }
int spawnle(int m, const char *p, const char *a, ...) { (void)m; (void)p; (void)a; return -1; }   /* QNX only: the watcher */
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c - 'a' + 10; }
int main(void) {             /* stdin: "msg <id hex> <payload hex>", "sleep <ms>" */
  r_open = mac_open; r_write = (long (*)(int, const void *, size_t))mac_write; r_read = (long (*)(int, void *, size_t))mac_read;
  r_close = close; r_unlink = unlink; inited = 1;
  char line[8192];
  while (fgets(line, sizeof line, H_IN)) {
    if (!strncmp(line, "sleep ", 6)) usleep((unsigned)strtol(line + 6, 0, 10) * 1000);
    else if (!strncmp(line, "msg ", 4)) {
      char *e; u32 mid = (u32)strtol(line + 4, &e, 16); while (*e == ' ') e++;
      static u8 b[4096]; u32 n = 0;
      for (const char *h = e; h[0] > ' ' && h[1] > ' ' && n < sizeof b; h += 2) b[n++] = (u8)(hexv(h[0]) << 4 | hexv(h[1]));
      on_rg(mid, b, n);
    }
    else if (!strncmp(line, "np ", 3)) {   /* info1: a NowPlayingUpdate's parameters (hex) */
      static u8 b[4096]; u32 n = 0;
      for (const char *h = line + 3; h[0] > ' ' && h[1] > ' ' && n < sizeof b; h += 2) b[n++] = (u8)(hexv(h[0]) << 4 | hexv(h[1]));
      on_np(b, n);
    }
    else if (!strncmp(line, "kick", 4)) rgk_kick();   /* info1: the CarPlay session up (packet_done's kick) */
    printf("ok\n"); fflush(H_OUT);
  }
  return 0;
}
'''


def tlv(pid, v):
    return struct.pack('>HH', len(v) + 4, pid) + v


def maneuver(idx, mtype, road, angle=0):
    return (tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', idx)) + tlv(3, bytes([mtype])) + tlv(4, road.encode() + b'\0')
            + tlv(11, struct.pack('>h', angle)) + tlv(8, b'\x00'))


def update(state=1, idx=0, metres=450, text='450 m', units=2):
    return (tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, bytes([state])) + tlv(10, struct.pack('>I', metres))
            + tlv(11, text.encode() + b'\0') + tlv(12, bytes([units])) + tlv(13, struct.pack('>H', idx)))


class RgKombi(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang++'):
            raise unittest.SkipTest('clang++ not found')
        cls.tmp = tempfile.TemporaryDirectory(prefix='rgkombi-')
        d = Path(cls.tmp.name)
        (d / 'h.c').write_text(HARNESS)
        inc = ['-I', str(ROOT / 'src')]
        subprocess.run(['clang', '-w', '-c', '-DRGHOOK_KOMBI', *inc, '-o', str(d / 'h.o'), str(d / 'h.c')], check=True)
        subprocess.run(['clang++', '-w', '-std=c++11', '-DKOMBI_HOST', '-c', *inc, '-o', str(d / 'k.o'),
                        str(ROOT / 'src/rgkombi.cpp')], check=True)
        cls.exe = d / 'h'
        subprocess.run(['clang++', '-o', str(cls.exe), str(d / 'h.o'), str(d / 'k.o'), '-lpthread'], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def setUp(self):
        self.k = FakeKombi()
        self.addCleanup(self.k.close)
        self.dir = Path(tempfile.mkdtemp(prefix='rgk-'))
        self.addCleanup(shutil.rmtree, self.dir)
        self.cfg = self.dir / 'cfg'
        self.cfg.mkdir()
        (self.cfg / 'hud_guidance').write_text('1')
        self.marker = self.dir / 'marker'
        self.log = self.dir / 'rghook.log'
        self.slog = self.dir / 'slog'
        self.slog.write_text('')

    def start(self):
        env = dict(os.environ, RGHOOK_KOMBI='127.0.0.1:%d' % self.k.port, RGHOOK_CFG=str(self.cfg), RGHOOK_MARKER=str(self.marker),
                   RGHOOK_NO_WATCH='1', RGHOOK_PPS=str(self.dir / 'routeguidance'), RGHOOK_LOG=str(self.log),
                   RGHOOK_SLOG=str(self.slog), RGHOOK_SLOG_SETTLE_MS='0', RGHOOK_CARPLAY_INI=str(self.dir / 'carplay.ini'),
                   RGHOOK_ALERT=str(self.dir / 'alert'))
        self.p = subprocess.Popen([str(self.exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
        self.addCleanup(self.stop)

    def stop(self):
        self.p.kill()
        self.p.wait()
        self.p.stdin.close()
        self.p.stdout.close()

    def send(self, *lines):
        for l in lines:
            self.p.stdin.write(l + '\n')
            self.p.stdin.flush()
            self.assertEqual(self.p.stdout.readline().strip(), 'ok')

    def msg(self, mid, payload):
        self.send('msg %x %s' % (mid, payload.hex()))

    def wait_requests(self, n, timeout=5.0):
        t = time.time() + timeout
        got = []
        while time.time() < t:
            got = list(self.k.requests)
            if len(got) >= n:
                time.sleep(0.3)
                return self.k.take()
            time.sleep(0.05)
        return self.k.take()

    def logtext(self):
        return self.log.read_text() if self.log.exists() else ''

    @staticmethod
    def text_at_bom(b):
        i = b.index(b'\xfe\xff', 18)
        end = i + b[i - 1]
        return b[i + 2:end - 2].decode('utf-16-be'), b[end] if end < len(b) else None

    def test_route_distance_end(self):
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))                  # left turn
        self.msg(0x5201, update())
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97, self.logtext())
        m0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in m0}, {6})
        d0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 29 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual(self.text_at_bom(d0[-1]['body']), ('450', 3))
        roads = {self.text_at_bom(r['body'])[0] for r in reqs if r['method'] == 0x3 and r['body'][8] == 3 and r['body'][5:8] == b'\0\0\0'
                 and len(r['body']) > 9}
        self.assertEqual(roads, {'Main Street'})
        self.assertEqual(self.marker.read_text().strip(), str(self.p.pid))
        self.assertIn('kombi: CarPlay directions to the Ethernet KOMBI', self.logtext())

        self.msg(0x5201, update(metres=400, text='400 m'))
        reqs = self.wait_requests(1)
        self.assertEqual([r['method'] for r in reqs], [0xA])
        self.assertEqual(self.text_at_bom(reqs[0]['body'])[0], '400')

        self.msg(0x5201, update(state=3, metres=400, text='400 m'))       # Loading: the arrow stays
        time.sleep(1.2)
        self.assertEqual(self.k.take(), [])
        self.msg(0x5201, update(state=2))                                 # Arrived: the factory cancel
        reqs = self.wait_requests(6)
        self.assertEqual([r['session'] for r in reqs], list(range(400, 406)))
        self.assertFalse(self.marker.exists())

    def test_log_kept_across_sessions(self):
        """G30-1.1: a new CarPlay session (mm-ipod) appends to rghook.log under a header line; the earlier session's lines stay.
        Past 3 MB the file goes to rghook.log.1 and a new one starts; switch rghook_log_truncate: as before"""
        (self.cfg / 'hud_debug').write_text('1')
        self.log.write_text('earlier session: RG 0x5201 dist 1200\n')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        log = self.logtext()
        self.assertTrue(log.startswith('earlier session: RG 0x5201 dist 1200\n'), log[:200])
        self.assertIn('===== CarPlay session (mm-ipod pid %d) from ' % self.p.pid, log)
        self.assertIn('log kept, appended =====', log)
        self.assertEqual(log.count('===== CarPlay session'), 1)
        self.assertIn('kombi: CarPlay directions to the Ethernet KOMBI', log)
        self.stop()
        self.log.write_bytes(b'x' * ((3 << 20) + 10))                        # too big: moved to .1, a new file
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.wait_requests(97)
        old = self.dir / 'rghook.log.1'
        self.assertEqual(old.stat().st_size, (3 << 20) + 10)
        self.assertIn('log the earlier sessions moved to rghook.log.1 =====', self.logtext())
        self.assertLess(self.log.stat().st_size, 1 << 20)
        self.stop()
        (self.cfg / 'rghook_log_truncate').write_text('1')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.wait_requests(97)
        log = self.logtext()
        self.assertTrue(log.startswith('\n===== CarPlay session'), log[:200])
        self.assertIn('log started again (no append) =====', log)

    def test_guidance_gap_keeps_the_arrow(self):
        """1.3.1: iOS's route state 0 between a reroute and the new route (and for a moment during a route) no longer clears the
        KOMBI and draws the whole graph again; one that lasts longer than 8 s ends the route"""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.msg(0x5201, update(state=5))                                 # rerouting
        time.sleep(0.7)
        self.msg(0x5201, update(state=0))                                 # the reset frame
        time.sleep(1.6)
        self.assertEqual(self.k.take(), [])                               # no cancel
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update(metres=400, text='400 m'))                # the new route, same turn
        reqs = self.wait_requests(1)
        self.assertEqual([r['method'] for r in reqs], [0xA])              # a distance update only, no whole graph
        self.msg(0x5201, update(state=0, metres=400, text='400 m'))       # the route ended in CarPlay
        time.sleep(6.5)
        self.assertEqual(self.k.take(), [])
        reqs = self.wait_requests(6, timeout=4)                           # cleared after 8 s
        self.assertEqual([r['session'] for r in reqs], list(range(400, 406)))
        self.assertFalse(self.marker.exists())

    def test_loading_and_no_route_flapping_within_a_route(self):
        """1.4.6, ghackt issue #5 (G30 rghook.log): iOS went 1, 0, 3, 0, 3, 0, ... through a route; the time in Loading counted
        towards the 8 s and the arrow was cleared until the next maneuver. Now it stays, its distance still updated; and a distance
        of 0 from such a message is not shown."""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        for k in range(6):                                                # 12 s of 0 / 3 / 0 / 3 without Route Set
            self.msg(0x5201, update(state=0, metres=450, text='450 m'))
            time.sleep(1.0)
            self.msg(0x5201, update(state=3, metres=450, text='450 m'))
            time.sleep(1.0)
        self.assertEqual(self.k.take(), [])                               # no cancel, nothing sent
        self.assertNotIn('route ended', self.logtext())
        self.msg(0x5201, update(state=3, metres=300, text='300 m'))       # the distance goes on in Loading
        reqs = self.wait_requests(1)
        self.assertEqual([r['method'] for r in reqs], [0xA])
        self.assertEqual(self.text_at_bom(reqs[0]['body'])[0], '300')
        self.msg(0x5201, update(state=0, metres=0, text=''))              # no distance: not drawn as "0 m"
        time.sleep(1.2)
        self.assertEqual(self.k.take(), [])
        self.msg(0x5201, update(state=1, metres=250, text='250 m'))       # Route Set again: no whole graph, the distance
        reqs = self.wait_requests(1)
        self.assertEqual([r['method'] for r in reqs], [0xA])
        self.assertEqual(self.text_at_bom(reqs[0]['body'])[0], '250')

    def test_maneuver_data_waited_for(self):
        """1.3.1: a maneuver named before its data arrived is not drawn as a straight arrow first"""
        self.start()
        self.msg(0x5201, update())                                        # maneuver 0 named, its 0x5202 not here yet
        time.sleep(1.2)
        self.assertEqual(self.k.take(), [])
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97)
        m0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in m0}, {6})                # the left turn, not a straight arrow first

    def test_route_start_and_clear_logged_with_the_time(self):
        """1.6.3 (J29 / A90 Supra: the speed limit sign changing style): the route start and the clear are in rghook.log without the
        debug log, each with the head unit's time of day, to be lined up with what the cluster showed"""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.msg(0x5201, update(state=2))
        self.assertEqual(len(self.wait_requests(6)), 6)
        log = self.logtext()
        self.assertRegex(log, r'(?m)^\d\d:\d\d:\d\d UTC CarPlayMenu: KOMBI: route start \(the whole graph\)$')
        self.assertRegex(log, r'(?m)^\d\d:\d\d:\d\d UTC CarPlayMenu: KOMBI: cleared$')
        self.assertRegex(log, r'(?m)^\d\d:\d\d:\d\d UTC kombi: CarPlay directions to the Ethernet KOMBI')

    def test_next_maneuver_without_data_waited_3_s(self):
        """1.6.4 (J29 / A90 Supra: "lane guidance shows a left turn when CarPlay navigation says make a right"): with an arrow
        shown, the next maneuver named before its data is waited for 3 s, as until 1.6.2, then drawn straight on until its data
        comes. G30-1.2: both the straight arrow and the maneuver once its data comes go as whole graphs. 1.6.3 kept the arrow and the lane row of the turn just made up to 8 s, while the iPhone showed the next turn."""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.msg(0x5201, update(idx=1, metres=900, text='900 m'))         # maneuver 1 named, its data not here
        time.sleep(2.0)
        self.assertEqual(self.k.take(), [])                               # waited for
        reqs = self.wait_requests(97, timeout=4)
        self.assertEqual(len(reqs), 97, self.logtext())                   # G30-1.2: a whole graph, the arrow drawn for certain
        m0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in m0}, {1}, self.logtext())   # then straight on, not the left turn just made
        self.assertIn('kombi: maneuver 1 still without its data after 3 s', self.logtext())
        self.msg(0x5201, update(idx=1, metres=850, text='850 m'))         # the distance alone goes on: in place
        reqs = self.wait_requests(1)
        self.assertEqual([r['method'] for r in reqs], [0xA], self.logtext())
        self.msg(0x5202, maneuver(1, 2, 'Oak Road'))                      # its data: a right turn, G30-1.2: a whole graph
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97, self.logtext())
        m0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in m0}, {7})
        self.assertIn('kombi: maneuver 1 with its data again: as a whole graph', self.logtext())
        self.assertIn('the maneuver sent as a whole graph: after the distance alone', self.logtext())
        self.msg(0x5201, update(idx=1, metres=800, text='800 m'))         # after it, in place as before
        reqs = self.wait_requests(1)
        time.sleep(1.0)
        reqs += self.k.take()
        self.assertEqual([r['method'] for r in reqs], [0xA], self.logtext())

    def test_maneuver_update_without_type_keeps_it(self):
        """1.6.3: a maneuver sent again without its type (some of its fields only) no longer turns it into a straight arrow"""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.msg(0x5202, tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', 0)) + tlv(5, struct.pack('>I', 700)))
        self.msg(0x5201, update(metres=400, text='400 m'))
        reqs = self.wait_requests(1)
        time.sleep(1.5)
        reqs += self.k.take()
        self.assertEqual([r['method'] for r in reqs], [0xA])              # the distance only: still the left turn, still its street
        self.assertEqual(self.text_at_bom(reqs[0]['body'])[0], '400')

    def car(self, model):
        """Connectivity's carplay.ini as it writes it from the coding (NBT-AAD's tests: J29-NBTEvo-0319, F20-NBTEvo-0716)"""
        (self.dir / 'carplay.ini').write_text('#Version: 1.10\n[General]\r\nModel=%s\r\nManufacturer=BMW\r\n[Screen]\r\n'
                                              'Width=1280\r\nHeight=480\r\n' % model)

    def restore_line(self):
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        lines = [l for l in self.logtext().splitlines() if 'kombi: car ' in l]
        self.assertEqual(len(lines), 1, self.logtext())
        return lines[0]

    def tuning_lines(self):
        return [l for l in self.logtext().splitlines() if 'kombi: lane row tuning:' in l]

    @unittest.skip('G30-1.0: the lane row tuning files but kombi_lanes_within are not read (a G30 menu)')
    def test_lane_row_tuning_from_the_next_route(self):
        """1.6.5-lanes7: the menu's "Lane row tuning" (files in the settings folder) is read when CarPlay connects and again at each
        route start: a change applies from the next route without a restart, and a file removed ("Recommended settings") is the
        default again; 0 is off for the hold and the resend"""
        self.car('G30-NBTEvo-0717')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        first = self.tuning_lines()
        self.assertTrue(first, self.logtext())
        self.assertIn('from 800 m (0 = any), hold 30 m, wait 1500 ms, shared on, sync on, follow on, destination off, resend 10 s', first[-1])
        for name, value in (('kombi_lanes_within', '300'), ('kombi_back_hold_m', '0'), ('kombi_lane_wait_ms', '0'),
                            ('kombi_alert_restore', '0'), ('kombi_lanes_single', ''), ('kombi_no_dist_sync', ''),
                            ('kombi_no_restore_with_lanes', ''), ('kombi_pos_template', ''), ('kombi_dest_text', '')):
            (self.cfg / name).write_text(value)                           # the menu's choices
        self.msg(0x5201, update(state=2))                                 # arrived: the route ends
        self.wait_requests(6)
        n = len(self.tuning_lines())
        self.msg(0x5202, maneuver(0, 2, 'Second Street'))                 # the next route
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        lines = self.tuning_lines()
        self.assertEqual(len(lines), n + 1, self.logtext())
        self.assertIn('from 300 m (0 = any), hold 0 m (off), wait 0 ms, shared off, sync off, follow off, destination on, resend 0 s (not with lanes)',
                      lines[-1])
        for name in ('kombi_lanes_within', 'kombi_back_hold_m', 'kombi_lane_wait_ms', 'kombi_alert_restore', 'kombi_lanes_single',
                     'kombi_no_dist_sync', 'kombi_no_restore_with_lanes', 'kombi_pos_template', 'kombi_dest_text'):
            (self.cfg / name).unlink()                                    # "Recommended settings"
        self.msg(0x5201, update(state=2))
        self.wait_requests(6)
        self.msg(0x5202, maneuver(0, 1, 'Third Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.assertIn('from 800 m (0 = any), hold 30 m, wait 1500 ms, shared on, sync on, follow on, destination off, resend 10 s', self.tuning_lines()[-1])

    def test_alert_restore_on_a_g30_only(self):
        """1.6.5 (bugfinderx issue #10): the maneuver sent again for the car's speed camera warning on a G30, by the model in
        Connectivity's carplay.ini; not on the J29 / A90 Supra or any other car"""
        self.car('G30-NBTEvo-0717')
        self.assertIn('car G30-NBTEvo-0717: the maneuver sent again every 10 s without a redraw, for the speed camera warning '
                      '(a G30)', self.restore_line())

    def test_alert_restore_not_on_the_j29(self):
        self.car('J29-NBTEvo-0319')
        self.assertIn('car J29-NBTEvo-0319: the maneuver not sent again (only on a G30, or with kombi_alert_restore)',
                      self.restore_line())

    def test_alert_restore_not_on_another_or_unknown_car(self):
        self.car('G01-NBTEvo-0717')
        self.assertIn('the maneuver not sent again', self.restore_line())

    def test_alert_restore_without_carplay_ini(self):
        self.assertIn('car not known: the maneuver not sent again', self.restore_line())

    def test_alert_restore_switches(self):
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_no_alert_restore').write_text('')
        self.assertIn('not sent again (kombi_no_alert_restore)', self.restore_line())

    def test_alert_restore_sends_the_maneuver_again(self):
        """kombi_alert_restore (any car; its number: the seconds): the maneuver shown again in place after that long without a
        redraw, as a new maneuver sends it"""
        self.car('J29-NBTEvo-0319')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.assertIn('the maneuver sent again every 3 s without a redraw, for the speed camera warning (kombi_alert_restore)',
                      self.logtext())
        time.sleep(1.5)
        self.assertEqual(self.k.take(), [])
        reqs = self.wait_requests(9, timeout=4)
        nodes = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in nodes}, {6}, self.logtext())
        self.assertIn('the maneuver sent again after 3 s without a redraw', self.logtext())

    def test_camera_lines_of_the_system_log_with_the_debug_log(self):
        """1.6.5: with the debug log, system log lines naming a camera go into rghook.log (to find the warning's own)"""
        (self.cfg / 'debug_log').write_text('')
        self.slog.write_text('NaviCore: SpeedCamWarning start id 12 dist 70\nnothing here\nHUD: camera alert off\n')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        time.sleep(0.5)
        log = self.logtext()
        self.assertIn('kombi: system log: NaviCore: SpeedCamWarning start id 12 dist 70', log)
        self.assertIn('kombi: system log: HUD: camera alert off', log)
        self.assertNotIn('nothing here', log)

    def test_switched_off(self):
        self.start()
        self.msg(0x5202, maneuver(0, 2, 'Oak Road'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        (self.cfg / 'hud_guidance').unlink()                              # "CarPlay directions in HUD" unticked
        self.assertEqual(len(self.wait_requests(6)), 6)
        self.assertFalse(self.marker.exists())

    def test_left_over_arrow_cleared_first(self):
        self.marker.write_text('4242\n')                                  # an earlier mm-ipod ended with an arrow shown
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        reqs = self.wait_requests(6 + 97)
        self.assertEqual([r['session'] for r in reqs[:6]], list(range(400, 406)))
        self.assertEqual(len(reqs), 6 + 97)
        self.assertIn('arrow of an earlier session (pid 4242) cleared', self.logtext())
        self.assertEqual(self.marker.read_text().strip(), str(self.p.pid))


    def street_of(self, reqs):
        return {self.text_at_bom(r['body'])[0] for r in reqs if r['method'] == 0x3 and r['body'][8] == 3 and r['body'][5:8] == b'\0\0\0'
                and len(r['body']) > 9}

    def test_highway_exit_number(self):
        # the exit number on the street line: from the description ("Take exit 23B ..."), or from ExitInfo (a text field of the
        # maneuver update rghook.c does not otherwise know), which wins
        self.start()
        self.msg(0x5202, maneuver(0, 23, 'I-95 North') + tlv(2, b'Take exit 23B onto I-95 North\0'))
        self.msg(0x5201, update())
        reqs = self.wait_requests(97)
        self.assertEqual(self.street_of(reqs), {'Exit 23B I-95 N'})                     # 1.3.5: fitted to the HUD's width (1.5.6: one space)
        self.msg(0x5202, maneuver(1, 23, 'Route 9') + tlv(2, b'Take the exit\0') + tlv(13, b'Exit 7A\0'))
        self.msg(0x5201, update(idx=1))                                  # same arrow, new street: drawn 4 s after the graph
        self.assertEqual(self.street_of(self.wait_requests(9, timeout=8)), {'Exit 7A Route 9'})

    def test_road_max_switch(self):
        # kombi_road_max: the HUD's width in digits (8 = 4170 / 1000 em): "Main Street" (5113) gets its USPS suffix
        (self.cfg / 'kombi_road_max').write_text('8\n')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(self.street_of(self.wait_requests(97)), {'Main ST'})
        self.assertIn('kombi: street at most 8 digits wide (kombi_road_max)', self.logtext())

    def test_road_ruler_switch(self):
        # kombi_road_ruler (an empty file will do): 40 digits instead of the street, to count the ones the HUD shows whole
        (self.cfg / 'kombi_road_ruler').write_text('')
        self.start()
        self.msg(0x5202, maneuver(0, 23, 'Main Street') + tlv(2, b'Take exit 104 onto Main Street\0'))
        self.msg(0x5201, update())
        self.assertEqual(self.street_of(self.wait_requests(97)), {'1234567890' * 4})
        self.assertIn('kombi: digits instead of the street (kombi_road_ruler)', self.logtext())

    def bmw(self, *lines):
        with self.slog.open('a') as f:
            for l in lines:
                f.write('Nov 13 10:00:00    2 19 0 NavNBTEvoController: %s\n' % l)

    def test_bmw_route_wins(self):
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.bmw('RouteGuidanceStarted', 'NaviRouteVisibleInMap sourceHandle = 12', 'disable route: routeId 11')   # old preview
        time.sleep(1.2)
        self.msg(0x5201, update(metres=300, text='300 m'))
        time.sleep(1.2)
        self.assertEqual(self.k.take(), [])                               # no cancel, no update: the BMW graph replaces ours
        self.assertFalse(self.marker.exists())
        self.assertIn('BMW navigation route: CarPlay arrows step aside', self.logtext())
        self.bmw('disable route: routeId 12')                             # the BMW route ended
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97)                                   # back with a whole graph
        d0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 29 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual(self.text_at_bom(d0[-1]['body'])[0], '300')
        self.assertIn('BMW route ended: CarPlay arrows back', self.logtext())

    def test_new_carplay_route_takes_over(self):
        self.start()
        self.bmw('RouteGuidanceStarted', 'NaviRouteVisibleInMap sourceHandle = 7')
        self.msg(0x5202, maneuver(0, 2, 'Oak Road'))
        self.msg(0x5201, update(state=2))                                 # no CarPlay route yet
        time.sleep(1.2)
        self.assertEqual(self.k.take(), [])
        self.msg(0x5201, update())                                        # the driver starts one in CarPlay
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.assertIn('BMW-route yield released: a new CarPlay route', self.logtext())

    def naver(self):
        """1.5.7 (ghackt issue #49, G30 with Naver Map, a video: with 1.5.5 the lane row still went within seconds): the lanes come
        once; after them, every second, the same right turn under a new number, with another of its sign's names and no lanes
        shown. -> the lane-row positions and the lane models the KOMBI got after the first graph"""
        lane = lambda pos, status, ang: tlv(2, tlv(0, struct.pack('>H', pos)) + tlv(1, bytes([status])) + tlv(2, struct.pack('>h', ang)))
        lanes = tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', 5)) + lane(0, 0, 0) + lane(1, 1, 90)
        shown = lambda show: tlv(16, struct.pack('>H', 5)) + tlv(18, bytes([show]))
        self.start()
        self.msg(0x5202, maneuver(0, 2, 'Deokpo Junction', angle=90))
        self.msg(0x5204, lanes)
        self.msg(0x5201, update(metres=300, text='300 m') + shown(1))
        reqs = self.wait_requests(94)
        self.assertIn(0x10, [r['method'] for r in reqs], self.logtext())
        names = ['Silla University', 'Deokpo Junction', 'Sasang Station']
        for i in range(1, 8):
            self.msg(0x5202, maneuver(i, 2, names[i % 3], angle=90))
            self.msg(0x5201, update(idx=i, metres=300 - 12 * i, text='%d m' % (300 - 12 * i)) + shown(0))
            time.sleep(1.0)
        reqs = self.k.take()
        self.last_reqs = reqs
        nodes = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertTrue(nodes, self.logtext())                            # a new sign name redraws maneuver 0 (in place)
        self.assertEqual({struct.unpack('>I', r['body'][54:58])[0] for r in nodes}, {4}, self.logtext())   # with our lane model
        return [r for r in reqs if r['method'] == 0x9 and r['body'][8] == 17], [r for r in reqs if r['method'] == 0x10]

    @unittest.skip('G30-1.0: the lane row tuning files but kombi_lanes_within are not read (a G30 menu)')
    def test_naver_lanes_stay_on_the_kombi(self):
        """The row stays on the KOMBI: every maneuver-0 node drawn lists our lane model. 1.6.4: its position (here at the section's
        180 m all along: the turn is further) goes when it has moved, as NBT-AAD's (car-verified on a J29). With the template's
        section and position (kombi_pos_template; 1.6.5-lanes8 follows the distance, below)"""
        (self.cfg / 'kombi_pos_template').write_text('')
        (self.cfg / 'kombi_feed_slow').write_text('')                    # 1.6.5-lanes10: the moved-only feed as lanes9
        pos, models = self.naver()
        self.assertEqual(len(pos), len(models), self.logtext())          # one after each lane model the redraws sent, no more
        self.assertNotIn('kombi_lane_feed_still', self.logtext())

    def test_g30_30_car_at_minus_one(self):
        """G30-3.0 (posBmw): every 0x11 and 0x21 sent carries the car at -1 m (-10 tenths), the BMW navigation's own value; maneuver 0
        sits the section's span below it, the other maneuvers further down, in order; the lane section holds -1; G30-3.1: no position
        feed between the redraws (the BMW navigation's own 0x11 keeps the row checked)"""
        pos, models = self.naver()
        reqs = self.last_reqs
        feed = [struct.unpack('>d', r['body'][22:30])[0] for r in pos]
        feed = [p for p in feed if p != 0]
        nodes = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertTrue(feed)
        self.assertLessEqual(len(feed), 2 * len(nodes), (len(feed), len(nodes)))   # G30-3.1: one after each redraw, none between
        self.assertEqual(set(feed), {-1.0}, feed)
        status = [struct.unpack('>d', r['body'][47:55])[0] for r in reqs if r['method'] == 0x9 and len(r['body']) >= 55 and r['body'][8] == 33]
        self.assertEqual(set(p for p in status if p != 0 and abs(p) < 1e300), {-10.0}, status)  # the template's own -DBL_MAX states stay
        dist0 = [struct.unpack('>d', r['body'][23:31])[0] for r in reqs
                 if r['method'] == 0xA and r['body'][8] == 29 and r['body'][5:8] == b'\0\0\0']
        self.assertTrue(dist0 and all(-1 - 10000 <= d <= -1 - 120 for d in dist0), dist0)
        for m in models:
            b = m['body']
            d0, d1, d2 = struct.unpack('>ddd', b[-25:-1])
            self.assertEqual(d0, 3000.0)                                    # G30-3.3: the car's warning positions inside it too
            self.assertTrue(d0 - d2 <= -1.0 <= d0, (d0, d2))                  # the car (-1) inside the lane section
        self.assertIn('the car position -1 in every 0x11 and 0x21', self.logtext())

    def test_g30_30_leaked_distance_emptied_once(self):
        """G30-3.1: a distance update of ours that went just before the car's warning was noticed is emptied again, once (the BMW
        navigation's warning shows maneuver 0's distance model without an arrow); nothing else goes under the warning"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        time.sleep(1.2)
        self.k.take()
        self.msg(0x5201, update(metres=140, text='140 m'))
        time.sleep(0.6)
        with alert.open('a') as f:
            f.write(self.native() + self.warning('70 km/h구간'))
        time.sleep(1.5)
        self.msg(0x5201, update(metres=120, text='120 m'))
        time.sleep(1.5)
        reqs = self.k.take()
        dist = [r['body'] for r in reqs if r['method'] == 0xA and r['body'][8] == 29]
        self.assertEqual(len(dist), 2, (len(dist), self.logtext()))                   # the leak, then its emptying; not "120 m"
        self.assertIn('140'.encode('utf-16-be'), dist[0])
        self.assertIn(b'\xfe\xff\x00\x00', dist[1])
        self.assertEqual([r['method'] for r in reqs if r['method'] not in (0xA,)], [], self.logtext())
        self.assertEqual(self.logtext().count('emptied again (once)'), 1)

    def warn_lanes_run(self, on):
        lane = lambda pos, status, ang: tlv(2, tlv(0, struct.pack('>H', pos)) + tlv(1, bytes([status])) + tlv(2, struct.pack('>h', ang)))
        lanes = tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', 5)) + lane(0, 0, 0) + lane(1, 1, 90)
        shown = tlv(16, struct.pack('>H', 5)) + tlv(18, bytes([1]))
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        if on:
            (self.cfg / 'kombi_warn_lanes').write_text('1')
        self.start()
        self.msg(0x5202, maneuver(0, 2, 'Deokpo Junction', angle=90))
        self.msg(0x5204, lanes)
        self.msg(0x5201, update(metres=300, text='300 m') + shown)
        reqs = self.wait_requests(94)
        self.assertIn(0x10, [r['method'] for r in reqs], self.logtext())
        time.sleep(2.5)
        self.k.take()
        with alert.open('a') as f:
            f.write(self.native() + self.warning('70 km/h구간'))
        time.sleep(2.5)
        with alert.open('a') as f:
            f.write(self.warning('70 km/h구간'))                             # the same warning again: nothing more of ours
        time.sleep(2.0)
        return self.k.take()

    def test_g30_36_lanes_under_the_warning_switch(self):
        """G30-3.6 (the menu's test switch, kombi_warn_lanes): once a warning model, our model 0x22 again and the BMW navigation's own
        maneuver-0 description with its warning model in the first list and our lane model in the lane list; nothing else"""
        reqs = self.warn_lanes_run(True)
        self.assertEqual([r['method'] for r in reqs], [0xA, 0xA], self.logtext())
        self.assertEqual(reqs[0]['body'][8], 34)
        d = reqs[1]['body']
        self.assertEqual(d.hex(), '000000c80f0000000f00000035000000010f0000000f0000ffffffff00ffffffff002800000022000000ffffffff1d000000'
                                  '0000000425000001000000041b00000000000000')
        self.assertEqual(struct.unpack('>I', d[9:13])[0], len(d) - 17)
        self.assertEqual(self.logtext().count('once for this warning'), 1)

    def test_g30_36_lanes_under_the_warning_off_by_default(self):
        reqs = self.warn_lanes_run(False)
        self.assertEqual(reqs, [], self.logtext())
        self.assertNotIn('once for this warning', self.logtext())

    def test_g30_30_others_below_maneuver_0(self):
        """G30-3.0: in a whole graph the maneuvers keep their order (maneuver 0 nearest the car, the others below it)"""
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        reqs = self.wait_requests(97)
        pos = {}
        for r in reqs:
            b = r['body']
            if r['method'] == 0xA and b[8] == 29:
                pos.setdefault(int.from_bytes(b[5:8], 'big'), struct.unpack('>d', b[23:31])[0])
        self.assertEqual(sorted(pos), [0, 1, 2, 3, 4], pos)
        self.assertEqual([pos[i] for i in range(5)], sorted(pos.values(), reverse=True), pos)
        self.assertLess(pos[0], -1.0)

    def test_g30_30_old_switch_files_ignored(self):
        """G30-3.0: the removed menu rows' files (kombi_lane_move, kombi_lanes_under_alert, kombi_alert_redraw, kombi_pos_dest), left
        from an older version, change nothing"""
        for f in ('kombi_lane_move', 'kombi_lanes_under_alert', 'kombi_pos_dest'):
            (self.cfg / f).write_text('')
        (self.cfg / 'kombi_alert_redraw').write_text('2')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.wait_requests(97)
        log = self.logtext()
        self.assertIn("under the car's warning nothing of ours; after it 1 whole graph(s) (3 s); lane row fixed", log)

    @unittest.skip('G30-3.1: no position feed between the graphs in the posBmw frame (kombi.h feed)')
    def test_lane_feed_still_switch(self):
        """kombi_lane_feed_still: the position every second, moved or not (1.5.7 to 1.6.3)"""
        (self.cfg / 'kombi_lane_feed_still').write_text('')
        (self.cfg / 'kombi_feed_slow').write_text('')                    # 1.6.5-lanes10: on top of lanes9's 500 ms
        pos, models = self.naver()
        self.assertGreaterEqual(len(pos), 6, self.logtext())
        self.assertIn('(kombi_lane_feed_still)', self.logtext())

    @staticmethod
    def tcpdump_x(*payloads):
        """tcpdump -x lines of TCP segments from the head unit to the KOMBI, one per SOME/IP payload"""
        out = []
        for pl in payloads:
            tcp = struct.pack('>HHIIBBHHH', 65501, 30502, 1, 1, 0x50, 0x18, 52560, 0, 0)
            ip = struct.pack('>BBHHHBBH4s4s', 0x45, 0, 20 + len(tcp) + len(pl), 1, 0x4000, 1, 6, 0, bytes([160, 48, 199, 119]),
                             bytes([160, 48, 199, 96]))
            pkt = ip + tcp + pl
            out.append('23:17:43.755802 IP 160.48.199.119.65501 > 160.48.199.96.30502: P 1:%d(%d) ack 1 win 52560' % (len(pl) + 1, len(pl)))
            for o in range(0, len(pkt), 16):
                h = pkt[o:o + 16].hex()
                out.append('\t0x%04x:  %s' % (o, ' '.join(h[i:i + 4] for i in range(0, len(h), 4))))
        return ''.join(l + '\n' for l in out)

    @staticmethod
    def someip(method, body):
        return struct.pack('>HHIIBBBB', 0xB006, method, 8 + len(body), 0x00010001, 1, 1, 0, 0) + body

    def warning(self, text):
        t = '\ufeff'.encode('utf-16-be') + text.encode('utf-16-be') + b'\0\0'
        body = bytes.fromhex('000000c8250000012500000024000000022500000125407fe00000000000001d00000600') + struct.pack('>I', len(t)) + t
        return self.tcpdump_x(self.someip(0x0D, body))

    def native(self):
        body = bytes.fromhex('000000c811000000110000003b000000011100000011bff000000000000000bb00000006feff0030000003ffff')
        return self.tcpdump_x(self.someip(0x09, body))

    def test_car_warning_watch_resends_when_it_ends(self):
        """info13 (a G30 drive's KOMBI record): the car's warning is the BMW navigation's text to the KOMBI (method 0x0D), and the same
        with an empty text when it goes. With the watch working (it saw the BMW navigation's frames), no resend while the warning
        shows, the maneuver again 0.5 s after it ended; not every restoreMs() any more"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        with alert.open('a') as f:
            f.write(self.native())
        time.sleep(0.8)
        self.assertIn('car warning watch works', self.logtext())
        with alert.open('a') as f:
            f.write(self.warning('80 km/h구간'))
        time.sleep(4.5)                                                   # longer than the 3 s resend
        self.assertEqual(self.k.take(), [], self.logtext())
        self.assertIn('car warning on: "80 km/h구간"', self.logtext())
        with alert.open('a') as f:
            f.write(self.warning(''))
        reqs = self.wait_requests(9, timeout=6)
        nodes = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        self.assertEqual({r['body'][33] for r in nodes}, {6}, self.logtext())
        log = self.logtext()
        self.assertIn('car warning ended', log)
        self.assertIn("the maneuver sent again as a whole graph: the car's warning ended", log)
        # G30-2.0: whole graphs one 3 s after the end (G30-2.5; FULL-slim8: 1, 3, 6 and 10 s; each one blinks the HUD), then none
        time.sleep(10)
        self.k.take()
        self.assertEqual(self.logtext().count("the maneuver sent again as a whole graph: the car's warning ended"), 1, self.logtext())
        time.sleep(5)
        self.assertEqual(self.k.take(), [], self.logtext())                # no 3 s resend after them (30 s fallback)

    def test_car_warning_end_no_graph_while_the_kombi_settles(self):
        """FULL-slim7 (a G30's KOMBI record): after a warning of over 30 s the fallback resend went 0.7 s after its end, the KOMBI
        took it and showed nothing (the distance alone, until the next warning). Nothing within 1 s of the end; then the maneuver"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        with alert.open('a') as f:
            f.write(self.native() + self.warning('30 km/h구간'))
        time.sleep(31)                                                    # the 30 s fallback due, held by the warning
        self.assertEqual(self.k.take(), [], self.logtext())
        with alert.open('a') as f:
            f.write(self.warning(''))
        t0 = time.time()
        reqs = self.wait_requests(9, timeout=6)
        nodes = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15]
        self.assertTrue(nodes, self.logtext())
        self.assertGreaterEqual(time.time() - t0, 2.9, self.logtext())
        self.assertIn("the maneuver sent again as a whole graph: the car's warning ended", self.logtext())

    def test_car_warning_nothing_of_ours_under_it(self):
        """G30-2.0 (a G30's KOMBI record and video): under the car's warning no distance, no position, no new maneuver of ours (the
        BMW navigation writes its countdown into the same elements; the whole HUD blinked); after it the new maneuver as a whole graph"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        with alert.open('a') as f:
            f.write(self.native() + self.warning('70 km/h구간'))
        time.sleep(1.0)
        self.k.take()
        self.msg(0x5202, maneuver(1, 2, 'Other Road'))                    # a new maneuver and distance under the warning
        self.msg(0x5201, update(idx=1, metres=300, text='300 m'))
        time.sleep(3)
        self.assertEqual(self.k.take(), [], self.logtext())
        with alert.open('a') as f:
            f.write(self.warning(''))
        time.sleep(4.5)
        log = self.logtext()
        self.assertIn("the maneuver sent again as a whole graph: the car's warning ended", log)

    def test_car_warning_long_no_news_kept(self):
        """G30-2.0: a warning without news for over 60 s (a 30 km/h zone, a section speed check) still counts as showing: nothing of
        ours goes over it (it ends at its empty 0x0D, or after 300 s)"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        with alert.open('a') as f:
            f.write(self.native() + self.warning('104km/h'))
        time.sleep(62)
        self.assertEqual(self.k.take(), [], self.logtext())
        self.assertNotIn('without news', self.logtext())

    def test_car_warning_watch_info_again_when_it_ends(self):
        """info13: the HUD info without a route as the maneuver: not while the car's warning shows, again when it has ended"""
        alert = self.dir / 'alert'
        alert.write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_info').write_text('1')
        (self.cfg / 'debug_log').write_text('')
        self.start()
        self.send('kick')
        self.assertEqual(len(self.wait_requests(97)), 97)
        with alert.open('a') as f:
            f.write(self.native() + self.warning('과속주의 '))
        time.sleep(1.5)
        self.k.take()
        with alert.open('a') as f:
            f.write(self.warning(''))
        reqs = self.wait_requests(3, timeout=6)
        self.assertTrue(reqs, self.logtext())
        log = self.logtext()                                              # (a new minute meanwhile: an info update instead)
        self.assertTrue("HUD info sent again: the car's warning ended" in log or log.count('car warning ended') == 1, log)

    def junction_lanes(self):
        """a right turn at 300 m and TMAP's lanes of a junction 150 m before it ("150m") -> the lane models sent"""
        lane = lambda pos, status, ang: tlv(2, tlv(0, struct.pack('>H', pos)) + tlv(1, bytes([status])) + tlv(2, struct.pack('>h', ang)))
        lanes = (tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', 5)) + lane(0, 1, 0) + lane(1, 0, 90)
                 + tlv(3, b'150m\0'))
        self.start()
        self.msg(0x5202, maneuver(0, 2, 'Oak Road', angle=90))
        self.msg(0x5204, lanes)
        self.msg(0x5201, update(metres=300, text='300 m') + tlv(16, struct.pack('>H', 5)) + tlv(18, b'\x01'))
        reqs = self.wait_requests(94)
        time.sleep(2.5)
        reqs += self.k.take()
        # our two-lane row (the route graph's template lane models have more): 16 bytes a lane of one arrow
        return [r for r in reqs if r['method'] == 0x10 and struct.unpack('>I', r['body'][22:26])[0] == 32]

    def test_lanes_of_another_junction_not_shown(self):
        """info13: TMAP's lanes of a junction before the turn: not under the turn's arrow"""
        self.assertEqual(self.junction_lanes(), [], self.logtext())

    def test_lanes_always_every_junction(self):
        """info15: "Lane row from: Always, every junction (as TMAP)" (kombi_lanes_within 1): those lanes too, at any distance"""
        (self.cfg / 'kombi_lanes_within').write_text('1')
        self.assertTrue(self.junction_lanes(), self.logtext())
        self.assertIn('lane row always, every junction', self.logtext())
        self.assertIn('from 0 m (0 = any), every junction', self.logtext())

    def test_lane_settings_apply_within_a_route(self):
        """FULL-slim4: "Lane row from" changed in the menu while guided applies within 2 s, not only from the next route"""
        self.assertEqual(self.junction_lanes(), [], self.logtext())
        (self.cfg / 'kombi_lanes_within').write_text('1')
        self.msg(0x5201, update(metres=290, text='290 m') + tlv(16, struct.pack('>H', 5)) + tlv(18, b'\x01'))
        time.sleep(3)
        reqs = self.k.take()
        self.msg(0x5201, update(metres=280, text='280 m') + tlv(16, struct.pack('>H', 5)) + tlv(18, b'\x01'))
        time.sleep(2)
        reqs += self.k.take()
        log = self.logtext()
        self.assertIn("the menu's lane row settings changed: applied now", log)
        self.assertIn('from 0 m (0 = any), every junction', log)
        rows = [r for r in reqs if r['method'] == 0x10 and struct.unpack('>I', r['body'][22:26])[0] == 32]
        self.assertTrue(rows, log)

    def test_car_warning_watch_not_working_resends_as_before(self):
        """info13: a watch that has seen nothing (or none at all) leaves the resend every restoreMs() as before"""
        (self.dir / 'alert').write_text('')
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        self.assertEqual(len(self.wait_requests(97)), 97)
        reqs = self.wait_requests(9, timeout=4.5)
        self.assertTrue(reqs, self.logtext())
        self.assertIn('the maneuver sent again after 3 s without a redraw', self.logtext())

    def test_lanes_of_the_turn_just_made_not_under_the_next(self):
        """1.6.4 (J29 / A90 Supra: "lane guidance shows a left turn when CarPlay navigation says make a right"): the iPhone moves on
        to the next maneuver before it changes its lane guidance index. The next turn is drawn without the lane row of the turn just
        made (until 1.6.3 the left turn's row came up under the right arrow, rghook.c lanes_shown), then with its own row."""
        lane = lambda pos, status, ang: tlv(2, tlv(0, struct.pack('>H', pos)) + tlv(1, bytes([status]))
                                             + tlv(2, struct.pack('>h', ang)) + (tlv(3, struct.pack('>h', ang)) if status else b''))
        lanes = lambda idx, *l: tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', idx)) + b''.join(l)
        shown = lambda idx: tlv(16, struct.pack('>H', idx)) + tlv(18, b'\x01')
        nodes = lambda reqs: [r for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0']
        row = lambda r: [(r['body'][27 + 16 * i], r['body'][33 + 16 * i])        # (kind, arrow) of each lane of a lane model
                         for i in range(struct.unpack('>I', r['body'][22:26])[0] // 16)]
        self.start()
        self.msg(0x5202, maneuver(0, 1, 'Main Street', angle=-90))       # a left turn
        self.msg(0x5202, maneuver(1, 2, 'Oak Road', angle=90))           # then a right turn
        self.msg(0x5204, lanes(5, lane(0, 2, -90), lane(1, 0, 0)))       # the left turn's lanes: left (preferred), straight
        self.msg(0x5204, lanes(6, lane(0, 0, 0), lane(1, 2, 90)))        # the right turn's: straight, right (preferred)
        self.msg(0x5201, update(metres=100, text='100 m') + shown(5))
        reqs = self.wait_requests(94)
        time.sleep(0.6)
        reqs += self.k.take()
        rows = [row(r) for r in reqs if r['method'] == 0x10]
        self.assertTrue(rows, self.logtext())
        self.assertEqual({str(r) for r in rows}, {'[(1, 6), (2, 1)]'})    # take left; straight
        self.msg(0x5201, update(idx=1, metres=400, text='400 m') + shown(5))   # the turn made, set 5 still shown
        reqs = self.wait_requests(9)
        time.sleep(1.0)
        reqs += self.k.take()
        self.assertEqual({r['body'][33] for r in nodes(reqs)}, {7}, self.logtext())                    # the right arrow
        self.assertEqual({struct.unpack('>I', r['body'][54:58])[0] for r in nodes(reqs)}, {0}, self.logtext())   # no lane row
        self.assertNotIn(0x10, [r['method'] for r in reqs])
        self.msg(0x5201, update(idx=1, metres=380, text='380 m') + shown(6))   # its own lanes
        t = time.time() + 8
        got = []
        while time.time() < t and not [r for r in got if r['method'] == 0x10]:
            time.sleep(0.2)
            got += self.k.take()
        rows = [row(r) for r in got if r['method'] == 0x10]
        self.assertTrue(rows, self.logtext())
        self.assertEqual({str(r) for r in rows}, {'[(2, 1), (1, 7)]'})    # straight; take right

    # ---- info1: HUD info without a route --------------------------------------------------------------------------------------
    def m0_roads(self, reqs):
        return [self.text_at_bom(r['body'])[0] for r in reqs if r['method'] == 0x3 and r['body'][8] == 3 and
                r['body'][5:8] == b'\0\0\0' and len(r['body']) > 9]

    def m0_dirs(self, reqs):
        return {r['body'][33] for r in reqs if r['method'] == 0xA and r['body'][8] == 15 and r['body'][5:8] == b'\0\0\0'}

    @staticmethod
    def now_playing(title=None, artist=None, status=1):
        g = b''
        if title is not None:
            g += tlv(1, title.encode())
        if artist is not None:
            g += tlv(0x0C, artist.encode())
        out = tlv(0, g) if g else b''
        if status is not None:
            out += tlv(1, tlv(0, bytes([status])))
        return out.hex()

    @staticmethod
    def utc_clock(off):
        t = time.gmtime(time.time() + off * 3600)
        return '%02d:%02d' % (t.tm_hour, t.tm_min)

    def test_info_off_by_default(self):
        self.start()
        self.send('kick')
        time.sleep(2.5)
        self.assertEqual(self.k.take(), [])
        self.assertIn('HUD info without a route: off', self.logtext())

    def test_info_clock(self):
        (self.cfg / 'kombi_info').write_text('1')
        (self.cfg / 'kombi_clock_utc').write_text('0')
        before = self.utc_clock(0)
        self.start()
        self.send('kick')
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97, self.logtext())
        self.assertEqual(self.m0_dirs(reqs), {0})                        # info3: no icon
        self.assertIn(self.m0_roads(reqs)[-1], {before, self.utc_clock(0)})
        self.assertEqual(self.marker.read_text().strip(), str(self.p.pid))
        shown = self.m0_roads(reqs)[-1]
        time.sleep(1.5)
        again = self.m0_roads(self.k.take())                             # the same text: nothing sent again (a new minute only)
        self.assertTrue(all(r != shown for r in again), again)

    def test_info_clock_time_zone_default_korea(self):
        (self.cfg / 'kombi_info').write_text('1')
        before = self.utc_clock(9)
        self.start()
        self.send('kick')
        reqs = self.wait_requests(97)
        self.assertIn(self.m0_roads(reqs)[-1], {before, self.utc_clock(9)})

    def test_info_now_playing_and_a_new_song_in_place(self):
        (self.cfg / 'kombi_info').write_text('2')
        self.start()
        self.send('kick')
        time.sleep(1.5)
        self.assertEqual(self.k.take(), [])                              # no song yet: nothing
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97, self.logtext())
        self.assertEqual(self.m0_roads(reqs)[-1], 'Song 1')
        self.send('np ' + self.now_playing('Song 2'))                 # the artist kept
        reqs = self.wait_requests(3)
        self.assertLess(len(reqs), 20)                                   # an update, not a route start
        self.assertEqual(self.m0_roads(reqs)[-1], 'Song 2')

    def test_info_song_goes_when_paused_and_comes_back(self):
        (self.cfg / 'kombi_info').write_text('2')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.send('np ' + self.now_playing(status=2))                  # paused
        time.sleep(1.5)
        self.assertEqual(self.k.take(), [])                              # a short pause: the song stays
        reqs = self.wait_requests(6, timeout=4)
        self.assertEqual(len(reqs), 6)                                   # then cleared
        self.send('np ' + self.now_playing(status=1))                  # playing again
        reqs = self.wait_requests(97)
        self.assertEqual(self.m0_roads(reqs)[-1], 'Song 1')

    def test_info_both_shows_the_clock_alone_when_stopped(self):
        (self.cfg / 'kombi_info').write_text('3')
        (self.cfg / 'kombi_clock_utc').write_text('0')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Hit', 'Band', status=0))   # stopped from the start
        reqs = self.wait_requests(97)
        self.assertRegex(self.m0_roads(reqs)[-1], r'^\d\d:\d\d$')

    def test_info_both_and_korean_text(self):
        (self.cfg / 'kombi_info').write_text('3')
        (self.cfg / 'kombi_clock_utc').write_text('0')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('\uc0ac\ub791', '\uac00\uc218'))
        reqs = self.wait_requests(97)
        road = self.m0_roads(reqs)[-1]
        self.assertRegex(road, r'^\d\d:\d\d  \uc0ac\ub791$')                   # info3: the title alone

    def m0_dist(self, reqs):
        d0 = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 29 and r['body'][5:8] == b'\0\0\0']
        return self.text_at_bom(d0[-1]['body'])

    def test_info_long_song_in_pages(self):
        """info2: a song longer than the street line in pages of whole words, the clock in front of each, every 3 s, round"""
        (self.cfg / 'kombi_info').write_text('3')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song Title That Does Not Fit At All', 'The Long Band', status=None))  # no status: shown
        roads = self.m0_roads(self.wait_requests(97))
        t = time.time() + 19
        while time.time() < t:
            time.sleep(0.3)
            roads += self.m0_roads(self.k.take())
        pages = []
        for r in roads:
            body = r[7:]
            self.assertRegex(r, r'^\d\d:\d\d  \S')
            self.assertNotIn('..', r)
            self.assertFalse(r.endswith('-') or body.startswith('-'), r)
            if body not in pages:
                pages.append(body)
        self.assertGreater(len(pages), 1, pages)
        self.assertEqual(' '.join(pages).split(), 'Song Title That Does Not Fit At All'.split())

    def test_info_long_korean_name_paged_by_characters(self):
        (self.cfg / 'kombi_info').write_text('2')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('\uac00\ub098\ub2e4\ub77c\ub9c8\ubc14\uc0ac\uc544\uc790\ucc28\uce74\ud0c0', '\uc774\ucc3d\uc12d'))
        roads = self.m0_roads(self.wait_requests(97))
        t = time.time() + 8
        while time.time() < t:
            time.sleep(0.3)
            roads += self.m0_roads(self.k.take())
        joined = ''.join(dict.fromkeys(roads))
        self.assertGreater(len(set(roads)), 1, roads)
        self.assertNotIn('\uc774\ucc3d\uc12d', joined)                    # no artist
        for ch in '\uac00\ub098\ub2e4\ub77c\ub9c8\ubc14\uc0ac\uc544\uc790\ucc28\uce74\ud0c0':
            self.assertIn(ch, joined)

    def test_info_without_icon_and_distance(self):
        """info3: no icon (direction 0) and an empty distance field (unit m), as seen on the G30"""
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        reqs = self.wait_requests(97)
        self.assertEqual(self.m0_dirs(reqs), {0})
        self.assertEqual(self.m0_dist(reqs), ('', 3))

    def test_g30_35_info_refused_never_shows_the_flag(self):
        """G30-3.5 (the driver, 2026-12-15 night: a song name with the destination flag and "0 m"): a refused info is never sent
        again with the flag and 0 m; it is tried again later as it was"""
        self.k.reject_dir = 0
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        time.sleep(4)
        reqs = self.wait_requests(1, timeout=6)
        self.assertNotIn(10, self.m0_dirs(reqs), self.logtext())
        self.assertNotIn('refused the test icon', self.logtext())
        self.assertIn('never with the flag', self.logtext())

    def test_info_title_and_artist_in_turn(self):
        """info5: song display 2: the title (first), then the artist, every 3 s, each cut with ".." alone"""
        (self.cfg / 'kombi_info').write_text('3')
        (self.cfg / 'kombi_info_song').write_text('2')
        (self.cfg / 'kombi_clock_utc').write_text('0')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('A Very Long Song Title Here', 'Singer'))
        roads = self.m0_roads(self.wait_requests(97))
        self.assertRegex(roads[-1], r'^\d\d:\d\d  A Very.*\.\.$')
        t = time.time() + 7
        while time.time() < t:
            time.sleep(0.3)
            roads += self.m0_roads(self.k.take())
        seen = [r[7:] for r in dict.fromkeys(roads)]
        self.assertIn('Singer', seen)
        self.assertTrue(all(x == 'Singer' or x.startswith('A Very') for x in seen), seen)
        self.assertEqual(len(set(x for x in seen if x.startswith('A Very'))), 1, seen)   # always the same cut title

    def test_info_artist_and_title_in_parts(self):
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('3')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.assertEqual(self.m0_roads(self.wait_requests(97))[-1], 'Band - Song 1')

    def test_info_title_and_artist_in_parts(self):
        """info6: song display 4, "Title - Artist" (3 is "Artist - Title")"""
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('4')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.assertEqual(self.m0_roads(self.wait_requests(97))[-1], 'Song 1 - Band')

    def test_info_sign_before_the_song(self):
        """info6: kombi_info_note puts a sign before the song (after the clock), 1 U+266A, 2 U+266B, 3 U+25B6; none before a clock
        alone"""
        for n, sign in (('1', '\u266a'), ('2', '\u266b'), ('3', '\u25b6')):
            with self.subTest(n=n):
                self.tearDown()
                self.setUp()
                (self.cfg / 'kombi_info').write_text('3')
                (self.cfg / 'kombi_info_note').write_text(n)
                self.start()
                self.send('kick')
                self.send('np ' + self.now_playing('Song 1', 'Band'))
                road = self.m0_roads(self.wait_requests(97))[-1]
                self.assertTrue(road.endswith('  ' + sign + ' Song 1'), road)
                self.assertIn('sign: ', self.logtext())

    def test_info_song_without_emoji(self):
        """FULL-slim3: a G30 KOMBI showed nothing for a title with an emoji (above U+FFFF); none of them, nor U+FE0F / U+200D,
        go to the KOMBI, and no space is doubled where one was left out"""
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('1')
        (self.cfg / 'kombi_info_note').write_text('1')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('\U0001f3a4Song A', 'Band'))
        self.assertEqual(self.m0_roads(self.wait_requests(97))[-1], '\u266a Song A')
        self.send('np ' + self.now_playing('\U0001f3a4 Song \U0001f496\ufe0f B \U0001f468\u200d\U0001f469 C', 'Band'))
        road = self.m0_roads(self.wait_requests(3, timeout=6))[-1]
        self.assertEqual(road, '\u266a Song B C')
        self.assertFalse(any(0xd800 <= ord(c) <= 0xdfff or ord(c) > 0xffff for c in road))

    def test_info_sent_again_after_a_camera_warning(self):
        """info7: the same info text sent again in place while "Resend after a camera warning" is on (the G30's camera warning
        leaves the street line blank), never a whole graph for it; info8: after 20 s, not the maneuver's restoreMs"""
        self.car('J29-NBTEvo-0319')
        (self.cfg / 'kombi_alert_restore').write_text('3')
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('1')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.assertEqual(self.m0_roads(self.wait_requests(97))[-1], 'Song 1')
        time.sleep(17)
        self.assertEqual(self.k.take(), [])                              # the same text: nothing for 20 s
        reqs = self.wait_requests(3, timeout=6)
        self.assertTrue(reqs, self.logtext())
        self.assertLess(len(reqs), 20)                                   # in place, not a route start
        self.assertEqual(self.m0_roads(reqs)[-1], 'Song 1')
        self.assertIn('HUD info sent again without a redraw', self.logtext())

    def test_info_not_sent_again_when_the_resend_is_off(self):
        self.car('G30-NBTEvo-0717')
        (self.cfg / 'kombi_alert_restore').write_text('0')
        (self.cfg / 'kombi_info').write_text('2')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.wait_requests(97)
        time.sleep(4.5)
        self.assertEqual(self.k.take(), [])

    def test_info_title_and_artist_one_line_cut(self):
        """info9: song display 4, "Title - Artist", one line (no pages), cut as the title-cut choice"""
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('4')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('A Very Long Song Title That Does Not Fit', 'Band'))
        roads = self.m0_roads(self.wait_requests(97))
        self.assertTrue(roads[-1].startswith('A Very') and roads[-1].endswith('..'), roads[-1])
        time.sleep(4)
        self.assertEqual(set(self.m0_roads(self.k.take())) - {roads[-1]}, set())   # no next page

    def test_info_title_cut_never_shows_the_artist(self):
        """info7: "Title (long: cut)" is the title alone; with no title from the phone, no artist in its place"""
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('1')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('', 'Band'))
        time.sleep(2)
        self.assertNotIn('Band', self.m0_roads(self.k.take()))

    def test_info_song_setting_kept_when_its_file_reads_empty(self):
        """info7: a song setting file that reads back empty (written at that moment) keeps the value read before; a change is
        logged with the one before"""
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('1')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('Song 1', 'Band'))
        self.wait_requests(97)
        (self.cfg / 'kombi_info_song').write_text('')
        time.sleep(2.5)
        self.assertNotIn('song setting changed', self.logtext())
        (self.cfg / 'kombi_info_song').write_text('4')
        time.sleep(2.5)
        self.assertIn('song setting changed: title cut -> title - artist cut', self.logtext())
        self.assertEqual(self.m0_roads(self.k.take())[-1], 'Song 1 - Band')

    def test_info_long_title_cut(self):
        (self.cfg / 'kombi_info').write_text('2')
        (self.cfg / 'kombi_info_song').write_text('1')
        self.start()
        self.send('kick')
        self.send('np ' + self.now_playing('A Very Long Song Title That Does Not Fit', 'Band'))
        road = self.m0_roads(self.wait_requests(97))[-1]
        self.assertTrue(road.startswith('A Very') and road.endswith('..'), road)
        time.sleep(4)
        self.assertEqual(self.k.take(), [])                              # one line, no pages

    def test_info_menu_off_clears_within_seconds(self):
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        self.assertEqual(len(self.wait_requests(97)), 97)
        (self.cfg / 'kombi_info').write_text('0')
        reqs = self.wait_requests(6, timeout=4)
        self.assertEqual(len(reqs), 6)                                   # the factory cancel
        self.assertFalse(self.marker.exists())

    def test_info_route_takes_over_and_comes_back(self):
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        reqs = self.wait_requests(6 + 97)
        self.assertEqual(len(reqs), 6 + 97, self.logtext())
        self.assertEqual([r['session'] for r in reqs[:6]], list(range(400, 406)))   # the info cleared first
        self.assertEqual(self.m0_dirs(reqs[6:]), {6})
        self.assertEqual(self.m0_roads(reqs[6:]), ['Main Street'] * len(self.m0_roads(reqs[6:])))
        self.msg(0x5201, update(state=2))                                # arrived
        self.assertEqual(len(self.wait_requests(6)), 6)
        time.sleep(1.5)
        self.assertEqual(self.k.take(), [])                              # not at once after the route
        reqs = self.wait_requests(97, timeout=5)
        self.assertEqual(len(reqs), 97)
        self.assertEqual(self.m0_dirs(reqs), {0})

    def test_info_refused_leaves_the_arrows(self):
        self.k.reject_info = True
        self.k.reject_dir = 0
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        reqs = self.wait_requests(97)
        time.sleep(2.5)
        self.assertEqual(self.k.take(), [])                              # G30-3.5: not again for 10 s (three times a session)
        self.assertIn('tried again in 10 s (never with the flag', self.logtext())
        self.assertNotIn(10, self.m0_dirs(reqs))
        self.msg(0x5202, maneuver(0, 1, 'Main Street'))
        self.msg(0x5201, update())
        reqs = self.wait_requests(97)
        self.assertEqual(len(reqs), 97, self.logtext())
        self.assertEqual(self.m0_dirs(reqs), {6})

    def test_info_steps_aside_for_a_bmw_route(self):
        (self.cfg / 'kombi_info').write_text('1')
        self.start()
        self.send('kick')
        self.assertEqual(len(self.wait_requests(97)), 97)
        self.bmw('RouteGuidanceStarted', 'NaviRouteVisibleInMap sourceHandle = 12')
        time.sleep(2.5)
        self.assertEqual(self.k.take(), [])                              # the BMW graph replaces ours, nothing sent
        self.assertFalse(self.marker.exists())
        self.bmw('disable route: routeId 12')
        reqs = self.wait_requests(97, timeout=6)
        self.assertEqual(len(reqs), 97)                                  # the info back after the BMW route
        self.assertEqual(self.m0_dirs(reqs), {0})


if __name__ == '__main__':
    unittest.main()
