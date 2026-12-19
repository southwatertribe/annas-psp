"""Build a fake memory stick for desktop testing: python3 tools/make_test_stick.py ms0
(needs: pip3 install pillow pycdlib)
Makes: sample games (PBP + ISO + CSO),
sample photos and letters. Sample content only, never copied to the real stick."""
import os, struct, sys, io, zlib, shutil
from PIL import Image, ImageDraw
import pycdlib

root = sys.argv[1]
def mk(p): os.makedirs(p, exist_ok=True); return p

def sfo(fields):
    keys, data, entries = b'', b'', []
    for k, v in fields.items():
        if isinstance(v, int): raw, fmt, ln, mx = struct.pack('<I', v), 0x0404, 4, 4
        else:
            raw = v.encode() + b'\0'; fmt = 0x0204; ln = len(raw); mx = (ln + 3) // 4 * 4; raw = raw.ljust(mx, b'\0')
        entries.append((len(keys), fmt, ln, mx, len(data))); keys += k.encode() + b'\0'; data += raw
    kt = 20 + 16 * len(entries); keys = keys.ljust((len(keys) + 3) // 4 * 4, b'\0'); dt = kt + len(keys)
    out = b'\0PSF' + struct.pack('<IIII', 0x101, kt, dt, len(entries))
    for e in entries: out += struct.pack('<HHIII', *e)
    return out + keys + data

def icon(title, col):
    im = Image.new('RGB', (144, 80), col); d = ImageDraw.Draw(im)
    d.ellipse((90, 10, 130, 50), fill=(243, 237, 225)); d.rectangle((0, 60, 144, 80), fill=(28, 27, 34))
    d.text((8, 64), title[:20], fill=(243, 237, 225))
    b = io.BytesIO(); im.save(b, 'PNG'); return b.getvalue()

def pbp(path, title, cat, col):
    s = sfo({'CATEGORY': cat, 'TITLE': title}); ic = icon(title, col)
    hdr = 40; offs = [hdr, hdr + len(s)] + [hdr + len(s) + len(ic)] * 6
    mk(os.path.dirname(path))
    with open(path, 'wb') as f: f.write(b'\0PBP' + struct.pack('<I', 0x10000) + struct.pack('<8I', *offs) + s + ic)

def iso(path, title, col):
    iso = pycdlib.PyCdlib(); iso.new(interchange_level=3)
    iso.add_directory('/PSP_GAME')
    s = sfo({'CATEGORY': 'UG', 'TITLE': title, 'DISC_ID': 'ULUS00000'})
    iso.add_fp(io.BytesIO(s), len(s), '/PSP_GAME/PARAM.SFO;1')
    ic = icon(title, col); iso.add_fp(io.BytesIO(ic), len(ic), '/PSP_GAME/ICON0.PNG;1')
    b = io.BytesIO(); iso.write_fp(b); iso.close(); mk(os.path.dirname(path))
    open(path, 'wb').write(b.getvalue()); return b.getvalue()

def cso(path, raw, bs=2048):
    n = (len(raw) + bs - 1) // bs; idx = []; body = b''; base = 24 + 4 * (n + 1)
    for i in range(n):
        blk = raw[i*bs:(i+1)*bs].ljust(bs, b'\0'); c = zlib.compressobj(9, zlib.DEFLATED, -15); z = c.compress(blk) + c.flush()
        if len(z) >= bs: idx.append((base + len(body)) | 0x80000000); body += blk
        else: idx.append(base + len(body)); body += z
    idx.append(base + len(body))
    with open(path, 'wb') as f:
        f.write(b'CISO' + struct.pack('<IQIBBH', 24, len(raw), bs, 1, 0, 0)); f.write(struct.pack('<%dI' % (n+1), *idx)); f.write(body)

ms = root
iso(f'{ms}/ISO/Patapon.iso', 'Patapon', (228, 71, 47))
raw = iso(f'{ms}/ISO/tmp.iso', 'LocoRoco', (242, 182, 50)); os.remove(f'{ms}/ISO/tmp.iso'); cso(f'{ms}/ISO/LocoRoco.cso', raw)
iso(f'{ms}/ISO/RPG/Persona 3 Portable.iso', 'Persona 3 Portable', (42, 140, 130))
pbp(f'{ms}/PSP/GAME/SLUS00620/EBOOT.PBP', 'Spyro the Dragon', 'ME', (120, 60, 160))
pbp(f'{ms}/PSP/GAME/SLUS01115/EBOOT.PBP', 'Harvest Moon: Back to Nature', 'ME', (90, 150, 70))
pbp(f'{ms}/PSP/GAME/CAVESTORY/EBOOT.PBP', 'Cave Story', 'MG', (200, 90, 90))
pbp(f'{ms}/PSP/GAME/UPDATE/EBOOT.PBP', 'PSP Update ver 6.61', 'MG', (0, 0, 0))

L = mk(f'{ms}/PSP/LANTERN')
ph = mk(f'{L}/photos')
pal = [(242,167,181),(42,140,130),(242,182,50),(228,71,47),(243,237,225),(140,133,121),(28,27,34)]
caps = ['01 Ferry, June', '02 The noodle place', '03 First snow', '04 Market Sunday', '05 Long walk', '06 Museum steps', '07 Picnic', '08 Night lanterns', '09 Tall one']
for i, c in enumerate(caps):
    w, h = (480, 272) if i != 8 else (200, 300)
    im = Image.new('RGB', (w, h), pal[i % 7]); d = ImageDraw.Draw(im)
    d.ellipse((w*.6, h*.15, w*.6+h*.3, h*.45), fill=pal[(i+2) % 7]); d.ellipse((-w*.2, h*.6, w*.7, h*1.4), fill=pal[(i+1) % 7])
    im.save(f'{ph}/{c}.jpg', quality=85)
le = mk(f'{L}/letters')
open(f'{le}/01.txt', 'w').write("title: Open when you can't sleep\nnote: any night\n---\nSample letter text for testing. The real letters are written by Danny.\n\nThis paragraph is here to check that long letters wrap and scroll properly on the small screen, line after line after line, until the reader presses down to read on and the page moves with them.\n\nOne more line.\nAnd another.\nAnd the end.")
open(f'{le}/02.txt', 'w').write("title: Open on a rainy day\nnote: whenever it rains\n---\nA short sample letter.")
open(f'{le}/03.txt', 'w').write("title: Open on your birthday\nnote: on her birthday\nopens: 2027-03-14\n---\nSealed sample.")
open(f'{L}/config.txt', 'w').write("# Lantern Market settings\nname Anna\n")
# the launcher's own files, as on the real stick
repo = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
shutil.copy(os.path.join(repo, 'data', 'font.bin'), L)
shutil.copytree(os.path.join(repo, 'data', 'sfx'), os.path.join(L, 'sfx'), dirs_exist_ok=True)
print('test stick ready in', ms)
