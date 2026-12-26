#!/usr/bin/env python3
"""The blind spot picture (src/nexthudblindpic.h): the car beside and behind ours, from above, amber on its side of the screen (issue #15;
the driver: "the yellow car alone"). Our own drawing. 4 bits a pixel."""
import math
from PIL import Image, ImageDraw
SS = 16
def car(d, x, y, w, h, k):
    r = lambda a, b, c, e, q, v: d.rounded_rectangle([k * (x + w * a), k * (y + h * b), k * (x + w * c), k * (y + h * e)], k * w * q, fill=v)
    r(-.13, .27, .2, .335, .06, 255), r(.8, .27, 1.13, .335, .06, 255)  # the mirrors
    r(0, 0, 1, 1, .27, 255)
    p = lambda pts: d.polygon([(k * (x + w * a), k * (y + h * b)) for a, b in pts], fill=0)
    p([(.13, .30), (.5, .25), (.87, .30), (.76, .42), (.24, .42)])  # the windscreen
    p([(.24, .77), (.76, .77), (.86, .87), (.14, .87)])  # the rear window
SIZES = ((28, 30),)
def make(w, h):  # the left side's: waves from its front corner towards us; the right side's mirrored
    im = Image.new('L', (SS * w, SS * h))
    d = ImageDraw.Draw(im)
    car(d, 2, 6.5, 11.5, 23, SS)
    cx, cy = 11, 13
    for r in (9, 14):
        d.arc([SS * (cx - r), SS * (cy - r), SS * (cx + r), SS * (cy + r)], -68, -14, fill=255, width=int(SS * 2.4))
    return im.resize((w, h), Image.BOX)
out = ["// Made by tools/blind_icon.py: do not edit. The car in the blind spot, 4 bits a pixel, rows of whole bytes", '#pragma once',
       'struct BlindPic {', '  int w, h;', '  const unsigned char *px;', '};']
for w, h in SIZES:
    v = [min(15, (p + 8) // 17) for p in make(w, h).tobytes()]
    b = [v[i] << 4 | v[i + 1] for i in range(0, w * h, 2)]
    out.append('alignas(8) static const unsigned char kBlind%d[%d] = { %s };' % (h, len(b), ', '.join(map(str, b))))
def tri(w, h):  # the lamp in the door mirror: a triangle of two outlines, one in the other, the corners round
    im = Image.new('L', (SS * w, SS * h))
    d = ImageDraw.Draw(im)
    P = [(w / 2, 1), (1, h - 1), (w - 1, h - 1)]
    L = [math.dist(P[1], P[2]), math.dist(P[0], P[2]), math.dist(P[0], P[1])]
    c = [sum(l * q[i] for l, q in zip(L, P)) / sum(L) for i in (0, 1)]  # the middle of the circle inside
    ri = P[1][1] - c[1]
    for inset, r in ((0, .85), (3.3, .7)):
        f = (ri - inset) / ri
        Q = [((c[0] + (x - c[0]) * f) * SS, (c[1] + (y - c[1]) * f) * SS) for x, y in P]
        for k in range(3):
            a, b = Q[k], Q[(k + 1) % 3]
            d.line([a, b], fill=255, width=int(2 * r * SS))
            d.ellipse([a[0] - r * SS, a[1] - r * SS, a[0] + r * SS, a[1] + r * SS], fill=255)
    return im.resize((w, h), Image.BOX)
TRI = ((22, 20),)
for w, h in TRI:
    v = [min(15, (p + 8) // 17) for p in tri(w, h).tobytes()]
    b = [v[i] << 4 | v[i + 1] for i in range(0, w * h, 2)]
    out.append('alignas(8) static const unsigned char kBlindT%d[%d] = { %s };' % (h, len(b), ', '.join(map(str, b))))
out.append('alignas(8) static const BlindPic kBlindTri = %s;' % ', '.join('{ %d, %d, kBlindT%d }' % (w, h, h) for w, h in TRI))
out.append('alignas(8) static const BlindPic kBlindPic = %s;' % ', '.join('{ %d, %d, kBlind%d }' % (w, h, h) for w, h in SIZES))
open('src/nexthudblindpic.h', 'w').write('\n'.join(out) + '\n')
