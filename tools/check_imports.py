#!/usr/bin/env python3
"""Every function the libraries take from the car must be one the released ones took already (tools/imports.txt): a new one the head
unit lacks (v1.5.2-test2: __cxa_guard_acquire) stops the library from loading. --update writes the list anew."""
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def undefined(path):
    b = path.read_bytes()
    shoff, = struct.unpack_from('<I', b, 32)
    size, num = struct.unpack_from('<HH', b, 46)
    sec = [struct.unpack_from('<10I', b, shoff + i * size) for i in range(num)]
    out = set()
    for s in sec:
        if s[1] == 11:  # SHT_DYNSYM
            names = sec[s[6]][4]
            for o in range(s[4] + 16, s[4] + s[5], 16):
                n, _, _, _, _, shndx = struct.unpack_from('<IIIBBH', b, o)
                if not shndx and n:
                    out.add(b[names + n:b.index(b'\0', names + n)].decode())
    return out


now = {f'{p.name} {s}' for p in sorted((ROOT / 'plugin').glob('*.so')) for s in undefined(p)}
lst = ROOT / 'tools' / 'imports.txt'
if '--update' in sys.argv:
    lst.write_text('\n'.join(sorted(now)) + '\n')
new = sorted(now - set(lst.read_text().split('\n')))
for s in new:
    print('NEW IMPORT:', s)
print(f'{len(now)} imports checked' + ('' if new else ': none new'))
sys.exit(bool(new))
