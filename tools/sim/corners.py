#!/usr/bin/env python3
"""The picture's corners against the car's own HUD line. corners.py out.png frame.bgra ...: the frames with the line over them (measured on the
film of 30 Dec 2026 16:42), and for each how many bright pixels lie within 3 px of it (the road's own marks at the bottom count too)."""
import sys
from PIL import Image, ImageDraw
LINE = [(0, 146), (14, 151), (30, 155), (45, 156), (249, 156), (255, 153), (260, 149), (265, 142), (268, 135)]
SKIP = (45, 249)  # the straight part: the road ends above it

def main(out, files):
    ims = []
    for f in files:
        im = Image.frombytes('RGBA', (277, 160), open(f, 'rb').read(), 'raw', 'BGRA').convert('RGB')
        m = Image.new('L', im.size)
        d = ImageDraw.Draw(m)
        d.line(LINE[:4], fill=255, width=7), d.line(LINE[4:], fill=255, width=7)
        n = [(x, y) for y in range(160) for x in range(277) if m.getpixel((x, y)) and max(im.getpixel((x, y))) > 110]
        print(f, 'left', sum(x < 60 for x, y in n), 'right', sum(x > 240 for x, y in n))
        ImageDraw.Draw(im).line(LINE, fill=(255, 190, 60), width=2)
        ims.append(im.resize((554, 320)))
    c = 3 if len(ims) > 2 else len(ims)
    w = Image.new('RGB', (c * 560, (len(ims) + c - 1) // c * 326), (60, 60, 60))
    for i, im in enumerate(ims):
        w.paste(im, (i % c * 560, i // c * 326))
    w.save(out)

main(sys.argv[1], sys.argv[2:])
