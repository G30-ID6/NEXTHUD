"""src/kombi.h, the Ethernet KOMBI output for CarPlay directions, built for the Mac (KOMBI_HOST: the Mac's own socket
calls) and run against a fake KOMBI on 127.0.0.1: the SOME/IP requests (service 0xB006, our client id, whitelisted methods only), the
route graph / in-place update / distance / lanes + position / cancel sequence, a rejection stopping the output, magic cookies skipped,
a lost link retried with the whole graph, the probe; and the iAP2 -> KOMBI direction, lane arrow and unit mapping.
The graph bytes themselves were compared with NBT-AAD's j29_graph.hpp (identical for the same inputs) when the port was made."""
import os
import socket
import struct
import subprocess
import tempfile
import threading
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src'
HARNESS = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "kombi.h"
static void out(const char *s) { printf("LOG %s\n", s); fflush(stdout); }
// stdin, one command per line:
//   tick <have> <dir> <unit> <metres> <index> <step> <road>|<dist>|<lanes "kind:arrow,...">   at time <now>
//   now <ms> | probe <port> | state | map <type> <angle> <side> | lane <angle> | unit <iap2> <text> | lastmetres | mot <unit>|<n>
int main(int argc, char **argv) {
  kombi::g_log = out;
  kombi::distSync() = false; kombi::feedMs() = 1000;   // the tests before 1.6.5-lanes2 check the behaviour until 1.6.5
  kombi::laneWaitMs() = 0; kombi::backHold() = false; kombi::restoreWithLanes() = true;   // and before 1.6.5-lanes3
  kombi::posFollow() = false;   // and before 1.6.5-lanes8
  kombi::smoothOn() = false;    // and before G30-2.0 (smooth 1)
  kombi::laneFixed() = false;   // and before G30-2.2 (fixed 1)
  kombi::posBmw() = false;  // G30-3.0: the tests before 3.0 in G30-2.6's route frame; "posbmw 1" for 3.0's
  static kombi::Output o; o.init();
  unsigned char ip[4] = {127, 0, 0, 1};
  o.c.init(ip, (unsigned short)atoi(argv[1]), 2000);
  unsigned now = 1000, lastMetres = 0; char line[512]; kombi::Man *lastMan = 0;
  char remTxt[12] = ""; int remUnit = 0;   // 1.6.5-lanes9: the destination's distance for the ticks (rem <unit>|<text>)
  while (fgets(line, sizeof line, stdin)) {
    line[strcspn(line, "\n")] = 0;
    if (!strncmp(line, "now ", 4)) now = (unsigned)atoi(line + 4);
    else if (!strncmp(line, "tick ", 5)) {
      static kombi::Man m; memset(&m, 0, sizeof m);
      int have, n = 0; sscanf(line + 5, "%d %d %d %u %u %u %n", &have, &m.dir, &m.unit, &m.metres, &m.index, &m.step, &n);
      m.hasStep = true;
      char *rest = line + 5 + n, *bar1 = strchr(rest, '|'), *bar2 = bar1 ? strchr(bar1 + 1, '|') : 0;
      if (!strncmp(rest, "fb:", 3)) { m.roadFb = true; rest += 3; }   // the street is the car's current road
      if (bar1) *bar1 = 0; if (bar2) *bar2 = 0;
      snprintf(m.road, sizeof m.road, "%s", rest); if (bar1) snprintf(m.dist, sizeof m.dist, "%s", bar1 + 1);
      if (bar2) for (char *q = bar2 + 1; *q && m.lanes.n < 8;) {
        m.lanes.kind[m.lanes.n] = (unsigned char)strtol(q, &q, 10); q++;
        m.lanes.arrow[m.lanes.n] = (unsigned char)strtol(q, &q, 10);
        if (*q == '/') {   // 1.6.5-lanes1: kind:arrow/a+b+c, the lane's arrows when it leads several ways
          unsigned c = 0; q++;
          while (*q && *q != ',' && c < 4) { m.lanes.more[m.lanes.n][c++] = (unsigned char)strtol(q, &q, 10); if (*q == '+') q++; }
          m.lanes.na[m.lanes.n] = (unsigned char)c;
        }
        m.lanes.n++; if (*q == ',') q++;
      }
      snprintf(m.rem, sizeof m.rem, "%s", remTxt); m.remUnit = remUnit;
      o.tick(have != 0, m, now);
      printf("STATE shown=%d failed=%d inplace=%d\n", o.shown, o.failed, o.inplaceOk); fflush(stdout);
    } else if (!strncmp(line, "probe ", 6)) {
      kombi::Client c; c.init(ip, (unsigned short)atoi(line + 6), 500); printf("PROBE %d\n", c.probe(500)); fflush(stdout);
    } else if (!strncmp(line, "map ", 4)) {
      unsigned t; int a; unsigned s; sscanf(line + 4, "%u %d %u", &t, &a, &s); printf("MAP %d\n", kombi::direction(t, a, s)); fflush(stdout);
    } else if (!strncmp(line, "lane ", 5)) { printf("LANE %d\n", kombi::laneArrow(atoi(line + 5))); fflush(stdout); }
    else if (!strncmp(line, "man ", 4)) {   // man [x:<exit number>] [fb] type angle side metres units <dist text>|<road>|<status/hl/a,a;...>
      static rg_view v; memset(&v, 0, sizeof v); int n = 0; char *s = line + 4;
      if (!strncmp(s, "x:", 2)) { int k = 0; s += 2; while (*s && *s != ' ' && k < 15) v.exitno[k++] = *s++; while (*s == ' ') s++; }
      if (!strncmp(s, "fb ", 3)) { v.roadfb = 1; s += 3; }
      sscanf(s, "%u %d %u %u %u %n", &v.type, &v.angle, &v.side, &v.dist, &v.units, &n);
      char *rest = s + n, *b1 = strchr(rest, '|'), *b2 = b1 ? strchr(b1 + 1, '|') : 0;
      if (b1) *b1 = 0; if (b2) *b2 = 0;
      snprintf(v.dist_s, sizeof v.dist_s, "%s", rest); if (b1) snprintf(v.road, sizeof v.road, "%s", b1 + 1);
      if (b2) for (char *q = b2 + 1; *q && v.nl < 8;) {
        rg_lane &L = v.lanes[v.nl++]; L.status = (unsigned)strtol(q, &q, 10); q++; L.hl = (int)strtol(q, &q, 10); q++;
        while (*q && *q != ';') { L.ang[L.na++] = (int)strtol(q, &q, 10); if (*q == ',') q++; }
        if (*q == ';') q++;
      }
      static kombi::Man m; kombi::manOf(v, m); lastMetres = m.metres; lastMan = &m;
      printf("MAN %d %d [%s] [%s] %u", m.dir, m.unit, m.dist, m.road, m.lanes.n);
      for (unsigned i = 0; i < m.lanes.n; i++) printf(" %d:%d", m.lanes.kind[i], m.lanes.arrow[i]);
      printf("\n"); fflush(stdout);
    }
    else if (!strncmp(line, "ways", 4)) {   // 1.6.5-lanes1: the last man's lanes with every arrow: kind:arrow/a+b
      printf("WAYS");
      for (unsigned i = 0; lastMan && i < lastMan->lanes.n; i++) {
        printf(" %d:%d", lastMan->lanes.kind[i], lastMan->lanes.arrow[i]);
        for (unsigned a = 0; a < lastMan->lanes.na[i]; a++) printf("%c%d", a ? '+' : '/', lastMan->lanes.more[i][a]);
      }
      printf("\n"); fflush(stdout);
    }
    else if (!strncmp(line, "rem ", 4)) {   // rem <unit>|<text>: the destination's distance in the next ticks
      char *bar = strchr(line + 4, '|');
      if (bar) { *bar = 0; remUnit = atoi(line + 4); snprintf(remTxt, sizeof remTxt, "%s", bar + 1); }
      printf("REM ok\n"); fflush(stdout);
    }
    else if (!strncmp(line, "dest ", 5)) { kombi::destText() = atoi(line + 5) != 0; printf("DEST ok\n"); fflush(stdout); }
    else if (!strncmp(line, "manrem ", 7)) {   // manrem <rem_s>|<rem metres>|<rem units>: manOf's destination text and unit
      static rg_view v; memset(&v, 0, sizeof v);
      char *b1 = strchr(line + 7, '|'), *b2 = b1 ? strchr(b1 + 1, '|') : 0;
      if (b1 && b2) {
        *b1 = 0; *b2 = 0;
        snprintf(v.rem_s, sizeof v.rem_s, "%s", line + 7); v.rem = (unsigned)atoi(b1 + 1); v.rem_units = (unsigned)atoi(b2 + 1);
        v.type = 2; snprintf(v.dist_s, sizeof v.dist_s, "300 m");
        static kombi::Man m; kombi::manOf(v, m);
        printf("MANREM [%s] %d\n", m.rem, m.remUnit); fflush(stdout);
      }
    }
    else if (!strncmp(line, "follow ", 7)) { kombi::posFollow() = atoi(line + 7) != 0; printf("FOLLOW ok\n"); fflush(stdout); }
    else if (!strncmp(line, "lanewait ", 9)) { kombi::laneWaitMs() = (unsigned)atoi(line + 9); printf("LANEWAIT ok\n"); fflush(stdout); }
    else if (!strncmp(line, "fixed ", 6)) { kombi::laneFixed() = atoi(line + 6) != 0; printf("FIXED ok\n"); fflush(stdout); }
    else if (!strncmp(line, "smooth ", 7)) { kombi::smoothOn() = atoi(line + 7) != 0; printf("SMOOTH ok\n"); fflush(stdout); }
    else if (!strncmp(line, "backhold ", 9)) { kombi::backHold() = atoi(line + 9) != 0; printf("BACKHOLD ok\n"); fflush(stdout); }
    else if (!strncmp(line, "restorelanes ", 13)) {
      kombi::restoreWithLanes() = atoi(line + 13) != 0; printf("RESTORELANES ok\n"); fflush(stdout);
    }
    else if (!strncmp(line, "noinplace", 9)) { o.inplaceOk = false; printf("NOINPLACE ok\n"); fflush(stdout); }
    else if (!strncmp(line, "sync ", 5)) { kombi::distSync() = atoi(line + 5) != 0; printf("SYNC ok\n"); fflush(stdout); }
    else if (!strncmp(line, "posbmw ", 7)) { kombi::posBmw() = atoi(line + 7) != 0; o.g.shiftOn = kombi::posBmw(); printf("POSBMW ok\n"); fflush(stdout); }
    else if (!strncmp(line, "feedms ", 7)) { kombi::feedMs() = (unsigned)atoi(line + 7); printf("FEEDMS ok\n"); fflush(stdout); }
    else if (!strncmp(line, "single ", 7)) { kombi::lanesSingle() = atoi(line + 7) != 0; printf("SINGLE ok\n"); fflush(stdout); }
    else if (!strncmp(line, "lastmetres", 10)) { printf("METRES %u\n", lastMetres); fflush(stdout); }   // manOf's, 1.5.7
    else if (!strncmp(line, "mot ", 4)) {   // mot <unit>|<number>: kombi::metresOfText (1.5.7)
      char *bar = strchr(line + 4, '|');
      if (bar) { *bar = 0; printf("MOT %u\n", kombi::metresOfText(bar + 1, atoi(line + 4))); fflush(stdout); }
    }
    else if (!strncmp(line, "roadmax ", 8)) { kombi::g_roadDigits = (unsigned)atoi(line + 8); printf("ROADMAX ok\n"); fflush(stdout); }
    else if (!strncmp(line, "ruler ", 6)) { kombi::g_ruler = atoi(line + 6) != 0; printf("RULER ok\n"); fflush(stdout); }
    else if (!strncmp(line, "within ", 7)) { kombi::lanesWithin() = (unsigned)atoi(line + 7); printf("WITHIN ok\n"); fflush(stdout); }
    else if (!strncmp(line, "feedstill ", 10)) {
      kombi::laneFeedStill() = atoi(line + 10) != 0; printf("FEEDSTILL ok\n"); fflush(stdout);
    }
    else if (!strncmp(line, "fill ", 5)) { kombi::fillBar() = atoi(line + 5) != 0; printf("FILL ok\n"); fflush(stdout); }
    else if (!strncmp(line, "restore ", 8)) {
      kombi::restoreMs() = (unsigned)atoi(line + 8); printf("RESTORE ok\n"); fflush(stdout);
    }
    else if (!strncmp(line, "width ", 6)) { printf("WIDTH %u %u\n", kombi::textW(line + 6, (unsigned)strlen(line + 6)), kombi::roadWidth()); fflush(stdout); }
    else if (!strncmp(line, "fit ", 4)) {   // fit <width>|<street>: kombi::fitRoad into <width> (1/1000 em)
      char *bar = strchr(line + 4, '|'), r[96];
      if (bar) { *bar = 0; kombi::fitRoad(bar + 1, r, sizeof r, (unsigned)atoi(line + 4)); printf("FIT [%s]\n", r); fflush(stdout); }
    }
    else if (!strncmp(line, "xfit ", 5)) {   // xfit <width>|<road>: kombi::fitExitRoad (the road on an exit's line, 1.5.6)
      char *bar = strchr(line + 5, '|'), r[96];
      if (bar) { *bar = 0; kombi::fitExitRoad(bar + 1, r, sizeof r, (unsigned)atoi(line + 5)); printf("XFIT [%s]\n", r); fflush(stdout); }
    }
    else if (!strncmp(line, "unit ", 5)) {
      unsigned u; char t[8] = ""; sscanf(line + 5, "%u %7s", &u, t); printf("UNIT %d %d\n", kombi::unitOf(u), kombi::unitOfText(t)); fflush(stdout);
    }
  }
}
'''


def lane_model(b):
    """1.6.5-lanes1: a lane model 0x1B body -> ([(kind, [arrows], [hints])...], [boundaries]): lane = 1 | kind | 1 | n | arrows | m | hints | 0"""
    n = struct.unpack('>I', b[22:26])[0]
    k, end, lanes = 26, 26 + n, []
    while k < end:
        kind = b[k + 1]
        c = struct.unpack('>I', b[k + 3:k + 7])[0]
        arrows = list(b[k + 7:k + 7 + c])
        k += 7 + c
        h = struct.unpack('>I', b[k:k + 4])[0]
        hints = list(b[k + 4:k + 4 + h])
        k += 4 + h + 4
        lanes.append((kind, arrows, hints))
    m = struct.unpack('>I', b[k:k + 4])[0]
    return lanes, list(b[k + 4:k + 4 + m])


def dest_text(b):
    """1.6.5-lanes9: a destination info's (0x11) text and the unit byte after it"""
    i = b.index(b'\xfe\xff', 18)
    end = i + b[i - 1]
    return b[i + 2:end - 2].decode('utf-16-be'), b[end]


def lane_section(b):
    """1.6.5-lanes8: a lane model's section (d0, d1, d2), after its boundaries"""
    n = struct.unpack('>I', b[22:26])[0]
    k = 26 + n
    m = struct.unpack('>I', b[k:k + 4])[0]
    k += 4 + m
    return tuple(struct.unpack('>d', b[k + 8 * i:k + 8 * i + 8])[0] for i in range(3))


class FakeKombi(object):
    """TCP server: records every SOME/IP request, answers E_OK (or an error for methods in reject), optionally a magic cookie first."""
    def __init__(self):
        self.srv = socket.socket()
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(('127.0.0.1', 0))
        self.srv.listen(8)
        self.port = self.srv.getsockname()[1]
        self.requests, self.connections, self.reject, self.cookie_first, self.drop_after = [], 0, set(), False, None
        self.reject_bar = False  # 1.6.4: refuse maneuver 0's ManeuverDistance with a distance bar shown (not 255)
        self.reject_multi = False  # 1.6.5-lanes1: refuse a lane model with a lane of more than one arrow
        self.reject_dest = False   # 1.6.5-lanes9: refuse a destination info (0x11) whose text is not the template's
        self.reject_info = False   # info1: refuse maneuver 0's ManeuverDescription with the destination flag (10)
        self.reject_dir = None     # info2: refuse maneuver 0's ManeuverDescription with this direction
        self.lock = threading.Lock()
        threading.Thread(target=self.serve, daemon=True).start()

    def serve(self):
        while True:
            try:
                c, _ = self.srv.accept()
            except OSError:
                return
            with self.lock:
                self.connections += 1
            threading.Thread(target=self.client, args=(c,), daemon=True).start()

    @staticmethod
    def recvn(c, n):
        b = b''
        while len(b) < n:
            k = c.recv(n - len(b))
            if not k:
                raise EOFError
            b += k
        return b

    def client(self, c):
        try:
            while True:
                h = self.recvn(c, 16)
                length = struct.unpack('>I', h[4:8])[0]
                body = self.recvn(c, length - 8)
                svc, method, client, session = struct.unpack('>HHHH', h[0:4] + h[8:12])
                with self.lock:
                    self.requests.append(dict(svc=svc, method=method, client=client, session=session, proto=h[12:16], body=body))
                    n = len(self.requests)
                if self.drop_after is not None and n >= self.drop_after:
                    self.drop_after = None
                    c.close()
                    return
                if self.cookie_first:
                    c.sendall(b'\xff\xff\x80\x00' + struct.pack('>I', 8) + b'\xde\xad\xbe\xef\x01\x01\x02\x00')
                code = 0x01 if method in self.reject else 0x00
                if self.reject_bar and method == 0xA and len(body) > 22 and body[8] == 29 and body[22] != 255:
                    code = 0x01
                if self.reject_dest and method == 0x9 and len(body) > 40 and body[8] == 17 and dest_text(body)[0] not in ('2.6', '0'):
                    code = 0x01
                if self.reject_dir is not None and method == 0xA and len(body) > 33 and body[8] == 15 and body[5:8] == b'\0\0\0' and body[33] == self.reject_dir:
                    code = 0x01
                if self.reject_info and method == 0xA and len(body) > 33 and body[8] == 15 and body[5:8] == b'\0\0\0' and body[33] == 10:
                    code = 0x01
                if self.reject_multi and method == 0x10 and body[4:9] == b'\x1b\x00\x00\x00\x1b' and \
                        any(len(a) > 1 for _, a, _ in lane_model(body)[0]):
                    code = 0x01
                c.sendall(h[0:4] + struct.pack('>I', 8) + h[8:12] + bytes([1, 1, 0x80, code]))
        except (EOFError, OSError):
            pass
        finally:
            c.close()

    def take(self):
        with self.lock:
            r, self.requests = self.requests, []
        return r

    def close(self):
        try:                    # Linux: a close() alone leaves the socket listening while serve() waits in accept()
            self.srv.shutdown(socket.SHUT_RDWR)
        except OSError:         # the Mac: no shutdown on a listening socket (its close() ends the accept)
            pass
        self.srv.close()


class Harness(object):
    """the harness program (HARNESS) against a fake KOMBI"""
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        src = Path(cls.tmp.name) / 'h.cpp'
        src.write_text(HARNESS)
        cls.exe = Path(cls.tmp.name) / 'h'
        subprocess.run(['c++', '-std=c++11', '-DKOMBI_HOST', '-I', str(SRC), '-o', str(cls.exe), str(src)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def setUp(self):
        self.k = FakeKombi()
        self.addCleanup(self.k.close)
        self.p = subprocess.Popen([str(self.exe), str(self.k.port)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.addCleanup(self.stop)

    def stop(self):
        self.p.kill()
        self.p.wait()
        self.p.stdin.close()
        self.p.stdout.close()

    def cmd(self, line, until):
        self.p.stdin.write(line + '\n')
        self.p.stdin.flush()
        logs = []
        while True:
            l = self.p.stdout.readline()
            self.assertTrue(l, 'harness ended')
            if l.startswith(until):
                return l.split(' ', 1)[1].strip(), logs
            logs.append(l.strip())

    def tick(self, have=1, d=6, unit=3, metres=450, road='Main Street', dist='450', lanes='', now=None, idx=None, step=0):
        # idx: the iPhone's maneuver index (1.6.3); by default one per arrow and street, as a new maneuver brings them. step: the
        # maneuver's step length (1.6.4, the distance bar's range), 0 = none
        if idx is None:
            idx = zlib.crc32(('%d %s' % (d, road[3:] if road.startswith('fb:') else road)).encode()) & 0xffff
        if now is not None:
            self.p.stdin.write('now %d\n' % now)
        st, logs = self.cmd('tick %d %d %d %d %d %d %s|%s|%s' % (have, d, unit, metres, idx, step, road, dist, lanes), 'STATE')
        return dict(kv.split('=') for kv in st.split()), logs



class KombiTest(Harness, unittest.TestCase):
    @staticmethod
    def fields(r):
        b = r['body']
        return dict(type=b[8] if len(b) > 8 else 0, index=int.from_bytes(b[5:8], 'big') if len(b) >= 8 else 0, body=b)

    @staticmethod
    def utf16_at_bom(b):
        i = b.index(b'\xfe\xff', 18)
        n = b[i - 1]
        return b[i + 2:i + n - 2].decode('utf-16-be'), i + n

    def check_requests(self, reqs):
        sessions = [r['session'] for r in reqs]
        for r in reqs:
            self.assertEqual(r['svc'], 0xB006)
            self.assertEqual(r['client'], 0x7E01)
            self.assertEqual(r['proto'], bytes([1, 1, 0, 0]))
            self.assertIn(r['method'], (0x2, 0x3, 0x4, 0x9, 0xA, 0xB, 0xC, 0xE, 0x10))
            self.assertEqual(r['body'][0:4], b'\x00\x00\x00\xc8')        # the factory instance handle
        return sessions

    def maneuver0(self, reqs):
        return [self.fields(r) for r in reqs if r['method'] == 0xA and self.fields(r)['type'] == 15 and self.fields(r)['index'] == 0]

    def test_route_graph_then_distance_then_in_place_then_clear(self):
        st, _ = self.tick(d=6, road='Main Street', dist='450', unit=3)
        reqs = self.k.take()
        self.assertEqual(len(reqs), 97)
        self.assertEqual(st['shown'], '1')
        sessions = self.check_requests(reqs)
        self.assertEqual(sessions, list(range(sessions[0], sessions[0] + 97)))
        self.assertEqual(self.k.connections, 1)
        for f in self.maneuver0(reqs):
            self.assertEqual(f['body'][33], 6)
        dist0 = [self.fields(r) for r in reqs if r['method'] == 0xA and self.fields(r)['type'] == 29 and self.fields(r)['index'] == 0]
        text, end = self.utf16_at_bom(dist0[-1]['body'])
        self.assertEqual((text, dist0[-1]['body'][end], dist0[-1]['body'][22]), ('450', 3, 255))   # text, unit m, bar hidden
        roads = [self.utf16_at_bom(r['body'])[0] for r in reqs if r['method'] == 0x3 and self.fields(r)['type'] == 3 and self.fields(r)['index'] == 0 and len(r['body']) > 9]
        self.assertTrue(roads and all(x == 'Main Street' for x in roads), roads)

        self.tick(d=6, road='Main Street', dist='400')            # same maneuver: one distance frame
        reqs = self.k.take()
        self.assertEqual([r['method'] for r in reqs], [0xA])
        self.assertEqual(self.utf16_at_bom(reqs[0]['body'])[0], '400')

        self.tick(d=6, road='Main Street', dist='400')            # nothing changed: nothing sent
        self.assertEqual(self.k.take(), [])

        self.tick(d=7, road='Oak Road', dist='1.2', unit=0)       # next maneuver: the factory's in-place update block
        reqs = self.k.take()
        self.assertEqual(len(reqs), 9)
        self.assertEqual(reqs[-1]['method'], 0x9)
        self.assertEqual(self.fields(reqs[-1])['type'], 33)
        self.assertEqual([f['body'][33] for f in self.maneuver0(reqs)], [7])
        self.assertEqual(self.k.connections, 1)                   # still the one persistent connection

        st, logs = self.tick(have=0)                              # guidance over: the factory cancel on a fresh connection
        reqs = self.k.take()
        self.assertEqual(len(reqs), 6)
        self.check_requests(reqs)
        self.assertEqual([r['session'] for r in reqs], list(range(400, 406)))
        self.assertEqual(self.k.connections, 2)
        self.assertEqual(st['shown'], '0')
        self.assertIn('LOG CarPlayMenu: KOMBI: cleared', logs)
        self.tick(have=0)
        self.assertEqual(self.k.take(), [])

    def test_street_change_redraws_only_the_maneuvers_own(self):
        self.tick(d=6, road='Main Street', dist='450', now=1000)
        self.assertEqual(len(self.k.take()), 97)
        self.tick(d=6, road='fb:Elm Road', dist='400', now=6000)      # the car's current road changed: the distance only
        self.assertEqual([r['method'] for r in self.k.take()], [0xA])
        self.tick(d=6, road='Oak Road', dist='350', now=7000)         # the maneuver's own street: the in-place update
        self.assertEqual(len(self.k.take()), 9)
        self.tick(d=6, road='Pine Road', dist='300', now=8000)        # again within 4 s of it: the distance only, for now
        self.assertEqual([r['method'] for r in self.k.take()], [0xA])
        self.tick(d=6, road='Pine Road', dist='300', now=11000)       # 4 s on: drawn
        self.assertEqual(len(self.k.take()), 9)

    def test_same_maneuver_arrow_flip_flop_not_drawn(self):
        # 1.6.3 (J29, Google Maps / Apple Maps: wrong arrows and flickering): the maneuver shown changing its arrow back and forth
        # (an update of it without its type read as straight on) is not drawn on each change; a steady change is, after 1 s
        self.tick(d=6, idx=5, now=1000)
        self.assertEqual(len(self.k.take()), 97)
        for i, d in enumerate([1, 6, 1, 6, 1, 6]):
            self.tick(d=d, idx=5, dist=str(440 - i), now=1500 + 500 * i)
            self.assertEqual([r['method'] for r in self.k.take()], [0xA])   # the distance only
        self.tick(d=7, idx=5, dist='430', now=5000)
        self.assertEqual([r['method'] for r in self.k.take()], [0xA])
        self.tick(d=7, idx=5, dist='420', now=5500)                         # the same on two ticks: drawn
        reqs = self.k.take()
        self.assertEqual(len(reqs), 9)
        self.assertEqual([f['body'][33] for f in self.maneuver0(reqs)], [7])

    def test_new_maneuver_drawn_at_once(self):
        self.tick(d=6, idx=5, now=1000)
        self.assertEqual(len(self.k.take()), 97)
        self.tick(d=7, idx=6, road='Oak Road', now=1500)
        self.assertEqual(len(self.k.take()), 9)

    def test_same_maneuver_street_flip_flop_not_drawn(self):
        self.tick(d=6, idx=5, road='Main Street', now=1000)
        self.assertEqual(len(self.k.take()), 97)
        for i, r in enumerate(['Main St', 'Main Street', 'Main St', 'Main Street', 'Main St', 'Main Street']):
            self.tick(d=6, idx=5, road=r, dist=str(440 - i), now=6000 + 500 * i)
            self.assertEqual([x['method'] for x in self.k.take()], [0xA])
        self.tick(d=6, idx=5, road='Main St', dist='400', now=9500)
        self.assertEqual([x['method'] for x in self.k.take()], [0xA])
        self.tick(d=6, idx=5, road='Main St', dist='400', now=10000)          # the same on two ticks: drawn
        self.assertEqual(len(self.k.take()), 9)

    def lane_models(self, reqs):
        return [lane_model(r['body']) for r in reqs if r['method'] == 0x10 and r['body'][4:9] == b'\x1b\x00\x00\x00\x1b']

    def test_shared_lanes_all_arrows(self):
        """1.6.5-lanes1 (G30, TMAP: the HUD's lane row unlike TMAP's at junctions): a lane that leads several ways (left and straight)
        goes with all its arrows, a counted list as the lane model has it; one-way lanes as before; boundaries by the whole list"""
        st, _ = self.tick(d=6, lanes='1:6/6+1,1:1,2:1,2:1/1+7', metres=300, now=1000)
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        models = self.lane_models(self.k.take())
        self.assertEqual(len(models), 2)
        lanes, bounds = models[0]
        self.assertEqual([(k, a) for k, a, _ in lanes], [(1, [6, 1]), (1, [1]), (2, [1]), (2, [1, 7])])
        self.assertEqual(bounds, [0, 0, 2, 0, 0])

    def test_shared_lanes_refused_go_single(self):
        """1.6.5-lanes1: a KOMBI that refuses a lane row with shared lanes: the same row again with one arrow per lane, the arrow kept,
        and one arrow per lane for the rest of the session"""
        self.k.reject_multi = True
        st, logs = self.tick(d=6, lanes='1:6/6+1,2:1', metres=300, now=1000)
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertTrue([l for l in logs if 'refused shared lanes' in l], logs)
        rows = [[(k, a) for k, a, _ in l] for l, _ in self.lane_models(self.k.take())]
        self.assertEqual(rows[0], [(1, [6, 1]), (2, [1])])
        self.assertEqual(rows[-1], [(1, [6]), (2, [1])])
        st, logs = self.tick(d=7, road='Other Road', lanes='1:7/1+7,2:1', metres=300, now=9000)
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertFalse([l for l in logs if 'refused shared lanes' in l], logs)
        rows = [[(k, a) for k, a, _ in l] for l, _ in self.lane_models(self.k.take())]
        self.assertTrue(rows and all(len(a) == 1 for row in rows for _, a in row), rows)

    def test_shared_lanes_single_switch(self):
        """1.6.5-lanes1: kombi_lanes_single: one arrow per lane, as until 1.6.5"""
        self.cmd('single 1', 'SINGLE')
        self.tick(d=6, lanes='1:6/6+1,2:1', metres=300, now=1000)
        rows = [[(k, a) for k, a, _ in l] for l, _ in self.lane_models(self.k.take())]
        self.assertEqual(rows[0], [(1, [6]), (2, [1])])

    def test_shared_lane_ways_from_the_iphone(self):
        """1.6.5-lanes1: manOf keeps every way a lane leads, distinct arrows left to right, its own arrow among them"""
        self.cmd('man 1 -90 2 300 2 300 m|Road|1/1000/0,-90;0/1000/0;0/1000/0,90,30', 'MAN')
        ways, _ = self.cmd('ways', 'WAYS')
        self.assertEqual(ways.split(), ['1:6/6+1', '2:1', '2:1/1+3+7'])
        self.cmd('man 1 -90 2 300 2 300 m|Road|1/-90/0,-90;0/1000/10,15', 'MAN')   # Apple's highlight; two angles one arrow
        ways, _ = self.cmd('ways', 'WAYS')
        self.assertEqual(ways.split(), ['1:6/6+1', '2:1'])

    def test_lane_to_take_without_its_lighter_way(self):
        """info13 (G30, TMAP, a photo at 59 m from a left turn): TMAP's lane to take "left (-90), also -45" came on the HUD as one
        half-left arrow (the KOMBI's drawing of the pair). A lighter turn to the lane's own side is left out: left alone. Other
        pairs as before: straight and right, U-turn and left"""
        self.cmd('man 1 -90 2 59 2 59 m|Road|2/-90/-45;0/1000/0,90', 'MAN')
        ways, _ = self.cmd('ways', 'WAYS')
        self.assertEqual(ways.split(), ['1:6', '2:1/1+7'])
        self.cmd('man 1 -90 2 59 2 59 m|Road|0/1000/-180,-90;2/-90/0,-90', 'MAN')
        ways, _ = self.cmd('ways', 'WAYS')
        self.assertEqual(ways.split(), ['2:8/8+6', '1:6/6+1'])

    @staticmethod
    def f64(b, o):
        return struct.unpack('>d', b[o:o + 8])[0]

    def status_dists(self, reqs):
        """the route distances (tenths of a metre) in the guidance status 0x21 frames that carry one (body[47])"""
        return [self.f64(r['body'], 47) for r in reqs if r['method'] == 0x9 and len(r['body']) >= 55 and r['body'][8] == 33
                and 0 < self.f64(r['body'], 47) < 1e9]

    def test_status_distance_follows_the_position(self):
        """1.6.5-lanes2 (G30, TMAP: the lane row pulled up and down near junctions): the guidance status 0x21 carries the route
        distance (tenths of a metre; 41320 for the template's 4132 m). It goes with each 0x11 position, 10 x the position, and the
        blocks sent after a position carry that position's, not the template's"""
        self.cmd('sync 1', 'SYNC')
        self.tick(d=2, lanes='2:6,1:1,1:1,2:7', metres=300, now=1000)
        reqs = self.k.take()
        self.assertTrue(self.is_position(reqs[-2]))                  # the graph, then the position and the status with it
        p0 = self.f64(reqs[-2]['body'], 22)
        self.assertEqual(self.status_dists(reqs[-1:]), [p0 * 10])
        self.tick(d=2, lanes='2:6,1:1,1:1,2:7', metres=150, dist='150', now=2100)
        reqs = self.k.take()
        pos = [r for r in reqs if self.is_position(r)]
        self.assertEqual(len(pos), 1)
        p1 = self.f64(pos[0]['body'], 22)
        self.assertLess(p1, p0)
        self.assertEqual(self.status_dists(reqs), [p1 * 10])
        self.tick(d=7, road='Other Road', lanes='1:7,2:1', metres=150, dist='150', now=9000)   # in place: no 0x21 with a distance
        self.assertNotIn(41320.0, self.status_dists(self.k.take()))
        self.cmd('noinplace', 'NOINPLACE')                         # whole graphs (an in-place update once refused)
        st, _ = self.tick(d=6, road='Third Road', lanes='1:6,2:1', metres=140, dist='140', now=16000)
        self.assertEqual(st['failed'], '0')
        reqs = self.k.take()
        graph = reqs[:-2]                                          # the whole graph, before its position and status
        self.assertTrue(len(graph) > 90 and self.is_position(reqs[-2]))
        self.assertEqual(self.status_dists(graph), [41020.0])      # the position fed last (4102 m), not the template's 41320
        self.assertEqual({self.f64(r['body'], 22) for r in graph if self.is_position(r) and self.f64(r['body'], 22) > 0}, {4102.0})

    def test_status_distance_switch_off(self):
        """1.6.5-lanes2: kombi_no_dist_sync: the 0x21 keeps the template's 41320 and only the 0x11 goes, as until 1.6.5"""
        self.tick(d=2, lanes='2:6,1:1', metres=300, now=1000)
        reqs = self.k.take()
        self.assertTrue(self.is_position(reqs[-1]))
        self.assertEqual(set(self.status_dists(reqs)), {41320.0})

    def test_feed_ms(self):
        """1.6.5-lanes2: kombi_feed_ms: the position at most this often (default 500 ms, the tick; 1000 until 1.6.5)"""
        self.cmd('feedms 500', 'FEEDMS')
        self.tick(d=2, lanes='2:6,1:1', metres=150, dist='150', now=1000)
        self.k.take()
        self.tick(d=2, lanes='2:6,1:1', metres=120, dist='120', now=1500)   # inside the section: the position moves
        self.assertEqual(len([r for r in self.k.take() if self.is_position(r)]), 1)
        self.cmd('feedms 1000', 'FEEDMS')
        self.tick(d=2, lanes='2:6,1:1', metres=100, dist='100', now=2000)
        self.assertEqual([r for r in self.k.take() if self.is_position(r)], [])

    def test_new_maneuver_waits_for_its_lanes(self):
        """1.6.5-lanes3 (G30, TMAP: the row pulled up and down at junctions): after a turn the iPhone names the next maneuver and
        sends its lanes in separate updates. Near enough for a row, the old maneuver stays up to 1.5 s for the new one's lanes:
        arrow and row go in one block, not an arrow first and the row in a second block"""
        self.cmd('lanewait 1500', 'LANEWAIT')
        self.tick(d=6, road='First Road', lanes='1:6,2:1', metres=100, dist='100', now=1000, idx=1)
        self.k.take()
        self.tick(d=7, road='Second Road', metres=400, dist='400', now=2000, idx=2)   # the next turn, no lanes yet
        self.assertEqual(self.k.take(), [])
        self.tick(d=7, road='Second Road', lanes='2:1,1:7', metres=395, dist='395', now=2500, idx=2)
        reqs = self.k.take()
        self.assertTrue(reqs)
        rows = [[(k, a) for k, a, _ in l] for l, _ in self.lane_models(reqs)]
        self.assertTrue(rows and rows[0] == [(2, [1]), (1, [7])], rows)
        self.tick(d=7, road='Second Road', lanes='2:1,1:7', metres=390, dist='390', now=3000, idx=2)
        self.assertNotIn(0x10, [r['method'] for r in self.k.take()])       # drawn once

    def test_new_maneuver_wait_ends(self):
        """1.6.5-lanes3: no lanes within the wait: the new maneuver goes without them; far from it (no row there): at once"""
        self.cmd('lanewait 1500', 'LANEWAIT')
        self.tick(d=6, road='First Road', lanes='1:6,2:1', metres=100, dist='100', now=1000, idx=1)
        self.k.take()
        self.tick(d=7, road='Second Road', metres=400, dist='400', now=2000, idx=2)
        self.assertEqual(self.k.take(), [])
        self.tick(d=7, road='Second Road', metres=390, dist='390', now=3000, idx=2)
        self.assertEqual(self.k.take(), [])
        self.tick(d=7, road='Second Road', metres=380, dist='380', now=3500, idx=2)     # 1.5 s: without lanes
        reqs = self.k.take()
        self.assertTrue(reqs)
        self.assertEqual(self.lane_models(reqs), [])
        self.tick(d=2, road='Third Road', metres=2000, dist='2.0', unit=0, now=9000, idx=3)   # beyond 800 m: at once
        self.assertTrue(self.k.take())

    def test_reroute_draws_at_once(self):
        """1.6.5-lanes6: a new maneuver while the shown one was still far (a reroute: a turn missed, the route found again) is drawn
        at once, without waiting for lanes: the old arrow is wrong then"""
        self.cmd('lanewait 1500', 'LANEWAIT')
        self.tick(d=6, road='First Road', lanes='1:6,2:1', metres=600, dist='600', now=1000, idx=5)
        self.k.take()
        self.tick(d=7, road='New Road', metres=400, dist='400', now=2000, idx=1)
        self.assertTrue(self.k.take())

    def test_position_follows_the_distance(self):
        """1.6.5-lanes8 (G30, TMAP: fine while standing, the row going and coming and moving while driving): the lane section
        starts at the car (the distance when the row goes) and the position is the turn's + the iPhone's distance, also further
        than the template's 180 m; the graph's own positions already there. Off (kombi_pos_template): the template's 180 m"""
        self.cmd('follow 1', 'FOLLOW')
        self.cmd('sync 1', 'SYNC')
        self.tick(d=2, lanes='2:6,1:1', metres=600, dist='600', now=1000)
        reqs = self.k.take()
        sec = [lane_section(r['body']) for r in reqs if r['method'] == 0x10 and r['body'][4:9] == b'\x1b\x00\x00\x00\x1b']
        self.assertTrue(sec)
        d0, d1, d2 = sec[0]
        p0 = d0 - d2                                                   # the turn's route position (3952)
        self.assertEqual((d2, p0), (700.0, 3952.0))                    # 600 m + the 100 m margin
        pos = [self.f64(r['body'], 22) for r in reqs if self.is_position(r)]
        self.assertEqual(pos[-1], p0 + 600)                            # the feed: where the car is
        self.assertEqual(set(p for p in pos if p > 0), {p0 + 600})     # the graph's own 0x11s too, not the template's 4132
        self.assertEqual(self.status_dists(reqs)[-1], (p0 + 600) * 10)
        self.tick(d=2, lanes='2:6,1:1', metres=590, dist='590', now=2100)
        self.assertEqual([self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)], [p0 + 590])
        self.tick(d=2, lanes='2:6,1:1', metres=150, dist='150', now=3200)
        self.assertEqual([self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)], [p0 + 150])

    def test_position_template_switch(self):
        """1.6.5-lanes8: kombi_pos_template: the template's section (180 m) and the position held at its start, as until lanes7"""
        self.tick(d=2, lanes='2:6,1:1', metres=600, dist='600', now=1000)
        reqs = self.k.take()
        sec = [lane_section(r['body']) for r in reqs if r['method'] == 0x10 and r['body'][4:9] == b'\x1b\x00\x00\x00\x1b']
        self.assertEqual(sec[0][2], 280.0)
        self.assertEqual([self.f64(r['body'], 22) for r in reqs if self.is_position(r)][-1], 3952.0 + 180)

    def dests(self, reqs):
        return [dest_text(r['body']) for r in reqs if r['method'] == 0x9 and len(r['body']) > 40 and r['body'][8] == 17]

    def test_dest_text_from_the_iphone(self):
        """1.6.5-lanes9: the destination's distance as the iPhone shows it (its number; the unit by its word, else its field), else
        the metres in km with one decimal"""
        self.assertEqual(self.cmd('manrem 12.3 km|12345|0', 'MANREM')[0], '[12.3] 0')
        self.assertEqual(self.cmd('manrem 8.1|13000|1', 'MANREM')[0], '[8.1] 1')
        self.assertEqual(self.cmd('manrem 850 m|850|2', 'MANREM')[0], '[850] 3')
        self.assertEqual(self.cmd('manrem |12345|0', 'MANREM')[0], '[12.3] 0')
        self.assertEqual(self.cmd('manrem |0|0', 'MANREM')[0], '[] 0')

    def test_dest_text_off_by_default(self):
        """1.6.5-lanes9: without kombi_dest_text the destination info goes as the template's, as until lanes8"""
        self.cmd('rem 0|12.3', 'REM')
        self.tick(d=2, lanes='2:6,1:1', metres=300, now=1000)
        self.assertTrue(set(self.dests(self.k.take())) <= {('2.6', 1), ('0', 1)})

    def test_dest_text_in_the_graph_and_the_feed(self):
        """1.6.5-lanes9: on, every destination info sent (the graph's and the lane row's position) carries the iPhone's distance
        to the destination and its unit"""
        self.cmd('dest 1', 'DEST')
        self.cmd('follow 1', 'FOLLOW')
        self.cmd('rem 0|12.3', 'REM')
        self.tick(d=2, lanes='2:6,1:1', metres=300, dist='300', now=1000)
        got = self.dests(self.k.take())
        self.assertTrue(got)
        self.assertEqual(set(got), {('12.3', 0)})
        self.cmd('rem 0|12.1', 'REM')
        self.tick(d=2, lanes='2:6,1:1', metres=290, dist='290', now=3100)
        self.assertEqual(self.dests(self.k.take()), [('12.1', 0)])

    def test_dest_text_without_a_lane_row(self):
        """1.6.5-lanes9: without a lane row (no position feed) the destination info goes when its text changes, at most every 2 s"""
        self.cmd('dest 1', 'DEST')
        self.cmd('rem 0|12.3', 'REM')
        self.tick(d=2, metres=900, dist='900', now=1000)
        self.k.take()
        self.cmd('rem 0|12.2', 'REM')
        self.tick(d=2, metres=850, dist='850', now=1500)
        self.assertEqual(self.dests(self.k.take()), [])                 # within 2 s of the graph's
        self.tick(d=2, metres=800, dist='800', now=3500)
        self.assertEqual(self.dests(self.k.take()), [('12.2', 0)])
        self.tick(d=2, metres=750, dist='750', now=6000)
        self.assertEqual(self.dests(self.k.take()), [])                 # unchanged: nothing

    def test_dest_text_refused(self):
        """1.6.5-lanes9: a KOMBI that refuses a destination info with our text: the same again with the template's, the arrow kept,
        and the template's for the rest of the session"""
        self.cmd('dest 1', 'DEST')
        self.cmd('rem 0|12.3', 'REM')
        self.k.reject_dest = True
        st, logs = self.tick(d=2, lanes='2:6,1:1', metres=300, dist='300', now=1000)
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertTrue([l for l in logs if 'refused the destination' in l], logs)
        got = self.dests(self.k.take())
        self.assertIn(('12.3', 0), got)                                 # tried once
        self.assertIn(got[-1], {('2.6', 1), ('0', 1)})                  # then the template's
        self.cmd('rem 0|12.1', 'REM')
        st, _ = self.tick(d=7, road='Other Road', lanes='1:7,2:1', metres=200, dist='200', now=9000)
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertTrue(set(self.dests(self.k.take())) <= {('2.6', 1), ('0', 1)})

    def test_position_back_hold(self):
        """1.6.5-lanes3/5: the distance growing back by up to 30 m (GPS) does not move the lane row's position back, for up to
        3 s; further back, or longer (a real correction), it does"""
        self.cmd('backhold 1', 'BACKHOLD')
        self.tick(d=2, lanes='2:6,1:1', metres=150, dist='150', now=1000)
        reqs = self.k.take()
        p0 = self.f64([r for r in reqs if self.is_position(r)][-1]['body'], 22)
        def positions(metres, now):
            self.tick(d=2, lanes='2:6,1:1', metres=metres, dist=str(metres), now=now)
            return [self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)]
        self.assertEqual(positions(170, 2100), [])                     # 20 m back: held
        self.assertEqual(positions(160, 3200), [])                     # still back, 1.1 s: held
        self.assertEqual(positions(140, 4300), [p0 - 10])              # on toward the turn: sent
        self.assertEqual(positions(160, 5400), [])                     # 20 m back again: held
        self.assertEqual(positions(160, 6500), [])                     # 1.1 s
        self.assertEqual(positions(160, 8500), [p0 + 10])              # 3.1 s still back: a real correction, sent
        self.assertEqual(positions(130, 9600), [p0 - 20])
        self.assertEqual(positions(175, 10700), [p0 + 25])             # 45 m back (more than 30): at once
        self.cmd('backhold 0', 'BACKHOLD')
        self.assertEqual(positions(150, 11800), [p0])
        self.assertEqual(positions(170, 12900), [p0 + 20])             # off: back as the distance says

    def smooth_positions(self, steps):
        """steps: (now, metres) ticks; the lane row's positions sent at each, smoothing on, feed every 100 ms"""
        self.cmd('smooth 1', 'SMOOTH')
        self.cmd('feedms 100', 'FEEDMS')
        self.cmd('feedstill 1', 'FEEDSTILL')
        out = []
        for now, m in steps:
            self.tick(d=2, lanes='2:6,1:1', metres=m, dist=str(m), now=now, idx=7)
            out.append([self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)])
        return out

    def test_lane_row_fixed_where_it_came(self):
        """G30-2.2 (the driver: the row should look still): the position stays as the graph sent it, sent on (the KOMBI keeps it)"""
        self.cmd('fixed 1', 'FIXED')
        self.cmd('follow 1', 'FOLLOW')
        self.cmd('feedms 100', 'FEEDMS')
        self.cmd('feedstill 1', 'FEEDSTILL')
        self.tick(d=2, lanes='2:6,1:1', metres=300, dist='300', now=1000, idx=9)
        p0 = [self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)]
        self.assertTrue(p0)
        seen = []
        for k, m in enumerate((290, 270, 250, 200, 150, 120, 80, 60)):
            self.tick(d=2, lanes='2:6,1:1', metres=m, dist=str(m), now=1500 + 300 * k, idx=9)
            seen += [self.f64(r['body'], 22) for r in self.k.take() if self.is_position(r)]
        self.assertTrue(seen)
        self.assertEqual(set(seen), {p0[-1]}, seen)

    def test_smooth_position_between_updates(self):
        """G30-2.0 (the driver: the row still moves up and down a little; the iPhone's distance changes every 0.7 s or so): between
        its updates the position moves on at the speed they showed, never back"""
        steps = [(1000, 170)]
        t, m = 1000, 170
        for k in range(1, 15):                       # 20 m every 700 ms (about 100 km/h), ticks every 100 ms
            t += 100
            if k % 7 == 0:
                m -= 20
            steps.append((t, m))
        pos = [p[-1] for p in self.smooth_positions(steps) if p]
        self.assertTrue(all(b <= a for a, b in zip(pos, pos[1:])), pos)  # never back
        self.assertGreater(len(set(pos)), 4, pos)                         # more steps than the iPhone's two

    def test_smooth_position_stops_one_step_ahead(self):
        """G30-2.0: the car slows to a stop (the iPhone's distance stays): the row runs ahead by one of its steps at most"""
        steps = [(1000, 150), (1700, 130)] + [(1700 + 100 * k, 130) for k in range(1, 40)]
        pos = [p[-1] for p in self.smooth_positions(steps) if p]
        first = pos[0]
        self.assertGreaterEqual(min(pos), first - 20 * 10 - 20 * 10, pos)  # position in tenths of metres: 130 m less one 20 m step
        self.assertEqual(len(set(pos[-10:])), 1, pos)                     # then it stays

    def test_smooth_position_real_correction(self):
        """G30-2.0: the iPhone's distance staying above ours for 3 s is a correction: the row goes back to it"""
        steps = [(1000, 150), (1700, 130), (2400, 110)] + [(2400 + 500 * k, 160) for k in range(1, 9)]
        out = self.smooth_positions(steps)
        flat = [p for q in out for p in q]
        self.assertGreater(flat[-1], min(flat), flat)

    def test_restore_not_while_a_row_is_shown(self):
        """1.6.5-lanes4: kombi_no_restore_with_lanes (off by default: the arrow after a camera warning comes first): no resend
        while a row is shown"""
        self.cmd('restore 10000', 'RESTORE')
        self.cmd('restorelanes 0', 'RESTORELANES')
        self.tick(d=2, lanes='2:6,1:1', metres=300, dist='300', now=1000)
        self.k.take()
        self.tick(d=2, lanes='2:6,1:1', metres=300, dist='300', now=12000)
        self.assertNotIn(0x10, [r['method'] for r in self.k.take()])
        self.tick(d=2, road='Far Road', metres=1500, dist='1.5', unit=0, now=20000)   # a new maneuver, no row
        self.k.take()
        self.tick(d=2, road='Far Road', metres=1500, dist='1.5', unit=0, now=31000)   # 11 s on, no row: resent as 1.6.5
        self.assertTrue([r for r in self.k.take() if r['method'] == 0xA])

    def test_lanes_and_position_feed(self):
        self.tick(d=2, lanes='2:6,1:1,1:1,2:7', metres=300, now=1000)
        reqs = self.k.take()
        self.assertEqual(len(reqs), 93 + 1)                       # graph with our lane model, then one 0x11 position update
        lane = [r for r in reqs if r['method'] == 0x10]
        self.assertEqual(len(lane), 2)                            # one before each of maneuver 0's two 0x0F nodes (as NBT-AAD)
        self.assertEqual(lane[0]['body'], lane[1]['body'])
        b = lane[0]['body']
        self.assertEqual(b[4:9], b'\x1b\x00\x00\x00\x1b')
        n = struct.unpack('>I', b[22:26])[0]
        lanes = b[26:26 + n]
        self.assertEqual([(lanes[i + 1], lanes[i + 7]) for i in range(0, n, 16)], [(2, 6), (1, 1), (1, 1), (2, 7)])
        pos = reqs[-1]
        self.assertEqual((pos['method'], self.fields(pos)['type']), (0x9, 17))
        p0 = struct.unpack('>d', pos['body'][22:30])[0]

        self.tick(d=2, lanes='2:6,1:1,1:1,2:7', metres=200, dist='200', now=1500)   # < 1 s: distance only
        self.assertEqual([r['method'] for r in self.k.take()], [0xA])
        self.tick(d=2, lanes='2:6,1:1,1:1,2:7', metres=150, dist='200', now=2600)   # > 1 s and moved: a position update
        reqs = self.k.take()
        self.assertEqual([r['method'] for r in reqs], [0x9])
        self.assertLess(struct.unpack('>d', reqs[0]['body'][22:30])[0], p0)

        self.tick(d=2, lanes='1:6,2:1,2:1,2:7', metres=150, dist='200', now=3000)   # lanes changed within 5 s: not yet
        self.assertEqual(self.k.take(), [])
        self.tick(d=2, lanes='1:6,2:1,2:1,2:7', metres=150, dist='200', now=4100)   # 1.6.1: not after 3 s either (until 1.6.0 it went)
        self.assertNotIn(0x10, [r['method'] for r in self.k.take()])
        self.tick(d=2, lanes='1:6,2:1,2:1,2:7', metres=150, dist='200', now=6100)   # third tick, 5 s on: in-place update, new row
        reqs = self.k.take()
        self.assertIn(0x10, [r['method'] for r in reqs])
        self.assertLess(len(reqs), 20)

    def is_position(self, r):
        return r['method'] == 0x9 and self.fields(r)['type'] == 17

    def no_pos(self, reqs):
        """the requests without the lane row's position updates (sent once a second while a row is shown, 1.5.7)"""
        return [r for r in reqs if not self.is_position(r)]

    @staticmethod
    def rows(reqs):
        """the lane rows in the lane models sent, (kind, arrow) per lane (the template's own models have the same model id)"""
        out = []
        for r in reqs:
            b = r['body']
            if r['method'] == 0x10 and b[4:9] == b'\x1b\x00\x00\x00\x1b':
                n = struct.unpack('>I', b[22:26])[0]
                out.append([(b[26 + i + 1], b[26 + i + 7]) for i in range(0, n, 16)])
        return out

    def test_lanes_near_the_turn_only(self):
        """1.6.1 (bugfinderx issue #3, G-series HUD, TMAP: at 1.6-1.8 km from a left turn the row went off and grew back in, again and
        again while driving): the row only within 800 m of the turn (kombi_lanes_within), and once shown until 200 m further"""
        far, near = '2:6,1:1,1:1,2:7', '1:6,2:1,2:1'
        FAR, NEAR = [(2, 6), (1, 1), (1, 1), (2, 7)], [(1, 6), (2, 1), (2, 1)]
        self.tick(d=6, lanes=far, metres=1700, dist='1.7', unit=1, now=1000)       # the graph, without TMAP's row
        self.assertNotIn(FAR, self.rows(self.k.take()))
        t = 1500
        for k in range(12):                                                       # TMAP's lanes of the junctions on the way
            self.tick(d=6, lanes=(far, near)[k // 4 % 2], metres=1690 - k * 10, dist='1.7', unit=1, now=t)
            t += 500
        self.assertEqual(self.k.take(), [])                                       # nothing sent: no row, no position
        for m in (790, 780, 770):                                                 # within 800 m: the row on the third tick
            self.tick(d=6, lanes=near, metres=m, dist=str(m), now=t)
            t += 500
        self.assertEqual(self.rows(self.k.take()), [NEAR])
        self.tick(d=6, lanes=near, metres=990, dist='990', now=t)                 # a GPS jump within the slack: kept
        t += 500
        self.assertEqual(self.rows(self.k.take()), [])
        for k in range(12):                                                       # beyond 1000 m: the row goes (2.5 s, 5 s)
            self.tick(d=6, lanes=near, metres=1010, dist='1.0', unit=1, now=t)
            t += 500
        reqs = self.no_pos(self.k.take())
        self.assertTrue([r for r in reqs if r['method'] != 0xA])                  # the in-place update without the row
        self.assertEqual(self.rows(reqs), [])

    def test_lanes_within_switch(self):
        self.cmd('within 0', 'WITHIN')                                            # kombi_lanes_within 0: at any distance, as before
        try:
            self.tick(d=6, lanes='2:6,1:1', metres=1700, dist='1.7', unit=1, now=1000)
            self.assertIn([(2, 6), (1, 1)], self.rows(self.k.take()))
        finally:
            self.cmd('within 800', 'WITHIN')

    def test_lane_row_steady(self):
        """1.3.1: a lane row that drops out for a moment stays, and one seen on a single tick is not sent"""
        lanes = '2:6,1:1,1:1'
        self.tick(d=2, lanes=lanes, metres=300, now=1000)
        self.assertIn(0x10, [r['method'] for r in self.k.take()])
        self.tick(d=2, lanes='', metres=300, now=5000)                   # gone (the lane index moved on before its lane set)
        self.tick(d=2, lanes='', metres=300, now=6000)
        self.tick(d=2, lanes=lanes, metres=300, now=6500)                # back within 2.5 s: nothing was sent
        self.assertEqual(self.no_pos(self.k.take()), [])
        self.tick(d=2, lanes='1:6,2:1,2:1', metres=300, now=10000)       # another row on one tick only
        self.tick(d=2, lanes=lanes, metres=300, now=10500)
        self.assertEqual(self.no_pos(self.k.take()), [])
        self.tick(d=2, lanes='', metres=300, now=11000)                  # gone for good: taken away after 2.5 s
        self.tick(d=2, lanes='', metres=300, now=12000)
        self.assertEqual(self.no_pos(self.k.take()), [])
        self.tick(d=2, lanes='', metres=300, now=13600)
        reqs = self.no_pos(self.k.take())
        self.assertTrue(reqs)
        self.assertLess(len(reqs), 20)                                   # the in-place update, not the whole graph
        self.tick(d=2, lanes='', metres=300, now=15000)                  # no row: no position updates
        self.assertEqual(self.k.take(), [])
        self.tick(d=2, lanes=lanes, metres=300, now=20000)               # a new row: sent on its third tick (1.6.1; two until 1.6.0)
        self.assertEqual(self.k.take(), [])
        self.tick(d=2, lanes=lanes, metres=300, now=20500)
        self.assertEqual(self.k.take(), [])
        self.tick(d=2, lanes=lanes, metres=300, now=21000)
        self.assertIn(0x10, [r['method'] for r in self.k.take()])
        self.tick(d=7, lanes='', metres=300, now=21500)                  # a new maneuver takes no row from the last one
        self.assertNotIn(0x10, [r['method'] for r in self.k.take() if self.fields(r)['index'] == 0])

    def test_position_only_when_moved(self):
        """1.6.4 (J29 / A90 Supra: "lane guidance does not stay filled and just flashes"): while a row is shown the position goes at
        most once a second and only when it has moved, as NBT-AAD's (car-verified on a J29); 1.5.7 to 1.6.3 sent it every second
        unmoved too (switch kombi_lane_feed_still, test_position_kept_up_while_a_row_is_shown)"""
        lanes = '2:6,1:1'
        self.tick(d=2, lanes=lanes, metres=300, dist='300', now=1000)
        reqs = self.k.take()
        self.assertTrue(self.is_position(reqs[-1]))                     # after the graph, as before
        for now, m in ((2100, 280), (3200, 260), (4300, 200)):           # further away than the span: the same position, none
            self.tick(d=2, lanes=lanes, metres=m, dist=str(m), now=now)
            self.assertEqual([r for r in self.k.take() if self.is_position(r)], [], now)
        moved = []
        for now, m in ((5400, 150), (5900, 140), (6500, 130), (7600, 130), (8700, 100)):
            self.tick(d=2, lanes=lanes, metres=m, dist=str(m), now=now)
            moved.append(len([r for r in self.k.take() if self.is_position(r)]))
        self.assertEqual(moved, [1, 0, 1, 0, 1])                          # moved: at most once a second; standing: none

    def test_position_kept_up_while_a_row_is_shown(self):
        """1.5.7 (ghackt issue #49, G30: the row went about a second after it came, 190 m before the turn): the position goes once a
        second while a lane row is shown, also when it has not moved (held at the span further away, or the car standing); until
        1.5.6 only a moved one went. 1.6.4: with the switch kombi_lane_feed_still only"""
        self.cmd('feedstill 1', 'FEEDSTILL')
        lanes = '2:6,1:1'
        self.tick(d=2, lanes=lanes, metres=300, dist='300', now=1000)
        reqs = self.k.take()
        self.assertTrue(self.is_position(reqs[-1]))                     # after the graph, as before
        p0 = reqs[-1]['body'][22:30]
        self.tick(d=2, lanes=lanes, metres=290, dist='290', now=1500)    # < 1 s: the distance only
        self.assertEqual([r['method'] for r in self.k.take()], [0xA])
        for now, m in ((2100, 280), (3200, 260), (4300, 200)):           # 1 s on, further away than the span: the same position
            self.tick(d=2, lanes=lanes, metres=m, dist=str(m), now=now)
            pos = [r for r in self.k.take() if self.is_position(r)]
            self.assertEqual(len(pos), 1, now)
            self.assertEqual(pos[0]['body'][22:30], p0)
            self.tick(d=2, lanes=lanes, metres=m, dist=str(m), now=now + 500)
            self.assertEqual(self.k.take(), [], now)                    # not twice within a second
        stand = None
        for now in (6000, 7100, 8200):                                    # standing 100 m before the turn: the same position too
            self.tick(d=2, lanes=lanes, metres=100, dist='100', now=now)
            pos = [r for r in self.k.take() if self.is_position(r)]
            self.assertEqual(len(pos), 1, now)
            stand = stand or pos[0]['body'][22:30]
            self.assertEqual(pos[0]['body'][22:30], stand)
        self.assertLess(struct.unpack('>d', stand)[0], struct.unpack('>d', p0)[0])
        self.tick(d=7, lanes='', metres=400, dist='400', road='Elm Street', now=9000)   # a maneuver without a row
        self.k.take()
        for now in (10100, 11200):
            self.tick(d=7, lanes='', metres=400, dist='400', road='Elm Street', now=now)
            self.assertEqual(self.k.take(), [], now)

    def bar_of(self, reqs):
        d = [r for r in reqs if r['method'] == 0xA and r['body'][8] == 29 and r['body'][5:8] == b'\0\0\0']
        return [r['body'][22] for r in d]

    def test_distance_bar_fills_toward_the_turn(self):
        """1.6.4: "Fill toward the turn" (hud_fill) on the KOMBI: its red distance bar, hidden (255) outside the range, then the
        share of it driven in tens up to 100 at the turn; the range is the step length, at most 300 m. Off: hidden, as before."""
        self.tick(d=7, metres=500, dist='500', now=1000)
        self.assertEqual(set(self.bar_of(self.k.take())), {255})         # off: hidden, as before
        self.cmd('fill 1', 'FILL')
        self.tick(d=7, metres=450, dist='450', now=2000)
        self.assertEqual(self.bar_of(self.k.take()), [255])               # outside the 300 m
        got = []
        for now, m in ((3000, 300), (4000, 270), (5000, 240), (6000, 150), (7000, 30), (8000, 0)):
            self.tick(d=7, metres=m, dist=str(m), now=now)
            got += self.bar_of(self.k.take())
        self.assertEqual(got, [0, 10, 20, 50, 90, 100])
        self.tick(d=6, road='Oak Road', metres=80, dist='80', step=100, now=9000)   # a new maneuver 100 m on: its own range
        self.assertEqual(set(self.bar_of(self.k.take())), {20})

    def test_distance_bar_refused_goes_without_it(self):
        """1.6.4: a KOMBI that refuses a frame with the bar: the bar is off for the session and the same goes again without it, so
        the arrow stays"""
        self.cmd('fill 1', 'FILL')
        self.tick(d=7, metres=500, dist='500', now=1000)
        self.k.take()
        self.k.reject_bar = True
        st, logs = self.tick(d=7, metres=150, dist='150', now=2000)
        self.assertEqual(st['failed'], '0')
        self.assertTrue([l for l in logs if 'refused its distance bar at 50' in l], logs)
        self.assertEqual(self.bar_of(self.k.take()), [50, 255])           # refused, then the same without the bar
        st, logs = self.tick(d=7, metres=100, dist='100', now=3000)
        self.assertEqual(self.bar_of(self.k.take()), [255])

    def test_maneuver_sent_again_for_the_g30_camera_warning(self):
        """1.6.5 (bugfinderx issue #10, G30: after the car's speed camera warning the HUD stayed blank until the next maneuver):
        with restoreMs (on a G30 only, rgkombi.cpp) the maneuver shown goes again in place after 10 s without a redraw; distance
        updates do not count as one, a redraw does. Off (0, every other car): nothing more than before."""
        self.tick(d=7, metres=900, dist='900', now=1000)
        self.assertEqual(len(self.k.take()), 97)
        self.tick(d=7, metres=900, dist='900', now=11500)
        self.assertEqual(self.k.take(), [])                               # off: nothing
        self.cmd('restore 10000', 'RESTORE')
        st, logs = self.tick(d=7, metres=900, dist='900', now=12000)
        reqs = self.k.take()
        self.assertEqual(len(reqs), 9)                                    # the maneuver block, as a new maneuver sends it
        self.assertEqual({r['body'][33] for r in reqs if r['method'] == 0xA and r['body'][8] == 15}, {7})
        self.assertTrue([l for l in logs if 'the maneuver sent again after 10 s' in l], logs)
        for now, m in ((13000, 880), (17000, 820), (21900, 760)):        # distance updates: not a redraw
            self.tick(d=7, metres=m, dist=str(m), now=now)
            self.assertEqual([r['method'] for r in self.k.take()], [0xA], now)
        st, logs = self.tick(d=7, metres=760, dist='760', now=22000)
        self.assertEqual(len(self.k.take()), 9)                           # 10 s after the last block
        self.assertFalse([l for l in logs if 'sent again' in l])          # logged once a session
        self.tick(d=6, road='Oak Road', metres=500, dist='500', now=25000)   # a new maneuver: drawn, the 10 s from it
        self.assertEqual(len(self.k.take()), 9)
        self.tick(d=6, road='Oak Road', metres=500, dist='500', now=34000)
        self.assertEqual(self.k.take(), [])
        self.tick(d=6, road='Oak Road', metres=500, dist='500', now=35000)
        self.assertEqual(len(self.k.take()), 9)

    def test_rejection_stops_the_output(self):
        self.k.reject.add(0x3)
        st, logs = self.tick()
        self.assertEqual(st['failed'], '1')
        self.assertTrue(any('rejected the route graph' in l for l in logs), logs)
        self.k.take()
        self.tick(d=7)
        self.tick(have=0)
        self.assertEqual(self.k.take(), [])

    def test_in_place_rejected_falls_back_to_whole_graph(self):
        self.tick()
        self.k.take()
        self.k.reject.add(0xC)                                    # the in-place block's list frame
        st, logs = self.tick(d=7)
        self.assertTrue(any('in-place update rejected' in l for l in logs), logs)
        self.assertEqual(st['failed'], '1')                       # the whole graph has the same frame: rejected too, off
        self.k.reject.clear()

    def test_magic_cookies_are_skipped(self):
        self.k.cookie_first = True
        st, _ = self.tick()
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertEqual(len(self.k.take()), 97)

    def test_lost_link_reconnects(self):
        self.k.drop_after = 5                                     # the KOMBI drops the connection on the 5th request
        st, _ = self.tick()
        self.assertEqual((st['shown'], st['failed']), ('1', '0'))
        self.assertEqual(len(self.k.take()), 98)                  # that frame again on a second connection
        self.assertEqual(self.k.connections, 2)

    def test_no_kombi(self):
        port = self.k.port
        self.k.close()
        st, logs = self.tick(now=1000)
        self.assertEqual((st['shown'], st['failed']), ('0', '0'))
        self.assertTrue(any('FAILED' in l for l in logs), logs)
        self.assertEqual(self.cmd('probe %d' % port, 'PROBE')[0], '0')

    def test_probe(self):
        self.assertEqual(self.cmd('probe %d' % self.k.port, 'PROBE')[0], '1')
        self.assertEqual(self.k.take(), [])                       # nothing sent

    def test_mapping(self):
        cases = {(1, 0, 0): 6, (2, 0, 0): 7, (3, 0, 0): 1, (4, 0, 0): 8, (4, 0, 1): 9, (6, 0, 0): 15, (6, 0, 1): 14, (30, 0, 0): 15,
                 (8, 45, 0): 29, (8, -45, 0): 28, (8, 0, 1): 28, (9, 0, 0): 26, (10, 0, 0): 10, (13, 0, 0): 2, (50, 0, 0): 3,
                 (47, 0, 0): 4, (48, 0, 0): 5, (22, 0, 0): 28, (23, 0, 0): 29, (52, 0, 0): 2, (53, 0, 0): 3, (255, 0, 0): 1,
                 # 1.6.4: no turn, straight ahead and follow road straight on whatever the angle again (1.6.3 drew them by it), as
                 # the car makers' own CarPlay guidance; types newer than the list still by the angle
                 (0, 0, 0): 1, (0, 90, 0): 1, (0, -90, 0): 1, (3, -45, 0): 1, (5, 30, 0): 1, (3, 15, 0): 1, (5, -140, 0): 1,
                 (0, 150, 0): 1, (5, 175, 0): 1, (5, 175, 1): 1, (60, -90, 0): 6, (60, 150, 0): 5, (60, 175, 1): 9,
                 (51, 90, 0): 1, (15, 90, 0): 1, (11, -90, 0): 1}
        for (t, a, s), want in cases.items():
            self.assertEqual(self.cmd('map %d %d %d' % (t, a, s), 'MAP')[0], str(want), (t, a, s))
        for a, want in {0: 1, -15: 1, 30: 3, -45: 2, 90: 7, -90: 6, 135: 5, -150: 4, 180: 9, -180: 8}.items():
            self.assertEqual(self.cmd('lane %d' % a, 'LANE')[0], str(want), a)
        self.assertEqual(self.cmd('unit 2 m', 'UNIT')[0], '3 3')
        self.assertEqual(self.cmd('unit 4 ft', 'UNIT')[0], '5 5')
        self.assertEqual(self.cmd('unit 0 km', 'UNIT')[0], '0 0')
        self.assertEqual(self.cmd('unit 9 xx', 'UNIT')[0], '-1 -1')


class ManTest(Harness, unittest.TestCase):
    """kombi::manOf: the iPhone's guidance (rgview.h, as librghook hands it over) -> the KOMBI's maneuver"""
    def man(self, line):
        return self.cmd('man ' + line, 'MAN')[0]

    def test_man_of(self):
        self.assertEqual(self.man('1 0 0 450 2 450 m|Main Street|'), '6 3 [450] [Main Street] 0')
        self.assertEqual(self.man('2 0 0 1200 0 1.2 km|Oak Road|'), '7 0 [1.2] [Oak Road] 0')
        self.assertEqual(self.man('3 0 0 800 4 0.5 mi||'), '1 1 [0.5] [ ] 0')                 # no street: a space, never ""
        self.assertEqual(self.man('3 0 0 300 4 1000||'), '1 5 [1000] [ ] 0')                 # text without unit: the iPhone's units (ft)
        self.assertEqual(self.man('3 0 0 75 2 ||'), '1 3 [75] [ ] 0')                        # no text: whole metres
        self.assertEqual(self.man('3 0 0 0 2 ||'), '1 3 [0] [ ] 0')                          # nothing at all: "0 m" (not "-m")
        self.assertEqual(self.man('10 0 0 0 2 0 m||'), '10 3 [0] [ ] 0')
        self.assertEqual(self.man('2 0 0 300 2 300 m|A1|0/1000/-90;1/1000/0;2/90/0,90'), '7 3 [300] [A1] 3 2:6 1:1 1:7')
        self.assertEqual(self.man('2 0 0 300 2 300 m|A1|1/1000/'), '7 3 [300] [A1] 0')       # a lane with no direction: no row
        # 1.6.4: a lane to take that leads more than one way, the way to take not named: the one nearest the turn (until 1.6.3 the
        # first: a left arrow to take under a right turn); a lane not to take, a named way, a roundabout: as before
        self.assertEqual(self.man('2 0 0 300 2 300 m|A1|0/1000/-90;1/1000/-90,0,90'), '7 3 [300] [A1] 2 2:6 1:7')
        self.assertEqual(self.man('3 0 0 300 2 300 m|A1|1/1000/-90,0;0/1000/0,90'), '1 3 [300] [A1] 2 1:1 2:1')
        self.assertEqual(self.man('1 0 0 300 2 300 m|A1|2/1000/90,-90;1/0/-90,0'), '6 3 [300] [A1] 2 1:6 1:1')
        self.assertEqual(self.man('4 0 0 300 2 300 m|A1|1/1000/-90,180'), '8 3 [300] [A1] 1 1:9')   # the way back (180 = -180)
        self.assertEqual(self.man('6 0 0 300 2 300 m|A1|1/1000/-90,0'), '15 3 [300] [A1] 1 1:6')

    def test_metres_without_the_iphones(self):
        """1.5.7: a view without metres takes them from the distance text, so the lane row's position is not put at the turn"""
        self.man('2 0 0 0 2 190 m|A1|1/90/90')
        self.assertEqual(self.cmd('lastmetres', 'METRES')[0], '190')
        self.man('2 0 0 185 2 190 m|A1|1/90/90')                                     # the iPhone's own metres first
        self.assertEqual(self.cmd('lastmetres', 'METRES')[0], '185')
        mot = lambda unit, n: int(self.cmd('mot %d|%s' % (unit, n), 'MOT')[0])
        self.assertEqual([mot(3, '190'), mot(3, '1,200'), mot(3, '0')], [190, 1200, 0])
        self.assertEqual([mot(0, '0.3'), mot(0, '1,5'), mot(0, '12')], [300, 1500, 12000])
        self.assertEqual([mot(1, '0.2'), mot(1, '1')], [322, 1609])
        self.assertEqual([mot(5, '500'), mot(5, '1,000'), mot(4, '200')], [152, 304, 183])
        self.assertEqual([mot(3, ''), mot(3, '-')], [0, 0])

    def width(self, text):
        w, field = self.cmd('width ' + text, 'WIDTH')[0].split()
        return int(w), int(field)

    def fit(self, width, street):
        return self.cmd('fit %d|%s' % (width, street), 'FIT')[0][1:-1]

    def xfit(self, width, road):
        return self.cmd('xfit %d|%s' % (width, road), 'XFIT')[0][1:-1]

    def test_width_model(self):
        # Helvetica's advance widths (1/1000 em): digits 556, "i" 222, "W" 944, other letters 600; the field 14 digits less half a digit
        self.assertEqual(self.width('1234567890'), (5560, 14 * 556 - 278))
        self.assertEqual(self.width('iiii')[0], 888)
        self.assertEqual(self.width('WWWW')[0], 3776)
        self.assertEqual(self.width('Main Street')[0], 5113)
        self.assertEqual(self.width('Großherzog')[0], 5324)
        self.assertEqual(self.width('Exit 104  Main Street')[0], 9282)                  # 16.7 digits: 1.3.3 sent it, the HUD cut it

    def test_street_fits(self):
        # by width, not by count: a name that fits stays as the iPhone wrote it (21 narrow characters), a wider one (20 capitals) does not
        self.assertEqual(self.man('1 0 0 450 2 450 m|Main Street|'), '6 3 [450] [Main Street] 0')
        self.assertEqual(self.man('1 0 0 450 2 450 m|Little Illinois Trail|'), '6 3 [450] [Little Illinois Trail] 0')
        self.assertEqual(self.man('1 0 0 450 2 450 m|US HIGHWAY 101 NORTH|'), '6 3 [450] [US HWY 101 N] 0')
        # USPS: the suffix and the directions; then Mount / Fort / Point / Saint; then trailing words; then one word cut (UTF-8)
        self.assertEqual(self.man('1 0 0 450 2 450 m|Fifth Avenue South Westbound|'), '6 3 [450] [Fifth AVE S WB] 0')
        self.assertEqual(self.man('1 0 0 450 2 450 m|Jefferson Davis Highway|'), '6 3 [450] [Jefferson Davis] 0')
        self.assertEqual(self.man('1 0 0 450 2 450 m|North Martin Luther King Junior Boulevard|'), '6 3 [450] [N Martin Luther] 0')
        self.assertEqual(self.man('1 0 0 450 2 450 m|Großherzog-Friedrich-Straße Nord|'), '6 3 [450] [Großherzog-Frie] 0')
        self.assertEqual(self.fit(6000, 'Highway 101'), 'Highway 101')                    # fits (5780)
        self.assertEqual(self.fit(4500, 'Highway 101'), 'HWY 101')                        # the suffix before a number
        self.assertEqual(self.fit(3000, 'I-95 North'), 'I-95 N')                          # a direction after a route
        self.assertEqual(self.fit(5000, 'North Avenue'), 'North AVE')                     # the direction is the name: it stays...
        self.assertEqual(self.fit(3700, 'North Avenue'), 'N AVE')                         # ...unless nothing else fits
        self.assertEqual(self.fit(6000, 'Mount Vernon Highway'), 'MT Vernon')
        self.assertEqual(self.fit(9500, 'Saint Charles Avenue South'), 'Saint Charles AVE S')   # stage 1 is enough
        self.assertEqual(self.fit(8500, 'Saint Charles Avenue South'), 'St Charles AVE S')
        self.assertEqual(self.fit(4500, 'North Kalanianaole Highway'), 'N Kalania')       # never just "N"
        self.assertEqual(self.fit(9000, 'Spring Garden Street'), 'Spring Garden ST')     # name words stay whole
        self.cmd('roadmax 45', 'ROADMAX')                                                      # kombi_road_max: 45 digits
        self.assertEqual(self.man('1 0 0 450 2 450 m|North Martin Luther King Junior Boulevard|'),
                         '6 3 [450] [North Martin Luther King Junior Boulevard] 0')
        self.cmd('roadmax 0', 'ROADMAX')

    # The list ghackt sent for 1.3.5 (USPS Publication 28), as sent: duplicates included
    USPS = ('Avenue=AVE Boulevard=BLVD Circle=CIR Court=CT Drive=DR Lane=LN Place=PL Road=RD Square=SQ Street=ST Terrace=TER Way=WAY '
            'Alley=ALY Beach=BCH Bend=BND Bluff=BLF Bottom=BTM Bridge=BRG Brook=BRK Burg=BG Bypass=BYP Causeway=CSWY Center=CTR '
            'Canyon=CYN Cape=CPE Crossing=XING Crest=CRST Creek=CRK Crescent=CRES Dale=DL Dam=DM Divide=DV Estate=EST '
            'Expressway=EXPY Extension=EXT Falls=FLS Ferry=FRY Field=FLD Fort=FT Freeway=FWY Garden=GDN Gateway=GTWY Glen=GLN '
            'Grove=GRV Harbor=HBR Heights=HTS Highway=HWY Hill=HL Hollow=HOLW Inlet=INLT Island=IS Junction=JCT Key=KY Knoll=KNL '
            'Lake=LK Landing=LNDG Light=LGT Lock=LCK Loop=LOOP Mall=MALL Manor=MNR Meadow=MDW Mill=ML Mission=MSN Mount=MT '
            'Mountain=MTN Neck=NCK Orchard=ORCH Oval=OVAL Park=PARK Parkway=PKWY Point=PT Port=PRT Prairie=PR Ranch=RNCH '
            'Rapids=RPDS Rest=RST Ridge=RDG River=RIV Road=RD Row=ROW Run=RUN Shoal=SHL Shore=SHR Spring=SPG Springs=SPGS Spur=SPUR '
            'Square=SQ Station=STA Stravenue=STRA Stream=STRM Street=ST Summit=SMT Terrace=TER Trace=TRCE Trail=TRL Trailer=TRLR '
            'Tunnel=TNL')

    def test_usps_suffixes(self):
        # every pair as a street's suffix, in a field just wide enough for its short form: the short form, unless it is no narrower
        # than the word in the HUD's font (PRT, CRST, INLT, TRCE and HOLW; WAY, LOOP, ... are the word itself): then the word stays
        kept = []
        for pair in self.USPS.split():
            full, short = pair.split('=')
            for word in (full, full.upper()):                                                # any case
                narrower = self.width(short)[0] < self.width(word)[0]
                got = self.fit(self.width('Oak ' + short)[0], 'Oak ' + word)
                self.assertEqual(got, 'Oak ' + (short if narrower else word), word)
            if not self.width(short)[0] < self.width(full)[0]:
                kept.append(full)
        self.assertEqual(kept, ['Way', 'Crest', 'Hollow', 'Inlet', 'Loop', 'Mall', 'Oval', 'Park', 'Port', 'Row', 'Run', 'Spur',
                                'Trace'])
        self.assertEqual(self.fit(3000, 'Oak Port'), 'Oak')                               # a word that stays is dropped, not widened
        self.assertEqual(self.fit(5000, 'Bay Port North'), 'Bay Port N')                  # "Bay PRT N" would be 5001 wide

    def test_exit_number(self):
        # an exit: its number in front of the road, whole; the road fitted into the width left; other maneuvers ignore the number
        self.assertEqual(self.man('x:23B 23 0 0 800 2 800 m|I-95 North|'), '29 3 [800] [Exit 23B I-95 N] 0')
        self.assertEqual(self.man('x:23B 8 -30 0 800 2 800 m|I-95|'), '28 3 [800] [Exit 23B I-95] 0')
        self.assertEqual(self.man('x:23B fb 23 0 0 800 2 800 m|Interstate 95|'), '29 3 [800] [Exit 23B] 0')  # the current road
        self.assertEqual(self.man('x:23B 23 0 0 800 2 800 m||'), '29 3 [800] [Exit 23B] 0')
        self.assertEqual(self.man('x:12 1 0 0 800 2 800 m|Main Street|'), '6 3 [800] [Main Street] 0')
        # 1.3.3's cut-off lines (ghackt, J29): now within the field, the exit number kept; 1.5.6: whole words only, the name's end
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Main Street|'), '29 3 [800] [Exit 104 Main] 0')
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Jefferson Davis Highway|'), '29 3 [800] [Exit 104 Davis] 0')
        for line in ('x:104 23 0 0 800 2 800 m|Jefferson Davis Highway|', 'x:104 23 0 0 800 2 800 m|Main Street|'):
            road = self.man(line).split('[')[2].split(']')[0]
            self.assertLessEqual(self.width(road)[0], self.width(road)[1], road)
        # exits off other roads: keep right (14), slight left (49), a highway change (53) with an exit number
        self.assertEqual(self.man('x:104 14 0 0 800 2 800 m|I-95 North|'), '3 3 [800] [Exit 104 I-95 N] 0')
        self.assertEqual(self.man('x:5 49 0 0 800 2 800 m|Route 9|'), '2 3 [800] [Exit 5 Route 9] 0')
        self.assertEqual(self.man('x:23B 53 0 0 800 2 800 m|I-95 North|'), '3 3 [800] [Exit 23B I-95 N] 0')   # G30-2.4
        self.assertEqual(self.man('x:2 6 0 0 800 2 800 m|Main Street|'), '15 3 [800] [Main Street] 0')   # a roundabout: no
        # a wider field (kombi_road_max 16): the road's suffix shortened after the number
        self.cmd('roadmax 16', 'ROADMAX')
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Main Street|'), '29 3 [800] [Exit 104 Main ST] 0')
        self.cmd('roadmax 0', 'ROADMAX')

    def test_exit_place_names(self):
        # 1.5.6 (ghackt, J29 / A90): "Exit 104 Port Angeles" came out as "Exit 104  Port". The exit number stays first; a place's name
        # loses its front words first and is never left as a fragment: the end of the name, or none
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Port Angeles|'), '29 3 [800] [Exit 104 Angeles] 0')
        self.assertEqual(self.man('x:23B 23 0 0 800 2 800 m|I-95 North Port Angeles|'), '29 3 [800] [Exit 23B I-95 N] 0')
        self.cmd('roadmax 12', 'ROADMAX')  # a narrower HUD: "Port" would fit, "Angeles" does not: the name goes
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Port Angeles|'), '29 3 [800] [Exit 104] 0')
        self.cmd('roadmax 20', 'ROADMAX')  # a wider one: the route, its direction and the name's end
        self.assertEqual(self.man('x:23B 23 0 0 800 2 800 m|I-95 North Port Angeles|'), '29 3 [800] [Exit 23B I-95 N Angeles] 0')
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Port Angeles|'), '29 3 [800] [Exit 104 Port Angeles] 0')  # fits whole
        self.cmd('roadmax 0', 'ROADMAX')
        for line in ('x:104 23 0 0 800 2 800 m|Port Angeles|', 'x:23B 23 0 0 800 2 800 m|I-95 North Port Angeles|'):
            road = self.man(line).split('[')[2].split(']')[0]
            self.assertLessEqual(self.width(road)[0], self.width(road)[1], road)

    def test_multi_part_names(self):
        # 1.5.10 (bugfinderx issue #2, G30 6WB + HUD, TMAP / KakaoNavi / Naver Map): cut after a '/', ',' or '·' inside a word too,
        # never ending on a separator; a trailing "방면" / "방향" first
        field = 14 * 556 - 278
        self.assertEqual(self.fit(field, '유덕IC / 나주,무안'), '유덕IC / 나주')           # was "유덕IC /"
        self.assertEqual(self.fit(field, '여성발전센터, 5.18 자유공원 방면'), '여성발전센터')  # was "여성발전센터,"
        self.assertEqual(self.fit(field, '유덕IC/나주·무안'), '유덕IC/나주')              # no spaces at all: not "나주·무"
        self.assertEqual(self.fit(field, '5.18 자유공원 방면'), '5.18 자유공원')           # "toward" goes first
        self.assertEqual(self.fit(field, '서울역, 시청'), '서울역, 시청')                   # fits: as it is
        self.assertEqual(self.fit(field, '나주,무안 방향'), '나주,무안 방향')               # fits: "방향" stays
        self.assertEqual(self.fit(self.width('1,200 Main')[0], '1,200 Main Street Springfield'), '1,200 Main')  # not "1,"

    def test_multi_part_names_every_width(self):
        names = ['유덕IC / 나주,무안', '여성발전센터, 5.18 자유공원 방면', '유덕IC/나주·무안', '광주, 목포 / 순천·여수 방면',
                 '1,200 Main Street, Springfield / Shelbyville']
        for name in names:
            for width in range(1000, 16000, 250):
                got = self.fit(width, name)
                with self.subTest(name=name, width=width, got=got):
                    if '방면' not in name and 'Street' not in name:
                        self.assertTrue(name.startswith(got))                          # a prefix of the name
                    self.assertFalse(got and got[-1] in ' /,-|·', got)                 # never on a separator
                    if width >= self.width('1,200')[0]:
                        self.assertFalse(got.endswith('1,') or got.endswith('1'), got)  # "1,200" stays whole
                    self.assertLessEqual(self.width(got)[0] if got else 0, width)

    def test_exit_road_fit(self):
        # fitExitRoad by itself (widths in 1/1000 em: a digit 556)
        w = lambda s: self.width(s)[0]
        self.assertEqual(self.xfit(w('Port Angeles'), 'Port Angeles'), 'Port Angeles')                    # fits: as it is
        self.assertEqual(self.xfit(w('Port Angeles') - 1, 'Port Angeles'), 'Angeles')                     # the front word first
        self.assertEqual(self.xfit(w('Angeles') - 1, 'Port Angeles'), '')                                 # never "Port"
        self.assertEqual(self.xfit(w('San Francisco') - 1, 'San Francisco'), 'Francisco')
        self.assertEqual(self.xfit(w('FT Worth'), 'Fort Worth'), 'FT Worth')                              # short forms first
        self.assertEqual(self.xfit(w('US-101 N/Angeles'), 'US-101 North/Port Angeles'), 'US-101 N/Angeles')  # a '/' kept
        self.assertEqual(self.xfit(w('US-101 N') + 100, 'US-101 North / Port Angeles'), 'US-101 N')        # and dropped with it
        self.assertEqual(self.xfit(w('I-95 N') - 1, 'I-95 North'), 'I-95')                                # the end, whole words
        self.assertEqual(self.xfit(w('I-95') - 1, 'I-95 North'), '')
        self.assertEqual(self.xfit(w('Davis'), 'Jefferson Davis Highway'), 'Davis')                       # the suffix, then the front
        self.assertEqual(self.xfit(w('Main'), 'Main Street'), 'Main')                                     # the suffix, not the name
        # a suffix before a '/' is not the street's last word: it stays whole, and the name's front goes first
        self.assertEqual(self.xfit(w('WM Floyd Parkway/Shirley') - 1, 'WM Floyd Parkway/Shirley'), 'Floyd Parkway/Shirley')
        for road in ('Port Angeles', 'Seattle / Tacoma', 'Jefferson Davis Highway', 'US-101 North / Port Angeles', 'Mount Vernon'):
            for width in range(500, 12000, 250):
                got = self.xfit(width, road)
                self.assertLessEqual(w(got) if got else 0, width, (road, width, got))
                words = road.replace('/', ' ').split()
                shorts = {'N', 'NORTH', 'HWY', 'MT', 'MOUNT', 'FT', 'FORT', 'PKWY'}
                for part in got.replace('/', ' ').split():  # every word whole: the iPhone's, or its short form
                    self.assertTrue(part in words or part.upper() in shorts, (road, width, got))

    def test_ruler(self):
        # kombi_road_ruler: 40 digits instead of every street, exits too, to count the ones the HUD shows whole
        self.cmd('ruler 1', 'RULER')
        row = '1234567890' * 4
        self.assertEqual(self.man('1 0 0 450 2 450 m|Main Street|'), '6 3 [450] [%s] 0' % row)
        self.assertEqual(self.man('x:104 23 0 0 800 2 800 m|Main Street|'), '29 3 [800] [%s] 0' % row)
        self.cmd('ruler 0', 'RULER')
        self.assertEqual(self.man('1 0 0 450 2 450 m|Main Street|'), '6 3 [450] [Main Street] 0')


class ProbeTest(unittest.TestCase):
    """libcpprobe.so (src/probe.cpp) built for the Mac as a program: its constructor runs before main, as it does under
    LD_PRELOAD of /bin/cat on the head unit. Detection line; and the watcher's clear of a left-over arrow, only for its own pid."""
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        main = Path(cls.tmp.name) / 'main.cpp'
        main.write_text('int main() { return 3; }\n')
        cls.exe = Path(cls.tmp.name) / 'probe'
        subprocess.run(['c++', '-std=c++11', '-w', '-DKOMBI_HOST', '-I', str(SRC), '-o', str(cls.exe), str(SRC / 'probe.cpp'),
                        str(main)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def setUp(self):
        self.k = FakeKombi()
        self.addCleanup(self.k.close)
        self.marker = Path(self.tmp.name) / 'marker'

    def run_probe(self, **env):
        e = dict(os.environ, CPM_KOMBI_ADDR='127.0.0.1:%d' % self.k.port, CPM_KOMBI_MARKER=str(self.marker), **env)
        r = subprocess.run([str(self.exe)], env=e, capture_output=True, text=True, timeout=30)
        self.assertEqual(r.returncode, 0)                         # the constructor exits; main never runs
        return r.stdout

    def test_detection(self):
        self.assertEqual(self.run_probe(), 'kombi=1\n')
        self.assertEqual(self.k.take(), [])
        port = self.k.port
        self.k.close()
        out = subprocess.run([str(self.exe)], env=dict(os.environ, CPM_KOMBI_ADDR='127.0.0.1:%d' % port), capture_output=True,
                             text=True, timeout=30).stdout
        self.assertTrue(out.startswith('kombi=0 '), out)

    def test_clear_only_its_own_arrow(self):
        self.marker.write_text('5555\n')
        self.run_probe(CPM_CLEAR='4444')                     # a newer session's marker: left alone
        self.assertEqual(self.k.take(), [])
        self.assertTrue(self.marker.exists())
        self.run_probe(CPM_CLEAR='5555')
        self.assertEqual([r['session'] for r in self.k.take()], list(range(400, 406)))
        self.assertFalse(self.marker.exists())
        self.run_probe(CPM_CLEAR='5555')                     # no marker: nothing
        self.assertEqual(self.k.take(), [])


if __name__ == '__main__':
    unittest.main()
