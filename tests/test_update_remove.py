"""v1.5.1 beta: plugin/update.sh remove (the menu's "Remove the patch") in a fake file tree, under every ksh at hand."""
import os, re, shutil, subprocess, tempfile, unittest
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
SYS = '#!/bin/ksh\n# system \\n "x"  \n\techo a\\\\b\nexit 0\n'
HOOK = 'CPM_BOOT=/x; [ -f $CPM_BOOT ] && /bin/ksh $CPM_BOOT   # CarPlayMenu boot hook (carplay-advanced.sh)\n'


class Remove(unittest.TestCase):
    def tree(self, sh):
        self.t = t = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, t, True)
        self.sh = sh
        for d in ('bin', 'fake', 'dev/shmem', 'opt/conn/bin/carplay', 'var/iap', 'var/opt/hmi/data/rw/Plugins', 'var/opt/hmi/data/rw/Plugins/Other',
                  'var/opt/hmi/data/rw/carplaymenu/bin', 'var/opt/carplay-advanced-backups/originals', 'var/opt/carplay-advanced-backups/20261222-1/plugin'):
            (t / d).mkdir(parents=True, exist_ok=True)
        self.P = t / 'var/opt/hmi/data/rw/Plugins/CarPlayMenu'
        self.D = t / 'var/opt/hmi/data/rw/carplaymenu'
        self.B = t / 'var/opt/carplay-advanced-backups'
        shutil.copytree(HERE / 'plugin', self.P)
        for f in self.P.glob('*.sh'):
            f.write_text(re.sub(r'(?<![\w}*"/.])/(bin/\.?start_screen|var/|fs/|opt/|dev/shmem|dev/starter|net/)', lambda m: '%s/%s' % (t, m[1]), f.read_text()))
        (self.P / 'libcpprobe.so').write_text('')
        (self.P / 'libcpreboot.so').write_text('')
        self.ss = t / 'bin/start_screen.sh'
        self.ss.write_text(SYS.replace('\n', '\n' + HOOK, 1))
        (self.B / 'originals/start_screen.sh').write_text(SYS)
        (self.B / 'originals/start_screen.sh.path').write_text('%s\n' % self.ss)
        real = t / 'real-mm-ipod'; real.write_text('mm')
        self.mm = t / 'opt/conn/bin/carplay/mm-ipod'
        (self.D / 'mm-ipod').write_text('ours'); self.mm.symlink_to(self.D / 'mm-ipod')
        (t / 'var/iap/rghook.log').write_text('x')
        (t / 'var/opt/nexthud-map').mkdir(); (t / 'var/opt/nexthud-map/nexthud.map').write_text('map')
        (t / 'dev/starter').write_text('')
        (t / 'opt/core/bin').mkdir(parents=True)
        one = t / 'opt/core/bin/OnOffDSICommander'
        one.write_text('#!/bin/sh\necho "$@" >> %s/restarted\n' % t); one.chmod(0o755)
        for n in ('sleep', 'mount'):
            (t / 'fake' / n).write_text('#!/bin/sh\nexit 0\n'); (t / 'fake' / n).chmod(0o755)

    def run_remove(self, **env):
        e = dict(os.environ, PATH='%s/fake:%s' % (self.t, os.environ['PATH']), **env)
        return subprocess.run([self.sh, str(self.P / 'update.sh'), 'remove'], env=e, capture_output=True, text=True, timeout=60)

    def each(self):
        for sh in ('ksh', 'mksh'):
            if shutil.which(sh):
                with self.subTest(sh=sh):
                    self.tree(sh)
                    yield

    def test_all_gone(self):
        for _ in self.each():
            self.run_remove()
            log = (self.t / 'dev/shmem/carplaymenu.log').read_text()
            self.assertEqual(self.ss.read_text(), SYS, log)
            self.assertTrue(os.access(self.ss, os.X_OK))
            for p in (self.P, self.D, self.B, self.mm, self.t / 'var/iap/rghook.log', self.t / 'var/opt/nexthud-map', self.t / 'var/opt/carplay-advanced-removing'):
                self.assertFalse(os.path.lexists(p), '%s\n%s' % (p, log))
            self.assertTrue((self.P.parent / 'Other').is_dir())
            self.assertEqual((self.t / 'restarted').read_text(), 'appreset\n')

    def test_a_changed_system_file_keeps_the_originals(self):
        for _ in self.each():
            (self.B / 'originals/start_screen.sh').write_text(SYS + '# older\n')
            self.run_remove()
            self.assertFalse(self.P.exists())
            self.assertEqual([p.name for p in self.B.iterdir()], ['originals'])

    def test_a_failure_puts_everything_back(self):
        for _ in self.each():
            before = self.ss.read_text()
            mv = self.t / 'fake/mv'   # the switch of start_screen.sh fails
            mv.write_text('#!/bin/sh\ncase "$*" in *.start_screen.sh.carplay-advanced*) exit 1 ;; esac\nexec /bin/mv "$@"\n'); mv.chmod(0o755)
            r = self.run_remove()
            self.assertEqual(r.returncode, 1)
            self.assertEqual(self.ss.read_text(), before)
            self.assertTrue((self.P / 'boot.sh').is_file())
            self.assertTrue((self.D / 'mm-ipod').is_file())
            self.assertTrue(self.mm.is_symlink())
            self.assertTrue((self.B / 'originals').is_dir())
            self.assertFalse((self.t / 'restarted').exists())

    def test_two_hook_lines_change_nothing(self):
        for _ in self.each():
            self.ss.write_text(HOOK + self.ss.read_text())
            self.assertEqual(self.run_remove().returncode, 1)
            self.assertEqual(self.ss.read_text().count('boot hook'), 2)
            self.assertTrue(self.P.is_dir())


if __name__ == '__main__':
    unittest.main()
