#!/usr/bin/env python3
"""v1.7.6 (issue #22): draws src/menu_icon.png, the 63 x 54 picture (white, transparent) in front of the "CarPlay Advanced Settings" row:
HUD under a windscreen's curve. Needs cairocffi and the Michroma font installed (tools/nexthud/fonts, OFL); build.sh only packs the PNG."""
import os
import cairocffi as c
W, H, X, Y = 63, 54, 31.5, 27
def draw(g):
    def fade(x0, x1, a0):
        p = c.LinearGradient(x0, 0, x1, 0)
        p.add_color_stop_rgba(0, 1, 1, 1, a0)
        p.add_color_stop_rgba(1, 1, 1, 1, 1)
        g.set_source(p)
    g.set_line_join(c.LINE_JOIN_ROUND)
    g.set_line_cap(c.LINE_CAP_ROUND)
    g.set_source_rgb(1, 1, 1)
    g.select_font_face('Michroma')
    g.set_font_size(15)
    x, y, w, h, _, _ = g.text_extents('HUD')
    g.move_to(X - x - w / 2, Y + 1 - y - h / 2)
    g.text_path('HUD')
    g.set_line_width(1.1)
    g.stroke_preserve()
    g.fill()
    g.set_line_width(2.7)
    for s in (-1, 1):  # the windscreen's upper edge
        fade(X + s * 26, X, .3)
        g.move_to(X + s * 26, Y - 10.5)
        g.curve_to(X + s * 12, Y - 17.6, X + s * 4, Y - 18, X, Y - 18)
        g.stroke()
    g.set_line_cap(c.LINE_CAP_BUTT)
    g.set_line_width(2.5)
    p = c.LinearGradient(X - 23, 0, X + 23, 0)
    for o, a in ((0, 0), (.3, .85), (.5, 1), (.7, .85), (1, 0)):
        p.add_color_stop_rgba(o, 1, 1, 1, a)
    g.set_source(p)
    g.move_to(X - 23, Y + 15)
    g.line_to(X + 23, Y + 15)
    g.stroke()
s = c.ImageSurface(c.FORMAT_ARGB32, W, H)
draw(c.Context(s))
s.write_to_png(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'src', 'menu_icon.png'))
