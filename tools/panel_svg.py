#!/usr/bin/env python3
"""Writes res/FractalXY.svg, the static art of the 24 HP panel.

Usage: python3 tools/panel_svg.py res/FractalXY.svg

Text, knobs, jacks, readouts, the XY pad and the scopes are drawn by the
plugin on top of this. Keep the geometry in step with
src/PanelPresentation.hpp. Rack's SVG loader has no text support, so the
title is drawn as paths.
"""
import math
import sys

W, H = 121.92, 128.5
SPLIT = 48.77                      # left column | right column
ROW0, ROW_H = 54.7, 30.9           # two control rows
TITLE, KNOB, MOD = 2.6, 9.3, 27.2  # offsets inside a control cell
SEED_H = ROW_H / 4
GOLD, TEAL, DIM, PALE = '#c18c57', '#53908d', '#406165', '#f1cb90'
ACCENT = ['#64dfe2', '#efb075', '#c3b0e7', '#dec295']
o = []


def raw(s):
    o.append(s)


def line(d, c=GOLD, w=.42, fill='none'):
    raw(f'<path d="{d}" fill="{fill}" stroke="{c}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')


def dia(x, y, r=.8, fill='#365252'):
    line(f'M{x - r * .68:.3f} {y:.3f}l{r * .68:.3f} {-r:.3f} {r * .68:.3f} {r:.3f} {-r * .68:.3f} {r:.3f}Z', GOLD, .24, fill)


def ticks(x, y, r, sides=(-1, 1)):
    for side in sides:
        for ang, major in ((45, 1), (67.5, 0), (90, 0), (112.5, 1), (135, 0)):
            a = math.radians(ang)
            dx, dy = side * math.sin(a), math.cos(a)
            r1 = r * (1.27 if major else 1.16)
            line(f'M{x + dx * r * 1.05:.3f} {y + dy * r * 1.05:.3f}L{x + dx * r1:.3f} {y + dy * r1:.3f}',
                 GOLD if major else TEAL, .37 if major else .28)


def wing(x, y, s, k=1.0):
    line(f'M{x:.3f} {y - .9:.3f}l{s * 1.4 * k:.3f} -1.8h{s * 2.4 * k:.3f}m{-s * .25:.3f} 1.1h{-s * 1.5 * k:.3f}l{-s * .85 * k:.3f} 1.1', GOLD, .33)
    line(f'M{x + s * .4:.3f} {y + 1.05:.3f}h{s * 2.8 * k:.3f}', TEAL, .33)
    line(f'M{x + s * 1.0:.3f} {y + 2.2:.3f}h{s * 1.6 * k:.3f}', TEAL, .25)


def brackets(x0, y0, x1, y1):
    for sx, x in ((1, x0), (-1, x1)):
        line(f'M{x + sx * .8:.3f} {y0 + 2.4:.3f}v-1.6h{sx * 1.6}', TEAL, .26)
        line(f'M{x + sx * .8:.3f} {y1 - 2.4:.3f}v1.6h{sx * 1.6}', TEAL, .26)
        raw(f'<circle cx="{x + sx * .8:.3f}" cy="{y0 + .8:.3f}" r="0.22" fill="{PALE}"/>')
        raw(f'<circle cx="{x + sx * .8:.3f}" cy="{y1 - .8:.3f}" r="0.22" fill="{PALE}"/>')


def rule(y, gems=()):
    line(f'M1.3 {y}H{W - 1.3:.3f}', GOLD, .42)
    line(f'M3.3 {y + .75}H{W - 3.3:.3f}', TEAL, .2)
    for g in gems:
        dia(g, y, 1.0, '#1d303a')


def vdiv(x, y0, y1):
    m = (y0 + y1) / 2
    line(f'M{x:.3f} {y0 + .4:.3f}V{m - 1.5:.3f}M{x:.3f} {m + 1.5:.3f}V{y1 - .4:.3f}', DIM, .26)
    dia(x, m)
    line(f'M{x - .9:.3f} {y0 + 1.4:.3f}h1.8M{x - .9:.3f} {y1 - 1.4:.3f}h1.8', GOLD, .24)


def corner(sx, sy):
    raw(f'<g transform="translate({W if sx < 0 else 0} {H if sy < 0 else 0}) scale({sx} {sy})">')
    line('M.8 9.3V2.8l2 -2h8.3M1.6 9.2V4.35L4.3 1.65h6.6', GOLD, .38)
    line('M2.5 8.2V5.2l2.7 -2.7h3.4', TEAL, .24)
    raw(f'<circle cx="1.95" cy="1.95" r="0.91" fill="#827363" stroke="{PALE}" stroke-width="0.24"/>')
    line('M1.48 2.28L2.42 1.62', '#263238', .3)
    dia(11.9, 1.2, .5, PALE)
    raw('</g>')


def cell(x0, w, row, title_mm, slew=False):
    """One control: brackets, title flanks, tick ring, wings, CV diamond."""
    y0 = ROW0 + ROW_H * row
    cx = x0 + w / 2
    ky = y0 + KNOB
    brackets(x0, y0, x0 + w, y0 + ROW_H)
    gap = w / 2 - title_mm / 2 - 2.6
    if gap > 1.6:
        for s in (-1, 1):
            line(f'M{cx + s * (title_mm / 2 + 1.2):.3f} {y0 + TITLE:.3f}h{s * min(gap, 3.2):.3f}', GOLD, .28)
    kx = cx - 2.1 if slew else cx
    ticks(kx, ky, 5, (-1,) if slew else (-1, 1))
    room = w / 2 - 6.5
    if not slew and room > 3.2:
        for s in (-1, 1):
            wing(kx + s * 6.7, ky, s, min(1, (room - .6) / 4.6))
    d = min(7, w / 2 - 3.5)
    if d > 4.2:
        dia(cx, y0 + MOD, .6)
        line(f'M{cx - 1.1:.3f} {y0 + MOD:.3f}h-.7M{cx + 1.1:.3f} {y0 + MOD:.3f}h.7', TEAL, .24)


raw(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">')
raw(f'<rect x="0" y="0" width="{W}" height="{H}" fill="#101d25"/>')
raw(f'<rect x="0.8" y="0.8" width="{W - 1.6:.3f}" height="7.6" fill="#1c3339"/>')
raw(f'<rect x="1.2" y="54.6" width="{W - 2.4:.3f}" height="61.8" fill="#1d303a"/>')
raw(f'<rect x="1.2" y="85.6" width="{W - 2.4:.3f}" height="30.8" fill="#192c35"/>')
line(f'M0.32 0.32H{W - .32:.3f}V{H - .32}H0.32Z', GOLD, .45)
line(f'M1.05 1.05H{W - 1.05:.3f}V{H - 1.05}H1.05Z', DIM, .3)

# Header: wings either side of the title, then the title itself.
c, tw = W / 2, 30.8
for s in (-1, 1):
    x, k = c + s * (tw / 2 + 3), .4
    line(f'M{x:.3f} 4.15h{s * 5 * k:.3f}l{s * 3 * k:.3f} -2.45h{s * 6.2 * k:.3f}l{s * 3.4 * k:.3f} 2.45h{s * 5.4 * k:.3f}'
         f'l{-s * 4 * k:.3f} 1.2h{-s * 3.6 * k:.3f}l{-s * 3.2 * k:.3f} -2.25h{-s * 3.2 * k:.3f}l{-s * 3.2 * k:.3f} 2.25h{-s * 4.8 * k:.3f}Z',
         GOLD, .22, '#a67b50')
    line(f'M{x + s * 1.5 * k:.3f} 6.45h{s * 6.2 * k:.3f}l{s * 2.7 * k:.3f} -2.1h{s * 1.9 * k:.3f}l{s * 3 * k:.3f} 2.2h{s * 4.3 * k:.3f}', TEAL, .42)
    dia(x + s * 24.5 * k, 4.3, .7, '#467a79')
raw(f'<g transform="translate({c - 15.39:.3f} 2.24) scale(.85)" fill="none" stroke-linejoin="round" stroke-linecap="square">')
LETTERS = [  # F R A C T O L I A N
    (0.00, 'M0 5V0H2.45 M0 2.45H1.95'), (3.53, 'M0 5V0H1.35Q2.65 0 2.65 1.25Q2.65 2.55 1.35 2.55H0 M1.2 2.55L2.85 5'),
    (7.46, 'M0 5L1.44 0H1.68L3.12 5 M.48 3.4H2.64'), (11.66, 'M2.65 .48Q2.2 0 1.45 0Q0 0 0 1.55V3.45Q0 5 1.45 5Q2.2 5 2.65 4.52'),
    (15.39, 'M0 0H2.9 M1.45 0V5'), (19.37, 'M1.45 0Q2.9 0 2.9 1.55V3.45Q2.9 5 1.45 5Q0 5 0 3.45V1.55Q0 0 1.45 0Z'),
    (23.35, 'M0 0V5H2.4'), (26.83, 'M0 0H1.2 M.6 0V5 M0 5H1.2'), (29.11, 'M0 5L1.44 0H1.68L3.12 5 M.48 3.4H2.64'),
    (33.31, 'M0 5V0L2.9 5V0')]
for dx, d in LETTERS:
    raw(f'<path transform="translate({dx:.2f} 0)" d="{d}" stroke="#f3e8cd" stroke-width=".53"/>')
for dx in (.59, 4.12, 23.94):
    raw(f'<path d="M{dx} 3.04v1.28" stroke="#c28b55" stroke-width=".22"/>')
raw('</g>')

rule(8.45)
for y in (ROW0, ROW0 + ROW_H, ROW0 + 2 * ROW_H):
    rule(y, (SPLIT,))
line(f'M{SPLIT} 9.2V53.8', DIM, .3)
dia(SPLIT, 31.5, 1.0, '#1d303a')
for sx, sy in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
    corner(sx, sy)

# A, B, C, D rows under the XY pad.
for i in range(4):
    y0 = ROW0 + SEED_H * i
    if i:
        line(f'M5 {y0 + .2:.3f}H{SPLIT - 4.2:.3f}', DIM, .22)
        dia(SPLIT - 2.8, y0 + .2, .45, PALE)
    line(f'M2.1 {y0 + 1.5:.3f}v{SEED_H - 2.6:.3f}', ACCENT[i], .75)
    line(f'M3 {y0 + 2.3:.3f}v{SEED_H - 4.2:.3f}', ACCENT[i], .22)

# Controls. Title widths are rough, only used to place the flank dashes.
half = (SPLIT - 2) / 2
cell(2, half, 1, 15)
cell(2 + half, half, 1, 15)
vdiv(2 + half, ROW0 + ROW_H, ROW0 + 2 * ROW_H)
cw = (W - 2 - SPLIT) / 4
TITLES = [10, 16, 17, 17, 9.5, 14, 10.5, 10.5]
for i in range(8):
    row, x0 = i // 4, SPLIT + cw * (i % 4)
    cell(x0, cw, row, TITLES[i], slew=i < 2)
    vdiv(x0, ROW0 + ROW_H * row, ROW0 + ROW_H * (row + 1))

# Bottom strip: output plate and voice-count frame.
ox = W - 20.4
line(f'M{ox + 1.6:.3f} 118h15l1.6 1.6v4.75l-1.6 1.6h-15l-1.6-1.6v-4.75Z', GOLD, .34, '#98c5be')
chx = ox - 7.5
line(f'M{chx - 5.5:.3f} 119.1h11M{chx - 5.5:.3f} 125h11', TEAL, .3)
dia(chx - 5.5, 122, .45, PALE)
dia(chx + 5.5, 122, .45, PALE)
raw('</svg>')
open(sys.argv[1], 'w').write('\n'.join(o) + '\n')
