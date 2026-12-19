"""1.6.4 (J29 / A90 Supra, Ethernet KOMBI and HUD: "lane guidance shows a left turn when CarPlay navigation says make a right"):
librghook (rghook.c lanes_shown) no longer takes the lanes the iPhone still shows right after a turn for the next turn. The iPhone
moves on to the next maneuver and changes its lane guidance index in separate updates; until 1.6.3 the left turn's set came up under
the right turn's arrow. A set belongs to the maneuver it came with and is always shown with it; it goes to another maneuver only by
the rules of the 1.5.5 / 1.5.7 hold (the same type within 250 m of the least distance, or a maneuver whose data has not come yet).
Else it is a passed turn's set: not shown with another maneuver again, whether the iPhone shows it on and off, until it shows
another set or a new route starts. A set seen with the start marker (after a reroute) is the first turn's. The MOST HUD's file
and the KOMBI's view alike. Switch lanes_no_hold: the iPhone's lanes as it shows them."""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

try:
    from test_rghook_issue49 import HARNESS, ROOT, lane, lanes_msg, maneuver, upd
except ImportError:
    from tests.test_rghook_issue49 import HARNESS, ROOT, lane, lanes_msg, maneuver, upd

LEFT = (lane(0, 2, [-90], hl=-90), lane(1, 0, [0]), lane(2, 0, [0]))   # left (preferred), straight, straight (not good)
RIGHT = (lane(0, 0, [0]), lane(1, 0, [0]), lane(2, 2, [90], hl=90))    # straight, straight (not good), right (preferred)
L = ('2/-90/-90;0/1000/0;0/1000/0', ['2/-90', '0/1000', '0/1000'])
R = ('0/1000/0;0/1000/0;2/90/90', ['0/1000', '0/1000', '2/90'])
NONE = (None, [])


class PassedLanes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang'):
            raise unittest.SkipTest('clang not found')
        cls.tmp = tempfile.TemporaryDirectory(prefix='rghook-passed-')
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
        (self.cfg / 'lanes_no_hold').unlink(missing_ok=True)

    def run_msgs(self, *msgs):
        """-> (the file's lanes line or None, the KOMBI view's lanes as 'status/highlight' strings)"""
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
        self.view_index = int(view[3])
        return out.get('lanes'), view[6:]

    def start(self, right_known=True):
        """a left turn (maneuver 1) with its lanes (set 5), then a right turn (2, its lanes set 6) and a left turn (3)"""
        m = [(0x5202, maneuver(1, 1, 800, b'Main Street'))]
        if right_known:
            m += [(0x5202, maneuver(2, 2, 400, b'Oak Road'))]
        return m + [(0x5202, maneuver(3, 1, 600, b'Elm Street')), (0x5204, lanes_msg(5, *LEFT)), (0x5204, lanes_msg(6, *RIGHT)),
                    upd([1, 2], 120, 5, 1), upd([1, 2], 10, 5, 1)]

    def test_the_left_turns_lanes_not_under_the_right_turn(self):
        self.assertEqual(self.run_msgs(*self.start()), L)
        # the turn made: the iPhone moves on to the right turn and still shows the left turn's set
        self.assertEqual(self.run_msgs(*self.start(), upd([2, 3], 400, 5, 1)), NONE)
        self.assertEqual(self.view_index, 2)
        self.assertEqual(self.run_msgs(*self.start(), upd([2, 3], 150, 5, 1)), NONE)       # a right turn 150 m on as well
        # until 1.6.3 the hold (1.5.5) then kept it as the right turn's own, down to the turn, when the iPhone had none for it
        self.assertEqual(self.run_msgs(*self.start(), upd([2, 3], 400, 5, 1), upd([2, 3], 380, 5, 0), upd([2, 3], 200, 5, 0),
                                       upd([2, 3], 30, 5, 0)), NONE)
        # then its own set
        self.assertEqual(self.run_msgs(*self.start(), upd([2, 3], 400, 5, 1), upd([2, 3], 380, 6, 1)), R)

    def test_a_passed_turns_set_stays_passed(self):
        base = self.start() + [upd([2, 3], 400, 5, 1)]
        self.assertEqual(self.run_msgs(*base, upd([2, 3], 390, 5, 0), upd([2, 3], 380, 5, 1)), NONE)   # shown off and on
        self.assertEqual(self.run_msgs(*base, upd([3, 4], 200, 5, 1)), NONE)    # the next maneuver, a left turn again
        # the right turn's own set, then the right turn made: not under the left turn after it either
        self.assertEqual(self.run_msgs(*base, upd([2, 3], 380, 6, 1), upd([2, 3], 5, 6, 1)), R)
        self.assertEqual(self.run_msgs(*base, upd([2, 3], 380, 6, 1), upd([2, 3], 5, 6, 1), upd([3, 4], 590, 6, 1)), NONE)

    def test_a_held_set_passes_when_the_hold_ends(self):
        # held while the iPhone shows none (1.5.5), ended by another maneuver: shown again by the iPhone, it stays off
        base = self.start() + [upd([1, 2], 8, 5, 0)]
        self.assertEqual(self.run_msgs(*base), L)
        self.assertEqual(self.run_msgs(*base, upd([2, 3], 400, 5, 0)), NONE)
        self.assertEqual(self.run_msgs(*base, upd([2, 3], 400, 5, 0), upd([2, 3], 390, 5, 1)), NONE)

    def test_a_maneuver_named_before_its_data(self):
        # 1.5.7: it may be the same turn under a new number, so the set stays until its data says otherwise
        base = self.start(right_known=False) + [upd([2, 3], 150, 5, 1)]
        self.assertEqual(self.run_msgs(*base), L)
        self.assertEqual(self.run_msgs(*base, (0x5202, maneuver(2, 2, 400, b'Oak Road')), upd([2, 3], 140, 5, 1)), NONE)
        self.assertEqual(self.run_msgs(*base, (0x5202, maneuver(2, 1, 160, b'Main Street')), upd([2, 3], 140, 5, 1)), L)
        # further than 250 m past the least distance: the next turn, not this one
        self.assertEqual(self.run_msgs(*self.start(right_known=False), upd([2, 3], 400, 5, 1)), NONE)

    def test_the_same_turn_under_another_number(self):
        """1.5.7 with the iPhone showing the set: an app that hands iOS its maneuvers again, which iOS numbers on"""
        got = self.run_msgs(*self.start(), (0x5202, maneuver(7, 1, 120, b'Main Street')), upd([7, 8], 9, 5, 1),
                            (0x5202, maneuver(8, 1, 110, b'Main Street')), upd([8, 9], 8, 5, 1))
        self.assertEqual(got, L)
        self.assertEqual(self.view_index, 8)

    def test_its_own_maneuver_always_shows_it(self):
        # the iPhone's set with the maneuver it came with, as it shows it (also after the distance grew: a GPS jump, a detour)
        self.assertEqual(self.run_msgs(*self.start(), upd([1, 2], 400, 5, 1)), L)
        self.assertEqual(self.run_msgs(*self.start(), upd([1, 2], 400, 5, 0), upd([1, 2], 390, 5, 1)), L)

    def test_a_new_route_starts_again(self):
        # a reroute: the maneuvers start again from 0 (the start marker), the same set index with the same lanes
        got = self.run_msgs(*self.start(), upd([2, 3], 400, 5, 1), (0x5202, maneuver(0, 11, 0, b'')),
                            (0x5202, maneuver(1, 1, 300, b'Main Street')), (0x5204, lanes_msg(5, *LEFT)), upd([0, 1], 5, 5, 1))
        self.assertEqual(got, L)
        self.assertEqual(self.view_index, 1)                                   # the first turn (cur_view), with its lanes

    def test_the_start_markers_set_is_the_first_turns(self):
        msgs = [(0x5202, maneuver(0, 11, 0, b'')), (0x5202, maneuver(1, 2, 500, b'Oak Road')), (0x5204, lanes_msg(5, *RIGHT))]
        self.assertEqual(self.run_msgs(*msgs, upd([0, 1], 80, 5, 1)), R)       # 80 m from the start marker: it is shown
        self.assertEqual(self.view_index, 0)
        self.assertEqual(self.run_msgs(*msgs, upd([0, 1], 80, 5, 1), upd([1, 2], 450, 5, 1)), R)

    def test_switch_off(self):
        (self.cfg / 'lanes_no_hold').write_text('')
        self.assertEqual(self.run_msgs(*self.start(), upd([2, 3], 400, 5, 1)), L)   # as the iPhone shows them (until 1.6.3)


if __name__ == '__main__':
    unittest.main()
