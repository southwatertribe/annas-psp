"""Rebuild data/font.ttf: a small subset of DotGothic16 holding only the characters the launcher uses.
Any character missing from the subset draws as nothing, so add new kanji or symbols to EXTRA and re-run:
    python3 tools/make_font.py            (needs: pip3 install fonttools)
Note: the font has no ◀ ▶; gfx.c draws those two as triangles."""
import os
from fontTools.ttLib import TTFont
from fontTools import subset

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'assets', 'DotGothic16.ttf')
OUT = os.path.join(HERE, '..', 'data', 'font.ttf')

# Japanese and symbols used on screen. Add to this string when you use a new one.
EXTRA = "遊音写文衣灯愛好手紙月日一二三四五六七八九十曜火水木金土？・·…‘’“”—–▲▼○×△□♪♥★☆"

text = ''.join(chr(i) for i in range(32, 127)) + ''.join(chr(i) for i in range(0xA0, 0x100)) + EXTRA
font = TTFont(SRC)
missing = [c for c in EXTRA if ord(c) not in font.getBestCmap()]
if missing: print('not in DotGothic16, will not draw:', ''.join(missing))
opts = subset.Options(); opts.layout_features = ['*']
s = subset.Subsetter(opts); s.populate(text=text); s.subset(font)
font.save(OUT)
print('wrote', OUT, os.path.getsize(OUT), 'bytes')
