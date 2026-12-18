#!/usr/bin/env python3
"""Writes docs/SCRIPT.md: every line of text in the game, in the order a player meets it.

The text itself lives in the C files (src/run.c, src/game.c, src/things.c). This tool only reads them.
To change a line: edit the string in the C file (find it by its id, e.g. L_A2.1 = array L_A2, first line),
then run `python3 tools/make_script.py` again so docs/SCRIPT.md matches. Never edit SCRIPT.md by hand.
"""
import re, os, datetime
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
def src(n): return open(os.path.join(ROOT, 'src', n), encoding='utf-8').read()
RUN, GAME, THINGS = src('run.c'), src('game.c'), src('things.c')
WHO = {0: '', 1: 'Lupe', 2: 'Momo', 3: 'Greg', 4: 'The Foreman', 5: 'Mercedes', 6: 'The Chief Inspector', 7: 'Sammy', 8: 'The Ice Ataman', 9: 'Anna', 10: 'The Chairman'}
STR = r'"((?:[^"\\]|\\.)*)"'
def unesc(s): return s.replace('\\"', '"').replace('\\\\', '\\')
def cat(s): return unesc(''.join(re.findall(STR, s)))          # adjacent C string literals join up
ARR = {}
for text in (RUN, GAME):
    for m in re.finditer(r'static const Line (\w+)\[\] = \{(.*?)\};', text, re.S):
        ARR[m.group(1)] = [(int(w), unesc(t)) for w, t in re.findall(r'\{\s*(\d+)\s*,\s*' + STR + r'\s*\}', m.group(2))]
used = set()
def block(name):
    used.add(name); out = []
    for i, (w, t) in enumerate(ARR[name], 1):
        out.append(f'| `{name}.{i}` | {WHO[w] or "*narrator*"} | {t} |')
    return ['| id | who | line |', '|---|---|---|'] + out + ['']
def things():
    out = {}
    for m in re.finditer(r'\n\s*\[(LOST_\w+)\]\s*=\s*\{(.*?)LAYER_\w+\s*\}', THINGS, re.S):
        lits = re.findall(STR, m.group(2))
        out[m.group(1)] = dict(name=unesc(lits[0]), pickup=unesc(lits[1]), owner=unesc(lits[2]), found=unesc(lits[3]), desc=unesc(''.join(lits[4:])))
    return out
TH = things()
def thing(lost, ret):
    t = TH[lost]
    return [f'#### {t["name"]}', '', f'- Popup when found (`{lost}`, pickup): {t["pickup"]}!',
            f'- Shelf card (`{lost}.desc`), belongs to {t["owner"]}, found in {t["found"]}: {t["desc"]}', '', f'Handing it back in the flat ({ret}):', ''] + block(ret)
# ---- the order of play ----
PLAN = [
 ('Before the first dig', [('note', 'Intro cards (game.c `intro[]`), shown once on a new save:'), ('intro',)]),
 ('Layer 1: the Cellar (floors 1-3, Momo on 4)', [
   ('note', 'Lupe is met in the smoke-break room. One talk per dig, in this order; after the fourth she only has the rest line.'),
   ('L', 'L_S1', 'First smoke break'), ('L', 'L_FIRST_VISIT', 'Back in the flat after meeting her (once)'), ('L', 'L_S2', 'Second smoke break'), ('L', 'L_S3', 'Third'), ('L', 'L_S4', 'Fourth'), ('L', 'L_REST', 'Every smoke break after that'),
   ('L', 'L_MOMO_IN', 'Floor 4: Momo, before the fight'), ('L', 'L_MOMO_OUT', 'Momo beaten'), ('L', 'L_AFTER_MOMO', 'Back in the flat after Momo (once)'),
   ('T', 'LOST_WHISTLE', 'L_WHISTLE'), ('T', 'LOST_PHOTO', 'L_PHOTO'), ('T', 'LOST_RIBBON', 'L_RIBBON'), ('T', 'LOST_STUDBOOK', 'L_STUD')]),
 ('Layer 2: the Old Pipes (floors 5-7, the Rat Foreman on 8)', [
   ('L', 'L_G1', 'First talk at his desk'), ('L', 'L_GREG_VISIT', 'Back in the flat after meeting him (once)'), ('L', 'L_G2', 'Second'), ('L', 'L_G3', 'Third'), ('L', 'L_G4', 'Fourth'), ('L', 'L_GREST', 'After that'),
   ('L', 'L_FORE_IN', 'Floor 8: the Foreman, before the fight'), ('L', 'L_FORE_OUT', 'Foreman beaten'), ('L', 'L_AFTER_FOREMAN', 'Back in the flat (once)'),
   ('T', 'LOST_LIGHTER', 'L_LIGHTER'), ('T', 'LOST_THERMOS', 'L_THERMOS'), ('T', 'LOST_LOGBOOK', 'L_LOGBOOK'), ('T', 'LOST_GLASSES', 'L_GLASSES'), ('T', 'LOST_TICKET', 'L_TICKET')]),
 ('Layer 3: the Metro (floors 9-11, the Chief Inspector on 12)', [
   ('L', 'L_M1', 'First talk on her bench'), ('L', 'L_MERC_VISIT', 'Back in the flat after meeting her (once)'), ('L', 'L_M2', 'Second'), ('L', 'L_M3', 'Third'), ('L', 'L_M4', 'Fourth'), ('L', 'L_MREST', 'After that'),
   ('L', 'L_CHIEF_IN', 'Floor 12: the Chief Inspector, before the fight'), ('L', 'L_CHIEF_OUT', 'Chief beaten'), ('L', 'L_AFTER_CHIEF', 'Back in the flat (once)'),
   ('T', 'LOST_GREENCARD', 'L_GREENCARD'), ('T', 'LOST_NOTARY', 'L_NOTARY'), ('T', 'LOST_PEN', 'L_PEN'), ('T', 'LOST_HEEL', 'L_HEEL'), ('T', 'LOST_POSTCARD', 'L_POSTCARD')]),
 ('Layer 4: the Frozen Spring (floors 13-15, the Ice Ataman on 16)', [
   ('L', 'L_Y1', 'First talk at the rink'), ('L', 'L_SAMMY_VISIT', 'Back in the flat after meeting her (once)'), ('L', 'L_Y2', 'Second'), ('L', 'L_Y3', 'Third'), ('L', 'L_Y4', 'Fourth'), ('L', 'L_YREST', 'After that'),
   ('L', 'L_ATA_IN', 'Floor 16: the Ice Ataman, before the fight'), ('L', 'L_ATA_OUT', 'Ataman beaten'), ('L', 'L_AFTER_ATAMAN', 'Back in the flat (once)'),
   ('T', 'LOST_BRACELET', 'L_BRACELET'), ('T', 'LOST_EARBUD', 'L_EARBUD'), ('T', 'LOST_GUARDS', 'L_GUARDS'), ('T', 'LOST_MEDAL', 'L_MEDAL'), ('T', 'LOST_SCRUNCHIE', 'L_SCRUNCHIE')]),
 ('Layer 5: the Deep Garden (floors 17-19, the Chairman on 20)', [
   ('L', 'L_A1', 'First talk, at her tripod'), ('L', 'L_ACARD', 'Straight after, if Toffee is carrying the green card (otherwise the next time they meet)'), ('L', 'L_A1_END', 'End of the first talk'),
   ('L', 'L_A2', 'Second'), ('L', 'L_A3', 'Third'), ('L', 'L_A4', 'Fourth'), ('L', 'L_AREST', 'After that'),
   ('L', 'L_CHAIR_IN', 'Floor 20: the Chairman, before the fight'), ('L', 'L_CHAIR_OUT', 'Chairman beaten; the ending follows'),
   ('ending',), ('L', 'L_AFTER_CHAIR', 'Back in the flat after the ending (once)'),
   ('note', 'Anna\'s things are handed back once she is home, so after the ending.'), ('T', 'LOST_CHAPMAN', 'L_CHAPMAN'), ('T', 'LOST_DUCK', 'L_DUCK')]),
]
out = ['# Toffee Underground: the script', '',
       f'Generated by `tools/make_script.py` on {datetime.date.today()}. Do not edit this file: change the line in the C source and run the tool again.',
       'Every line has an id. `L_A2.1` is the first line of the array `L_A2` (in `src/run.c` or `src/game.c`). Quote the id when asking for a change.',
       'Room on screen: a dialogue line gets 4 rows of about 45 characters with a portrait (about 53 without), so keep a line under roughly 170 characters. Shop descriptions fit about 33 characters. Card "Found in" text fits about 14.', '']
intro = re.search(r'static const char \*intro\[4\] = \{(.*?)\};', GAME, re.S)
for title, items in PLAN:
    out += [f'## {title}', '']
    for it in items:
        if it[0] == 'note': out += [it[1], '']
        elif it[0] == 'intro': out += [f'{i}. {unesc(t)}' for i, t in enumerate(re.findall(STR, intro.group(1)), 1)] + ['']
        elif it[0] == 'L': out += [f'### {it[2]} (`{it[1]}`)', ''] + block(it[1])
        elif it[0] == 'T': out += thing(it[1], it[2])
        elif it[0] == 'ending':
            out += ['### The ending (game.c, `end_caption` lines, the letter, the credits)', '']
            out += [f'- Caption: {unesc(t)}' for t in re.findall(r'end_caption\(' + STR, GAME)]
            lt = re.search(r'\*l1 = ' + STR + r', \*l2 = ' + STR + r', \*l3 = ' + STR, GAME)
            out += ['', f'The letter (Danny\'s own words, do not change without him): "{lt.group(1)}" + a drawn smile / "{lt.group(2)}" / "{lt.group(3)}"', '']
            cr = re.search(r'cr\[\] = \{(.*?)\};', GAME, re.S)
            out += ['Credits: ' + ' / '.join(unesc(t) for t in re.findall(STR, cr.group(1)) if t), '']
left = [n for n in ARR if n not in used]
if left:
    out += ['## Not placed yet', ''];
    for n in left: out += [f'### `{n}`', ''] + block(n)
# ---- everything else on screen ----
out += ['## Shops in the flat', '', 'Order per shop: header, greeting, already has it, too poor, bought, word for owned, footer, locked (game.c `shop_txt`). Then the goods: name, description.', '']
st = re.search(r'shop_txt\[5\]\[8\] = \{(.*?)\n\};|shop_txt\[5\]\[8\] = \{(.*?)\} \};', GAME, re.S)
if st:
    for row in re.findall(r'\{([^{}]*)\}', st.group(0)): out.append('- ' + ' | '.join(unesc(t) or '(none)' for t in re.findall(STR, row)))
out += ['', 'Goods:', '']
for m in re.finditer(r'\{ UP_\w+, \d+, \w+, ' + STR + ', ' + STR + r' \}', GAME): out.append(f'- {unesc(m.group(1))}: {unesc(m.group(2))}')
out += ['', '## Callouts during a dig (run.c)', '']
for t in sorted(set(re.findall(r'say\(' + STR, RUN))): out.append(f'- Banner: {unesc(t)}')
for t in sorted(set(re.findall(r'fx_popup(?:_at)?\([^"]*' + STR, RUN + GAME))): out.append(f'- Popup: {unesc(t)}')
pn = re.search(r'perk_name\[PERK_COUNT\] = \{(.*?)\}', RUN, re.S); pd = re.search(r'perk_desc\[PERK_COUNT\] = \{(.*?)\}', RUN, re.S)
if pn and pd:
    out += ['', '## Pocket items', '']
    out += [f'- {unesc(a)}: {unesc(b)}' for a, b in zip(re.findall(STR, pn.group(1)), re.findall(STR, pd.group(1)))]
dg = re.search(r'\*desc\[5\] = \{(.*?)\}', GAME, re.S)
if dg: out += ['', '## Dig menu', ''] + [f'- {unesc(t)}' for t in re.findall(STR, dg.group(1))]
open(os.path.join(ROOT, 'docs', 'SCRIPT.md'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
n = sum(len(v) for v in ARR.values())
print(f'wrote docs/SCRIPT.md: {len(ARR)} scenes, {n} dialogue lines, {len(TH)} lost things' + (f'; NOT PLACED: {left}' if left else ''))
