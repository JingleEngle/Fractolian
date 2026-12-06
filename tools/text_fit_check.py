#!/usr/bin/env python3
"""Checks that panel labels fit their space at full size (no text under 9 px).

Usage: python3 tools/text_fit_check.py <ShareTechMono-Regular.ttf>
(the number font comes from Rack's res/fonts; Audiowide is in res/fonts).
Needs Pillow. Sizes and spaces mirror textSize()/fitText() calls in
src/FractalXY.cpp; keep them in step when labels or layout change.
"""
import sys
from PIL import ImageFont

PX = 75 / 25.4                       # Rack px per mm
BOOST, LABEL_SCALE, MIN_PX = 1.2, .86, 9.0
W, SPLIT = 121.92, 48.77
CW, HALF = (W - 2 - SPLIT) / 4, (SPLIT - 2) / 2
STRIP = SPLIT - 3.2 - 2
LABEL = ImageFont.truetype('res/fonts/Audiowide-Regular.ttf', 100)
NUMBER = ImageFont.truetype(sys.argv[1], 100)


def check(text, size, room_mm, label=True):
    font = LABEL if label else NUMBER
    px = max(size * (LABEL_SCALE if label else 1) * BOOST, MIN_PX)
    width = font.getlength(text) / 100 * px / PX
    if width > room_mm:
        px *= room_mm / width
        width = room_mm
    return px, width


ITEMS = [(t, 11.3, CW - 1) for t in ('ZOOM', 'POSITION', 'ROUGH', 'SMOOTH', 'TUNE', 'OCTAVE', 'GLIDE', 'LEVEL')]
ITEMS += [(t, 11.3, HALF - 1) for t in ('MORPH X', 'MORPH Y')]
ITEMS += [('CV', 9.5, 12), ('V/OCT', 9.5, 12), ('SLEW', 7.4, 10)]
ITEMS += [('Center', 9.8, 13.6 - 1.6), ('Auto lvl', 9.1, STRIP - 13.6 - 8.6 - 5), ('A/B', 9.8, 8.6 - 1.6)]
ITEMS += [('STORE', 9.8, 14.5 - 1.6), ('RECALL', 9.8, 16 - 1.6)]
ITEMS += [('JINGLEENGLE', 9.4, 25), ('24 HP', 9.4, 16), ('FRACTOLIAN', 15.5, 30.8), ('16 ch', 9.2, 10), ('OUT', 9.2, 7.5)]
ALGO_W = SPLIT - 1.2 - (19.0 + 14.0 + .4)
ITEMS += [(t, 9.4, ALGO_W - 1 / PX) for t in ('Mid.', 'fBm', 'Ridged', 'Harm.', 'Tent', 'Takagi', 'Fibo.', 'Brown.', 'Julia', 'Mandel.', 'Weier.', 'Koch', 'Ship', 'Cantor')]
bad = 0
for text, size, room in ITEMS:
    px, width = check(text, size, room)
    flag = '' if px >= MIN_PX - .05 else '  <-- too small'
    bad += bool(flag)
    print(f'{text:12s} {px:5.1f} px  {width:5.1f} mm of {room:5.1f}{flag}')
# Number boxes: one fixed size (NUMBER_PX), no shrinking, so the longest strings must fit as they are.
NUMBER_PX = 10.5
def number_ink(text):
    box = NUMBER.getmask(text).getbbox()
    return (box[2] - box[0]) / 100 * NUMBER_PX / PX
for text, room in [('9999999', 14.0 - 2 / PX)] + [(t, CW - 1.6 - 2 / PX) for t in
        ('0.50000', '64.000x', '100.0%', '261.6Hz', '9.99kHz', '99.9kHz', '1000kHz', '20.0ms', '999ms', '5.00s', '-60.0dB')]:
    width = number_ink(text)
    flag = '' if width <= room and len(text) <= 7 else '  <-- does not fit'
    bad += bool(flag)
    print(f'{text:12s} {NUMBER_PX:5.1f} px  {width:5.1f} mm of {room:5.1f}{flag}')
sys.exit(1 if bad else 0)
