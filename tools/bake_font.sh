#!/bin/bash
# Bake data/font.ttf into data/font.bin (pre-rendered 16 and 32 px glyphs, zlib-packed) for the launcher.
# Run after tools/make_font.py. Needs SDL2 + SDL2_ttf (desktop) and python3. Checks that strings drawn from
# the baked glyphs match SDL_ttf pixel for pixel, using every string in src/ui.c plus samples.
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d)
cc -O2 tools/bake_font.c -o "$T/bake" $(sdl2-config --cflags --libs) -lSDL2_ttf
python3 - "$T" <<'P'
import re, sys
from fontTools.ttLib import TTFont
t = sys.argv[1]
cps = sorted(TTFont('data/font.ttf').getBestCmap())
open(t + '/cps.txt', 'w').write('\n'.join(map(str, cps)) + '\n')
s = open('src/ui.c', encoding='utf8').read()
lits = [l for l in set(re.findall(r'"((?:[^"\\\n]|\\.)*)"', s)) if l.strip() and '%' not in l and '\\' not in l and '◀' not in l and '▶' not in l]
lits += ['The quick brown fox jumps over the lazy dog 0123456789', 'find office flow', 'I hope you had fun with this game 🙂',
         ''.join(chr(c) for c in cps if c < 0x3000 and chr(c) not in '◀▶'), ''.join(chr(c) for c in cps if c >= 0x3000)]
open(t + '/tests.txt', 'w', encoding='utf8').write('\n'.join(lits) + '\n')
P
"$T/bake" data/font.ttf "$T/cps.txt" "$T/font.raw" "$T/tests.txt"
python3 - "$T/font.raw" data/font.bin <<'P'
import sys, zlib, struct
raw = open(sys.argv[1], 'rb').read()
open(sys.argv[2], 'wb').write(b'LFZ1' + struct.pack('<I', len(raw)) + zlib.compress(raw, 9))
print('data/font.bin', 8 + len(zlib.compress(raw, 9)), 'bytes')
P
rm -rf "$T"
