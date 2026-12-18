#!/usr/bin/env python3
"""Bakes the font atlas and character portraits into src/assets.h.
Run from the underground/ folder:  python3 tools/make_assets.py
Needs Pillow (pip3 install pillow). The font comes from the launcher (../assets/DotGothic16.ttf)."""
from PIL import Image, ImageDraw, ImageFont
import os
here = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(here, '..', '..', 'assets', 'DotGothic16.ttf')
EXTRA = "□×○△…’“”éñ¡¿♥●◆—áíóú"
chars = [chr(c) for c in range(32, 127)] + list(EXTRA)
f = ImageFont.truetype(FONT, 16)
COLS, CELL = 16, 16
rows = (len(chars) + COLS - 1) // COLS
W, H = 256, 128
assert rows * CELL <= H
img = Image.new('1', (W, H), 0)
d = ImageDraw.Draw(img)
widths = []
for i, ch in enumerate(chars):
    x, y = (i % COLS) * CELL, (i // COLS) * CELL
    cell = Image.new('1', (CELL, CELL), 0)                 # draw each glyph in its own cell so nothing spills into a neighbour
    # the font keeps 4 empty rows above every glyph; the underscore sits one row lower than the cell, so lift it
    ImageDraw.Draw(cell).text((0, -5 if ch == '_' else -4), ch, font=f, fill=1)
    img.paste(cell, (x, y))
    widths.append(max(1, min(16, int(round(f.getlength(ch))))))
bits = img.tobytes()

# ---- portraits: 64x64, palette indexed, drawn in a thick-outline cartoon style ----
def lupe():
    P = [(58,86,84),(31,26,23),(196,140,100),(160,106,74),(150,150,150),(100,100,104),(74,48,34),(44,30,24),
         (242,182,50),(243,237,225),(228,71,47),(120,80,56),(70,100,98),(214,160,120),(200,196,186),(90,60,44)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(0, 64, 8): d.rectangle((0, y, 63, y+3), fill=12)          # wallpaper stripes
    # jacket (leather) and shoulders
    d.polygon([(2,63),(6,48),(20,42),(44,42),(58,48),(62,63)], fill=6, outline=1)
    d.polygon([(22,42),(32,56),(26,63),(14,63),(18,46)], fill=7, outline=1)   # lapels
    d.polygon([(42,42),(32,56),(38,63),(50,63),(46,46)], fill=7, outline=1)
    d.polygon([(26,44),(32,54),(38,44)], fill=9, outline=1)                   # white tee
    d.line([(25,46),(32,58),(39,46)], fill=8, width=1)                        # gold chain
    d.rectangle((31,57,33,59), fill=8)
    # neck + head
    d.rectangle((26,36,38,45), fill=3, outline=1)
    d.rounded_rectangle((16,10,48,40), 7, fill=2, outline=1, width=2)
    d.polygon([(18,30),(46,30),(42,40),(32,43),(22,40)], fill=2)
    d.line([(20,36),(24,41),(32,43),(40,41),(44,36)], fill=1, width=2)        # jaw
    # flat-top grey hair
    d.rectangle((15,4,49,13), fill=4, outline=1, width=2)
    d.rectangle((17,6,47,8), fill=14)
    d.rectangle((15,13,18,22), fill=5, outline=1); d.rectangle((46,13,49,22), fill=5, outline=1)
    # ears
    d.rectangle((12,20,16,28), fill=2, outline=1); d.rectangle((48,20,52,28), fill=2, outline=1)
    d.point((13,29), fill=8)                                                 # earring
    # brows (heavy), half-lidded eyes
    d.line([(20,18),(29,20)], fill=1, width=3); d.line([(35,20),(44,18)], fill=1, width=3)
    for ex in (21, 36):
        d.rectangle((ex,22,ex+7,26), fill=9, outline=1)
        d.rectangle((ex,22,ex+7,23), fill=3)                                 # lid
        d.rectangle((ex+3,24,ex+5,26), fill=1)
    # nose, mouth, toothpick
    d.line([(32,24),(30,31),(34,31)], fill=1, width=1); d.point((31,30), fill=3)
    d.line([(26,36),(38,35)], fill=1, width=2)
    d.line([(37,35),(47,39)], fill=14, width=1)
    d.point((22,32), fill=13); d.point((42,32), fill=13)
    # whistle cord
    d.line([(22,44),(20,56)], fill=10); d.line([(42,44),(44,56)], fill=10)
    return im, P
def momo():
    """Momo: a Maine Coon. Black and grey with silver flecks, white muzzle, chin and chest, green eyes, tall ears with lynx tufts, a big ruff."""
    P = [(40,28,34),(24,22,26),(92,92,100),(44,43,50),(238,234,226),(120,210,90),(228,71,47),(242,182,50),
         (214,150,156),(140,140,148),(196,110,120),(60,40,46),(184,184,192),(0,0,0),(0,0,0),(0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(0, 64, 6): d.line([(0,y),(63,y)], fill=11)
    d.ellipse((-4,30,68,84), fill=9, outline=1, width=2)                     # the ruff, a mane of fur
    for x in range(2, 64, 6): d.polygon([(x,40),(x+3,30),(x+6,40)], fill=9, outline=1)   # tufty edge of the ruff
    d.ellipse((4,34,60,84), fill=2, outline=1)
    d.polygon([(20,50),(32,64),(44,50)], fill=4, outline=1)                  # white chest
    d.polygon([(8,18),(12,5),(26,12)], fill=2, outline=1); d.polygon([(56,18),(52,5),(38,12)], fill=2, outline=1)   # tall ears
    d.polygon([(12,14),(13,8),(21,12)], fill=8); d.polygon([(52,14),(51,8),(43,12)], fill=8)
    d.line([(12,5),(10,0)], fill=1, width=2); d.line([(52,5),(54,0)], fill=1, width=2)   # lynx tufts
    d.line([(11,4),(8,2)], fill=1); d.line([(53,4),(56,2)], fill=1)
    d.rounded_rectangle((7,8,57,48), 12, fill=2, outline=1, width=2)         # broad head
    d.polygon([(4,30),(9,24),(9,42)], fill=9, outline=1); d.polygon([(60,30),(55,24),(55,42)], fill=9, outline=1)   # cheek fluff
    for x in (25, 32, 39): d.line([(x,9),(x,16)], fill=3, width=2)           # the M on his forehead
    d.line([(14,26),(10,30)], fill=3, width=2); d.line([(50,26),(54,30)], fill=3, width=2)
    for (fx, fy) in ((12,36),(50,20),(16,18),(46,38),(30,20)): d.point((fx,fy), fill=12); d.point((fx+1,fy), fill=12)   # silver flecks
    d.rounded_rectangle((18,30,46,48), 6, fill=4, outline=1)                 # square white muzzle and chin
    for ex in (15, 38):                                                      # green eyes, mean
        d.ellipse((ex,20,ex+11,30), fill=5, outline=1); d.rectangle((ex+5,21,ex+6,29), fill=1)
    d.line([(13,17),(27,22)], fill=1, width=3); d.line([(51,17),(37,22)], fill=1, width=3)
    d.polygon([(29,32),(35,32),(32,36)], fill=10, outline=1)
    d.line([(32,36),(32,40)], fill=1); d.arc((24,35,32,45), 0, 120, fill=1); d.arc((32,35,40,45), 60, 180, fill=1)
    d.polygon([(27,42),(29,47),(31,42)], fill=4, outline=1); d.polygon([(33,42),(35,47),(37,42)], fill=4, outline=1)
    for dy in (-3, 0, 3):
        d.line([(2,39+dy),(18,39)], fill=4); d.line([(62,39+dy),(46,39)], fill=4)
    d.ellipse((29,53,35,59), fill=7, outline=1)                              # his bell, collar lost in the ruff
    return im, P

# ---- lost things: 64x64, palette indexed, same thick-outline hand-drawn style as the portraits ----
# Every lost thing gets one of these. Index 0 is the paper, 1 the ink outline. Shown at 2x on the shelf card.
PAPER, INK, SHADOW = (243,237,225), (31,26,23), (214,204,186)
def paper(d):
    for y in range(3, 64, 7): d.line([(0, y), (63, y - 2)], fill=2)          # faint pencil hatching on the card
def whistle():
    P = [PAPER, INK, (234,226,210), SHADOW, (214,166,62), (242,206,110), (150,108,40), (228,71,47), (170,44,34), (90,60,44),
         (255,240,190), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((10,44,56,54), fill=3)                                           # shadow
    d.ellipse((14,4,50,36), outline=1, width=5); d.ellipse((15,5,49,35), outline=7, width=3)   # braided cord, a loose loop
    import math
    for i in range(0, 360, 24):                                                # the braid
        a = math.radians(i); x = 32 + 17 * math.cos(a); y = 20 + 15 * math.sin(a); d.rectangle((x - 1, y - 1, x, y), fill=8)
    d.rectangle((14,26,50,40), fill=0)                                         # the loop goes behind the whistle
    paper_rows = [y for y in range(3, 64, 7)]
    d.line([(17,28),(22,38)], fill=1, width=5); d.line([(17,28),(22,38)], fill=7, width=3)
    d.line([(47,28),(42,38)], fill=1, width=5); d.line([(47,28),(42,38)], fill=8, width=3)
    d.rounded_rectangle((14,36,50,48), 4, fill=4, outline=1, width=2)          # brass barrel
    d.rectangle((17,38,46,40), fill=5)                                         # shine
    d.rectangle((44,37,50,47), fill=6, outline=1)                              # mouthpiece
    d.rectangle((22,41,28,44), fill=1)                                         # the slot
    d.ellipse((10,38,19,47), fill=4, outline=1, width=2); d.ellipse((13,41,16,44), fill=6)   # ring
    d.point((33,39), fill=10); d.point((34,39), fill=10)
    d.line([(36,44),(38,46)], fill=6)                                          # dent
    return im, P
def photo():
    P = [PAPER, INK, (234,226,210), SHADOW, (250,246,236), (196,164,120), (150,112,76), (110,80,56), (70,52,40), (170,170,170),
         (226,200,150), (120,150,170), (228,71,47), (60,44,36), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(10,14),(56,8),(60,52),(14,58)], fill=3)                        # shadow
    d.polygon([(6,10),(52,6),(56,50),(10,54)], fill=4, outline=1)              # white border, a little crooked
    d.polygon([(11,14),(48,11),(51,40),(14,43)], fill=10, outline=1)           # sepia picture
    d.polygon([(11,14),(48,11),(49,24),(12,27)], fill=11)                      # sea and sky
    d.line([(12,27),(49,24)], fill=5)
    # Lupe: flat-top, jacket
    d.rectangle((19,20,25,23), fill=9, outline=1); d.rectangle((19,23,25,29), fill=5, outline=1); d.rectangle((17,29,27,41), fill=8, outline=1)
    # the ex: long dark hair, sunglasses, a drawn-on moustache
    d.ellipse((32,18,41,28), fill=13); d.rectangle((33,21,40,29), fill=5, outline=1); d.rectangle((32,23,41,25), fill=1)
    d.line([(34,27),(36,26),(38,27)], fill=12)
    d.rectangle((30,29,43,41), fill=7, outline=1); d.rectangle((30,29,33,38), fill=13)
    d.polygon([(48,11),(56,6),(52,6)], fill=0)                                 # torn corner
    d.line([(15,47),(30,46)], fill=6); d.line([(32,46),(38,46)], fill=6)       # handwriting: "Vallarta '91"
    return im, P
def ribbon():
    P = [PAPER, INK, (234,226,210), SHADOW, (52,92,186), (90,130,214), (32,60,130), (242,182,50), (255,220,120), (170,120,30),
         (243,237,225), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((14,52,50,60), fill=3)
    d.polygon([(22,30),(16,58),(23,53),(28,59),(32,32)], fill=4, outline=1)    # tails
    d.polygon([(42,30),(48,58),(41,53),(36,59),(32,32)], fill=6, outline=1)
    import math
    pts = []
    for i in range(24):                                                       # pleated rosette edge
        r = 22 if i % 2 == 0 else 18; a = i * math.pi / 12
        pts.append((32 + r * math.cos(a), 26 + r * math.sin(a)))
    d.polygon(pts, fill=5, outline=1)
    d.ellipse((17,11,47,41), fill=4, outline=1, width=1)
    d.ellipse((22,16,42,36), fill=7, outline=1, width=2)                      # gold centre
    d.arc((24,18,40,34), 200, 300, fill=8, width=2)
    d.line([(31,21),(33,20),(33,31)], fill=9, width=2); d.line([(30,31),(36,31)], fill=9, width=2)   # "1"
    return im, P
def studbook():
    P = [PAPER, INK, (234,226,210), SHADOW, (124,62,48), (160,88,66), (84,40,32), (236,228,206), (200,190,166), (242,182,50),
         (228,71,47), (42,140,130), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(10,52),(54,52),(58,58),(14,58)], fill=3)
    d.rectangle((12,14,50,52), fill=7, outline=1)                              # page edges, it is thick
    for y in range(17, 52, 3): d.line([(49,y),(53,y-1)], fill=8)
    d.polygon([(10,10),(48,10),(48,48),(10,48)], fill=4, outline=1)            # worn leather cover
    d.rectangle((10,10,15,48), fill=6, outline=1)                              # spine
    d.rectangle((12,10,13,48), fill=5)
    d.rectangle((20,15,43,21), fill=6, outline=9)                              # gold-stamped label
    d.line([(23,18),(40,18)], fill=9)
    d.ellipse((26,29,36,38), fill=9, outline=1)                                # paw print emblem
    for x, y in ((24,25),(29,23),(34,23),(39,25)): d.ellipse((x-2,y-2,x+2,y+2), fill=9, outline=1)
    d.line([(44,10),(44,4)], fill=10, width=2); d.line([(40,48),(40,60)], fill=11, width=2)   # bookmark ribbons
    d.line([(46,30),(48,34)], fill=5); d.line([(18,44),(24,42)], fill=5)       # scuffs
    return im, P
def lighter():
    P = [PAPER, INK, (234,226,210), SHADOW, (214,166,62), (242,206,110), (150,108,40), (255,240,190), (255,170,60), (228,71,47),
         (120,84,30), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((14,52,50,60), fill=3)
    d.rounded_rectangle((18,26,46,56), 3, fill=4, outline=1, width=2)         # brass body
    d.rectangle((21,29,26,53), fill=5)                                        # shine
    d.line([(18,34),(46,34)], fill=1)                                         # hinge line
    d.polygon([(46,34),(58,22),(58,14),(46,26)], fill=6, outline=1)           # lid flipped open
    d.rectangle((24,18,40,26), fill=10, outline=1)                            # chimney
    for x in (27, 31, 35): d.rectangle((x,20,x+1,21), fill=1)
    d.polygon([(32,4),(27,16),(32,19),(37,16)], fill=8, outline=9)            # flame
    d.polygon([(32,9),(30,15),(32,17),(34,15)], fill=7)
    for y in (40, 44, 48): d.line([(28,y),(40,y)], fill=6)                    # "To Greg, from the boiler crew"
    d.point((29,40), fill=1)
    return im, P
def thermos():
    P = [PAPER, INK, (234,226,210), SHADOW, (78,130,88), (120,170,120), (48,88,60), (200,200,206), (150,150,160), (243,237,225),
         (228,71,47), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((14,54,46,62), fill=3)
    d.rounded_rectangle((18,20,42,58), 4, fill=4, outline=1, width=2)         # green enamel
    d.rectangle((21,23,25,55), fill=5)
    d.rectangle((18,30,42,33), fill=6); d.rectangle((18,47,42,50), fill=6)    # bands
    d.ellipse((30,38,35,42), fill=6); d.ellipse((35,25,39,28), fill=6)        # dents
    d.rounded_rectangle((16,10,44,20), 3, fill=8, outline=1, width=2)         # cup that is also the lid
    d.rectangle((19,12,41,14), fill=7)
    d.arc((40,24,52,40), 270, 90, fill=1, width=2)                            # handle
    for i, x in enumerate((26, 32, 38)):                                      # still warm
        d.arc((x - 3, 0 + i % 2, x + 3, 8 + i % 2), 180, 360, fill=8)
    return im, P
def logbook():
    P = [PAPER, INK, (234,226,210), SHADOW, (70,90,120), (100,124,156), (46,60,84), (240,234,214), (200,190,166), (120,112,108),
         (228,71,47), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(6,50),(58,50),(62,58),(2,58)], fill=3)
    d.polygon([(4,14),(32,18),(60,14),(60,52),(32,56),(4,52)], fill=4, outline=1)   # cloth cover, open
    d.polygon([(7,16),(31,20),(31,52),(7,49)], fill=7, outline=1)             # left page: columns of numbers
    for y in range(24, 48, 4): d.line([(10,y),(27,y+1)], fill=9)
    d.line([(17,21),(17,50)], fill=8)
    d.polygon([(33,20),(57,16),(57,49),(33,52)], fill=7, outline=1)           # right page: the doodle
    d.ellipse((38,30,52,46), fill=8, outline=1)                               # a big man asleep in a chair
    d.ellipse((41,22,49,31), fill=7, outline=1); d.line([(43,27),(47,27)], fill=1)
    d.rectangle((37,44,53,47), fill=9)
    d.text((48,17), "Z", fill=1); d.text((53,13), "z", fill=1)
    d.line([(32,18),(32,56)], fill=6, width=2)                                # spine
    return im, P
def glasses():
    P = [PAPER, INK, (234,226,210), SHADOW, (60,50,46), (180,210,230), (230,244,250), (40,40,46), (120,112,108), (0,0,0),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((6,40,58,50), fill=3)
    for cx in (18, 44):
        d.ellipse((cx-12,22,cx+12,46), fill=4, outline=1)                     # thick frames
        d.ellipse((cx-8,26,cx+8,42), fill=5, outline=1)                       # thick lenses
        d.arc((cx-6,28,cx+2,36), 180, 270, fill=6, width=2)                   # glint
    d.arc((26,26,36,36), 200, 340, fill=4, width=3)                           # bridge
    d.line([(6,30),(0,20)], fill=4, width=3); d.line([(57,30),(63,18)], fill=4, width=3)   # arms
    d.rectangle((58,20,63,25), fill=7); d.line([(58,22),(63,22)], fill=8)     # electrical tape
    return im, P
def ticket():
    P = [PAPER, INK, (234,226,210), SHADOW, (250,244,226), (228,71,47), (170,44,34), (120,112,108), (42,140,130), (60,90,190),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(10,12),(58,8),(60,58),(12,60)], fill=3)
    d.polygon([(6,8),(54,4),(56,54),(8,56)], fill=4, outline=1)
    d.polygon([(7,9),(53,5),(54,15),(8,19)], fill=5)                          # red header: Sportloto
    for x in range(12, 50, 6): d.line([(x,10),(x+3,10)], fill=4)
    win = {(1,1),(3,0),(4,4),(0,5),(5,2),(2,6)}
    for r in range(7):
        for c in range(7):
            x, y = 12 + c * 6, 23 + r * 4.5
            d.rectangle((x, y, x + 3, y + 2), fill=7)
            if (c, r) in win: d.ellipse((x - 2, y - 2, x + 5, y + 4), outline=9)   # circled twice
    d.line([(40,52),(52,50)], fill=8, width=2)                                # stamp
    return im, P
TINY = {'G': ("###", "#..", "#.#", "#.#", "###"), 'R': ("##.", "#.#", "##.", "#.#", "#.#"), 'I': ("#", "#", "#", "#", "#"),
        'S': ("###", "#..", "###", "..#", "###"), 'H': ("#.#", "#.#", "###", "#.#", "#.#"),
        'C': ("###", "#..", "#..", "#..", "###"), 'A': ("###", "#.#", "###", "#.#", "#.#"), 'P': ("###", "#.#", "###", "#..", "#.."),
        'M': ("#.#", "###", "###", "#.#", "#.#"), 'N': ("##.", "#.#", "#.#", "#.#", "#.#"),
        'E': ("###", "#..", "##.", "#..", "###"), 'L': ("#..", "#..", "#..", "#..", "###"), 'O': ("###", "#.#", "#.#", "#.#", "###"),
        'W': ("#.#", "#.#", "###", "###", "#.#"), 'T': ("###", ".#.", ".#.", ".#.", ".#."), 'D': ("##.", "#.#", "#.#", "#.#", "##."),
        'Y': ("#.#", "#.#", ".#.", ".#.", ".#."), ' ': ("..", "..", "..", "..", "..")}
def tiny_text(d, x, y, text, fill):                                           # 3x5 pixel letters, for name patches
    for ch in text:
        g = TINY[ch]
        for r, row in enumerate(g):
            for c, v in enumerate(row):
                if v == '#': d.point((x + c, y + r), fill=fill)
        x += len(g[0]) + 1
def greg():
    """Grish: a long, heavy face with jowls, grey stubble (no moustache), flat cap, telnyashka, and a name patch."""
    P = [(70,90,96),(31,26,23),(214,160,120),(176,120,88),(80,70,64),(52,46,44),(60,90,150),(40,62,110),
         (243,237,225),(228,71,47),(120,112,108),(150,96,70),(90,110,118),(240,234,214),(190,150,122),(160,40,44)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(0, 64, 9): d.rectangle((0, y, 63, y + 4), fill=12)        # boiler-room tiles
    d.polygon([(0,63),(1,54),(14,49),(50,49),(62,54),(63,63)], fill=6, outline=1)   # work vest, stretched
    for y in range(51, 64, 3): d.line([(21,y),(34,y)], fill=8 if (y // 3) % 2 else 7, width=2)   # telnyashka stripes
    d.polygon([(19,49),(21,63),(15,63),(11,52)], fill=7, outline=1); d.polygon([(36,49),(35,63),(39,63),(41,52)], fill=7, outline=1)
    d.rectangle((40,54,61,62), fill=8, outline=1)                             # name patch, sewn on
    tiny_text(d, 42, 56, "GRISH", 9)
    d.rectangle((9,22,13,34), fill=2, outline=1); d.rectangle((51,22,55,34), fill=2, outline=1)   # ears
    shapes = [("r", (14,10,50,44)), ("e", (11,28,31,50)), ("e", (33,28,53,50)), ("e", (18,36,46,54))]   # long face, heavy jowls, chin
    for grow, fill in ((2, 1), (0, 2)):                                       # outline the whole silhouette once, then fill it
        for kind, (x0, y0, x1, y1) in shapes:
            box = (x0 - grow, y0 - grow, x1 + grow, y1 + grow)
            if kind == "r": d.rounded_rectangle(box, 10, fill=fill)
            else: d.ellipse(box, fill=fill)
    d.arc((22,45,42,54), 25, 155, fill=3, width=1)                            # double chin crease
    # stubble: a five o'clock shadow over the jaw, jowls and upper lip, with scattered darker bristles
    def hsh(x, y): h = (x * 374761393 + y * 668265263) & 0xffffffff; h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff; return h ^ (h >> 16)
    for y in range(33, 55):
        for x in range(10, 55):
            if im.getpixel((x, y)) != 2: continue
            jaw = y >= 41 or (y >= 37 and (x < 23 or x > 41)) or (y >= 34 and (x < 16 or x > 48)) or (y in (36, 37, 38) and 25 <= x <= 39)
            if not jaw: continue
            h = hsh(x, y) % 20
            im.putpixel((x, y), 10 if h < 5 else 4 if h == 5 else 14)
    d.polygon([(10,14),(54,14),(52,7),(30,5),(12,8)], fill=4, outline=1)       # flat cap (kepka)
    d.polygon([(10,14),(56,14),(58,18),(8,18)], fill=5, outline=1)            # peak
    for ex in (20, 36):                                                       # kind, sleepy eyes
        d.arc((ex,21,ex+8,29), 20, 160, fill=1, width=2)
    d.line([(19,20),(27,19)], fill=5, width=2); d.line([(37,19),(45,20)], fill=5, width=2)
    d.polygon([(31,26),(27,35),(36,35)], fill=3, outline=1)                   # nose
    d.ellipse((14,29,19,34), fill=15); d.ellipse((45,29,50,34), fill=15)      # ruddy cheeks
    d.line([(26,41),(32,42),(38,41)], fill=1, width=2)                        # a small tired smile
    d.line([(36,41),(48,44)], fill=8, width=2); d.point((48,44), fill=9); d.point((49,44), fill=9)   # cigarette
    return im, P
def foreman():
    P = [(60,52,50),(31,26,23),(150,144,146),(118,112,116),(242,182,50),(200,140,30),(236,120,40),(226,150,160),
         (243,237,225),(214,150,70),(90,84,88),(60,56,60),(255,220,120),(40,30,30),(170,170,180),(120,120,130)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(0, 64, 5): d.line([(0,y),(63,y)], fill=11)
    d.polygon([(0,63),(4,46),(18,40),(46,40),(60,46),(63,63)], fill=6, outline=1)   # orange vest
    d.rectangle((14,50,50,53), fill=12)                                       # reflective stripe
    d.line([(50,30),(62,62)], fill=14, width=5); d.line([(50,30),(62,62)], fill=1)   # giant wrench on the shoulder
    d.ellipse((44,22,58,36), fill=14, outline=1); d.rectangle((48,24,54,30), fill=0)
    d.ellipse((10,14,54,48), fill=2, outline=1, width=2)                      # big rat head
    d.ellipse((22,32,46,50), fill=3, outline=1)                               # snout
    d.ellipse((30,44,38,50), fill=7, outline=1)                               # nose
    d.polygon([(4,14),(10,2),(18,12)], fill=7, outline=1); d.polygon([(60,14),(54,2),(46,12)], fill=7, outline=1)   # ears
    d.chord((10,4,54,30), 180, 360, fill=4, outline=1); d.rectangle((8,16,56,20), fill=5, outline=1)   # hard hat
    d.rectangle((30,4,34,16), fill=5)
    d.line([(4,18),(14,10)], fill=8, width=2); d.line([(60,18),(50,10)], fill=8, width=2)   # Greg's cigarettes behind both ears
    d.point((4,18), fill=9); d.point((60,18), fill=9)
    for ex in (18, 36):                                                       # squinting, mean
        d.line([(ex,26),(ex+10,28)], fill=1, width=3)
    d.line([(16,22),(28,26)], fill=1, width=2); d.line([(48,22),(36,26)], fill=1, width=2)
    d.rectangle((28,50,31,55), fill=8, outline=1); d.rectangle((33,50,36,55), fill=8, outline=1)   # buck teeth
    for dy in (-2, 1): d.line([(6,40+dy),(20,40)], fill=8); d.line([(58,40+dy),(44,40)], fill=8)
    return im, P
def mercedes():
    """Mercedes, 5C: immigration lawyer. Sharp grey coat, dark hair pulled back, red lipstick, gold hoops, reading glasses."""
    P = [(92,74,66),(31,26,23),(206,150,112),(170,112,82),(44,34,34),(70,56,56),(92,96,110),(64,68,82),
         (243,237,225),(196,44,48),(242,182,50),(120,100,90),(150,70,60),(60,90,150),(228,200,180),(110,84,74)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for x in range(0, 64, 8): d.rectangle((x, 0, x + 3, 63), fill=11)         # station tiles
    for y in range(0, 64, 8): d.line([(0, y), (63, y)], fill=15)
    d.polygon([(2,63),(6,50),(22,43),(42,43),(58,50),(62,63)], fill=6, outline=1)   # sharp coat with big shoulders
    d.polygon([(22,43),(32,58),(25,63),(15,63),(17,47)], fill=7, outline=1)   # lapels
    d.polygon([(42,43),(32,58),(39,63),(49,63),(47,47)], fill=7, outline=1)
    d.polygon([(27,45),(32,56),(37,45)], fill=8, outline=1)                   # white blouse
    d.rectangle((27,37,37,46), fill=3, outline=1)                             # neck
    d.ellipse((38,2,54,16), fill=4, outline=1)                                # bun
    d.rounded_rectangle((16,9,48,24), 8, fill=4, outline=1, width=2)          # hair, pulled back tight
    d.polygon([(18,16),(46,16),(46,32),(40,40),(32,43),(24,40),(18,32)], fill=2, outline=1)   # face: sharp chin
    d.polygon([(18,14),(30,10),(46,14),(46,19),(34,15),(18,21)], fill=4)       # hairline, side parting
    d.rectangle((13,22,17,29), fill=2, outline=1); d.rectangle((47,22,51,29), fill=2, outline=1)   # ears
    d.ellipse((11,29,17,35), outline=10, width=1); d.ellipse((47,29,53,35), outline=10, width=1)   # gold hoops
    d.line([(21,20),(29,19)], fill=1, width=2); d.line([(35,19),(43,20)], fill=1, width=2)       # brows, one raised
    for ex in (21, 35):
        d.rectangle((ex,22,ex+8,27), outline=1)                               # reading glasses
        d.rectangle((ex+1,23,ex+7,26), fill=8); d.rectangle((ex+3,24,ex+5,26), fill=1)
    d.line([(29,24),(35,24)], fill=1)
    d.line([(32,25),(31,31),(34,31)], fill=3, width=1)                        # nose
    d.polygon([(27,35),(32,34),(37,35),(32,38)], fill=9, outline=1)           # red lipstick, unimpressed
    d.point((39,33), fill=1)                                                  # beauty mark
    d.rectangle((44,54,60,63), fill=12, outline=1); d.rectangle((49,51,55,54), outline=1)   # briefcase corner
    d.rectangle((46,52,48,56), fill=8); d.rectangle((56,53,59,57), fill=8)    # papers sticking out
    return im, P
def chief():
    """The Chief Inspector: a rat in a peaked cap with a red band, monocle, waxed whiskers, navy uniform with brass buttons."""
    P = [(70,58,52),(31,26,23),(150,144,146),(118,112,116),(36,44,84),(24,30,60),(196,44,48),(226,150,160),
         (243,237,225),(242,182,50),(90,84,88),(60,56,60),(200,214,230),(40,30,30),(170,170,180),(120,40,44)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for x in range(0, 64, 8): d.rectangle((x, 0, x + 3, 63), fill=11)
    d.polygon([(0,63),(4,48),(18,42),(46,42),(60,48),(63,63)], fill=4, outline=1)   # navy uniform
    d.line([(32,44),(32,63)], fill=5)
    for y in (48, 54, 60): d.ellipse((34,y-1,37,y+2), fill=9, outline=1)      # brass buttons
    d.rectangle((6,50,16,54), fill=9, outline=1); d.rectangle((48,50,58,54), fill=9, outline=1)   # epaulettes
    d.polygon([(4,18),(9,6),(18,14)], fill=7, outline=1); d.polygon([(60,18),(55,6),(46,14)], fill=7, outline=1)   # ears
    d.ellipse((10,14,54,48), fill=2, outline=1, width=2)                      # head
    d.ellipse((22,32,46,50), fill=3, outline=1)                               # snout
    d.ellipse((30,44,38,50), fill=7, outline=1)
    d.polygon([(8,18),(56,18),(60,8),(46,2),(18,2),(4,8)], fill=4, outline=1)  # peaked cap, wide crown
    d.rectangle((9,13,55,18), fill=6, outline=1)                              # red band
    d.polygon([(10,18),(54,18),(50,23),(14,23)], fill=13, outline=1)          # shiny peak
    d.polygon([(29,6),(32,3),(35,6),(34,11),(30,11)], fill=9, outline=1)      # cap badge
    d.line([(16,25),(27,28)], fill=1, width=3); d.line([(48,25),(37,28)], fill=1, width=3)   # heavy brows
    d.rectangle((18,29,26,32), fill=8, outline=1); d.rectangle((22,30,24,32), fill=1)
    d.ellipse((35,26,47,38), outline=9, width=2); d.ellipse((37,28,45,36), fill=12)   # monocle
    d.rectangle((40,31,42,33), fill=1); d.line([(47,34),(52,46)], fill=9)     # its chain
    d.line([(22,41),(4,36)], fill=8, width=2); d.line([(46,41),(60,36)], fill=8, width=2)   # waxed whiskers
    d.point((4,35), fill=8); d.point((60,35), fill=8)
    d.rectangle((28,50,31,54), fill=8, outline=1); d.rectangle((33,50,36,54), fill=8, outline=1)   # teeth
    return im, P
def greencard():
    P = [PAPER, INK, (234,226,210), SHADOW, (150,196,150), (110,160,116), (206,150,112), (92,60,44), (243,237,225), (60,90,150),
         (228,71,47), (70,110,80), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(8,52),(58,48),(60,54),(10,58)], fill=3)
    d.polygon([(5,18),(57,13),(60,45),(8,50)], fill=4, outline=1)             # the card, slightly turned
    d.polygon([(6,20),(57,15),(57,19),(6,24)], fill=5)                        # header band
    d.rectangle((11,27,25,43), fill=8, outline=1)                             # photo: brown hair with bangs
    d.ellipse((13,29,23,41), fill=6); d.chord((12,27,24,39), 180, 360, fill=7); d.rectangle((13,32,23,34), fill=7)
    d.rectangle((13,35,14,41), fill=7); d.rectangle((22,35,23,41), fill=7)
    for i, w in enumerate((22, 16, 20, 12)): d.line([(29,27+i*4),(29+w,26+i*4)], fill=11)   # lines of print
    d.line([(29,43),(52,41)], fill=9, width=2)                                # signature
    d.ellipse((44,24,56,36), outline=10, width=1)                             # a faint stamp
    d.line([(8,47),(58,42)], fill=5)
    return im, P
def notary():
    P = [PAPER, INK, (234,226,210), SHADOW, (120,70,44), (160,100,60), (90,50,32), (150,150,160), (200,200,210), (60,70,150),
         (40,50,120), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((30,44,62,58), outline=10, width=2); d.ellipse((35,47,57,55), outline=9)      # the mark it leaves
    for x in (40, 45, 50): d.point((x, 51), fill=10)
    d.ellipse((6,46,34,58), fill=3)
    d.ellipse((14,2,30,16), fill=5, outline=1, width=2)                       # wooden knob
    d.rectangle((19,14,25,30), fill=4, outline=1)                             # handle
    d.polygon([(10,30),(34,30),(36,40),(8,40)], fill=7, outline=1)            # brass collar
    d.rectangle((6,40,38,50), fill=6, outline=1, width=2)                     # the block
    d.rectangle((8,48,36,51), fill=9)                                         # inky rubber
    d.rectangle((17,5,20,9), fill=8)
    return im, P
def pen():
    P = [PAPER, INK, (234,226,210), SHADOW, (40,60,120), (70,100,180), (214,166,62), (242,206,110), (243,237,225), (60,70,150),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.line([(10,56),(56,16)], fill=3, width=3)
    d.line([(14,46),(50,10)], fill=1, width=9); d.line([(14,46),(50,10)], fill=4, width=7)   # barrel
    d.line([(20,38),(46,12)], fill=5, width=2)                                # shine
    d.line([(28,32),(33,27)], fill=6, width=8)                                # gold band
    d.polygon([(14,46),(9,41),(4,56),(19,51)], fill=7, outline=1)             # nib
    d.line([(5,55),(12,47)], fill=1)
    d.line([(44,6),(52,14),(40,26)], fill=6, width=2)                         # clip
    d.line([(8,60),(20,58),(26,61),(38,57)], fill=9)                          # a confident signature
    d.rectangle((48,40,60,52), outline=1); d.line([(50,46),(53,49),(58,42)], fill=9, width=2)   # every case it signed was won
    return im, P
def heel():
    P = [PAPER, INK, (234,226,210), SHADOW, (170,36,44), (214,70,70), (120,24,32), (243,237,225), (60,56,60), (0,0,0),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((6,50,58,60), fill=3)
    d.polygon([(6,40),(14,22),(30,30),(50,44),(58,50),(56,54),(30,54),(22,44),(12,50),(6,50)], fill=4, outline=1)   # the shoe
    d.polygon([(16,26),(28,32),(26,38),(14,32)], fill=5)                      # shine
    d.polygon([(30,54),(56,54),(57,56),(30,56)], fill=6)                      # sole
    d.polygon([(8,48),(14,48),(13,54),(10,56)], fill=6, outline=1)            # the stump where the heel was
    d.polygon([(36,8),(44,8),(42,26),(40,26)], fill=4, outline=1)             # the heel itself, snapped clean off
    d.line([(36,8),(44,8)], fill=6, width=2)
    for x, y in ((30,14),(48,16),(33,22)): d.line([(x,y),(x+3,y-2)], fill=8)  # snap!
    return im, P
def postcard():
    P = [PAPER, INK, (234,226,210), SHADOW, (236,170,150), (214,130,116), (250,214,170), (150,170,214), (243,237,225), (120,90,110),
         (228,71,47), (90,120,90), (255,240,220), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(7,54),(59,50),(60,56),(8,60)], fill=3)
    d.polygon([(4,12),(58,8),(60,48),(6,52)], fill=8, outline=1)              # the card
    d.polygon([(7,15),(55,11),(56,45),(9,49)], fill=7)                        # sky
    d.polygon([(8,34),(20,18),(27,26),(36,14),(52,34)], fill=12, outline=9)   # a mountain with two peaks, snow on both
    d.polygon([(8,34),(52,32),(56,34),(8,36)], fill=9)
    d.rectangle((10,32,22,48), fill=4, outline=1); d.rectangle((22,28,36,48), fill=5, outline=1); d.rectangle((36,34,54,46), fill=4, outline=1)   # pink stone buildings
    for x in (13, 18, 25, 31, 40, 46): d.chord((x,38,x+3,46), 180, 360, fill=9); d.rectangle((x,42,x+3,46), fill=9)   # arches
    d.rectangle((48,12,54,18), fill=10, outline=1)                            # stamp
    d.line([(12,50),(30,49)], fill=11)
    return im, P
def sammy():
    """Sammy, 4D: ice skater, Anna's close friend. Oversized mint hoodie, messy bun, earbuds, skates over one shoulder, easy grin."""
    P = [(150,186,214),(31,26,23),(232,184,150),(204,150,120),(110,60,44),(150,90,60),(120,206,186),(86,170,152),
         (243,237,225),(228,71,47),(200,224,240),(170,170,180),(242,182,50),(60,56,60),(214,120,120),(120,160,196)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(6, 64, 12): d.line([(0, y), (63, y - 4)], fill=15)         # ice, scratched by blades
    d.line([(4,10),(14,4)], fill=10); d.line([(50,40),(62,34)], fill=10)
    d.polygon([(0,63),(3,49),(18,41),(46,41),(61,49),(63,63)], fill=6, outline=1)   # huge hoodie
    d.polygon([(18,41),(24,52),(40,52),(46,41),(40,46),(24,46)], fill=7, outline=1)  # hood, down
    d.line([(28,52),(27,62)], fill=8, width=1); d.line([(36,52),(37,62)], fill=8, width=1)   # drawstrings
    d.rectangle((27,36,37,45), fill=3, outline=1)                             # neck
    d.ellipse((24,0,42,13), fill=4, outline=1)                                # messy bun
    d.line([(22,3),(26,6)], fill=1); d.line([(43,2),(40,6)], fill=1); d.line([(33,0),(33,3)], fill=5)   # loose strands
    d.rounded_rectangle((15,8,49,26), 9, fill=4, outline=1, width=2)          # hair
    d.polygon([(18,16),(46,16),(46,31),(40,39),(32,42),(24,39),(18,31)], fill=2, outline=1)   # face
    d.polygon([(18,13),(32,10),(46,13),(46,20),(38,15),(28,17),(18,22)], fill=4)   # hairline
    d.line([(18,22),(17,32)], fill=5, width=2); d.line([(46,20),(47,31)], fill=5, width=2)     # strands by her face
    d.rectangle((14,23,17,29), fill=2, outline=1); d.rectangle((47,23,50,29), fill=2, outline=1)
    d.rectangle((14,25,16,28), fill=8); d.rectangle((48,25,50,28), fill=8)    # earbuds
    d.line([(22,21),(29,20)], fill=1, width=2); d.line([(35,20),(42,21)], fill=1, width=2)       # relaxed brows
    d.rectangle((23,24,28,27), fill=8, outline=1); d.rectangle((25,25,27,27), fill=1)
    d.rectangle((36,24,41,27), fill=8, outline=1); d.rectangle((38,25,40,27), fill=1)
    d.line([(32,26),(31,31),(33,31)], fill=3)                                 # nose
    d.point((22,30), fill=14); d.point((24,31), fill=14); d.point((40,31), fill=14); d.point((42,30), fill=14)   # cold cheeks
    d.arc((25,28,40,38), 20, 160, fill=1, width=1); d.line([(39,33),(41,31)], fill=1)             # lopsided grin
    d.line([(48,42),(56,63)], fill=8, width=2)                                # laces over her shoulder
    d.polygon([(50,46),(62,46),(62,58),(54,58),(50,54)], fill=8, outline=1)   # a skate, hanging
    d.line([(51,61),(63,61)], fill=11, width=2); d.line([(54,58),(54,61)], fill=11); d.line([(61,58),(61,61)], fill=11)
    d.line([(52,49),(60,49)], fill=13); d.line([(52,52),(60,52)], fill=13)
    return im, P
def ataman():
    """The Ice Ataman: a huge rat in a tall fur papakha with a red top, frost in his whiskers, sheepskin coat, an ice auger on his shoulder."""
    P = [(96,130,166),(31,26,23),(150,144,146),(118,112,116),(70,50,40),(96,70,54),(196,44,48),(226,150,160),
         (243,237,225),(242,182,50),(200,224,240),(150,150,160),(124,92,66),(60,84,120),(170,196,220),(44,34,30)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for y in range(4, 64, 10): d.line([(0, y), (63, y + 3)], fill=13)         # blowing snow
    for x, y in ((6,30),(58,12),(52,38),(10,8),(60,54)): d.point((x, y), fill=8); d.point((x+1, y), fill=8)
    d.polygon([(0,63),(3,48),(18,42),(46,42),(61,48),(63,63)], fill=12, outline=1)   # sheepskin coat
    d.polygon([(18,42),(26,63),(38,63),(46,42),(40,48),(24,48)], fill=8, outline=1)  # fleece collar
    for x in range(22, 44, 4): d.point((x, 52), fill=14); d.point((x+2, 57), fill=14)
    d.rectangle((0,56,10,63), fill=9, outline=1)                              # a gold shoulder cord
    d.polygon([(4,22),(9,10),(18,18)], fill=7, outline=1); d.polygon([(60,22),(55,10),(46,18)], fill=7, outline=1)   # ears
    d.ellipse((10,16,54,50), fill=2, outline=1, width=2)                      # head
    d.ellipse((22,34,46,52), fill=3, outline=1)                               # snout
    d.ellipse((30,45,38,51), fill=7, outline=1)
    d.rounded_rectangle((9,3,55,22), 5, fill=4, outline=1, width=2)           # papakha: tall fur hat
    for x in range(12, 54, 5): d.line([(x,8),(x+2,18)], fill=5)               # fur
    d.rectangle((13,1,51,5), fill=6, outline=1)                               # red cloth top
    d.line([(32,1),(32,5)], fill=9); d.line([(22,1),(22,5)], fill=9); d.line([(42,1),(42,5)], fill=9)
    d.line([(14,25),(27,30)], fill=1, width=3); d.line([(50,25),(37,30)], fill=1, width=3)   # scowl
    d.rectangle((18,30,26,33), fill=10, outline=1); d.rectangle((22,31,24,33), fill=1)
    d.rectangle((38,30,46,33), fill=10, outline=1); d.rectangle((40,31,42,33), fill=1)
    d.line([(44,24),(48,38)], fill=6)                                         # an old scar
    d.polygon([(22,42),(4,40),(2,46),(20,46)], fill=8, outline=1); d.polygon([(46,42),(60,40),(62,46),(48,46)], fill=8, outline=1)   # frozen moustache
    for x in (6, 12, 54, 58): d.line([(x,46),(x,50)], fill=10)                # icicles on it
    d.rectangle((28,51,31,55), fill=8, outline=1); d.rectangle((33,51,36,55), fill=8, outline=1)
    d.line([(52,63),(62,24)], fill=11, width=3); d.line([(52,63),(62,24)], fill=1)             # the auger over his shoulder
    for i in range(4): d.line([(56-i*1,50-i*7),(62-i*1,47-i*7)], fill=14, width=2)
    return im, P
def bracelet():
    P = [PAPER, INK, (234,226,210), SHADOW, (228,71,47), (42,140,130), (242,182,50), (243,237,225), (120,90,110), (150,170,214),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((12,44,54,56), fill=3)
    d.ellipse((10,14,54,50), outline=1, width=6)                              # the braided band
    for i in range(0, 360, 20):
        d.arc((10,14,54,50), i, i + 10, fill=(4, 5, 6)[(i // 20) % 3], width=4)
    d.rectangle((26,10,38,20), fill=7, outline=1)                             # a little bead: half a heart
    d.polygon([(29,13),(32,12),(32,18)], fill=4); d.line([(32,12),(32,18)], fill=1)
    d.line([(52,40),(60,48)], fill=1, width=2); d.line([(54,38),(61,42)], fill=1, width=2)   # the loose ends of the knot
    return im, P
def earbud():
    P = [PAPER, INK, (234,226,210), SHADOW, (243,237,225), (200,204,214), (150,154,166), (228,71,47), (60,56,60), (42,140,130),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((14,46,50,56), fill=3)
    d.ellipse((16,10,44,38), fill=4, outline=1, width=2)                      # the bud
    d.ellipse((22,16,34,28), fill=5); d.ellipse((25,19,31,25), fill=8)
    d.polygon([(30,34),(40,30),(46,52),(38,54)], fill=4, outline=1)           # the stem
    d.line([(40,50),(44,49)], fill=6)
    d.text((48,8), "L", fill=7)
    for i, r in enumerate((6, 10)): d.arc((2-r,18-r,14+r,30+r), 150, 210, fill=9, width=1)     # still playing something
    return im, P
def guards():
    P = [PAPER, INK, (234,226,210), SHADOW, (240,120,150), (206,84,120), (243,237,225), (150,154,166), (242,182,50), (0,0,0),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(6,50),(58,42),(60,48),(8,56)], fill=3)
    for oy in (0, 16):
        d.polygon([(6,22+oy),(52,14+oy),(58,18+oy),(58,24+oy),(8,32+oy),(4,28+oy)], fill=4, outline=1)    # two pink blade guards
        d.line([(8,29+oy),(56,21+oy)], fill=5, width=2)
        for x in range(14, 50, 9): d.rectangle((x,20+oy-(x-14)//6,x+3,23+oy-(x-14)//6), fill=6, outline=1)   # drain slots
    d.ellipse((48,6,56,14), fill=8, outline=1)                                # a star sticker
    return im, P
def medal():
    P = [PAPER, INK, (234,226,210), SHADOW, (200,204,214), (150,154,166), (60,90,190), (243,237,225), (228,71,47), (120,124,136),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((16,50,50,60), fill=3)
    d.polygon([(18,2),(30,2),(36,26),(26,28)], fill=6, outline=1); d.polygon([(46,2),(34,2),(28,26),(38,28)], fill=8, outline=1)   # ribbon
    d.ellipse((14,22,50,58), fill=4, outline=1, width=2); d.ellipse((19,27,45,53), outline=5, width=1)   # silver
    d.text((28,32), "2", fill=1)
    d.line([(24,48),(40,48)], fill=9); d.line([(27,51),(37,51)], fill=9)
    d.line([(18,30),(22,26)], fill=7, width=2)                                # shine
    return im, P
def scrunchie():
    P = [PAPER, INK, (234,226,210), SHADOW, (150,110,200), (116,80,170), (190,160,230), (243,237,225), (110,60,44), (242,182,50),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((10,46,54,58), fill=3)
    import math
    pts = [(32 + math.cos(a / 16 * 6.283) * (22 + (3 if a % 2 else -2)), 30 + math.sin(a / 16 * 6.283) * (18 + (3 if a % 2 else -2))) for a in range(16)]
    d.polygon(pts, fill=4, outline=1)                                         # ruffled velvet ring
    d.ellipse((23,23,41,37), fill=0, outline=1)
    for a in range(0, 16, 2): d.line([pts[a], (32 + (pts[a][0]-32) * 0.55, 30 + (pts[a][1]-30) * 0.55)], fill=5)   # gathers
    d.arc((14,14,50,46), 200, 260, fill=6, width=2)
    d.line([(36,36),(46,44),(52,42)], fill=8); d.line([(30,38),(26,48)], fill=8)                # a few hairs still in it
    for x, y in ((50,10),(56,16)): d.line([(x-2,y),(x+2,y)], fill=9); d.line([(x,y-2),(x,y+2)], fill=9)   # lucky sparkles
    return im, P
def anna():
    """Anna: Toffee's person. Brown hair with bangs, calm half-smile, oversized dark jacket, headphones round her neck, her camera on its strap. Pink stone arches behind her."""
    P = [(236,170,150),(31,26,23),(236,190,160),(208,156,128),(96,58,40),(132,84,56),(44,44,56),(70,70,86),
         (243,237,225),(228,71,47),(242,182,50),(206,128,112),(250,214,170),(42,140,130),(226,140,140),(120,120,134)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    d.rectangle((0,0,63,63), fill=12)                                        # warm sky
    for x0 in (-6, 22, 50):                                                  # arches of pink tuff
        d.rectangle((x0,10,x0+20,63), fill=0, outline=11); d.pieslice((x0+3,14,x0+17,40), 180, 360, fill=12, outline=11); d.rectangle((x0+3,27,x0+17,63), fill=12)
        d.line([(x0,10),(x0+20,10)], fill=11, width=2)
    d.polygon([(0,63),(2,50),(16,42),(48,42),(62,50),(63,63)], fill=6, outline=1)    # oversized jacket
    d.polygon([(16,42),(26,56),(32,48),(38,56),(48,42),(40,46),(24,46)], fill=7, outline=1)   # collar
    d.rectangle((30,50,34,63), fill=8)                                        # white tee
    d.arc((16,36,48,56), 10, 170, fill=15, width=3)                           # headphones round her neck
    d.rectangle((13,42,19,52), fill=9, outline=1); d.rectangle((45,42,51,52), fill=9, outline=1)
    d.rectangle((27,36,37,45), fill=3, outline=1)                             # neck
    d.rounded_rectangle((14,3,50,40), 10, fill=4, outline=1, width=2)         # hair, to the shoulders
    d.polygon([(19,14),(45,14),(45,31),(40,39),(32,42),(24,39),(19,31)], fill=2, outline=1)   # face
    d.rectangle((18,8,46,19), fill=4); d.line([(18,19),(46,19)], fill=1)      # bangs, cut straight
    for x in range(21, 46, 4): d.line([(x,13),(x,19)], fill=5)
    d.line([(18,19),(17,36)], fill=5, width=2); d.line([(46,19),(47,36)], fill=5, width=2)
    d.line([(23,22),(29,22)], fill=1); d.line([(35,22),(41,22)], fill=1)      # level brows
    d.rectangle((23,24,28,27), fill=8, outline=1); d.rectangle((25,25,27,27), fill=4)
    d.rectangle((36,24,41,27), fill=8, outline=1); d.rectangle((38,25,40,27), fill=4)
    d.line([(32,26),(31,31),(33,31)], fill=3)                                 # nose
    d.point((22,31), fill=14); d.point((23,31), fill=14); d.point((41,31), fill=14); d.point((42,31), fill=14)
    d.arc((27,29,38,37), 25, 155, fill=1, width=1)                            # a calm half-smile
    d.line([(20,45),(38,56)], fill=5, width=2)                                # camera strap
    d.rectangle((34,54,55,63), fill=15, outline=1); d.rectangle((37,51,43,54), fill=1)   # her camera
    d.ellipse((40,55,50,63), fill=1, outline=8); d.point((44,58), fill=8)
    return im, P
def chairman():
    """The Rat Committee Chairman: an old grey rat with huge black eyebrows, a grey suit heavy with medals, a red sash and a karakul hat. Cold blue fire behind him."""
    P = [(24,30,52),(31,26,23),(150,144,146),(118,112,116),(96,98,108),(70,72,84),(196,44,48),(226,150,160),
         (243,237,225),(242,182,50),(90,170,230),(160,214,250),(40,40,48),(60,90,150),(200,200,210),(20,20,24)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im)
    for x in range(0, 64, 9): d.polygon([(x,63),(x+4,20+(x*7)%17),(x+9,63)], fill=13)       # cold flames
    for x in range(4, 64, 11): d.polygon([(x,63),(x+3,34+(x*5)%13),(x+7,63)], fill=10)
    d.polygon([(0,63),(3,48),(18,42),(46,42),(61,48),(63,63)], fill=4, outline=1)   # grey suit
    d.polygon([(18,42),(27,63),(37,63),(46,42),(38,48),(26,48)], fill=8, outline=1) # shirt
    d.polygon([(30,48),(34,48),(35,63),(29,63)], fill=6, outline=1)                 # tie
    d.polygon([(8,44),(16,42),(40,63),(30,63)], fill=6, outline=1)                  # sash
    for i, (x, y) in enumerate(((44,50),(50,51),(56,53),(46,57),(52,58))):         # medals, far too many
        d.rectangle((x,y,x+3,y+2), fill=6 if i % 2 else 13); d.ellipse((x,y+2,x+4,y+6), fill=9, outline=1)
    d.polygon([(14,10),(18,2),(46,2),(50,10),(50,16),(14,16)], fill=12, outline=1)   # karakul hat
    for x in range(18, 48, 4): d.point((x,6), fill=5); d.point((x+2,10), fill=5)
    d.rectangle((30,8,34,12), fill=6, outline=9)
    d.ellipse((6,12,20,26), fill=7, outline=1); d.ellipse((44,12,58,26), fill=7, outline=1)   # ears
    d.polygon([(16,16),(48,16),(50,30),(42,40),(32,44),(22,40),(14,30)], fill=2, outline=1)  # face
    d.polygon([(24,34),(40,34),(38,42),(32,45),(26,42)], fill=14, outline=1)                 # muzzle
    d.ellipse((29,34,35,38), fill=7, outline=1)
    d.rectangle((17,19,30,23), fill=15); d.rectangle((34,19,47,23), fill=15)                 # the eyebrows
    d.line([(17,23),(15,25)], fill=15, width=2); d.line([(47,23),(49,25)], fill=15, width=2)
    d.rectangle((22,25,27,28), fill=8, outline=1); d.point((25,27), fill=1)
    d.rectangle((37,25,42,28), fill=8, outline=1); d.point((39,27), fill=1)
    d.line([(26,41),(38,41)], fill=1); d.rectangle((30,42,31,44), fill=8); d.rectangle((33,42,34,44), fill=8)   # mouth, two teeth
    d.line([(20,36),(8,34)], fill=8); d.line([(20,38),(8,40)], fill=8); d.line([(44,36),(56,34)], fill=8); d.line([(44,38),(56,40)], fill=8)
    d.rectangle((0,30,3,46), fill=5, outline=1); d.rectangle((-2,24,7,31), fill=5, outline=1)   # a gavel, held up
    return im, P
def chapman():
    P = [PAPER, INK, (234,226,210), SHADOW, (110,66,44), (150,96,62), (214,170,70), (243,237,225), (70,40,28), (228,71,47),
         (190,186,180), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(12,54),(50,58),(56,52),(18,48)], fill=3)
    d.polygon([(14,20),(40,16),(44,50),(18,54)], fill=4, outline=1)           # the pack
    d.polygon([(40,16),(48,19),(52,52),(44,50)], fill=8, outline=1)
    d.polygon([(14,20),(40,16),(41,24),(15,28)], fill=6, outline=1)           # gold band
    tiny_text(d, 16, 32, "CHAPMAN", 6)
    d.ellipse((22,40,34,48), fill=5, outline=6)                               # a little crest
    d.polygon([(18,20),(22,6),(26,6),(23,20)], fill=4, outline=1)             # four left, one pulled up
    d.rectangle((22,6,26,9), fill=6)
    d.polygon([(26,19),(29,9),(33,9),(31,18)], fill=4, outline=1); d.rectangle((29,9,33,11), fill=6)
    d.polygon([(33,18),(35,11),(39,11),(38,17)], fill=4, outline=1); d.rectangle((35,11,39,13), fill=6)
    d.line([(24,4),(26,0)], fill=10); d.line([(27,3),(30,0)], fill=10)        # smells of chocolate
    return im, P
def duck():
    P = [PAPER, INK, (234,226,210), SHADOW, (246,204,60), (222,170,40), (236,120,40), (243,237,225), (250,230,130), (120,190,220),
         (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((8,48,56,60), fill=3)
    d.ellipse((8,28,52,56), fill=4, outline=1)                                # body
    d.polygon([(44,36),(58,28),(54,44)], fill=4, outline=1)                   # tail
    d.arc((16,34,40,52), 20, 150, fill=5, width=2)                            # wing
    d.ellipse((12,8,38,32), fill=4, outline=1)                                # head
    d.polygon([(4,20),(15,17),(15,25),(5,26)], fill=6, outline=1)             # beak
    d.rectangle((19,15,23,19), fill=1); d.point((20,16), fill=7)
    d.line([(17,12),(25,13)], fill=1, width=2)                                # a very serious brow
    d.arc((16,10,34,22), 200, 260, fill=8, width=2)
    for x, y in ((50,10),(57,16),(54,22)): d.arc((x-3,y-3,x+3,y+3), 0, 360, fill=9)   # bubbles
    return im, P
def elorea():
    """Elorea "Water": a frosted white capsule of a bottle with a heavy black wooden cap."""
    P = [PAPER, INK, (234,226,210), SHADOW, (238,240,240), (214,220,224), (190,198,204), (34,32,34), (70,66,66), (255,255,255),
         (160,170,178), (242,182,50), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.ellipse((12,55,52,62), fill=3)                                          # shadow
    d.rectangle((28,15,36,22), fill=6, outline=1)                             # a short neck
    d.ellipse((14,20,50,56), fill=4, outline=1)                               # a dome on top...
    d.rectangle((14,38,50,58), fill=4, outline=1); d.rectangle((15,38,49,44), fill=4)   # ...straight sides, flat base
    d.rectangle((42,30,47,57), fill=5); d.line([(45,32),(45,57)], fill=6)     # frosted glass turning away from the light
    d.line([(18,32),(18,53)], fill=9, width=2)                                # a highlight down the left
    d.pieslice((20,-6,44,16), 0, 180, fill=7, outline=1); d.rectangle((20,1,44,5), fill=7, outline=1); d.rectangle((21,2,43,5), fill=7)   # black wooden cap: flat top, round below
    d.line([(26,2),(27,10)], fill=8); d.line([(32,2),(32,12)], fill=8); d.line([(38,2),(37,10)], fill=8)   # wood grain
    tiny_text(d, 23, 34, "WATER", 1)
    tiny_text(d, 21, 47, "ELOREA", 1)
    return im, P
def miyagi():
    """Miyagi, "Old Days": a black record half out of a plain card sleeve, white typewriter label."""
    P = [PAPER, INK, (234,226,210), SHADOW, (28,28,30), (60,60,64), (232,232,228), (200,198,190), (120,114,104), (176,170,156),
         (90,88,92), (0,0,0), (0,0,0), (0,0,0), (0,0,0), (0,0,0)]
    im = Image.new('P', (64, 64), 0); d = ImageDraw.Draw(im); paper(d)
    d.polygon([(2,60),(40,60),(62,54),(24,54)], fill=3)                       # shadow
    d.ellipse((26,8,64,46), fill=4, outline=1)                                # the record, sliding out to the right
    for r in (16, 13, 10): d.arc((45-r,27-r,45+r,27+r), 300, 80, fill=5)      # grooves catching the light
    d.ellipse((39,21,51,33), fill=6, outline=1); d.point((45,27), fill=1)     # white label, spindle hole
    d.rectangle((2,8,40,56), fill=9, outline=1)                               # the sleeve, plain card
    d.rectangle((4,10,38,54), fill=7)
    d.line([(2,8),(8,14)], fill=8); d.line([(40,56),(34,50)], fill=8)         # soft, worn corners
    d.rectangle((5,14,38,46), fill=6, outline=10)                             # the label, printed on the front
    tiny_text(d, 10, 18, "MIYAGI", 1)
    d.ellipse((19,26,23,30), fill=1)
    tiny_text(d, 9, 36, "OLD DAYS", 1)
    return im, P
ART = (("whistle", whistle), ("photo", photo), ("ribbon", ribbon), ("studbook", studbook),
       ("lighter", lighter), ("thermos", thermos), ("logbook", logbook), ("glasses", glasses), ("ticket", ticket),
       ("greencard", greencard), ("notary", notary), ("pen", pen), ("heel", heel), ("postcard", postcard),
       ("bracelet", bracelet), ("earbud", earbud), ("guards", guards), ("medal", medal), ("scrunchie", scrunchie),
       ("chapman", chapman), ("duck", duck), ("elorea", elorea), ("miyagi", miyagi))
out = ["/* Generated by tools/make_assets.py. Do not edit by hand. */",
       f"#define FONT_COUNT {len(chars)}", f"#define FONT_ASCII 95",
       "static const unsigned short font_extra[] = {" + ",".join(str(ord(c)) for c in EXTRA) + "};",
       "static const unsigned char font_w[] = {" + ",".join(map(str, widths)) + "};",
       "static const unsigned char font_bits[4096] = {" + ",".join(map(str, bits)) + "};"]
for name, fn in (("lupe", lupe), ("momo", momo), ("greg", greg), ("foreman", foreman), ("mercedes", mercedes), ("chief", chief), ("sammy", sammy), ("ataman", ataman), ("anna", anna), ("chairman", chairman)):
    im, P = fn()
    out.append(f"static const unsigned char pal_{name}[48] = {{" + ",".join(str(v) for c in P for v in c) + "};")
    out.append(f"static const unsigned char pix_{name}[4096] = {{" + ",".join(map(str, im.tobytes())) + "};")
    rgb = Image.new('RGB', (64, 64)); rgb.putdata([P[i] for i in im.tobytes()])
    rgb.resize((256, 256), Image.NEAREST).save(os.path.join(here, f"preview_{name}.png"))
# lost things, in the same order as the LOST_ enum in ug.h
out.append(f"#define ART_COUNT {len(ART)}")
pals, pixs = [], []
for name, fn in ART:
    im, P = fn(); pals.append("{" + ",".join(str(v) for c in P for v in c) + "}"); pixs.append("{" + ",".join(map(str, im.tobytes())) + "}")
    rgb = Image.new('RGB', (64, 64)); rgb.putdata([P[i] for i in im.tobytes()])
    rgb.resize((256, 256), Image.NEAREST).save(os.path.join(here, f"preview_thing_{name}.png"))
out.append("static const unsigned char art_pal[ART_COUNT][48] = {" + ",".join(pals) + "};")
out.append("static const unsigned char art_pix[ART_COUNT][4096] = {" + ",".join(pixs) + "};")
open(os.path.join(here, '..', 'src', 'assets.h'), 'w').write("\n".join(out) + "\n")
print("wrote src/assets.h:", len(chars), "glyphs")
