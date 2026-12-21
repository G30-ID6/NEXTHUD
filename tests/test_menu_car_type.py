import unittest
"""1.4.0: "Car and HUD type" (in the main menu since 1.4.2; "MINI + HUD" since 1.5.3, ghackt issue #45). The menu XMLs, the plugin's
table (cpm.cpp kCars), the texts and hud.h's words agree."""
import os, re, shutil, subprocess, sys, tempfile, unittest, zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def app_of(path):
    t = path.read_text()
    return ET.fromstring(t[t.index('<pluginApps'):]).find('pluginApp')


class MenuCarType(unittest.TestCase):
    def cars(self):
        cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
        block = cpm[cpm.index('const CarType kCars[kCarN] = {'):]
        block = block[:block.index('};')]
        return [(int(a), int(m), w, l) for a, m, w, l in re.findall(r'\{ (\d+), (\d+), "([^"]+)", "([^"]+)" \}', block)]

    def test_table(self):
        self.assertEqual([c[2] for c in self.cars()],
                         ['auto', '6wa', '6wb', '6wb_hud', 'hud_only', 'mini', 'mini_hud'])  # 1.5.0: hud_only (#1); 1.5.3: mini_hud
        self.assertIn('const int kCarN = 7;', (ROOT / 'src' / 'cpm.cpp').read_text())

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_both_menus_have_the_submenu(self):
        for f in ('CarPlayMenu.xml', 'CarPlayMenu-hud.xml'):
            app = app_of(ROOT / 'plugin' / f)
            main = app.find("hmiStates/hmiState[@id='20']/components")
            effects = app.find("hmiStates/hmiState[@id='81']/components")
            self.assertIn('120', [c.get('action') for c in main], f)             # 1.4.2: the button in the main menu
            self.assertNotIn('120', [c.get('action') for c in effects], f)       # no longer under HUD effects
            acts = [c.get('action') for c in main]
            self.assertEqual(acts.index('120'), acts.index('80') + 1, f)         # right after HUD effects >
            self.assertEqual(app.find("actions/hmiAction[@id='120']").get('target'), '121', f)
            radios = app.find("hmiStates/hmiState[@id='121']/components").findall('radiobutton')
            got = [(int(r.get('action')), int(r.get('model'))) for r in radios]
            self.assertEqual(got, [(a, m) for a, m, _, _ in self.cars()], f)
            for a, m, _, _ in self.cars():
                self.assertIsNotNone(app.find("actions/raAction[@id='%d']" % a), f)
                self.assertIsNotNone(app.find("models/raBoolModel[@id='%d']" % m), f)

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_texts_in_every_language(self):
        with tempfile.TemporaryDirectory() as d:
            out = Path(d, 't.zip')
            subprocess.run([sys.executable, '-I', str(ROOT / 'src' / 'texts.py'), str(out)], check=True)
            with zipfile.ZipFile(out) as z:
                for n in z.namelist():
                    body = z.read(n).decode('utf-8')
                    for i in [k for k in range(26, 37) if k != 32]:  # 32 (Restart CarPlay) went in 1.6.0
                        self.assertRegex(body, r'(?m)^%d=.+$' % i, n)
        app = app_of(ROOT / 'plugin' / 'CarPlayMenu.xml')
        tid = {int(m.get('id')): int(m.get('textId')) for m in app.find('models') if m.get('textId')}
        radios = app.find("hmiStates/hmiState[@id='121']/components").findall('radiobutton')
        self.assertEqual([tid[int(r.get('textModel'))] for r in radios], [27, 28, 29, 30, 33, 31, 36])

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_restart_carplay_removed(self):
        # 1.6.0: "Restart CarPlay" (1.4.3-1.5.10, action 144, text model 145, button 146, text 32) is gone from both menus, with its
        # handler, cprestart.h and librghook's watcher in mm-ipod; one Media/Radio entry only
        for f in ('CarPlayMenu.xml', 'CarPlayMenu-hud.xml'):
            t = (ROOT / 'plugin' / f).read_text()
            apps = ET.fromstring(t[t.index('<pluginApps'):]).findall('pluginApp')
            self.assertEqual(len(apps), 1, f)
            self.assertIsNone(apps[0].get('entryButtonFocusID'), f)
            app = app_of(ROOT / 'plugin' / f)
            acts = [c.get('action') for c in app.find("hmiStates/hmiState[@id='20']/components")]
            self.assertNotIn('144', acts, f)
            self.assertEqual(acts[acts.index('120') + 1:acts.index('120') + 4], ['170', '280', '40'], f)   # Car and HUD type >, Lane row
            # tuning > (1.6.5-lanes7), then iDrive control >
            self.assertEqual(acts[-1], '9', f)                              # Restart to apply last
            self.assertIsNone(app.find("actions/raAction[@id='144']"), f)
            self.assertIsNone(app.find("models/textIdModel[@id='145']"), f)
            self.assertNotIn('Restart CarPlay', t[t.index('<pluginApps'):], f)
        cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
        code = '\n'.join(l for l in cpm.split('\n') if not l.lstrip().startswith('//'))  # the header's history line aside
        for gone in ('onRestartCarPlay', 'kActRestartCarPlay', 'cprestart.h', 'cpr::'):
            self.assertNotIn(gone, code)
        self.assertFalse((ROOT / 'src' / 'cprestart.h').exists())
        rg = (ROOT / 'src' / 'rghook.c').read_text()
        self.assertNotIn('restart_watch(', rg)
        self.assertNotIn('carplaymenu-cprestart"', rg)
        with tempfile.TemporaryDirectory() as d:                              # no text 32
            out = Path(d, 't.zip')
            subprocess.run([sys.executable, '-I', str(ROOT / 'src' / 'texts.py'), str(out)], check=True)
            with zipfile.ZipFile(out) as z:
                for n in z.namelist():
                    self.assertNotIn('\n32=', '\n' + z.read(n).decode('utf-8'), n)

    def restart_sh(self, onoff_rc=None, running_pid=None, jacinto=False):
        """plugin/restart.sh under ksh with its paths in a temporary folder: OnOffDSICommander (exit onoff_rc; None: none) and
        /bin/cat (for libcpprobe.so / libcpreboot.so) write what they were run with to calls"""
        if not shutil.which('ksh'):
            self.skipTest('ksh not found')
        d = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, d)
        calls = d / 'calls'
        (d / 'starter').write_text('')
        (d / 'libcpprobe.so').write_text('')
        (d / 'libcpreboot.so').write_text('')
        fake = d / 'fakecat'
        fake.write_text('#!/bin/sh\necho "cat ${LD_PRELOAD##*/} sync=${CPM_SYNC:-} hsfz=${CPREBOOT_HSFZ:-}" >> %s\n' % calls)
        fake.chmod(0o755)
        onoff = d / 'OnOffDSICommander'
        if onoff_rc is not None:
            onoff.write_text('#!/bin/sh\necho "onoff $*" >> %s\nexit %d\n' % (calls, onoff_rc))
            onoff.chmod(0o755)
        if running_pid is not None:
            (d / 'running').write_text('%d\n' % running_pid)
        sh = (ROOT / 'plugin' / 'restart.sh').read_text()
        for a, b in (('P=/var/opt/hmi/data/rw/Plugins/CarPlayMenu', 'P=%s' % d), ('LOG=/dev/shmem/carplaymenu.log', 'LOG=%s/log' % d),
                     ('RUNNING=/dev/shmem/carplaymenu-restarting', 'RUNNING=%s/running' % d), ('APPRESET_WAIT=5', 'APPRESET_WAIT=0'),
                     ("ONOFF_BINS='/opt/core/bin/OnOffDSICommander /opt/car/bin/OnOffDSICommander'", "ONOFF_BINS='%s'" % onoff),
                     ('ONOFF_JACINTO=/net/hu-jacinto/opt/car/bin/OnOffDSICommander', 'ONOFF_JACINTO=%s/none' % d),
                     ('[ ! -e /dev/starter ]', '[ ! -e %s/starter ]' % d), ('/bin/cat', str(fake))):
            self.assertIn(a, sh)
            sh = sh.replace(a, b)
        (d / 'restart.sh').write_text(sh)
        r = subprocess.run(['ksh', str(d / 'restart.sh')], capture_output=True, text=True, timeout=30,
                           env=dict(os.environ, PATH='/usr/bin:/bin'))
        self.assertEqual(r.returncode, 0, r.stderr)
        log = (d / 'log').read_text() if (d / 'log').exists() else ''
        return (calls.read_text().split('\n')[:-1] if calls.exists() else []), log, (d / 'running').exists()

    def test_restart_to_apply_order(self):
        # 1.6.0: no sleep first; flush, OnOffDSICommander appreset, then (the unit still up) the ECU reset / sysmgr_reboot
        calls, log, running = self.restart_sh(onoff_rc=0)
        self.assertEqual(calls, ['cat libcpprobe.so sync=1 hsfz=', 'onoff appreset', 'cat libcpreboot.so sync= hsfz=1'])
        self.assertIn('appreset', log)
        self.assertIn('still running 0 s after appreset', log)
        self.assertFalse(running)                                             # its pid file goes when it ends
        sh = (ROOT / 'plugin' / 'restart.sh').read_text()
        self.assertNotIn('sleep 1', sh)
        self.assertIn('APPRESET_WAIT=5', sh)

    def test_restart_to_apply_appreset_fails(self):
        calls, log, _ = self.restart_sh(onoff_rc=3)
        self.assertEqual(calls, ['cat libcpprobe.so sync=1 hsfz=', 'onoff appreset', 'cat libcpreboot.so sync= hsfz=1'])
        self.assertIn('appreset failed (exit 3)', log)

    def test_restart_to_apply_without_onoff(self):
        calls, log, _ = self.restart_sh()
        self.assertEqual(calls, ['cat libcpprobe.so sync=1 hsfz=', 'cat libcpreboot.so sync= hsfz=1'])
        self.assertIn('no OnOffDSICommander on this unit', log)

    def test_restart_to_apply_twice(self):
        # a second press while a restart runs (its pid alive) does nothing; a stale pid file is ignored
        calls, log, running = self.restart_sh(onoff_rc=0, running_pid=os.getpid())
        self.assertEqual(calls, [])
        self.assertIn('a restart is already running (pid %d)' % os.getpid(), log)
        self.assertTrue(running)
        calls, log, _ = self.restart_sh(onoff_rc=0, running_pid=999999)
        self.assertEqual(len(calls), 3)

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_effect_colour_first_in_hud_effects(self):
        # 1.4.3: Effect colour > above Fill toward the turn and Blink near the turn, in both menus
        for f in ('CarPlayMenu.xml', 'CarPlayMenu-hud.xml'):
            app = app_of(ROOT / 'plugin' / f)
            rows = [(c.tag, c.get('action')) for c in app.find("hmiStates/hmiState[@id='81']/components")]
            self.assertEqual(rows, [('button', '92'), ('checkbox', '84'), ('checkbox', '88'), ('checkbox', '151'), ('checkbox', '155'),
                                    ('checkbox', '108')], f)  # 1.5.4: Show the next turn, Large lane arrows (issue #44)

    def tunes(self):
        cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
        block = cpm[cpm.index('const Tune kTunes[kTuneN] = {'):]
        block = block[:block.index('};')]
        return [(f, int(a), int(m), [int(v) for v in vals.split(',')], int(d)) for f, a, m, vals, d in
                re.findall(r'\{ "([a-z_]+)", (?:0|"[a-z_]+"), (\d+), (\d+), \{ ([\d, ]+) \}, (\d), "', block)]

    def flips(self):
        cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
        block = cpm[cpm.index('const Flip kFlips[kFlipN] = {'):]
        block = block[:block.index('};')]
        return [(f, int(a), int(m)) for f, a, m in re.findall(r'\{ "([a-z_]+)", (\d+), (\d+), "', block)]

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_lane_row_tuning(self):
        """1.6.5-lanes7: "Lane row tuning" in both menus: four choices of four and three switches; the menu's actions and models are
        the plugin's tables (cpm.cpp kTunes / kFlips), the files and values are the ones rgkombi.cpp reads, the defaults lit"""
        tunes, flips = self.tunes()[:4], self.flips()[:5]
        self.assertEqual([t[0] for t in tunes], ['kombi_lanes_within', 'kombi_back_hold_m', 'kombi_lane_wait_ms',
                                                 'kombi_alert_restore'])
        self.assertEqual([t[3] for t in tunes], [[300, 500, 800, 0, 1], [0, 20, 30, 50], [0, 1000, 1500, 2000], [0, 5, 10, 20]])
        self.assertEqual([t[4] for t in tunes], [2, 2, 2, 2])          # 800 m, 30 m, 1.5 s, 10 s: the defaults in kombi.h / rgkombi
        self.assertEqual([f[0] for f in flips], ['kombi_lanes_single', 'kombi_no_dist_sync', 'kombi_no_restore_with_lanes',
                                                 'kombi_pos_template', 'kombi_dest_text'])  # 1.6.5-lanes8, lanes9
        rg = (ROOT / 'src' / 'rgkombi.cpp').read_text()
        for name in [t[0] for t in tunes] + [f[0] for f in flips] + ['kombi_no_back_hold', 'kombi_no_alert_restore']:
            self.assertIn('/%s"' % name, rg, name)
        for f in ('CarPlayMenu.xml', 'CarPlayMenu-hud.xml'):
            app = app_of(ROOT / 'plugin' / f)
            self.assertEqual(app.find("actions/hmiAction[@id='170']").get('target'), '171', f)
            rows = app.find("hmiStates/hmiState[@id='171']/components")
            got = [(c.tag, int(c.get('action'))) for c in rows]
            self.assertEqual(got, [('button', 174), ('button', 178), ('button', 182), ('button', 186), ('checkbox', 190),
                                   ('checkbox', 194), ('checkbox', 198), ('checkbox', 269), ('checkbox', 273), ('button', 202)],
                             f)
            for (fl, a, m), c in zip(flips, rows.findall('checkbox')):
                self.assertEqual((int(c.get('action')), int(c.get('model'))), (a, m), f)
                self.assertIsNotNone(app.find("models/raBoolModel[@id='%d']" % m), f)
            for (name, a0, m0, vals, d), (btn, st) in zip(tunes, ((174, 175), (178, 179), (182, 183), (186, 187))):
                self.assertEqual(app.find("actions/hmiAction[@id='%d']" % btn).get('target'), str(st), f)
                radios = app.find("hmiStates/hmiState[@id='%d']/components" % st).findall('radiobutton')
                want = [(a0 + k, m0 + k) for k in range(4)] + ([(364, 366)] if name == 'kombi_lanes_within' else [])  # info15
                # info16: every radio button has its handler (info15's fifth one had none: a tap stopped the HMI)
                cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
                self.assertIn('{ onTune00, onTune01, onTune02, onTune03, onTune04 }', cpm)
                self.assertIn('TUNE_STUB(0, 4)', cpm)
                self.assertEqual([(int(r.get('action')), int(r.get('model'))) for r in radios], want, f)
                for k in range(4):
                    self.assertIsNotNone(app.find("actions/raAction[@id='%d']" % (a0 + k)), f)
            self.assertIsNotNone(app.find("actions/raAction[@id='202']"), f)
        with tempfile.TemporaryDirectory() as d:
            out = Path(d, 't.zip')
            subprocess.run([sys.executable, '-I', str(ROOT / 'src' / 'texts.py'), str(out)], check=True)
            with zipfile.ZipFile(out) as z:
                for n in z.namelist():
                    body = z.read(n).decode('utf-8')
                    for i in list(range(40, 50)) + list(range(50, 67)):
                        self.assertRegex(body, r'(?m)^%d=.+$' % i, n)

    @unittest.skip('G30-1.0: a G30 menu (HUD effects, Car and HUD type and Lane row tuning gone)')
    def test_hud_info_menu(self):
        """info1: "HUD info without a route" in both menus' main page, after "Lane row tuning": four choices (off, clock, now
        playing, both; none lit = off) and the clock's time zone (UTC+9 the default), files the KOMBI worker reads every 2 s"""
        tunes = self.tunes()[4:]
        self.assertEqual([(t[0], t[3], t[4]) for t in tunes], [('kombi_info', [0, 1, 2, 3], 0), ('kombi_clock_utc', [9, 0, 8, 10, 3], 0),
                                                               ('kombi_info_song', [0, 1, 2, 3, 4], 0),
                                                               ('kombi_info_note', [0, 1, 2, 3], 0)])
        self.assertEqual(len(self.flips()), 5)
        rg = (ROOT / 'src' / 'rgkombi.cpp').read_text()
        self.assertIn('"kombi_info", 0, 3, ', rg)
        self.assertIn('"kombi_clock_utc", 9, 14, ', rg)
        self.assertIn('"kombi_info_song", 0, 4, ', rg)   # info6: 4 = "Title - Artist"
        self.assertIn('"kombi_info_note", 0, 3, ', rg)   # info6: the sign before the song
        cpm = (ROOT / 'src' / 'cpm.cpp').read_text()
        self.assertIn('for (int t = 0; t < kLaneTuneN; t++) {\n    cfgPath(kTunes[t].file', cpm)   # "Recommended settings": lanes only
        self.assertIn('for (int f = 0; f < kLaneFlipN; f++) {\n    cfgPath(kFlips[f].file', cpm)
        for f in ('CarPlayMenu.xml', 'CarPlayMenu-hud.xml'):
            app = app_of(ROOT / 'plugin' / f)
            main = [int(c.get('action')) for c in app.find("hmiStates/hmiState[@id='20']/components")]
            self.assertEqual(main[main.index(170) + 1], 280, f)
            self.assertEqual(app.find("actions/hmiAction[@id='280']").get('target'), '283', f)
            self.assertEqual(app.find("actions/hmiAction[@id='300']").get('target'), '303', f)
            self.assertEqual([(c.tag, int(c.get('action'))) for c in app.find("hmiStates/hmiState[@id='283']/components")][-3:],
                             [('button', 300), ('button', 320), ('button', 344)], f)
            self.assertEqual(app.find("actions/hmiAction[@id='320']").get('target'), '323', f)
            self.assertEqual([(c.tag, int(c.get('action'))) for c in app.find("hmiStates/hmiState[@id='283']/components")][-1],
                             ('button', 344), f)                                          # info6: Sign before the song
            self.assertEqual(app.find("actions/hmiAction[@id='344']").get('target'), '347', f)
            for (name, a0, m0, vals, d), st in zip(tunes, (283, 303, 323, 347)):
                radios = app.find("hmiStates/hmiState[@id='%d']/components" % st).findall('radiobutton')
                extra = [(340, 342)] if name == 'kombi_info_song' else []                 # info6: a fifth choice, its own ids
                self.assertEqual([(int(r.get('action')), int(r.get('model'))) for r in radios],
                                 [(a0 + k, m0 + k) for k in range(4)] + extra, f)
                for a, m in extra:
                    self.assertIsNotNone(app.find("actions/raAction[@id='%d']" % a), f)
                    self.assertIsNotNone(app.find("models/raBoolModel[@id='%d']" % m), f)
                for k in range(4):
                    self.assertIsNotNone(app.find("actions/raAction[@id='%d']" % (a0 + k)), f)
                    self.assertIsNotNone(app.find("models/raBoolModel[@id='%d']" % (m0 + k)), f)
        with tempfile.TemporaryDirectory() as d:
            out = Path(d, 't.zip')
            subprocess.run([sys.executable, '-I', str(ROOT / 'src' / 'texts.py'), str(out)], check=True)
            with zipfile.ZipFile(out) as z:
                for n in z.namelist():
                    body = z.read(n).decode('utf-8')
                    for i in range(67, 88):
                        self.assertRegex(body, r'(?m)^%d=.+$' % i, n)

    def test_hud_reads_the_same_words(self):
        hud = (ROOT / 'src' / 'hud.h').read_text()
        rc = hud[hud.index('void readCar() {'):]
        rc = rc[:rc.index('\n}\n')]
        for w in ('6wb_hud', '6wb', '6wa', 'mini_hud', 'mini'):
            self.assertIn('wordIs(w, "%s")' % w, rc)
        self.assertLess(rc.index('"6wb_hud"'), rc.index('"6wb")'))   # the longer word first (wordIs matches a prefix)
        self.assertLess(rc.index('"mini_hud"'), rc.index('"mini")'))


if __name__ == '__main__':
    unittest.main()
