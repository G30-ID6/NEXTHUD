"""v1.7.2: one program and one menu for every car: update.sh usb over an earlier HUD-only install and over a full one, in a fake file
tree. CPM_OLD_UPDATE: an earlier version's update.sh (the one in the car runs the update), by default this version's."""
import os, re, shutil, subprocess, tempfile, unittest
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]


class Usb(unittest.TestCase):
    def tree(self, hud_only, updater):
        self.t = t = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, t, True)
        for d in ('fake', 'dev/shmem', 'opt/conn/bin/carplay', 'var/iap', 'var/opt/hmi/data/rw/Plugins', 'var/opt/hmi/data/rw/carplaymenu/bin',
                  'var/opt/carplay-advanced-backups', 'mnt/umass0/nbtevo-carplay-advanced', 'fs', 'media', 'opt/core/bin'):
            (t / d).mkdir(parents=True, exist_ok=True)
        fix = lambda s: re.sub(r'(?<![\w}*"/.$])/(var|fs|opt|mnt|media|dev/shmem)(?=[/ ;*\n])', lambda m: '%s/%s' % (t, m[1]), s)
        self.P = t / 'var/opt/hmi/data/rw/Plugins/CarPlayMenu'
        self.D = t / 'var/opt/hmi/data/rw/carplaymenu'
        self.S = t / 'mnt/umass0/nbtevo-carplay-advanced/plugin'
        shutil.copytree(HERE / 'plugin', self.S)
        for f in ('boot.sh', 'restart.sh', 'update.sh'):
            (self.S / f).write_text(fix((self.S / f).read_text()))
        (self.S / 'restart.sh').write_text('#!/bin/ksh\necho restarted > %s/restarted\n' % t)
        self.P.mkdir()
        for f in ('CarPlayMenu.manifest', 'CarPlayMenu.xml', 'libCarPlayMenu.so', 'librghook.so'):
            (self.P / f).write_text('old ' + f)
        (self.P / 'version').write_text('G30-NEXTHUD-v1.7.1-beta\n')
        (self.P / 'update.sh').write_text(fix(Path(updater).read_text()))
        if hud_only:
            (self.P / 'hud_only').write_text('1\n')
        (self.D / 'cluster').write_text('kombi\n')
        (self.D / 'nexthud_theme').write_text('10\n')
        (self.D / 'hud_guidance').write_text('1\n')
        (self.D / 'mm-ipod').write_text('wrapper')
        (self.D / 'bin/mm-ipod').write_text('original')
        for n in ('mount', 'pidin'):
            (t / 'fake' / n).write_text('#!/bin/sh\nexit 0\n'); (t / 'fake' / n).chmod(0o755)

    def test_same_program_and_menu(self):
        for sh in ('ksh', 'mksh'):
            for hud_only in (True, False):
                for updater in {str(HERE / 'plugin/update.sh'), os.environ.get('CPM_OLD_UPDATE') or str(HERE / 'plugin/update.sh')}:
                    if not shutil.which(sh):
                        continue
                    with self.subTest(sh=sh, hud_only=hud_only, updater=updater):
                        self.tree(hud_only, updater)
                        e = dict(os.environ, PATH='%s/fake:%s' % (self.t, os.environ['PATH']), CPM_DIR=str(self.D), CPM_PLUGIN_DIR=str(self.P),
                                 CPM_LOG=str(self.t / 'dev/shmem/carplaymenu.log'))
                        subprocess.run([sh, str(self.P / 'update.sh'), 'usb'], env=e, capture_output=True, text=True, timeout=120)
                        log = (self.t / 'dev/shmem/carplaymenu.log').read_text()
                        self.assertIn('DONE', log)
                        self.assertTrue((self.t / 'restarted').exists(), log)
                        for f in ('libCarPlayMenu.so', 'CarPlayMenu.xml'):
                            want = (HERE / 'plugin' / f).read_bytes()
                            if f.endswith('.xml'):  # no picture of the car's own to be had here: boot.sh takes the row's picture out (v1.7.6)
                                want = b''.join(b'    <entryButton action="2" id="1" model="10" text="CarPlay Advanced Settings"/>\n' if b'<entryButton ' in x else x
                                                for x in want.splitlines(True) if b'id="478"' not in x)
                            self.assertEqual((self.P / f).read_bytes(), want, f + log)
                        self.assertEqual((self.P / 'librghook.so').read_bytes(), (HERE / 'plugin/librghook-kombi.so').read_bytes())
                        self.assertFalse((self.P / 'hud_only').exists(), log)
                        self.assertEqual((self.D / 'nexthud_theme').read_text(), '10\n')          # the settings stay
                        self.assertFalse((self.D / 'safe_mode').exists())


if __name__ == '__main__':
    unittest.main()
