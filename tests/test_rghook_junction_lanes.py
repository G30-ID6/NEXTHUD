"""info13 (G30, TMAP, a drive log): the iPhone's lane set is not always the turn's. TMAP shows the lanes of the next junction that has
any, often one before the turn, and names each set by its distance ("582m", the set's description). librghook (rghook.c lanes_judge,
lanes_shown) shows a set only when that distance matches the maneuver's (the turn's own junction); another junction's set is not
shown, under any arrow. A set without a distance in its description (other apps) as before. Switch lanes_any_junction: every set.
The MOST HUD's file and the KOMBI's view alike."""
import os
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

try:
    from test_rghook_issue49 import HARNESS, ROOT, lane, maneuver, tlv, upd
except ImportError:
    from tests.test_rghook_issue49 import HARNESS, ROOT, lane, maneuver, tlv, upd


def lanes_at(idx, desc, *lanes):
    return 0x5204, (tlv(0, struct.pack('>H', 0x0F0E)) + tlv(1, struct.pack('>H', idx)) + b''.join(lanes)
                    + tlv(3, desc.encode() + b'\0'))


WAY = (lane(0, 0, [-90]), lane(1, 2, [], hl=0), lane(2, 2, [90], hl=0))         # the junction 140 m before: straight on
OWN = (lane(0, 2, [-45], hl=-90), lane(1, 0, [0, 90]))                          # the left turn's own: left
NONE = (None, [])


class JunctionLanes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang'):
            raise unittest.SkipTest('clang not found')
        cls.tmp = tempfile.TemporaryDirectory(prefix='rghook-junction-')
        d = Path(cls.tmp.name)
        (d / 'h.c').write_text(HARNESS)
        cls.exe = d / 'h'
        subprocess.run(['clang', '-w', '-I', str(ROOT / 'src'), '-o', str(cls.exe), str(d / 'h.c')], check=True)
        cls.cfg = d / 'cfg'
        cls.cfg.mkdir()

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def setUp(self):
        (self.cfg / 'lanes_any_junction').unlink(missing_ok=True)

    def run_msgs(self, *msgs):
        pps = Path(self.tmp.name) / 'routeguidance'
        pps.unlink(missing_ok=True)
        args = [str(self.exe)]
        for mid, payload in msgs:
            args += ['%x' % mid, payload.hex()]
        r = subprocess.run(args, check=True, capture_output=True, text=True,
                           env=dict(os.environ, RGHOOK_PPS=str(pps), RGHOOK_CFG=str(self.cfg)))
        text = pps.read_text(errors='replace').split('\0')[0]
        out = dict(l.split(':', 2)[0::2] for l in text.splitlines() if l.count(':') >= 2)
        (view,) = [l.split() for l in r.stdout.splitlines() if l.startswith('VIEW ')]
        return out.get('lanes'), view[6:]

    def route(self):
        return [(0x5202, maneuver(18, 1, 737, b'Yeongmal')), (0x5202, maneuver(19, 50, 3700, b'Suryangjae'))]

    def test_an_earlier_junctions_lanes_not_under_the_left_turn(self):
        # the drive: at 722 m from the left turn TMAP showed the lanes of the junction 140 m before it ("582m")
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(1, '582m', *WAY), upd([18, 19], 722, 1, 1)), NONE)
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(1, '582m', *WAY), upd([18, 19], 722, 1, 1),
                                       upd([18, 19], 400, 1, 1), upd([18, 19], 160, 1, 1)), NONE)

    def test_the_turns_own_lanes_shown(self):
        own = ('2/-90/-45;0/1000/0,90', ['2/-90', '0/1000'])
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(1, '582m', *WAY), upd([18, 19], 722, 1, 1),
                                       lanes_at(2, '139m', *OWN), upd([18, 19], 151, 2, 1)), own)
        # the iPhone's distance for the maneuver may come a moment after the set (the old one first): judged on the next
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(2, '139m', *OWN), upd([18, 19], 7, 2, 1),
                                       upd([18, 19], 151, 2, 1)), own)

    def test_kilometres(self):
        own = ('2/-90/-45;0/1000/0,90', ['2/-90', '0/1000'])
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(3, '1.2km', *OWN), upd([18, 19], 1260, 3, 1)), own)
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(3, '472m', *WAY), upd([19, 20], 3184, 3, 1)), NONE)

    def test_a_set_without_a_distance_as_before(self):
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(1, 'Use the left lane', *OWN), upd([18, 19], 722, 1, 1))[1],
                         ['2/-90', '0/1000'])

    def test_switch_lanes_any_junction(self):
        (self.cfg / 'lanes_any_junction').write_text('')
        self.assertEqual(self.run_msgs(*self.route(), lanes_at(1, '582m', *WAY), upd([18, 19], 722, 1, 1))[1],
                         ['0/1000', '2/0', '2/0'])


    def test_g30_30_always_set_before_the_maneuvers_distance(self):
        """G30-3.0 (a G30 drive, TMAP, "Always", 2026-12-14 16:34): a junction's set ("954m") came while the distance was still the
        previous maneuver's (286 m), the new maneuver's (3654 m) a moment later and TMAP showing none: until G30-2.7 the hold took
        that for driving away and never showed the set. Now it is shown, and kept while TMAP shows none"""
        (self.cfg / 'lanes_any_junction').write_text('')
        way = ['0/1000', '2/0', '2/0']
        seq = [*self.route(), upd([18, 19], 286, None, None), lanes_at(0, '954m', *WAY), upd([19, 20], 286, 0, 1),
               upd([19, 20], 3654, 0, 0)]
        self.assertEqual(self.run_msgs(*seq)[1], way)
        self.assertEqual(self.run_msgs(*seq, upd([19, 20], 3200, None, 0))[1], way)       # 454 m on: the junction still ahead

    def test_g30_30_always_set_ends_when_its_junction_is_passed(self):
        """G30-3.0: with "Always", a held set that names its junction's distance ends once the car has gone that far (+30 m)"""
        (self.cfg / 'lanes_any_junction').write_text('')
        seq = [*self.route(), upd([19, 20], 3654, None, None), lanes_at(0, '954m', *WAY), upd([19, 20], 3654, 0, 1),
               upd([19, 20], 3600, 0, 0)]
        self.assertEqual(self.run_msgs(*seq, upd([19, 20], 2700, None, 0))[1], ['0/1000', '2/0', '2/0'])  # 954 m on: not yet
        self.assertEqual(self.run_msgs(*seq, upd([19, 20], 2600, None, 0)), NONE)         # 1054 m on: passed

if __name__ == '__main__':
    unittest.main()
