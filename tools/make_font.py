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
EXTRA = "遊音写文衣灯愛好手紙月日一二三四五六七八九十曜火水木金土？・·…‘’“”—–▲▼○×△□♪♥★☆映画犬"

text = ''.join(chr(i) for i in range(32, 127)) + ''.join(chr(i) for i in range(0xA0, 0x100)) + EXTRA
font = TTFont(SRC)
missing = [c for c in EXTRA if ord(c) not in font.getBestCmap()]
if missing: print('not in DotGothic16, will not draw:', ''.join(missing))
opts = subset.Options(); opts.layout_features = ['*']
s = subset.Subsetter(opts); s.populate(text=text); s.subset(font)

# DotGothic16 has no emoji, but Danny's letter from Toffee Underground ends a line with 🙂 (U+1F642).
# Draw one on the font's own 16-dot grid and map it, so the launcher shows it like any other character.
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib.tables._c_m_a_p import CmapSubtable
SMILE = ["................",
         ".....######.....",
         "...##......##...",
         "..#..........#..",
         ".#............#.",
         ".#...#....#...#.",
         "#....#....#....#",
         "#..............#",
         "#..............#",
         "#..#........#..#",
         ".#..#......#..#.",
         ".#...######...#.",
         "..#..........#..",
         "...##......##...",
         ".....######.....",
         "................"]
pen = TTGlyphPen(None); u = 1000 / 16; top = 880
for r, row in enumerate(SMILE):
    for c, ch in enumerate(row):
        if ch != '#': continue
        x0, x1, y1 = round(c * u), round((c + 1) * u), round(top - r * u); y0 = round(top - (r + 1) * u)
        pen.moveTo((x0, y0)); pen.lineTo((x0, y1)); pen.lineTo((x1, y1)); pen.lineTo((x1, y0)); pen.closePath()
name = 'smile_dot'
order = font.getGlyphOrder() + [name]; font.setGlyphOrder(order); font['glyf'].glyphOrder = order
font['glyf'][name] = pen.glyph(); font['hmtx'].metrics[name] = (1000, 0)
if 'vmtx' in font: font['vmtx'].metrics[name] = (1000, 0)
if 'maxp' in font: font['maxp'].numGlyphs = len(order)
cm = font['cmap']; t12 = None
for t in cm.tables:
    if t.format == 12: t12 = t
if not t12:
    t12 = CmapSubtable.newSubtable(12); t12.platformID, t12.platEncID, t12.language = 3, 10, 0
    t12.cmap = dict(font.getBestCmap()); cm.tables.append(t12)
t12.cmap[0x1F642] = name
font.save(OUT)
print('wrote', OUT, os.path.getsize(OUT), 'bytes')
