#!/usr/bin/env python3
"""A zip uploaded at the top of the repository (GitHub: Add file > Upload files) unpacked into the repository, then removed.
Run by .github/workflows/check.yml on every push; then it builds and checks the result as usual.

- The zip may be the whole project (as "Code > Download ZIP" gives it, or an AI's zip) or only some files. A single top folder
  around the project (NEXTHUD-main/, NEXTHUD/, ...) is taken off. The install zip (nbtevo-carplay-advanced/plugin/...) goes to plugin/
  and carplay-advanced.sh.
- Files in the zip are added or replace the repository's. Nothing is deleted: files the zip does not have stay, and are listed in
  the run's summary (delete them on GitHub if they should go).
- Never written: .git/, .github/ (GitHub does not let the workflow change workflows), and paths that would leave the repository.
- More than one zip at the top: stops, nothing changed.
Prints the changed paths; writes changed=1/0 to $GITHUB_OUTPUT.
"""
import os, shutil, subprocess, sys, tempfile, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP_TOP = {'.git', '.github', '__MACOSX'}
JUNK = {'.DS_Store', 'Thumbs.db', 'desktop.ini'}


def out(key, val):
    p = os.environ.get('GITHUB_OUTPUT')
    if p:
        with open(p, 'a') as f:
            f.write('%s=%s\n' % (key, val))


def summary(text):
    p = os.environ.get('GITHUB_STEP_SUMMARY')
    if p:
        with open(p, 'a', encoding='utf-8') as f:
            f.write(text + '\n')
    print(text)


def tracked():
    r = subprocess.run(['git', 'ls-files'], cwd=ROOT, capture_output=True, text=True)
    return set(r.stdout.split('\n')) - {''}


def names_in(zf):
    names = []
    for info in zf.infolist():
        n = info.filename.replace('\\', '/')
        if info.is_dir() or not n or n.endswith('/'):
            continue
        if (info.external_attr >> 16) & 0o170000 == 0o120000:
            continue  # a symlink: not taken
        if n.startswith('/') or '..' in n.split('/') or ':' in n.split('/')[0]:
            raise SystemExit('zip has a path outside the folder: %s (nothing changed)' % n)
        names.append((info, n))
    return names


def base_of(paths):
    """The prefix to strip so the project's files land at the repository's top."""
    tops = {p.split('/')[0] for p in paths}
    has = lambda pre, f: (pre + f) in paths or any(p.startswith(pre + f + '/') for p in paths)
    if has('', 'build.sh') or has('', 'src') or has('', 'plugin'):
        return '', None
    if len(tops) == 1:
        t = tops.pop() + '/'
        if has(t, 'build.sh') or has(t, 'src') or has(t, 'README.md') or has(t, 'tools'):
            return t, None
        if has(t, 'plugin') and has(t, 'carplay-advanced.sh'):
            return t, 'install'
        inner = {p[len(t):].split('/')[0] for p in paths}
        if len(inner) == 1:  # two folders deep (NEXTHUD-main/NEXTHUD/...)
            t2 = t + inner.pop() + '/'
            if has(t2, 'build.sh') or has(t2, 'src'):
                return t2, None
        return t, None
    return '', None


def main():
    zips = sorted(f for f in os.listdir(ROOT) if f.lower().endswith('.zip') and os.path.isfile(os.path.join(ROOT, f)))
    if not zips:
        print('no zip at the top of the repository: nothing to unpack')
        out('changed', 0)
        return
    if len(zips) > 1:
        summary('### zip 풀기: 멈춤\n\n맨 위에 zip이 %d개 있다(%s). 한 번에 하나만 올릴 것. 아무것도 바꾸지 않았다.' % (len(zips), ', '.join(zips)))
        sys.exit(1)
    zpath = os.path.join(ROOT, zips[0])
    before = tracked()
    with zipfile.ZipFile(zpath) as zf:
        entries = names_in(zf)
        base, kind = base_of([n for _, n in entries])
        written, skipped = [], []
        with tempfile.TemporaryDirectory() as tmp:
            for info, n in entries:
                if not n.startswith(base):
                    skipped.append(n)
                    continue
                rel = n[len(base):]
                parts = rel.split('/')
                if not rel or parts[0] in SKIP_TOP or parts[-1] in JUNK or rel.lower().endswith('.zip') and '/' not in rel:
                    skipped.append(n)
                    continue
                dest = os.path.realpath(os.path.join(ROOT, rel))
                if not dest.startswith(os.path.realpath(ROOT) + os.sep):
                    raise SystemExit('zip path leaves the repository: %s (nothing changed)' % n)
                staged = os.path.join(tmp, rel)
                os.makedirs(os.path.dirname(staged), exist_ok=True)
                with zf.open(info) as src, open(staged, 'wb') as dst:
                    shutil.copyfileobj(src, dst)
                mode = (info.external_attr >> 16) & 0o777
                if mode & 0o111:
                    os.chmod(staged, 0o755)
                written.append(rel)
            if not written:
                summary('### zip 풀기: 멈춤\n\n`%s` 안에 넣을 파일이 없다. 아무것도 바꾸지 않았다.' % zips[0])
                sys.exit(1)
            for rel in written:  # all staged and checked: now copy into the repository
                dest = os.path.join(ROOT, rel)
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                shutil.copy2(os.path.join(tmp, rel), dest)
    os.remove(zpath)
    subprocess.run(['git', 'add', '-A', '--', '.', ':!.github'], cwd=ROOT, check=True)
    subprocess.run(['git', 'rm', '-q', '--cached', '--ignore-unmatch', zips[0]], cwd=ROOT, check=True)
    st = subprocess.run(['git', 'status', '--porcelain'], cwd=ROOT, capture_output=True, text=True).stdout.splitlines()
    changed = [l for l in st if not l.endswith(zips[0])]
    missing = sorted(p for p in before if p not in set(written) and not p.startswith('.github/') and p != zips[0])
    lines = ['### zip 풀기: `%s`' % zips[0], '']
    if kind == 'install':
        lines.append('설치용 zip으로 보고 `plugin/`과 `carplay-advanced.sh`에 넣었다.')
    if base:
        lines.append('zip 안의 맨 위 폴더 `%s`는 떼고 넣었다.' % base.rstrip('/'))
    lines.append('zip 안 파일 %d개 중 바뀌거나 새로 생긴 것 %d개, zip은 지웠다.' % (len(written), len(changed)))
    if changed:
        lines += ['', '<details><summary>바뀐 파일</summary>', '', '```'] + changed[:300] + ['```', '</details>']
    if skipped:
        lines += ['', '넣지 않은 것(.github, .git, 다른 zip, 시스템 파일 등): %d개' % len(skipped)]
    if missing and kind != 'install' and len(written) > 20:
        lines += ['', '<details><summary>저장소에는 있는데 zip에는 없는 파일 %d개 (지우지 않았다)</summary>' % len(missing), '', '```']
        lines += missing[:300] + ['```', '</details>']
    summary('\n'.join(lines))
    out('changed', 1)
    out('zipname', zips[0])


if __name__ == '__main__':
    main()
