#!/usr/bin/env python3
# v3.38 (the driver: "the car's lines thick and crude: refine them all"): the lines thickened less (MaxFilter 9 -> 5, 7 -> 5),
# the turn signals' strips 11 / 9 -> 7
"""NEXTHUD's built-in pictures and fonts -> src/nexthudart.h (G30-3.9). Run after changing tools/nexthud/*.png or the sizes here.

  python3 tools/nexthud_assets.py

* v1.0: the side view (tools/nexthud/side_body.png, wheel.png: the driver's drawings), its wheels in four turned frames, 200 px.
* The car (tools/nexthud/car_off.png, car_on.png: the driver's own drawings, one framing, white lines on black, the second with the
  headlights lit): cropped to the drawing, the white lines thickened (they are about 1 px at HUD size otherwise), the yellow kept
  over them, scaled to 140 px wide (no route) and 120 px (the warning screen), at most 15 colours. Black is transparent in the HUD.
* Fonts: Pretendard SemiBold (SIL OFL 1.1, tools/nexthud/fonts; v3.52) on Noto Sans CJK KR Bold's metrics (/usr/share/fonts/opentype/noto). Small, 13 px: ASCII, the 2350 Hangul
  syllables of KS X 1001 and a few signs; big, 30 px: digits and ". , : m k M K". 2 bits a pixel (4 levels), each glyph cut to
  its ink, its advance and offsets kept. Glyphs are sorted by code point (the renderer looks them up by binary search).
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
# v3.52 (the driver: "a classier font"): Pretendard SemiBold (SIL OFL 1.1, tools/nexthud/fonts) for every text, set on Noto's baseline
# and line height (the HUD's layout was made with Noto's metrics); Noto still measures the lines
FONT_P = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'nexthud', 'fonts', 'Pretendard-SemiBold.otf')
OUT = os.path.join(ROOT, 'src', 'nexthudart.h')


def ink(mask, scale, width=1.3):
    """v3.65 (the driver: "the car pictures' lines clean, all of them"): a drawing's lines made even: thinned to their middle line
    (skeleton) and drawn again round it at one width (width px at the picture's size, scale source px per picture px), with a soft
    edge, so the shrunk picture (area-averaged) has clean lines of one weight. Coverage 0 .. 1 at the source's size."""
    from skimage.morphology import skeletonize
    from scipy.ndimage import distance_transform_edt
    sk = skeletonize(mask.astype(bool))
    d = distance_transform_edt(~sk)
    r = max(1.5, width * scale / 2)
    return np.clip(r + 0.5 - d, 0, 1)


def ink_img(im, scale, thr=110):
    """v3.78: ink() for a grey drawing (PIL 'L'): its lines over thr thinned and drawn again at one width; back as 'L' 0 .. 255"""
    wc = ink(np.array(im) > thr, scale)
    return Image.fromarray((wc * 255).astype('uint8'))


def car(src, w, ydil=3, lw=1.3):
    im = Image.open(src).convert('RGB')
    a = np.array(im).astype(int)
    box = (9, 198, 1015, 838)  # both drawings' ink (the rays of the lit one reach further out)
    a = a[box[1]:box[3], box[0]:box[2]]
    yellow = (a[:, :, 0] > 150) & (a[:, :, 1] > 120) & (a[:, :, 2] < 110)
    wc = ink((a.min(axis=2) > 110) & ~yellow, a.shape[1] / w, lw)  # v3.65; v1.1 beta: lw, the close-up's steps
    out = np.zeros(a.shape, float)
    out[:] = wc[:, :, None] * 245
    ym = Image.fromarray((yellow * 255).astype('uint8')).filter(ImageFilter.MaxFilter(ydil))  # v1.3: the thin turn signals wider (11)
    out[np.array(ym) > 0] = [255, 211, 74]
    if ydil > 3:  # v1.3: a turn signal: amber, and a fixed palette (10 greys, 5 ambers), so the few amber pixels are not merged away
        out[np.array(ym) > 0] = [255, 150, 0]
    img = Image.fromarray(out.astype('uint8'))
    h = round(img.height * w / img.width)
    img = img.resize((w, h), Image.BOX)  # v3.65: area-averaged (no ringing)
    if ydil > 3:
        fixed = [[0, 0, 0]] + [[v, v, v] for v in (27, 54, 82, 109, 136, 163, 190, 218, 245)] + \
                [[255 * k // 5, 150 * k // 5, 0] for k in range(1, 6)] + [[245, 245, 245]]
        pi = Image.new('P', (1, 1))
        pi.putpalette(sum(fixed, []) + [0] * (768 - 48))
        q = img.quantize(palette=pi, dither=Image.Dither.NONE)
    else:
        q = img.quantize(colors=16, dither=Image.Dither.NONE)
    pal = q.getpalette()[:48]
    idx = np.array(q)
    # index 0 = black (transparent): the darkest palette entry becomes 0
    lum = [pal[i * 3] + pal[i * 3 + 1] + pal[i * 3 + 2] for i in range(16)]
    order = sorted(range(16), key=lambda i: lum[i])
    remap = {old: new for new, old in enumerate(order)}
    idx = np.vectorize(remap.get)(idx).astype('uint8')
    pal = [pal[order[i] * 3:order[i] * 3 + 3] for i in range(16)]
    pal[0] = [0, 0, 0]
    return w, h, idx, pal


def pack4(idx):
    """v3.27: two pixels a byte (every picture has at most 16 colours): pixel i (row by row) in byte i / 2, the low nibble for an
    even i, the high for an odd one (nexthud.h picIdx). Halves the pictures (the library was 2.3 MB)."""
    f = np.asarray(idx, dtype=np.uint8).flatten()
    assert f.max() < 16, 'a picture with more than 16 colours'
    if len(f) & 1:
        f = np.append(f, 0)
    return (f[0::2] | (f[1::2] << 4)).tolist()


def side_frames(w):
    """the side view (side_body.png, empty wheel arches) with the wheel (wheel.png) in both arches, turned 0, 18, 36, 54 degrees
    (five spokes: the same look every 72 degrees, so four frames turn on and on); white lines thickened as the front view's"""
    body = Image.open(os.path.join(ROOT, 'tools', 'nexthud', 'side_body.png')).convert('L')
    wheel = Image.open(os.path.join(ROOT, 'tools', 'nexthud', 'wheel.png')).convert('L')
    a = np.array(wheel)
    ys, xs = np.nonzero(a > 110)
    wheel = wheel.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))
    bodyT = body.point(lambda v: 255 if v > 110 else 0)  # v3.78: not thickened here (ink below, as the front car's lines)
    centres, R = [(236, 620), (843, 618)], 80  # the arches (circles through each arch's ends and top), the wheel a little inside
    out = []
    for k in range(4):
        im = bodyT.copy()
        # clockwise (PIL: negative): side_body.png's car faces right. v2.3: back to this (v2.0 turned it the other way, not seeing that
        # the greeting draws the picture mirrored: there the car faces left and these wheels turn counter-clockwise, as they should)
        wr = wheel.rotate(-18 * k, resample=Image.BICUBIC).resize((2 * R, 2 * R), Image.LANCZOS)
        mask = Image.new('L', (2 * R, 2 * R), 0)
        ImageDraw.Draw(mask).ellipse((0, 0, 2 * R - 1, 2 * R - 1), fill=255)
        for cx, cy in centres:
            im.paste(0, (cx - R, cy - R), mask)
            im.paste(wr, (cx - R, cy - R), mask)
        im = im.crop((20, 370, 1000, 712))
        h = round(im.height * w / im.width)
        # v3.78 (the driver: "in the intro the side car's lines differ from the front car's: the same"): the lines inked (skeleton,
        # one width) and area-averaged, as car() since v3.65 (were thickened by a 5 px filter and shrunk with Lanczos)
        im = ink_img(im, im.width / w)
        small = np.array(im.resize((w, h), Image.BOX))
        idx = np.clip((small.astype(int) + 8) // 17, 0, 15).astype('uint8')  # 16 grey levels, 0 = black
        pal = [[v * 17, v * 17, v * 17] for v in range(16)]
        out.append((w, h, idx, pal))
    return out


def glyphs(size, chars):
    fn = ImageFont.truetype(FONT, size, index=1)
    asc, desc = fn.getmetrics()
    f = ImageFont.truetype(FONT_P, size)
    shift = asc - f.getmetrics()[0]  # v3.52: Pretendard's baseline onto Noto's
    out = []
    for ch in sorted(set(chars)):
        bb = f.getbbox(ch)
        adv = round(f.getlength(ch))
        if bb[2] <= bb[0] or bb[3] <= bb[1]:
            out.append((ord(ch), 0, 0, 0, 0, adv, b''))
            continue
        im = Image.new('L', (bb[2] - bb[0] + 2, bb[3] - bb[1] + 2), 0)
        ImageDraw.Draw(im).text((-bb[0] + 1, -bb[1] + 1), ch, font=f, fill=255)
        a = np.array(im)
        ys, xs = np.nonzero(a > 24)
        if not len(xs):
            out.append((ord(ch), 0, 0, 0, 0, adv, b''))
            continue
        a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        x0, y0 = bb[0] - 1 + xs.min(), bb[1] - 1 + ys.min() + shift  # from the pen (left, top of the line)
        lv = np.clip((a.astype(int) + 42) // 85, 0, 3).flatten()
        lv = np.concatenate([lv, np.zeros((-len(lv)) % 4, int)])
        data = bytes(int(lv[i] | lv[i + 1] << 2 | lv[i + 2] << 4 | lv[i + 3] << 6) for i in range(0, len(lv), 4))
        out.append((ord(ch), a.shape[1], a.shape[0], x0, y0, adv, data))
    return out, asc + desc


def emit_font(lines, name, gl, height):
    blob = b''.join(g[6] for g in gl)
    lines.append('alignas(8) const unsigned char %sData[%d] = {' % (name, max(len(blob), 1)))
    for i in range(0, len(blob), 32):
        lines.append('  ' + ','.join(str(b) for b in blob[i:i + 32]) + ',')
    lines.append('};')
    lines.append('alignas(8) const Glyph %sGlyphs[%d] = {' % (name, len(gl)))
    off = 0
    for cp, w, h, x, y, adv, data in gl:
        lines.append('  { 0x%x, %d, %d, %d, %d, %d, %d },' % (cp, off, w, h, x, y, adv))
        off += len(data)
    lines.append('};')
    lines.append('alignas(8) const Font %s = { %sGlyphs, %d, %sData, %d };' % (name, name, len(gl), name, height))


def turn_frame(src, h):
    """v1.0 greeting: the car turning towards the driver (tools/nexthud/car_turn75/60/45/30/15.png: the driver's drawings, nose left),
    cropped to the drawing, white lines thickened, h px high, 16 grey levels. A drawing on a light ground (a black car with white
    lines, as a sticker): the ground found from the picture's edges and made black, the car's own outline drawn in white."""
    from scipy import ndimage
    a = np.array(Image.open(os.path.join(ROOT, 'tools', 'nexthud', src)).convert('L')).astype(int)
    a[:12, :] = a[-12:, :] = 0
    a[:, :12] = a[:, -12:] = 0
    if np.median(np.concatenate([a[12:40, 12:-12].ravel(), a[-40:-12, 12:-12].ravel()])) > 150:
        lab, _ = ndimage.label(a > 150)
        edge = set(np.unique(np.concatenate([lab[12], lab[-13], lab[:, 12], lab[:, -13]]))) - {0}
        car = ndimage.binary_fill_holes(~np.isin(lab, list(edge)) & (np.indices(a.shape)[0] > 11) & (np.indices(a.shape)[0] < a.shape[0] - 12)
                                        & (np.indices(a.shape)[1] > 11) & (np.indices(a.shape)[1] < a.shape[1] - 12))
        ink = ((a > 110) & car) | (car & ~ndimage.binary_erosion(car, iterations=5))
    else:
        ink = a > 110
    t = Image.fromarray((ink * 255).astype('uint8'))
    bb = t.getbbox()
    t = t.filter(ImageFilter.MaxFilter(5)).crop((bb[0] - 4, bb[1] - 4, bb[2] + 4, bb[3] + 4))
    w = round(t.width * h / t.height)
    small = np.array(t.resize((w, h), Image.LANCZOS))
    idx = np.clip((small.astype(int) + 8) // 17, 0, 15).astype('uint8')
    pal = [[v * 17, v * 17, v * 17] for v in range(16)]
    return w, h, idx, pal


def car_signal(sig_src, lit, w, box=(9, 198, 1015, 838)):
    """v3.2: the front car with its turn signal lit (the driver's drawings car_signal_left/right.png, car_hazard.png: car_off with the
    amber strips and rays), with the headlights lit too (lit: car_on.png with the amber of sig_src over it). Same framing and size as
    kCarOff140; a fixed palette: black, 6 greys, 5 ambers, 4 headlight yellows (so the few amber pixels are not merged away)."""
    nd = os.path.join(ROOT, 'tools', 'nexthud')
    s = np.array(Image.open(os.path.join(nd, sig_src)).convert('RGB')).astype(int)[box[1]:box[3], box[0]:box[2]]
    b = np.array(Image.open(os.path.join(nd, 'car_on.png' if lit else 'car_off.png')).convert('RGB')).astype(int)[box[1]:box[3], box[0]:box[2]]
    isy = lambda a: (a[:, :, 0] > 150) & (a[:, :, 1] > 100) & (a[:, :, 2] < 110)
    amber = isy(s)
    yellow = isy(b) & ~amber
    wc = ink((b.min(axis=2) > 110) & ~isy(b), b.shape[1] / w)  # v3.65
    out = np.zeros(b.shape, float)
    out[:] = wc[:, :, None] * 245
    out[np.array(Image.fromarray((yellow * 255).astype('uint8')).filter(ImageFilter.MaxFilter(3))) > 0] = [255, 211, 74]
    out[np.array(Image.fromarray((amber * 255).astype('uint8')).filter(ImageFilter.MaxFilter(7))) > 0] = [255, 150, 0]
    img = Image.fromarray(out.astype('uint8'))
    h = round(img.height * w / img.width)
    img = img.resize((w, h), Image.BOX)  # v3.65
    fixed = [[0, 0, 0]] + [[v, v, v] for v in (42, 85, 128, 170, 212, 245)] + [[255 * k // 5, 150 * k // 5, 0] for k in range(1, 6)] + \
            [[255 * k // 4, 211 * k // 4, 74 * k // 4] for k in range(1, 5)]
    pi = Image.new('P', (1, 1))
    pi.putpalette(sum(fixed, []) + [0] * (768 - 48))
    q = img.quantize(palette=pi, dither=Image.Dither.NONE)
    return w, h, np.array(q).astype('uint8'), fixed


def _arches(t):
    """the wheel arches of a drawing without wheels: where its lowest line rises more than 45 px over its neighbourhood's, at
    least 45 px wide; (x0, x1, top) left to right"""
    m = np.array(t) > 0
    W = m.shape[1]
    low = np.array([np.nonzero(m[:, x])[0].max() if m[:, x].any() else -1 for x in range(W)])
    ok = low > 0
    base = np.array([low[max(0, x - 150):x + 150][ok[max(0, x - 150):x + 150]].max() if ok[x] else -1 for x in range(W)])
    dip = ok & (base - low > 45)
    res, x = [], 0
    while x < W:
        if dip[x]:
            x2 = x
            while x2 < W and dip[x2]:
                x2 += 1
            if x2 - x > 45:
                res.append((x, x2, int(low[x:x2].min())))
            x = x2
        else:
            x += 1
    return res


def _wheel():
    wh = Image.open(os.path.join(ROOT, 'tools', 'nexthud', 'wheel.png')).convert('L')
    a = np.array(wh)
    ys, xs = np.nonzero(a > 110)
    return wh.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))


def _turn_frames(srcs, h0, h1, pick):
    """srcs: (thresholded drawing, yaw); pick(yaw, arches) -> the arches to put wheels in, each (x0, x1, top, Rv, front). Heights
    ease from h0 to h1. Returns per frame (yaw, w, h, idx, pal, [(x, y, 4 sprites)])"""
    import math
    wh = _wheel()
    n = len(srcs)
    out = []
    pal = [[v * 17, v * 17, v * 17] for v in range(16)]
    for i, (t, yaw) in enumerate(srcs):
        ar = pick(yaw, _arches(t))
        body = t.copy()  # v3.78: inked below at the frame's scale (was a 5 / 7 px MaxFilter)
        sn = abs(math.sin(math.radians(yaw)))
        wheels = []
        for (x0, x1, top, Rv, front) in ar:
            Rh = max(8, int(Rv * sn))
            cx = (x0 + x1) // 2 if (yaw > 60 and yaw < 120) or not front else (x0 + int((x1 - x0) * 0.45) if yaw <= 60 else x0 + int((x1 - x0) * 0.55))
            cy = top + int(Rv * 1.04)
            mask = Image.new('L', (2 * Rh, 2 * Rv), 0)
            ImageDraw.Draw(mask).ellipse((0, 0, 2 * Rh - 1, 2 * Rv - 1), fill=255)
            body.paste(0, (cx - Rh, cy - Rv), mask)
            wheels.append((cx, cy, Rh, Rv, mask))
        full = body.copy()
        for cx, cy, Rh, Rv, mask in wheels:
            full.paste(255, (cx - Rh, cy - Rv), mask)
        bb = full.getbbox()
        th = round(h0 + (h1 - h0) * i / max(1, n - 1))
        sc = th / (bb[3] - bb[1])
        bw = round((bb[2] - bb[0]) * sc)

        def small(im):  # v3.78: inked lines, area-averaged (as car())
            im = ink_img(im, 1 / sc)
            g = np.array(im.resize((max(1, round(im.width * sc)), max(1, round(im.height * sc))), Image.BOX))
            return np.clip((g.astype(int) + 8) // 17, 0, 15).astype('uint8')
        bidx = small(body.crop(bb))[:th, :bw]
        wl = []
        for cx, cy, Rh, Rv, mask in wheels:
            sprites = []
            for ph in range(4):
                wr = wh.rotate(18 * ph, resample=Image.BICUBIC).resize((2 * Rh, 2 * Rv), Image.LANCZOS)
                sp = Image.new('L', (2 * Rh, 2 * Rv), 0)
                sp.paste(wr, (0, 0), mask)
                sprites.append(small(sp))
            wl.append((round((cx - Rh - bb[0]) * sc), round((cy - Rv - bb[1]) * sc), sprites))
        out.append((yaw, bidx.shape[1], bidx.shape[0], bidx, pal, wl))
    return out


def _sheet_cells(path, thr=100, star_last=None):
    """v1.1 beta: the cells of a generated sheet (white lines on black, cells apart by dark gaps), left to right, top to bottom: each
    cut out, read at 3x and thresholded, specks under 40 px out. star_last: (y0, y1, x0, x1) fractions of the last cell where the
    generator's mark (a flat grey star) sits: its grey made black. Returns [(image, (x0, y0, x1, y1) on the sheet)]"""
    from scipy import ndimage as nd
    S = np.array(Image.open(path).convert('L')).astype(float)
    m = S > 90

    def runs(idx, gap):
        out, st, pv = [], idx[0], idx[0]
        for i in idx[1:]:
            if i - pv > gap:
                out.append((st, pv))
                st = i
            pv = i
        out.append((st, pv))
        return out
    cs = []
    for r0, r1 in runs(np.where(m.any(1))[0], 20):
        for c0, c1 in runs(np.where(m[r0:r1 + 1].any(0))[0], 15):
            ys = np.where(m[r0:r1 + 1, c0:c1 + 1].any(1))[0]
            cs.append((c0, r0 + ys[0], c1, r0 + ys[-1]))
    out = []
    for k, c in enumerate(cs):
        x0, y0, x1, y1 = c[0] - 4, c[1] - 4, c[2] + 5, c[3] + 5
        cr = S[y0:y1, x0:x1].copy()
        if star_last and k == len(cs) - 1:
            hh, ww = cr.shape
            sub = cr[int(hh * star_last[0]):int(hh * star_last[1]), int(ww * star_last[2]):int(ww * star_last[3])]
            sub[(sub > 35) & (sub < 150)] = 0
        big = Image.fromarray(cr.astype('uint8')).resize(((x1 - x0) * 3, (y1 - y0) * 3), Image.LANCZOS)
        b = np.array(big) > thr
        lab, n = nd.label(b, structure=np.ones((3, 3)))
        if n:
            sz = nd.sum(b, lab, range(1, n + 1))
            b = np.isin(lab, np.where(sz >= 40)[0] + 1)
        out.append((Image.fromarray((b * 255).astype('uint8')), (x0, y0, x1, y1)))
    return out


def ink_to(t, h, target=1.4):
    """v1.1 beta: a thresholded drawing at h px high, its lines inked as wide as the front car's (about 1.4 px: the widest of 1.3 ..
    0.8 that is not wider), area-averaged, 16 greys"""
    from skimage.morphology import skeletonize
    sc = h / t.height
    m = np.array(t) > 110
    best = None
    for wd in (1.3, 1.2, 1.1, 1.0, 0.9, 0.8):
        wc = ink(m, 1 / sc, wd)
        g = np.array(Image.fromarray((wc * 255).astype('uint8')).resize((max(1, round(t.width * sc)), h), Image.BOX)).astype(int)
        q = np.clip((g + 8) // 17, 0, 15)
        th = (q * 17).sum() / 255 / max(1, skeletonize(q * 17 > 60).sum())
        if best is None or abs(th - target) < abs(best[0] - target):
            best = (th, q)
        if th <= target:
            break
    return best[1].astype('uint8')


def intro_frames():
    """v1.1 beta (the driver: the drawings changed as the car came to face him, its height too; "its front wheels turned towards
    me"; "a natural turn, not a left face"): tools/nexthud/intro_sheet9.png, 7 cells (90, 75, 60, 50, 40, 30, 15 degrees, nose
    left, the wheels drawn, the front ones steered), then the front car itself (kCarOff140's drawing, its tyres with their tread): all
    89 px high, inked as the front car. The side view's wheels turn: their discs (where sheet9 differs from intro_sheet3.png, the
    same car without wheels) cut out of the body and given as 4 sprites, turned 0 / 18 / 36 / 54 degrees (five spokes)."""
    import math
    from scipy import ndimage as nd
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    cells = _sheet_cells(os.path.join(nd_, 'intro_sheet9.png'), star_last=(0.55, 0.85, 0.6, 0.95))[:7]
    S9 = np.array(Image.open(os.path.join(nd_, 'intro_sheet9.png')).convert('L')).astype(float)
    S3 = np.array(Image.open(os.path.join(nd_, 'intro_sheet3.png')).convert('L')).astype(float)
    pal = [[v * 17, v * 17, v * 17] for v in range(16)]
    yaws = [90, 75, 60, 50, 40, 30, 15]
    out = []
    for k, (t, (x0, y0, x1, y1)) in enumerate(cells):
        bb = t.getbbox()
        tc = t.crop(bb)
        idx = ink_to(tc, 89)
        wl = []
        if k == 0:  # the side view: its two wheels as turning sprites
            cr, old = S9[y0:y1, x0:x1], S3[y0:y1, x0:x1]
            add = (cr > 90) & ~nd.binary_dilation(old > 90, iterations=2)
            add = nd.binary_closing(add, iterations=3)
            lab, n = nd.label(add)
            sz = nd.sum(add, lab, range(1, n + 1))
            sc = 89 / tc.height
            for j in sorted(np.argsort(sz)[::-1][:2], key=lambda j: np.nonzero(lab == j + 1)[1].mean()):
                ys, xs = np.nonzero(lab == j + 1)
                cx = (xs.mean() * 3 - bb[0]) * sc
                cy = (ys.mean() * 3 - bb[1]) * sc
                r = (xs.max() - xs.min()) / 2 * 3 * sc
                R = int(r + 2)
                X0, Y0 = max(0, int(round(cx)) - R), max(0, int(round(cy)) - R)
                disc = idx[Y0:Y0 + 2 * R, X0:X0 + 2 * R].copy()
                hh, ww = disc.shape
                yy, xx = np.mgrid[0:hh, 0:ww]
                inside = ((yy - (cy - Y0)) ** 2 + (xx - (cx - X0)) ** 2) <= (r - 0.5) ** 2
                sprites = []
                for ph in range(4):
                    rot = np.array(Image.fromarray((disc * 17).astype('uint8')).rotate(18 * ph, resample=Image.BICUBIC, center=(cx - X0, cy - Y0)))
                    sp = np.where(inside, np.clip((rot.astype(int) + 8) // 17, 0, 15), 0).astype('uint8')
                    sprites.append(sp)
                sub = idx[Y0:Y0 + 2 * R, X0:X0 + 2 * R]
                sub[inside] = 0  # the body without the disc: the sprite is drawn there
                wl.append((X0, Y0, sprites))
        out.append((yaws[k], idx.shape[1], idx.shape[0], idx, pal, wl))
    fw, fh, fidx, fpal = car(os.path.join(nd_, 'car_off.png'), 140)
    grey = np.array(fpal)[fidx][:, :, 0]
    out.append((0, fw, fh, np.clip((grey.astype(int) + 8) // 17, 0, 15).astype('uint8'), pal, []))
    return out


def intro_path(n=64, cx0=138):
    """v1.1 beta: the greeting's drive (the driver's chosen one): n frames of 40 ms; it slows down ((1 - t)^1.15) and turns from 90
    to 0 degrees over the last 65 % (eased), its x from off the right edge to the middle; each frame's drawing (the nearest angle,
    no blending), its middle x and its wheels' step (18 degrees of the side view's wheel a step)"""
    import math
    yawsC = [90, 75, 60, 50, 40, 30, 15, 0]
    v = [(1 - f / (n - 1)) ** 1.15 for f in range(n)]
    yaw = []
    for f in range(n):
        q = min(1, max(0, (f / (n - 1) - 0.35) / 0.65))
        q = q * q * (3 - 2 * q)
        yaw.append(90 * (1 - q))
    dx = [v[f] * math.sin(math.radians(yaw[f])) for f in range(n)]
    k = (277 + 150 - cx0) / sum(dx)
    xs = [cx0 + k * sum(dx[f:]) for f in range(n)]
    cell = [int(np.argmin([abs(y - yaw[f]) for y in yawsC])) for f in range(n)]
    ph, acc, p = [], 0.0, 0
    for f in range(n):
        ph.append(p)
        if f < n - 1:
            acc += xs[f] - xs[f + 1]
            while acc >= 3.5:  # 18 degrees of an 11 px wheel
                acc -= 3.5
                p = (p + 1) & 3
    return [round(x) for x in xs], cell, ph

def _cells_lit(path, litpath, heights, thr=100, star_last=None):
    """v1.1 beta: a sheet's cells (_sheet_cells) inked at each height (ink_to), with each cell's red (its tail lights) from the lit
    sheet of the same layout: [(grey 0..15, red 0..255)]"""
    cells = _sheet_cells(path, thr, star_last)
    L = np.array(Image.open(litpath).convert('RGB')).astype(int) if litpath else None
    out = []
    for k, (t, (x0, y0, x1, y1)) in enumerate(cells):
        bb = t.getbbox()
        tc = t.crop(bb)
        h = heights[k] if isinstance(heights, (list, tuple)) else heights
        g = ink_to(tc, h)
        red = np.zeros(g.shape)
        if L is not None:
            cl = L[y0:y1, x0:x1]
            rm = ((cl[:, :, 0] > 90) & (cl[:, :, 0] > cl[:, :, 1] + 40) & (cl[:, :, 0] > cl[:, :, 2] + 40)).astype('uint8') * 255
            rb = Image.fromarray(rm).resize(((x1 - x0) * 3, (y1 - y0) * 3), Image.BILINEAR).crop(bb)
            red = np.clip(np.array(rb.resize(g.shape[::-1], Image.BOX)).astype(float) * 1.6, 0, 255)
        out.append((g, red))
    return out


def _quant(rgb, fixed):
    pi = Image.new('P', (1, 1))
    pi.putpalette(sum(fixed, []) + [0] * (768 - 3 * len(fixed)))
    q = Image.fromarray(np.clip(rgb, 0, 255).astype('uint8')).quantize(palette=pi, dither=Image.Dither.NONE)
    return np.array(q).astype('uint8')


kRearFixed = [[0, 0, 0]] + [[v, v, v] for v in (49, 98, 147, 196, 245)] + [[255 * k // 5, 40 * k // 5, 40 * k // 5] for k in range(1, 6)] + \
             [[255 * k // 5, 150 * k // 5, 0] for k in range(1, 6)]


def grey_red(g, red, lit):
    """a grey drawing (0..15) with its tail lights (red 0..255) in the rear pictures' palette (black, 5 greys, 5 reds, 5 ambers)"""
    rgb = np.repeat((g.astype(float) * 17)[:, :, None], 3, 2)
    if lit:
        r = red > 60
        rgb[r] = [255, 40, 40]
    return _quant(rgb, kRearFixed)


def rot_side():
    """v1.1 beta: the turn to the rear's first half (the driver: "its rear wheels must not turn"): tools/nexthud/rot_sheet6.png, the
    same car as the greeting's with its wheels straight, 90 .. 15 degrees, 89 px high"""
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    cells = _cells_lit(os.path.join(nd_, 'rot_sheet6.png'), None, 89, star_last=(0.55, 0.85, 0.6, 0.95))
    pal = [[v * 17, v * 17, v * 17] for v in range(16)]
    return [(g.shape[1], g.shape[0], g, pal) for g, _ in cells[:7]]


def rear_cells():
    """v1.1 beta: tools/nexthud/rear_sheet2.png (and its lit twin): 90 .. 180 degrees, the wheels drawn; cells 1 .. 6 the turn
    (105 .. 165), cell 7 the rear car itself. 89 px high"""
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    return _cells_lit(os.path.join(nd_, 'rear_sheet2.png'), os.path.join(nd_, 'rear_sheet2_lit.png'), 89, star_last=(0.5, 0.9, 0.6, 0.97))


def rear_pic2(side, h=89, lit=False):
    """v1.1 beta (the driver: the rear turn signal is the top bar: a thin strip on the inner (trunk) lamp and the top wedge of the
    outer one, with the mirror's lamp; the tail and brake lights the lower L bars): the rear car of rear_sheet2.png's 180-degree cell,
    the lamps from the driver's rear2_tail.png (red) and rear2_hazard.png (amber, its rays and mirrors) on the same sheet: each lamp
    split along its length (the top 22 % at the inner end, 30 .. 52 % towards the outer end: the signal; the rest: the tail), solid
    shapes. lit: the tail lights red; side 1 left half amber, 2 right, 3 both, 0 none"""
    from scipy import ndimage as nd
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    cells = _sheet_cells(os.path.join(nd_, 'rear_sheet2.png'), 100, (0.5, 0.9, 0.6, 0.97))
    t, (x0, y0, x1, y1) = cells[7]

    def colmasks(f):
        a = np.array(Image.open(os.path.join(nd_, f)).convert('RGB')).astype(int)
        r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
        red = (r > 110) & (r > g + 60) & (r > b + 60) & (g < 110)
        amb = (r > 150) & (g > 90) & (b < 120) & (r > b + 70) & ~((r > 200) & (g > 200))
        return red[y0:y1, x0:x1], amb[y0:y1, x0:x1], a[y0:y1, x0:x1]
    redC, _, _ = colmasks('rear2_tail.png')
    _, ambB, ha = colmasks('rear2_hazard.png')
    U = nd.binary_closing(redC | ambB, iterations=2)
    lab, n = nd.label(U)
    sz = nd.sum(U, lab, range(1, n + 1))
    lampsm = np.zeros_like(U)
    for j in np.argsort(sz)[::-1][:2]:
        lampsm |= lab == j + 1
    lampsm = nd.binary_fill_holes(lampsm)
    glow = (ha[:, :, 0] > 120) & (ha[:, :, 1] > 60) & (ha[:, :, 2] < 140) & (ha[:, :, 0] > ha[:, :, 2] + 40)
    extra = (glow | (ambB & ~lampsm)) & ~nd.binary_dilation(lampsm, iterations=4)  # the mirrors' lamps and the rays
    lab2, n2 = nd.label(extra)
    sz2 = nd.sum(extra, lab2, range(1, n2 + 1))
    extra = np.isin(lab2, np.where(sz2 >= 6)[0] + 1)
    top = np.zeros_like(lampsm)
    low = np.zeros_like(lampsm)
    lab3, n3 = nd.label(lampsm)
    cxc = lampsm.shape[1] / 2.0
    for k in range(1, n3 + 1):
        m = lab3 == k
        cols = np.nonzero(m.any(0))[0]
        inner = cols.min() if cols.mean() > cxc else cols.max()
        outer = cols.max() if cols.mean() > cxc else cols.min()
        span = abs(outer - inner)
        for xx in cols:
            u = abs(xx - inner) / max(1, span)
            frac = 0.22 if u < 0.55 else 0.30 + 0.22 * (u - 0.55) / 0.45
            ys = np.nonzero(m[:, xx])[0]
            cut = ys.min() + max(1, int(round((ys.max() - ys.min() + 1) * frac)))
            top[ys[ys < cut], xx] = True
            low[ys[ys >= cut], xx] = True
    sig = top | extra
    bb = t.getbbox()
    tc = t.crop(bb)
    g = ink_to(tc, h)

    def tomask(mm):
        r = Image.fromarray(mm.astype('uint8') * 255).resize(((x1 - x0) * 3, (y1 - y0) * 3), Image.BILINEAR).crop(bb)
        v = np.clip(np.array(r.resize(g.shape[::-1], Image.BOX)).astype(float) / 255 * 16 * 1.4, 0, 16)
        return nd.binary_fill_holes(nd.binary_closing(v >= 5, iterations=1))
    S = tomask(sig)
    T = tomask(low) & ~S
    rgb = np.repeat((g.astype(float) * 17)[:, :, None], 3, 2)
    if lit:
        rgb[T] = [255, 40, 40]
    if side:
        xs = np.arange(g.shape[1])[None, :].repeat(g.shape[0], 0)
        half = g.shape[1] / 2
        sm = S & ((xs < half) if side == 1 else (xs >= half) if side == 2 else True)
        rgb[sm] = [255, 150, 0]
    return g.shape[1], g.shape[0], _quant(rgb, kRearFixed), kRearFixed


def top_frames2():
    """v1.1 beta (the driver: "its lower right not drawn", "the camera and the brake light half drawn", "the lines grow thicker"):
    tools/nexthud/top_sheet2.png and its lit twin (the generator's mark covered by the car's other half, mirrored), threshold 70 (the
    thin lines kept), each step inked as the front car at 89 .. 104 px high; the tail lights red when lit. [lit][k] = (w, h, idx, pal)"""
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    HS = [89, 92, 95, 98, 100, 102, 104, 104]
    fixed = [[0, 0, 0]] + [[v, v, v] for v in (25, 50, 75, 100, 125, 150, 175, 200, 225, 250)] + \
            [[255 * j // 5, 40 * j // 5, 40 * j // 5] for j in range(1, 6)]
    cells = _cells_lit(os.path.join(nd_, 'top_sheet2.png'), os.path.join(nd_, 'top_sheet2_lit.png'), HS, thr=70)
    out = [[], []]
    for g, red in cells[:8]:
        for lit in (0, 1):
            rgb = np.repeat((g.astype(float) * 17)[:, :, None], 3, 2)
            if lit:
                rgb[red > 60] = [255, 40, 40]
            out[lit].append((g.shape[1], g.shape[0], _quant(rgb, fixed), fixed))
    return out


def front_signal_srcs():
    """v1.1 beta (the driver's photos: the front signal is the headlight's outer lower edge and the mirror's strip, with his rays):
    car_signal's amber from front_hazard.png (the same frame as car_off.png) and front_rays.png (car()'s box), the left half (the
    picture's left, the driver's left), the right or both: written as tools/nexthud/sig2_*.png for car_signal"""
    from scipy import ndimage as nd
    nd_ = os.path.join(ROOT, 'tools', 'nexthud')
    a = np.array(Image.open(os.path.join(nd_, 'front_hazard.png')).convert('RGB')).astype(int)
    r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
    amb = (r > 150) & (g > 90) & (b < 120) & (r > b + 70) & ~((r > 200) & (g > 200))
    amb[860:, 820:] = False  # the generator's mark
    rays = np.zeros_like(amb)
    fr = np.array(Image.open(os.path.join(nd_, 'front_rays.png')).convert('L')) > 0
    rays[198:838, 9:1015] = fr & ~nd.binary_dilation(amb[198:838, 9:1015], iterations=12)
    base = np.array(Image.open(os.path.join(nd_, 'car_off.png')).convert('RGB'))
    for nm, side in (('left', 1), ('right', 2), ('hazard', 3)):
        m = amb | rays
        if side == 1:
            m[:, 512:] = False
        elif side == 2:
            m[:, :512] = False
        o = base.copy()
        o[m] = [255, 150, 0]
        Image.fromarray(o).save(os.path.join(nd_, 'sig2_%s.png' % nm))

def rear_frames():
    """v3.5: on from the side view to the rear (the turn signal and the rear greeting): tools/nexthud/rear_sheet.png (a 4 x 2 sheet,
    100 .. 170 degrees, its last cell nearly straight from behind, no wheels), nose left. Wheels as intro_frames'; the heights from
    the side view's 81 to the rear car's 89 px."""
    nd = os.path.join(ROOT, 'tools', 'nexthud')
    sh = np.array(Image.open(os.path.join(nd, 'rear_sheet.png')).convert('L'))
    xr = [(13, 329), (342, 658), (671, 987), (1000, 1316)]
    yr = [(13, 377), (391, 755)]
    srcs = []
    for r in range(2):
        for c in range(4):
            m = sh[yr[r][0] + 3:yr[r][1] - 3, xr[c][0] + 3:xr[c][1] - 3].astype(float)
            if r == 1 and c == 3:  # the generator's mark over the bumper: its grey only
                sub = m[210:330, 150:300]
                sub[(sub > 40) & (sub < 150)] = 0
            im = Image.fromarray(m.astype('uint8')).resize((m.shape[1] * 3, m.shape[0] * 3), Image.LANCZOS)
            srcs.append((im.point(lambda v: 255 if v > 100 else 0), 100 + 10 * (r * 4 + c)))

    def pick(yaw, ar):
        if yaw >= 160:
            return []  # from behind: the wheels are edge-on, under the body
        res = []
        for k, (x0, x1, top) in enumerate(ar[:2]):
            res.append((x0, x1, top, 66 if k == 0 else 74, k == 0))  # the front wheel (left) farther now, the rear one nearer
        return res
    return _turn_frames(srcs, 82, 89, pick)


def rear_pic(base, side, h=89):
    """v3.5: the rear car (the driver's drawings rear_off / rear_tail / rear_brake.png) with the turn signal of rear_hazard.png on
    the left half (side 1), the right half (2), both (3) or none (0). Cropped to all of them, white lines thickened, h px high; a
    fixed palette: black, 5 greys, 5 reds, 5 ambers."""
    nd = os.path.join(ROOT, 'tools', 'nexthud')
    box = (115, 335, 909, 876)
    def load(f):
        a = np.array(Image.open(os.path.join(nd, f)).convert('RGB')).astype(int)
        a[850:, 850:] = 0  # the generator's mark
        return a[box[1]:box[3], box[0]:box[2]]
    b = load(base)
    hz = load('rear_hazard.png')
    red = (b[:, :, 0] > 140) & (b[:, :, 1] < 110) & (b[:, :, 2] < 110)
    amber = (hz[:, :, 0] > 150) & (hz[:, :, 1] > 90) & (hz[:, :, 1] < 220) & (hz[:, :, 2] < 110)
    half = b.shape[1] // 2
    if side == 1:
        amber[:, half:] = False
    elif side == 2:
        amber[:, :half] = False
    elif side == 0:
        amber[:] = False
    wc = ink((b.min(axis=2) > 110) & ~red, b.shape[0] / h)  # v3.65
    out = np.zeros(b.shape, float)
    out[:] = wc[:, :, None] * 245
    out[np.array(Image.fromarray((red * 255).astype('uint8')).filter(ImageFilter.MaxFilter(5))) > 0] = [255, 40, 40]
    out[np.array(Image.fromarray((amber * 255).astype('uint8')).filter(ImageFilter.MaxFilter(7))) > 0] = [255, 150, 0]
    img = Image.fromarray(out.astype('uint8'))
    w = round(img.width * h / img.height)
    img = img.resize((w, h), Image.BOX)  # v3.65
    fixed = [[0, 0, 0]] + [[v, v, v] for v in (49, 98, 147, 196, 245)] + [[255 * k // 5, 40 * k // 5, 40 * k // 5] for k in range(1, 6)] + \
            [[255 * k // 5, 150 * k // 5, 0] for k in range(1, 6)]
    pi = Image.new('P', (1, 1))
    pi.putpalette(sum(fixed, []) + [0] * (768 - 48))
    q = img.quantize(palette=pi, dither=Image.Dither.NONE)
    return w, h, np.array(q).astype('uint8'), fixed

def top_frame(lit, k):
    """v3.18: the reverse view's turn up from the rear to the top (the driver's sheets top_off_sheet / top_lit_sheet.png, 4 x 2
    cells of 343 px: 0 the rear at the car's height .. 7 straight overhead, the front up). The generator's mark in cell 7 is covered
    with the car's other half, mirrored. Widths from the rear car's (131 px) down to the top view's at 104 px high, none taller than 108 px."""
    nd = os.path.join(ROOT, 'tools', 'nexthud')
    def cell(f, i):
        a = np.array(Image.open(os.path.join(nd, f)).convert('RGB')).astype(int)
        xs = [(5, 348), (357, 700), (708, 1051), (1060, 1403)][i % 4]
        ys = [(5, 348), (356, 699)][i // 4]
        c = a[ys[0]:ys[1], xs[0]:xs[1]].copy()
        c[:, :3] = 0; c[:, -3:] = 0; c[:3] = 0; c[-3:] = 0
        if i == 7:
            m = c[40:160].sum(2) > 300
            cols = np.nonzero(m.any(0))[0]
            ax = (cols.min() + cols.max()) / 2
            for y in range(198, 256):
                for x in range(198, 260):
                    c[y, x] = c[y, int(round(2 * ax - x))]
        return c
    c = cell('top_lit_sheet.png' if lit else 'top_off_sheet.png', k)
    red = (c[:, :, 0] > 120) & (c[:, :, 1] < 110) & (c[:, :, 2] < 110) & (c[:, :, 0] > c[:, :, 1] + 50)
    white = Image.fromarray((((c.min(axis=2) > 95) & ~red) * 255).astype('uint8')).filter(ImageFilter.MaxFilter(3))
    out = np.zeros_like(c)
    out[np.array(white) > 0] = [245, 245, 245]
    out[red] = [255, 40, 40]
    m = out.sum(2) > 0
    ys, xs = np.nonzero(m)
    out = out[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    # the top view's width at 104 px high, the cells' widths stepping evenly from 140 to it
    t = cell('top_off_sheet.png', 7)
    tm = t.sum(2) > 200
    tys, txs = np.nonzero(tm)
    topw = round((txs.max() - txs.min() + 1) * 104 / (tys.max() - tys.min() + 1))
    w0 = 110  # v3.20: the rear car's drawn body (kRearOff: 131 px with its margins, the car 110 x 86 in it, its middle at row 47)
    w = round(w0 + (topw - w0) * k / 7)
    img = Image.fromarray(out.astype('uint8'))
    h = max(1, round(img.height * w / img.width))
    if h > 108:  # never taller than the top view's room (rows 26 .. 134)
        w = max(1, round(w * 108 / h))
        h = 108
    img = img.resize((w, h), Image.LANCZOS)
    # v3.20: smoother lines: the shrunk lines brightened (x1.6) and 10 greys (was 5)
    img = Image.fromarray(np.clip(np.array(img).astype(int) * 16 // 10, 0, 255).astype('uint8'))
    fixed = [[0, 0, 0]] + [[v, v, v] for v in (25, 50, 75, 100, 125, 150, 175, 200, 225, 250)] + \
            [[255 * j // 5, 40 * j // 5, 40 * j // 5] for j in range(1, 6)]
    pi = Image.new('P', (1, 1))
    pi.putpalette(sum(fixed, []) + [0] * (768 - 48))
    q = img.quantize(palette=pi, dither=Image.Dither.NONE)
    return w, h, np.array(q).astype('uint8'), fixed


def main():
    hangul = bytes(range(0xB0, 0xC9))
    ks = []
    for hi in range(0xB0, 0xC9):
        for lo in range(0xA1, 0xFF):
            try:
                ks.append(bytes([hi, lo]).decode('euc-kr'))
            except UnicodeDecodeError:
                pass
    small = [chr(c) for c in range(0x20, 0x7F)] + ks + list('♪·…°→')
    big = list('0123456789.,:mkMK -SPORTDN')  # v1.1 beta: D, N (M TrackView's gear as large as its number)  # v3.34: '-' (a negative torque); v3.79: SPORT (the drive mode's banner)
    gs, hs = glyphs(20, small)  # v1.0 after the car: 13 px was too small in the HUD
    gb, hb = glyphs(40, big)
    gm, hm = glyphs(28, list('0123456789.,-'))  # v3.45: the sport panel's rpm (the driver: "too large"): 0.7 of the big
    lines = ['// Generated by tools/nexthud_assets.py (G30-3.9): do not edit. The car: the driver\'s drawings (tools/nexthud/*.png). The',
             '// fonts: Pretendard SemiBold, (c) Kil Hyung-jin, SIL Open Font License 1.1 (on Noto Sans CJK KR\'s metrics).',
             '#pragma once', 'namespace nexthud {',
             'struct Glyph { unsigned cp, off; unsigned char w, h; signed char x, y; unsigned char adv; };',
             'struct Font { const Glyph *g; unsigned n; const unsigned char *data; unsigned height; };',
             'struct Pic { unsigned w, h; const unsigned char *pal; const unsigned char *px; };  // px: 4 bits a pixel (v3.27), nexthud.h picIdx']
    for name, src, w in (('kCarOff140', 'car_off.png', 140), ('kCarOn140', 'car_on.png', 140)):  # v1.0: one size, larger
        cw, ch, idx, pal = car(os.path.join(ROOT, 'tools', 'nexthud', src), w)
        lines.append('alignas(8) const unsigned char %sPal[64] = { %s };' % (name, ','.join('%d,%d,%d,0' % (p[2], p[1], p[0]) for p in pal)))
        flat = pack4(idx)
        lines.append('alignas(8) const unsigned char %sPx[%d] = {' % (name, len(flat)))
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        lines.append('alignas(8) const Pic %s = { %d, %d, %sPal, %sPx };' % (name, cw, ch, name, name))
    for k, (cw, ch, idx, pal) in enumerate(side_frames(233)):  # v1.0: at the 140 px front car's size (200 x 140 / 120)
        name = 'kSide%d' % k
        lines.append('alignas(8) const unsigned char %sPal[64] = { %s };' % (name, ','.join('%d,%d,%d,0' % (p[2], p[1], p[0]) for p in pal)))
        flat = pack4(idx)
        lines.append('alignas(8) const unsigned char %sPx[%d] = {' % (name, len(flat)))
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        lines.append('alignas(8) const Pic %s = { %d, %d, %sPal, %sPx };' % (name, cw, ch, name, name))
    lines.append('alignas(8) const Pic *const kSide[4] = { &kSide0, &kSide1, &kSide2, &kSide3 };')
    # v3.2: the v1.0 turn drawings (car_turn75 .. 15) are no longer used: the greeting turns with intro_sheet.png
    def pic(name, cw, ch, idx, pal):
        lines.append('alignas(8) const unsigned char %sPal[64] = { %s };' % (name, ','.join('%d,%d,%d,0' % (p[2], p[1], p[0]) for p in pal)))
        flat = pack4(idx)
        lines.append('alignas(8) const unsigned char %sPx[%d] = {' % (name, len(flat)))
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        lines.append('alignas(8) const Pic %s = { %d, %d, %sPal, %sPx };' % (name, cw, ch, name, name))
    # v3.2: the turn signal on the front car (off / with the headlights lit); v1.1 beta: its lamps where the car has them
    front_signal_srcs()
    for name, src, lit in (('kCarSigL140', 'sig2_left.png', False), ('kCarSigR140', 'sig2_right.png', False),
                           ('kCarHaz140', 'sig2_hazard.png', False), ('kCarSigLOn140', 'sig2_left.png', True),
                           ('kCarSigROn140', 'sig2_right.png', True), ('kCarHazOn140', 'sig2_hazard.png', True)):
        pic(name, *car_signal(src, lit, 140))
    # v3.9: the front bumper close up (the colourful theme): the headlights, the grille, the intakes, 250 px wide, off / lit, with the
    # turn signal
    bumps = []
    for nm, src, lit in (('kBumpOff', 'car_off.png', False), ('kBumpOn', 'car_off.png', True), ('kBumpL', 'sig2_left.png', False),
                         ('kBumpR', 'sig2_right.png', False), ('kBumpH', 'sig2_hazard.png', False),
                         ('kBumpLOn', 'sig2_left.png', True), ('kBumpROn', 'sig2_right.png', True),
                         ('kBumpHOn', 'sig2_hazard.png', True)):
        pic(nm, *car_signal(src, lit, 250, box=(0, 470, 1024, 729)))
        bumps.append('&' + nm)
    # v3.25: the close-up theme's front car, 238 px wide (v3.26: 1.7 x kCarOff140, was 1.3): off / lit, with the turn signal
    for nm, src, lit in (('kCloseOff', 'car_off.png', False), ('kCloseL', 'sig2_left.png', False), ('kCloseR', 'sig2_right.png', False),
                         ('kCloseH', 'sig2_hazard.png', False), ('kCloseOn', 'car_off.png', True), ('kCloseLOn', 'sig2_left.png', True),
                         ('kCloseROn', 'sig2_right.png', True), ('kCloseHOn', 'sig2_hazard.png', True)):
        pic(nm, *car_signal(src, lit, 238))
    # v1.1 beta (the driver: the close-up's lines changed as it came near, and blurred on the way): its way in drawn at 15 sizes
    # between the front car (140) and the close-up (238), each inked at its own size, the lines 1.0 .. 1.3 x the front car's; packed
    # (4 bits a pixel): runs of black and literal pixels, unpacked when drawn (nexthud.h closeUnpack)
    cz = []
    for k in range(1, 16):
        w = 140 + round(98 * k / 16)
        w += w % 2
        cw, ch, idx, pal = car(os.path.join(ROOT, 'tools', 'nexthud', 'car_off.png'), w, lw=1.3 * (1 + 0.3 * k / 16))
        flat = pack4(idx)
        f = idx.flatten()
        rle, i, n = [], 0, len(f)  # tokens: t < 128: t + 1 black pixels; t >= 128: t - 127 pixels follow, two a byte (low nibble first)
        while i < n:
            j = i
            if f[i] == 0:
                while j < n and f[j] == 0 and j - i < 128:
                    j += 1
                rle.append(j - i - 1)
            else:
                while j < n and f[j] != 0 and j - i < 128:
                    j += 1
                rle.append(127 + j - i)
                lit = list(f[i:j]) + ([0] if (j - i) & 1 else [])
                rle += [int(lit[q]) | (int(lit[q + 1]) << 4) for q in range(0, len(lit), 2)]
            i = j
        nm = 'kCloseZ%d' % k
        lines.append('alignas(8) const unsigned char %sPal[64] = { %s };' % (nm, ','.join('%d,%d,%d,0' % (p_[2], p_[1], p_[0]) for p_ in pal)))
        lines.append('alignas(8) const unsigned char %sRle[%d] = {' % (nm, len(rle)))
        for i in range(0, len(rle), 48):
            lines.append('  ' + ','.join(str(v) for v in rle[i:i + 48]) + ',')
        lines.append('};')
        cz.append((nm, cw, ch, len(rle), len(flat)))
    lines.append('struct PicZ { unsigned w, h; const unsigned char *pal, *rle; unsigned n; };  // v1.1 beta: black runs and literal pixels (closeUnpack)')
    lines.append('const int kCloseZN = %d;' % len(cz))
    lines.append('alignas(8) const PicZ kCloseZ[%d] = { %s };' % (len(cz), ', '.join('{ %d, %d, %sPal, %sRle, %d }' % (cw, ch, nm, nm, n) for nm, cw, ch, n, _ in cz)))
    print('close-up steps: %d bytes run-length coded (%d packed)' % (sum(c[3] for c in cz), sum(c[4] for c in cz)))
    lines.append('alignas(8) const Pic *const kClosePic[2][4] = { { &kCloseOff, &kCloseL, &kCloseR, &kCloseH }, { &kCloseOn, &kCloseLOn, &kCloseROn, &kCloseHOn } };')
    # kBumpPic[headlights off / on][signal 0 none, 1 left, 2 right, 3 both]
    lines.append('alignas(8) const Pic *const kBumpPic[2][4] = { { %s }, { %s } };' % (', '.join(bumps[0:1] + bumps[2:5]), ', '.join(bumps[1:2] + bumps[5:8])))
    # v3.22: the same, 214 px wide, for the gear column at the left (the full width ran under it)
    nb = []
    for nm, src, lit in (('kBumpNOff', 'car_off.png', False), ('kBumpNOn', 'car_off.png', True), ('kBumpNL', 'sig2_left.png', False),
                         ('kBumpNR', 'sig2_right.png', False), ('kBumpNH', 'sig2_hazard.png', False),
                         ('kBumpNLOn', 'sig2_left.png', True), ('kBumpNROn', 'sig2_right.png', True),
                         ('kBumpNHOn', 'sig2_hazard.png', True)):
        pic(nm, *car_signal(src, lit, 214, box=(0, 470, 1024, 729)))
        nb.append('&' + nm)
    lines.append('alignas(8) const Pic *const kBumpPicN[2][4] = { { %s }, { %s } };' % (', '.join(nb[0:1] + nb[2:5]), ', '.join(nb[1:2] + nb[5:8])))
    # v3.2: the greeting's turn (intro_side.png, intro_sheet.png) with its wheels
    fr = intro_frames()
    lines.append('const int kIntroFrames = %d;' % len(fr))
    wx, wy, wn, wp = [], [], [], []
    for i, (yaw, cw, ch, idx, pal, wl) in enumerate(fr):
        pic('kIntro%d' % i, cw, ch, idx, pal)
        row = []
        for k, (x, y, sprites) in enumerate(wl):
            for ph, sp in enumerate(sprites):
                pic('kIntro%dW%dP%d' % (i, k, ph), sp.shape[1], sp.shape[0], sp, pal)
            row.append((x, y))
        wn.append(len(wl))
        wx.append([r[0] for r in row] + [0] * (2 - len(row)))
        wy.append([r[1] for r in row] + [0] * (2 - len(row)))
        wp.append(['&kIntro%dW%dP%d' % (i, k, ph) if k < len(wl) else '0' for k in range(2) for ph in range(4)])
    lines.append('alignas(8) const Pic *const kIntroPic[%d] = { %s };' % (len(fr), ', '.join('&kIntro%d' % i for i in range(len(fr)))))
    lines.append('alignas(8) const short kIntroYaw[%d] = { %s };' % (len(fr), ', '.join(str(f[0]) for f in fr)))
    lines.append('alignas(8) const short kIntroWheelN[%d] = { %s };' % (len(fr), ', '.join(str(v) for v in wn)))
    lines.append('alignas(8) const short kIntroWX[%d][2] = { %s };' % (len(fr), ', '.join('{ %d, %d }' % tuple(v) for v in wx)))
    lines.append('alignas(8) const short kIntroWY[%d][2] = { %s };' % (len(fr), ', '.join('{ %d, %d }' % tuple(v) for v in wy)))
    lines.append('alignas(8) const Pic *const kIntroWheel[%d][8] = { %s };' % (len(fr), ', '.join('{ %s }' % ', '.join(v) for v in wp)))
    xs, cell, ph = intro_path()  # v1.1 beta: the drive, frame by frame
    lines.append('const int kIntroPathN = %d;' % len(xs))
    lines.append('alignas(8) const short kIntroPathX[%d] = { %s };' % (len(xs), ', '.join(str(v) for v in xs)))
    lines.append('alignas(8) const unsigned char kIntroPathCell[%d] = { %s };' % (len(xs), ', '.join(str(v) for v in cell)))
    lines.append('alignas(8) const unsigned char kIntroPathPh[%d] = { %s };' % (len(xs), ', '.join(str(v) for v in ph)))
    # v1.1 beta: the turn to the rear: its first half (kRotSide: rot_sheet6.png, wheels straight, 90 .. 15 degrees), its second
    # (kRT / kRTLit: rear_sheet2.png 105 .. 165, the tail lights unlit / lit), wheels drawn (no wheel sprites)
    rs = rot_side()
    for i, (cw, ch, idx, pal) in enumerate(rs):
        pic('kRotSide%d' % i, cw, ch, idx, pal)
    lines.append('const int kRotSideN = %d;' % len(rs))
    lines.append('alignas(8) const Pic *const kRotSide[%d] = { %s };' % (len(rs), ', '.join('&kRotSide%d' % i for i in range(len(rs)))))
    rc = rear_cells()[1:7]
    lines.append('const int kRTFrames = %d;' % len(rc))
    for i, (g, red) in enumerate(rc):
        pic('kRT%d' % i, g.shape[1], g.shape[0], grey_red(g, red, False), kRearFixed)
        pic('kRTLit%d' % i, g.shape[1], g.shape[0], grey_red(g, red, True), kRearFixed)
    lines.append('alignas(8) const Pic *const kRTPic[%d] = { %s };' % (len(rc), ', '.join('&kRT%d' % i for i in range(len(rc)))))
    lines.append('alignas(8) const Pic *const kRTLitPic[%d] = { %s };' % (len(rc), ', '.join('&kRTLit%d' % i for i in range(len(rc)))))
    lines.append('alignas(8) const short kRTWheelN[%d] = { %s };' % (len(rc), ', '.join('0' for _ in rc)))
    lines.append('alignas(8) const short kRTWX[%d][2] = { %s };' % (len(rc), ', '.join('{ 0, 0 }' for _ in rc)))
    lines.append('alignas(8) const short kRTWY[%d][2] = { %s };' % (len(rc), ', '.join('{ 0, 0 }' for _ in rc)))
    lines.append('alignas(8) const Pic *const kRTWheel[%d][8] = { %s };' % (len(rc), ', '.join('{ 0, 0, 0, 0, 0, 0, 0, 0 }' for _ in rc)))
    # v1.1 beta: the rear car: rear_sheet2.png's 180-degree cell, its lamps where the car has them (rear_pic2)
    names = []
    for bi, bn in enumerate(('Off', 'Tail', 'Brake')):
        for si, sn in enumerate(('', 'L', 'R', 'H')):
            nm = 'kRear%s%s' % (bn, sn)
            pic(nm, *rear_pic2(si, 89, bi > 0))
            names.append('&' + nm)
    # kRearPic[lights 0 off, 1 tail, 2 brake][signal 0 none, 1 left, 2 right, 3 both]
    lines.append('alignas(8) const Pic *const kRearPic[3][4] = { { %s }, { %s }, { %s } };' % (', '.join(names[0:4]), ', '.join(names[4:8]), ', '.join(names[8:12])))
    names = []
    for bi, bn in enumerate(('Off', 'Tail', 'Brake')):
        for si, sn in enumerate(('', 'L', 'R', 'H')):
            nm = 'kCloseRear%s%s' % (bn, sn)
            pic(nm, *rear_pic2(si, 151, bi > 0))
            names.append('&' + nm)
    lines.append('alignas(8) const Pic *const kCloseRearPic[3][4] = { { %s }, { %s }, { %s } };' % (', '.join(names[0:4]), ', '.join(names[4:8]), ', '.join(names[8:12])))
    # v3.18: kTopPic[tail lights 0 off, 1 lit][0 the rear .. 7 the top]: the reverse view's turn up
    tf = top_frames2()  # v1.1 beta
    for lit in (0, 1):
        for k in range(8):
            pic('kTop%d%d' % (lit, k), *tf[lit][k])
    lines.append('alignas(8) const Pic *const kTopPic[2][8] = { { %s }, { %s } };' % (', '.join('&kTop0%d' % k for k in range(8)), ', '.join('&kTop1%d' % k for k in range(8))))
    # v3.81 (the driver chose A, B, C of the G30's own pictures, read from the head unit: tools/nexthud/g30): light masks (0 .. 255,
    # a byte a pixel) drawn as light over the screens: A the car's floor shadow from above (the reverse view's floor light, 50 x 103
    # top car: the mask 108 x 136 with its soft edge), B the welcome light carpet (both sides, 230 x 16), C the lens flare (48 x 48)
    g30 = os.path.join(ROOT, 'tools', 'nexthud', 'g30')
    def mask(name, arr):
        arr = np.clip(arr, 0, 255).astype('uint8')
        h, w = arr.shape
        lines.append('alignas(8) const unsigned char %sPx[%d] = {' % (name, w * h))
        flat = arr.flatten().tolist()
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        lines.append('alignas(8) const FxMask %s = { %d, %d, %sPx };' % (name, w, h, name))
    lines.append('struct FxMask { unsigned w, h; const unsigned char *px; };  // v3.81: a light mask, 0 .. 255 a pixel')
    sh = np.array(Image.open(os.path.join(g30, 'vehicle_shadow.png')).convert('RGBA'))[:, :, 3]
    # the texture holds one half of the footprint (rows 0 .. 153, the car lengthwise across): mirrored into the whole, turned nose up
    # (row 0 the car's middle line, the soft edge out to row ~260): the whole height kept for the soft edge; the solid part (574 px
    # long) to the top car's 103 px: 0.18
    half = sh[:, 100:860]
    whole = np.vstack([half[::-1], half])
    shm = Image.fromarray(whole).rotate(90, expand=True).resize((108, 136), Image.LANCZOS)
    mask('kFxShadow', np.array(shm).astype(float))
    lc = np.array(Image.open(os.path.join(g30, 'lightcarpet.png')).convert('L'))[:150]
    xs = np.nonzero(lc.max(axis=0) > 20)[0]
    half = Image.fromarray(lc[:, xs.min():xs.max() + 1]).resize((115, 16), Image.LANCZOS)
    full = np.zeros((16, 230))
    full[:, :115] = np.array(half)[:, ::-1]
    full[:, 115:] = np.array(half)
    mask('kFxCarpet', full)
    fl = np.array(Image.open(os.path.join(g30, 'flare.png')).convert('RGBA')).astype(float)
    lum = fl[:, :, :3].max(axis=2) * fl[:, :, 3] / 255
    lum = lum - np.percentile(lum, 20)  # the texture's dim ground off
    lum = np.clip(lum / max(1, lum.max()), 0, 1) ** 0.6  # its halo wider (the core alone read as a dot on the HUD)
    flm = Image.fromarray((lum * 255).astype('uint8')).resize((48, 48), Image.LANCZOS)
    mask('kFxFlare', np.array(flm).astype(float))
    # v1.0 beta: the drive mode's name as the driver's own pictures (tools/nexthud/banner_*.png: SPORT 250 x 48, COMFORT 250 x 53,
    # ECO PRO 250 x 56 with COMFORT's light haze behind it in its blue), RGB on black (light only), with a dim mask: the car's lines
    # behind the letters made fainter (soft, wide: no box), 0 .. 217
    lines.append('struct BanPic { unsigned w, h; const unsigned char *rgb, *dim; };  // v1.0 beta: the drive mode banners')
    from PIL import ImageFilter
    for nm, fn in (('kBanSport', 'banner_sport'), ('kBanComfort', 'banner_comfort'), ('kBanEco', 'banner_eco')):
        im = Image.open(os.path.join(ROOT, 'tools', 'nexthud', fn + '.png')).convert('RGB')
        a = np.array(im)
        h, w = a.shape[:2]
        lines.append('alignas(8) const unsigned char %sRgb[%d] = {' % (nm, w * h * 3))
        flat = a.flatten().tolist()
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        m = Image.fromarray((a.max(axis=2) > 30).astype('uint8') * 255).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(4))
        d = (np.array(m).astype(float) * 0.85).astype('uint8')
        lines.append('alignas(8) const unsigned char %sDim[%d] = {' % (nm, w * h))
        flat = d.flatten().tolist()
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')
        lines.append('alignas(8) const BanPic %s = { %d, %d, %sRgb, %sDim };' % (nm, w, h, nm, nm))
    mtv_assets(lines)
    emit_font(lines, 'kSmall', gs, hs)
    emit_font(lines, 'kBig', gb, hb)
    emit_font(lines, 'kMid', gm, hm)
    lines.append('}  // namespace nexthud')
    open(OUT, 'w').write('\n'.join(lines) + '\n')
    print('%s: small %d glyphs, big %d glyphs, %d bytes' % (OUT, len(gs), len(gb), os.path.getsize(OUT)))


def mtv_assets(lines):
    """v1.1 beta: M TrackView. The rev band (the driver's two generated pictures, unlit and lit, tools/nexthud/mtv_band_*.png) cut to
    252 x 60 with each pixel's rpm (x32, 0 .. 256 = 0 .. 8000 rpm: the slope by the distance along it, the straight part by x); the
    three stripes of its intro (one bar each, a vertical shade and a light rim, with a soft glow round it); the route's road: the
    driver's asphalt strip (64 x 64: 11 texels of glow, 42 of road between its edge lines, 11 of glow) and roundabout ring (128 x 128,
    the ring's outer edge at radius 46.9), RGB565; and the ground's tables for the HUD's rows 64 .. 149 (a camera 75770 / F = 219: the
    ground's depth Z of each row, ground units a pixel x256 and pixels a unit x4096; for Z = 8 k the row x8 and F / Z x65536), so that
    the drawing needs no division"""
    import math
    from PIL import ImageDraw, ImageFilter
    d = os.path.join(ROOT, 'tools', 'nexthud')
    B = Image.open(os.path.join(d, 'mtv_band_base.png')).convert('RGB')
    L = Image.open(os.path.join(d, 'mtv_band_lit.png')).convert('RGB').resize(B.size, Image.LANCZOS)
    Ba = np.array(B).astype(float)
    La = np.array(L).astype(float)
    for a in (Ba, La):
        a[440:, 1380:] = 0  # the generator's mark (an empty corner)
    poly = [(178, 452), (300, 345), (400, 272), (440, 255)]
    seg = [math.hypot(poly[i + 1][0] - poly[i][0], poly[i + 1][1] - poly[i][1]) for i in range(3)]
    tot = sum(seg)
    ys, xs = np.mgrid[0:Ba.shape[0], 0:Ba.shape[1]]
    R = np.zeros(xs.shape)
    best = np.full(xs.shape, 1e9)
    acc = 0
    for i in range(3):
        (ax, ay), (bx, by) = poly[i], poly[i + 1]
        dx, dy = bx - ax, by - ay
        l2 = dx * dx + dy * dy
        t = np.clip(((xs - ax) * dx + (ys - ay) * dy) / l2, 0, 1)
        px, py = ax + t * dx, ay + t * dy
        dd = np.hypot(xs - px, ys - py)
        sel = dd < best
        best[sel] = dd[sel]
        R[sel] = (acc + t[sel] * seg[i]) / tot * 2.0
        acc += seg[i]
    hor = xs >= 440
    R[hor] = 2 + (xs[hor] - 440) / (1435 - 440) * 6
    cx0, cy0, cx1, cy1 = 140, 205, 1480, 525
    hw = 252
    hh = round((cy1 - cy0) * hw / (cx1 - cx0))

    def small(a):
        return np.array(Image.fromarray(a[cy0:cy1, cx0:cx1].clip(0, 255).astype('uint8')).resize((hw, hh), Image.BOX))
    Bs, Ls = small(Ba), small(La)
    Rs = np.array(Image.fromarray(R[cy0:cy1, cx0:cx1].astype('float32'), mode='F').resize((hw, hh), Image.BILINEAR))
    Ls = np.maximum(Ls, Bs)  # lit is never darker than unlit
    rmap = np.clip(np.round(Rs * 32), 0, 255).astype('uint8')

    def arr(name, a):
        flat = np.asarray(a).flatten().tolist()
        lines.append('alignas(8) const unsigned char %s[%d] = {' % (name, len(flat)))
        for i in range(0, len(flat), 48):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 48]) + ',')
        lines.append('};')

    def arr16(name, a):
        flat = np.asarray(a).flatten().tolist()
        lines.append('alignas(8) const unsigned short %s[%d] = {' % (name, len(flat)))
        for i in range(0, len(flat), 24):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 24]) + ',')
        lines.append('};')

    def arr32(name, a, t='int'):
        flat = [int(v) for v in a]
        lines.append('alignas(8) const %s %s[%d] = {' % (t, name, len(flat)))
        for i in range(0, len(flat), 16):
            lines.append('  ' + ','.join(str(v) for v in flat[i:i + 16]) + ',')
        lines.append('};')
    lines.append('// v1.1 beta: M TrackView (tools/nexthud_assets.py mtv_assets)')
    lines.append('struct MtvBand { unsigned w, h; const unsigned char *base, *lit, *rpm; };')
    arr('kMtvBandBase', Bs)
    arr('kMtvBandLit', Ls)
    arr('kMtvBandRpm', rmap)
    lines.append('alignas(8) const MtvBand kMtvBand = { %d, %d, kMtvBandBase, kMtvBandLit, kMtvBandRpm };' % (hw, hh))
    # the intro's bars: drawn at 4x, a vertical shade and a light rim on the upper part, a soft glow round it
    cols = [(70, 160, 245), (28, 58, 175), (228, 38, 28)]
    BW, HGT, SL, SS, G = 15, 44, 19, 4, 6
    for i, c in enumerate(cols):
        w, h = (BW + SL + 2 * G) * SS, (HGT + 2 * G) * SS
        m = Image.new('L', (w, h), 0)
        ImageDraw.Draw(m).polygon([((SL + G) * SS, G * SS), ((SL + G + BW) * SS, G * SS), ((G + BW) * SS, (HGT + G) * SS), (G * SS, (HGT + G) * SS)], fill=255)
        a = np.zeros((h, w, 3))
        for y in range(h):
            a[y] = np.clip(np.array(c) * (1.15 - 0.35 * y / h), 0, 255)
        rim = np.array(m.filter(ImageFilter.FIND_EDGES)).astype(float) / 255
        top = np.zeros((h, w))
        top[:int(h * 0.3)] = 1
        mm = np.array(m).astype(float) / 255
        a = np.clip(a + (rim * top)[:, :, None] * 90, 0, 255) * mm[:, :, None]
        im = Image.fromarray(a.astype('uint8')).resize((w // SS, h // SS), Image.BOX)
        A = np.array(im).astype(float)
        glow = np.array(im.filter(ImageFilter.GaussianBlur(3))).astype(float) * 0.4
        A = np.clip(np.maximum(A, glow), 0, 255).astype('uint8')
        nm = 'kMtvBar%d' % i
        arr(nm + 'Rgb', A)
        lines.append('alignas(8) const BanPic %s = { %d, %d, %sRgb, %sRgb };  // dim: never read (drawn without it)' % (nm, A.shape[1], A.shape[0], nm, nm))
    lines.append('alignas(8) const BanPic *const kMtvBars[3] = { &kMtvBar0, &kMtvBar1, &kMtvBar2 };')

    def to565(a):
        a = a.astype(int)
        return (((a[:, :, 0] >> 3) << 11) | ((a[:, :, 1] >> 2) << 5) | (a[:, :, 2] >> 3)).astype('uint16')
    st = np.array(Image.open(os.path.join(d, 'mtv_road_strip.png')).convert('RGB'))[0:1200]
    sl, sr = 141, 562  # its edge lines
    k = (sr - sl) / 42.0
    st = st[:, int(round(sl - 11 * k)):int(round(sr + 11 * k))]
    strip = np.array(Image.fromarray(st).resize((64, 64), Image.LANCZOS))
    arr16('kMtvRoad', to565(strip))
    rg = np.array(Image.open(os.path.join(d, 'mtv_road_ring.png')).convert('RGB')).astype(float)
    yy, xx = np.mgrid[0:1024, 0:1024]
    rg[np.hypot(xx - 512, yy - 512) > 430] = 0  # the generator's mark outside it
    ring = np.array(Image.fromarray(rg.astype('uint8')).resize((128, 128), Image.LANCZOS))
    arr16('kMtvRing', to565(ring))
    asph = strip[:, 25:40].reshape(-1, 3).mean(0)
    lines.append('alignas(8) const unsigned char kMtvAsph[3] = { %d, %d, %d };  // the road between its lines, plain' % tuple(int(v) for v in asph))
    # the ground's tables
    FH, F, YH = 75770.0, 219.0, 32.4
    zs = [FH / (y - YH) for y in range(64, 150)]
    arr32('kMtvZ', [round(z) for z in zs])
    arr32('kMtvKx', [round(z / F * 256) for z in zs])
    arr32('kMtvInvKx', [round(F / z * 4096) for z in zs])
    zk = [max(8, 8 * k) for k in range(0, 512)]
    arr32('kMtvRowOfZ', [min(4095, round((YH + FH / z) * 8)) for z in zk])
    arr32('kMtvFoZ', [round(F / z * 65536) for z in zk])


if __name__ == '__main__':
    main()
