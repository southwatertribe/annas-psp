import sys
from PIL import Image
names = sys.argv[2:]; out = sys.argv[1]
ims = [Image.open(f'{n}.png').convert('RGB').resize((480, 272), Image.NEAREST) if False else Image.open(f'{n}.png').convert('RGB') for n in names]
cols = 2; rows = (len(ims) + 1) // 2
s = Image.new('RGB', (cols * 484, rows * 276), 'white')
for i, im in enumerate(ims): s.paste(im, ((i % 2) * 484, (i // 2) * 276))
s.save(out)
