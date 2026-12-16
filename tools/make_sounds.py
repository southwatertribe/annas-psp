"""Synthesise the launcher's sound effects (koto plucks, chimes, paper slide, yip) as 22 kHz mono WAVs."""
import numpy as np, wave, sys, os
SR = 22050
out = sys.argv[1]
os.makedirs(out, exist_ok=True)

def env(n, attack=0.008, decay=0.5):
    t = np.arange(n) / SR
    a = np.minimum(1, t / attack)
    return a * np.exp(-t / (decay / 5))

def tone(f, d=0.5, v=0.5, kind='tri', f2=None):
    n = int(SR * d); t = np.arange(n) / SR
    if f2: fr = f * (f2 / f) ** np.minimum(1, t / (d * 0.6))
    else:  fr = f * (0.985 ** (t / d))
    ph = 2 * np.pi * np.cumsum(fr) / SR
    w = np.sin(ph) if kind == 'sine' else (2 / np.pi) * np.arcsin(np.sin(ph))
    if kind == 'koto':  # triangle plus a bright, fast-decaying 2nd harmonic
        w = (2 / np.pi) * np.arcsin(np.sin(ph)) + 0.35 * np.sin(2 * ph) * np.exp(-t * 18)
    return w * env(n, decay=d) * v

def mix(parts, total):
    buf = np.zeros(int(SR * total))
    for start, sig in parts:
        s = int(SR * start); buf[s:s + len(sig)] += sig[:len(buf) - s]
    return buf

def save(name, x):
    x = np.clip(x, -1, 1)
    with wave.open(os.path.join(out, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((x * 32000).astype('<i2').tobytes())

scale = [293.7, 311.1, 392, 440, 466.2, 587.3, 622.3, 784]
for i, f in enumerate(scale):
    save(f'move{i}', tone(f, 0.45, 0.45, 'koto'))
save('open', mix([(0, tone(1174.7, 1.2, .3, 'sine')), (.07, tone(1568, 1.2, .25, 'sine')), (.14, tone(2349, 1.4, .18, 'sine'))], 1.6))
n = int(SR * .14); rng = np.random.default_rng(1)
noise = rng.uniform(-1, 1, n) * (1 - np.arange(n) / n) * .5
# crude band-pass: difference of two moving averages
k1, k2 = np.ones(3) / 3, np.ones(12) / 12
save('back', np.convolve(noise, k1, 'same') - np.convolve(noise, k2, 'same'))
save('no', mix([(0, tone(196, .25, .5)), (.12, tone(185, .3, .5))], .45))
yip = tone(900, .16, .35, 'sine', 1500)
save('yip', yip)
save('yip2', mix([(0, yip), (.25, yip)], .45))
save('stamp', tone(110, .18, .9, 'sine', 60))
save('boot', mix([(0, tone(587.3, 1.4, .5, 'koto')), (.4, tone(784, 1.4, .5, 'koto')), (.8, tone(1174.7, 2, .45, 'koto')), (1.5, yip)], 2.9))
print('ok')
