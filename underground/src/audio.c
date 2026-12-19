/* audio.c: all sound is made in code, so there are no sound files to ship.
   - sound effects are synthesised once at start-up into short buffers
   - music is a tiny three-part waltz (bass, accordion chords, balalaika-ish melody) played by a sequencer
   The mixer runs on the sound thread; the game only calls sfx() and music(). */
#include <math.h>
#include <string.h>
#include "ug.h"

#define SR 22050                     /* effects are stored at half rate and doubled on playback */
#define SMAX 16000
static short sbuf[S_COUNT][SMAX]; static int slen[S_COUNT];
typedef struct { const short *buf; int len, pos; } Voice;
static volatile Voice voices[8];
static volatile int mus_track;
static unsigned nz = 12345;
static float noise(void) { nz = nz * 1103515245u + 12345u; return ((nz >> 16) & 0x7fff) / 16384.0f - 1.0f; }

static void synth(int id, float dur, float (*fn)(float t, float u)) {
    int n = (int)(dur * SR); if (n > SMAX) n = SMAX; slen[id] = n;
    for (int i = 0; i < n; i++) { float t = (float)i / SR, v = fn(t, t / dur); if (v > 1) v = 1; if (v < -1) v = -1; sbuf[id][i] = (short)(v * 14000); }
}
static float sq(float ph) { return (ph - floorf(ph)) < 0.5f ? 1.0f : -1.0f; }
static float saw(float ph) { return 2 * (ph - floorf(ph)) - 1; }
/* A cheap sine for the music (ph in turns, not radians). The sound thread runs 44100 times a second, and the PSP's real
   sinf() is far too slow for that: it made the whole game stutter on the Old Pipes floors. */
static float fsin(float ph) { float x = ph - (float)(int)ph, t = x < 0.5f ? x : x - 0.5f, y = 16.0f * t * (0.5f - t); return x < 0.5f ? y : -y; }
#define WRAP(p) do { if ((p) > 1024.0f) (p) -= 1024.0f; } while (0)      /* keep a phase small so it stays exact */
static float lp;                     /* one-pole low-pass state for noisy effects */
static float f_dig(float t, float u)   { lp += (noise() - lp) * 0.18f; return lp * 2.2f * (1 - u) * (1 - u); }
static float f_bite(float t, float u)  { return (noise() * 0.6f + sq(t * 900)) * 0.5f * (1 - u) * (1 - u); }
static float f_hit(float t, float u)   { return (sinf(6.283f * (140 - 80 * u) * t) + noise() * 0.3f) * (1 - u); }
static float f_squeak(float t, float u){ float f = u < 0.4f ? 1800 - 2200 * u : 900 + 2600 * (u - 0.4f); return sinf(6.283f * f * t) * 0.7f * (1 - u); }
static float f_pick(float t, float u)  { return sq(t * (u < 0.45f ? 880 : 1320)) * 0.35f * (1 - u); }
static float f_hurt(float t, float u)  { return saw(t * (300 - 180 * u)) * 0.6f * (1 - u); }
static float f_bark(float t, float u)  { float g = u < 0.42f ? 1 - u / 0.42f : u < 0.5f ? 0 : 1 - (u - 0.5f) / 0.5f; return (saw(t * (430 - 120 * u)) * 0.7f + noise() * 0.3f) * g; }
static float f_ui(float t, float u)    { return sq(t * 660) * 0.3f * (1 - u); }
static float f_hatch(float t, float u) { lp += (noise() - lp) * 0.05f; return (saw(t * (200 - 110 * u)) * 0.4f + lp * 2) * (1 - u); }
static float f_meow(float t, float u)  { float f = 480 + 260 * sinf(u * 3.1f) + 14 * sinf(t * 40); float p = 6.283f * f * t; return (sinf(p) + 0.4f * sinf(2 * p) + 0.2f * saw(f * t)) * 0.5f * sinf(u * 3.14159f); }
static float f_boom(float t, float u)  { lp += (noise() - lp) * 0.04f; return (lp * 4 + sinf(6.283f * (70 - 30 * u) * t)) * (1 - u) * (1 - u); }
static float f_sniff(float t, float u) { float g = (u < 0.35f || (u > 0.5f && u < 0.85f)) ? 1 : 0; return noise() * 0.35f * g; }
static float f_match(float t, float u) { float k = u < 0.12f ? 1 : 0.18f * (1 - u); lp += (noise() - lp) * (u < 0.12f ? 0.6f : 0.25f); return lp * k * 1.4f; }   /* scratch, then the flame hiss */
static float f_puff(float t, float u)  { lp += (noise() - lp) * 0.05f; return lp * sinf(u * 3.14159f) * 1.6f; }                                     /* a long soft breath out */
static float f_howl(float t, float u)  {                                  /* a dachshund's best wolf: rises, holds, sags */
    float f = 520 + 380 * sinf(fminf(u * 2.2f, 1.0f) * 1.5708f) - 260 * u * u + 9 * sinf(t * 34); float p = 6.283f * f * t;
    float env = u < 0.08f ? u / 0.08f : u > 0.8f ? (1 - u) / 0.2f : 1;
    return (sinf(p) * 0.7f + sinf(2 * p) * 0.18f + noise() * 0.04f) * env * 0.55f; }
static float f_steam(float t, float u) { static float hp; float n = noise(); hp += (n - hp) * 0.35f; float g = u < 0.08f ? u / 0.08f : (1 - u); return (n - hp) * g * 1.5f; }   /* a hiss */
static float f_clank(float t, float u) { float e = (1 - u) * (1 - u); return (sinf(6.283f * 1130 * t) * 0.4f + sinf(6.283f * 1793 * t) * 0.3f + sinf(6.283f * 2471 * t) * 0.2f + sinf(6.283f * 310 * t) * 0.4f) * e + noise() * 0.3f * (u < 0.04f); }
static float f_splash(float t, float u) { lp += (noise() - lp) * (0.5f - 0.44f * u); return lp * 2.4f * (u < 0.05f ? u / 0.05f : (1 - u) * (1 - u)); }
static float f_bell(float t, float u)  { float g = u < 0.5f ? 1 - u * 2 : 1 - (u - 0.5f) * 2, tt = u < 0.5f ? t : t - 0.25f;      /* ding-ding: a tram bell */
    return (sinf(6.283f * 1568 * tt) * 0.5f + sinf(6.283f * 2349 * tt) * 0.3f + sinf(6.283f * 3136 * tt) * 0.15f) * g * g; }
static float f_whistle(float t, float u) { float f = 2300 + 160 * sq(t * 34); return (sinf(6.283f * f * t) * 0.5f + noise() * 0.12f) * (u < 0.06f ? u / 0.06f : u > 0.85f ? (1 - u) / 0.15f : 1) * 0.6f; }   /* a pea whistle */
static float f_stamp(float t, float u) { lp += (noise() - lp) * 0.1f; return (sinf(6.283f * (95 - 50 * u) * t) * 1.1f + lp * 2 * (u < 0.15f)) * (1 - u) * (1 - u); }   /* THUD */
static float f_crack(float t, float u) { static float hp; float n = noise(); hp += (n - hp) * 0.5f;                 /* ice letting go: a snap, a thump, some tinkling */
    return (n - hp) * (u < 0.08f ? 1.6f : 0.25f * (1 - u)) + sinf(6.283f * (170 - 90 * u) * t) * (1 - u) * (1 - u) * 0.7f + sinf(6.283f * 3100 * t) * sq(t * 23) * (1 - u) * 0.08f; }
static float f_swish(float t, float u) { lp += (noise() - lp) * (0.25f + 0.5f * u); float n = noise(); return (n - lp) * sinf(u * 3.14159f) * 0.7f; }   /* a blade across ice */
static float f_lantern(float t, float u) { float tt = u < 0.35f ? t : t - 0.21f, f = u < 0.35f ? 988 : 1319, e = u < 0.35f ? 1 - u / 0.5f : 1 - (u - 0.35f) / 0.65f;   /* a lantern catching: two glass notes */
    return (sinf(6.283f * f * tt) * 0.5f + sinf(6.283f * f * 2.01f * tt) * 0.18f + sinf(6.283f * f * 3.0f * tt) * 0.06f) * e * e; }
static float f_roar(float t, float u)  { lp += (noise() - lp) * (0.04f + 0.3f * u); float g = u < 0.3f ? u / 0.3f : (1 - u) / 0.7f; return (lp * 3.0f + saw(t * (60 + 50 * u)) * 0.35f) * g; }   /* the Stoker breathing in, and out */
static float f_found(float t, float u) { int k = (int)(u * 5); if (k > 4) k = 4; static const float nf[5] = { 523, 659, 784, 1047, 1319 };   /* a music-box run up: found something */
    float tt = t - k * 0.144f, d = u * 5 - k, g = k == 4 ? 1 - d : 1 - d * 0.6f; if (tt < 0) tt = 0;
    return (sinf(6.283f * nf[k] * tt) * 0.45f + sinf(6.283f * nf[k] * 2.0f * tt) * 0.12f + sinf(6.283f * nf[k] * 3.01f * tt) * 0.05f) * g * g; }
/* Momo's entrance */
static float f_whine(float t, float u) { float g = u < 0.42f ? sinf(u / 0.42f * 3.14159f) : u < 0.52f ? 0 : sinf((u - 0.52f) / 0.48f * 3.14159f) * 0.8f;   /* a pup crying: two thin sobs, each sliding down */
    float f = (u < 0.5f ? 1500 - 700 * u : 1700 - 800 * u) + 30 * sinf(t * 60); return (sinf(6.283f * f * t) * 0.6f + sinf(12.566f * f * t) * 0.12f) * g * 0.5f; }
static float f_hiss(float t, float u) { static float hp; float n = noise(); hp += (n - hp) * 0.3f;                     /* a big cat hissing: harsh air with a rattle in it */
    float g = u < 0.05f ? u / 0.05f : u > 0.7f ? (1 - u) / 0.3f : 1; return (n - hp) * (0.75f + 0.25f * sq(t * 64)) * g * 1.5f; }
static float f_slam(float t, float u) { lp += (noise() - lp) * 0.06f; float v = u < 0.3f ? 0 : (u - 0.3f) / 0.7f;        /* something very heavy landing: a deep drop, grit, then the floor answering */
    return sinf(6.283f * (62 - 34 * u) * t) * (1 - u) * 1.3f + lp * 5 * (u < 0.12f ? 1 : 0.25f * (1 - u)) + (u > 0.3f ? sinf(6.283f * 41 * (t - 0.216f)) * (1 - v) * (1 - v) * 0.7f : 0); }
static float f_scratch(float t, float u) { static float hp; float n = noise(); hp += (n - hp) * 0.45f; return (n - hp) * (sq(t * (240 + 700 * u)) > 0 ? 1.4f : 0.2f) * (1 - u * u); }   /* claws across metal */
static float f_slowmo(float t, float u) { float f = 240 * (1 - u) * (1 - u) + 36; static float ph; if (u == 0) ph = 0; ph += f / SR;   /* everything winding down */
    return (sinf(6.283f * ph) * 0.8f + sinf(12.566f * ph) * 0.15f) * (u < 0.04f ? u / 0.04f : 1 - u * 0.6f) * 0.9f; }
static float crush(float v, float steps) { return floorf(v * steps + 0.5f) / steps; }   /* 8-bit: few levels, held samples */
static float f_crunch(float t, float u) { static float h; static int k; if (u == 0) k = 0; if ((k++ % 5) == 0) h = noise();   /* a light bite: square chirp down + crushed noise */
    float f = 1100 - 800 * u, sq_ = (fmodf(t * f, 1.0f) < 0.5f) ? 1.0f : -1.0f; return crush((sq_ * 0.45f + h * 0.55f) * (1 - u) * (1 - u), 4); }
static float f_thud(float t, float u) { static float h; static int k; if (u == 0) k = 0; if ((k++ % 9) == 0) h = noise();    /* a heavy hit: low square drop + chunky noise */
    float f = 260 - 200 * u, sq_ = (fmodf(t * f, 1.0f) < 0.5f) ? 1.0f : -1.0f; float e = u < 0.04f ? 1 : (1 - u); return crush((sq_ * 0.6f + h * 0.5f) * e * e, 3); }
static float f_pop(float t, float u) { static float h; static int k; if (u == 0) k = 0; if ((k++ % 3) == 0) h = noise();     /* a rat going: crushed burst with a little upward squeak */
    float f = 500 + 1400 * u, sq_ = (fmodf(t * f, 1.0f) < 0.5f) ? 1.0f : -1.0f; return crush((h * 0.7f * (1 - u) + sq_ * 0.25f * (u > 0.4f ? 1 - u : 0)) * (1 - u), 4); }
static float f_huh(float t, float u) {                                 /* 8-bit "hm?": a low note, then one bending up */
    float f = u < 0.4f ? 392 : 392 + 360 * (u - 0.4f) / 0.6f, d = u < 0.4f ? u / 0.4f : (u - 0.4f) / 0.6f, sq_ = (fmodf(t * f, 1.0f) < 0.5f) ? 1.0f : -1.0f;
    float e = (u < 0.36f || u > 0.42f) ? (1 - d * 0.5f) : 0; return crush(sq_ * 0.32f * e * (u > 0.8f ? (1 - u) * 5 : 1), 4); }
static float f_buy(float t, float u)   { float f = u < 0.33f ? 660 : u < 0.66f ? 880 : 1320; return sq(t * f) * 0.3f * (1 - u * 0.6f); }

void sfx(int id) {
    for (int i = 0; i < 8; i++) if (!voices[i].buf || voices[i].pos >= voices[i].len * 2) { voices[i].pos = 0; voices[i].len = slen[id]; voices[i].buf = sbuf[id]; return; }
}
static int mus_want; int dev_mute;                                     /* developer menu: music off, to see what it costs */
void music(int track) { mus_want = track; mus_track = dev_mute ? MUS_NONE : track; }
void music_refresh(void) { music(mus_want); }

/* ---- the waltz ---- */
static const signed char chord[5][4] = { {45,57,60,64}, {50,57,62,65}, {40,56,59,64}, {48,55,60,64}, {43,55,59,62} };   /* Am Dm E C G: bass + three notes */
static const signed char prog[16] = { 0,0,1,1,2,2,0,0, 3,3,4,4,2,2,0,0 };
static const signed char tune[16][3] = { {69,72,76},{76,74,72},{74,77,81},{81,79,77},{76,80,83},{83,80,76},{72,76,69},{69,0,0},
                                         {76,79,84},{84,83,79},{74,79,83},{83,81,79},{80,83,88},{86,83,80},{81,76,72},{69,0,0} };
static float hz[128];
/* ---- the Old Pipes: a slow march in D minor. Tuba-ish bass on the beat, a muffled accordion off the beat,
   a low tune that comes and goes, a pipe clank and the odd drip. The Foreman's fight is the same thing, fast and loud. ---- */
static const signed char pchord[4][4] = { {38,57,62,65}, {43,58,62,67}, {45,57,61,64}, {41,57,60,65} };          /* Dm Gm A F */
static const signed char pprog[8] = { 0,0,1,1,2,2,0,3 };
static const signed char ptune[8][4] = { {62,0,65,64}, {62,0,0,57}, {58,0,62,67}, {65,0,62,0}, {61,0,64,69}, {67,64,61,0}, {62,65,69,0}, {65,0,60,0} };
static float pipes_music(int track, float tempo) {
    static float t_step, ph[6], acc_lp, clank_t = 9, drip_t = 9, drip_f; static int step, cur;
    int fast = track == MUS_FOREMAN; float sps = 60.0f / tempo / 2;        /* seconds per eighth note */
    if (cur != track) { cur = track; step = 0; t_step = 0; }
    t_step += 1.0f / 44100.0f; clank_t += 1.0f / 44100.0f; drip_t += 1.0f / 44100.0f;
    if (t_step >= sps) { t_step -= sps; step = (step + 1) % 64;
        int s8 = step % 8, bar = step / 8;
        if (fast ? (s8 == 4) : (s8 == 4 && (bar & 1))) clank_t = 0;
        if (!fast && (nz >> 18) % 5 == 0) { drip_t = 0; drip_f = 1500 + (float)((nz >> 20) % 700); } }
    int s8 = step % 8, bar = step / 8; const signed char *c = pchord[pprog[bar]]; float u = t_step / sps, m = 0;
    if (s8 % 4 == 0 || (fast && s8 % 2 == 0)) {                             /* bass: root on one, fifth on three */
        int n = c[0] + ((s8 == 4) ? 7 : 0) - ((fast && s8 % 4 == 2) ? 0 : 0);
        ph[0] += hz[n] / 44100.0f; WRAP(ph[0]); float p = ph[0]; float tri = fabsf(saw(p)) * 2 - 1;
        m += (tri * 0.8f + fsin(p * 2) * 0.25f + saw(p) * 0.12f) * (1 - u * (fast ? 0.9f : 0.55f)) * 0.5f; }
    if (s8 % 4 == 2 || (fast && s8 % 2 == 1)) {                             /* accordion, heard through a wall */
        float a = 0, env = 1 - u * 0.8f;
        for (int k = 0; k < 3; k++) { ph[1 + k] += hz[(int)c[1 + k]] / 44100.0f; WRAP(ph[1 + k]); a += saw(ph[1 + k]) * 0.6f + sq(ph[1 + k] * 1.004f) * 0.4f; }
        acc_lp += (a * env - acc_lp) * (fast ? 0.2f : 0.07f); m += acc_lp * 0.13f; } else acc_lp *= 0.9995f;
    { int note = ptune[bar][s8 / 2]; if (!fast && (bar % 4 == 1)) note = 0;      /* the tune leaves room for the drips */
      if (note) { float v = s8 % 2 ? 0.55f : 1.0f; ph[4] += hz[note - (fast ? 0 : 12)] / 44100.0f; WRAP(ph[4]);
          float w = 0.8f + 0.2f * fsin(t_step * 6.0f), p = ph[4]; m += (saw(p) * 0.45f + sq(p * 1.003f) * 0.25f + fsin(p) * 0.3f) * w * v * (1 - u * 0.35f) * (fast ? 0.2f : 0.15f); } }
    if (clank_t < 0.3f) { float e = (1 - clank_t / 0.3f); e *= e; m += (fsin(1130 * clank_t) + fsin(1793 * clank_t) * 0.7f + fsin(310 * clank_t)) * e * 0.07f; }
    if (drip_t < 0.09f) { float e = 1 - drip_t / 0.09f; m += fsin((drip_f - 6000 * drip_t) * drip_t) * e * e * 0.1f; }
    return m * (fast ? 1.0f : 0.8f);
}
/* ---- the Metro: a busker's tune in E minor over a walking bass, with the ta-tam, ta-tam of wheels on rail joints
   and a three-note station chime. The Chief Inspector's fight is the same tune as a quick march with a snare.
   No sinf() here: see fsin above. ---- */
static const signed char mchord[4][4] = { {40,59,64,67}, {45,57,60,64}, {47,57,63,66}, {48,55,60,64} };           /* Em Am B7 C */
static const signed char mprog[8] = { 0,0,1,1,2,2,0,3 };
static const signed char mtune[8][4] = { {64,67,71,69}, {67,0,64,0}, {69,72,76,74}, {72,0,69,0}, {71,75,78,75}, {71,0,66,0}, {67,71,76,0}, {72,0,67,0} };
static float metro_music(int track, float tempo) {
    static float t_step, ph[6], chime_t = 9, nlp; static int step, cur;
    int fast = track == MUS_CHIEF; float sps = 60.0f / tempo / 2;
    if (cur != track) { cur = track; step = 0; t_step = 0; }
    t_step += 1.0f / 44100.0f; chime_t += 1.0f / 44100.0f;
    if (t_step >= sps) { t_step -= sps; step = (step + 1) % 64; if (!fast && step == 56) chime_t = 0; }
    int s8 = step % 8, bar = step / 8; const signed char *c = mchord[mprog[bar]]; float u = t_step / sps, m = 0;
    { static const signed char walk[8] = { 0, 7, 12, 7, 0, 7, 12, 10 };      /* walking bass */
      ph[0] += hz[c[0] + walk[s8]] / 44100.0f; WRAP(ph[0]); float tri = fabsf(saw(ph[0])) * 2 - 1; m += (tri * 0.8f + saw(ph[0]) * 0.1f) * (1 - u * 0.7f) * 0.36f; }
    if (s8 % 4 == 2) { float a = 0; for (int k = 0; k < 3; k++) { ph[1 + k] += hz[(int)c[1 + k]] / 44100.0f; WRAP(ph[1 + k]); a += saw(ph[1 + k]) * 0.6f + sq(ph[1 + k] * 1.004f) * 0.4f; }
        m += a * (1 - u) * 0.07f; }                                         /* a chord on the off beat */
    { int note = mtune[bar][s8 / 2]; if (note) { ph[4] += hz[note] / 44100.0f; WRAP(ph[4]);
          float vib = 1 + 0.004f * fsin(t_step * 5.5f), p = ph[4] * vib, v = s8 % 2 ? 0.6f : 1.0f; m += (saw(p) * 0.4f + sq(p * 1.003f) * 0.3f) * v * (1 - u * 0.3f) * (fast ? 0.2f : 0.16f); } }
    { float n = noise(); nlp += (n - nlp) * 0.3f;                           /* wheels: ta-tam ... ta-tam; in the fight, a snare on two and four */
      if (!fast && (s8 == 0 || s8 == 1 || s8 == 4 || s8 == 5) && u < 0.25f) m += nlp * (1 - u * 4) * (s8 & 1 ? 0.16f : 0.1f);
      if (fast && (s8 == 2 || s8 == 6 || s8 == 7) && u < 0.5f) m += (n - nlp) * (1 - u * 2) * 0.16f; }
    if (chime_t < 1.2f) { int k = (int)(chime_t / 0.4f); static const float cf[3] = { 1318.5f, 1046.5f, 784.0f }; float lt = chime_t - k * 0.4f, e = 1 - lt / 0.4f;
        m += (fsin(cf[k] * lt) + fsin(cf[k] * 2 * lt) * 0.3f) * e * e * 0.12f; }
    return m * (fast ? 1.0f : 0.85f);
}
/* ---- the Frozen Spring: glassy bells falling over a slow deep note, and wind. The Ice Ataman's fight keeps the bells
   but puts a hard kick under them: the first hint of the boiler room at the very bottom. No sinf() here. ---- */
static const signed char ichord[4][4] = { {38,62,65,69}, {34,58,62,65}, {41,60,65,69}, {36,60,64,67} };           /* Dm Bb F C */
static const signed char iprog[8] = { 0,0,1,1,2,2,3,3 };
static const signed char iarp[8] = { 3, 2, 1, 2, 3, 1, 2, 1 };
static float ice_music(int track, float tempo) {
    static float t_step, ph[6], wlp, wmod; static int step, cur;
    int fast = track == MUS_ATAMAN; float sps = 60.0f / tempo / 2;
    if (cur != track) { cur = track; step = 0; t_step = 0; }
    t_step += 1.0f / 44100.0f;
    if (t_step >= sps) { t_step -= sps; step = (step + 1) % 64; }
    int s8 = step % 8, bar = step / 8; const signed char *c = ichord[iprog[bar]]; float u = t_step / sps, m = 0;
    ph[0] += hz[(int)c[0]] / 44100.0f; WRAP(ph[0]);                         /* the deep note */
    if (fast) { if (s8 % 2 == 1) m += saw(ph[0]) * (1 - u) * 0.22f; }       /* off-beat bass */
    else m += fsin(ph[0]) * (0.26f + 0.06f * fsin(ph[0] * 0.01f)) ;
    if (fast && s8 % 2 == 0) { ph[5] += (48 + 130 * (1 - u) * (1 - u) * (1 - u)) / 44100.0f; WRAP(ph[5]); m += fsin(ph[5]) * (1 - u) * 0.6f; }   /* kick */
    if (fast || s8 % 2 == 0 || bar % 2 == 1) {                               /* bells */
        int note = c[iarp[s8]] + ((s8 == 0 || s8 == 4) ? 24 : 12); float e = (1 - u); e *= e;
        ph[1] += hz[note] / 44100.0f; WRAP(ph[1]); m += (fsin(ph[1]) + fsin(ph[1] * 2.76f) * 0.25f + fsin(ph[1] * 5.4f) * 0.08f) * e * (fast ? 0.15f : 0.2f); }
    if (fast && (s8 == 2 || s8 == 6) && u < 0.4f) m += (noise() - wlp) * (1 - u * 2.5f) * 0.12f;   /* a clap */
    { float n = noise(); wmod += 0.00002f; WRAP(wmod); wlp += (n - wlp) * (0.02f + 0.015f * fsin(wmod)); m += wlp * (fast ? 0.1f : 0.22f); }   /* wind over the lake */
    return m * (fast ? 0.95f : 0.8f);
}
/* ---- the Deep Garden: one long reedy voice (a duduk, as near as a sine and two overtones get) sliding between the notes of an
   old scale, over a drone that never moves, a plucked string and a soft hand drum. No sinf() here. ---- */
static const signed char gtune[8][4] = { {69,0,70,69}, {67,66,0,0}, {66,67,69,0}, {67,66,63,62}, {62,0,66,67}, {69,70,72,70}, {69,0,67,66}, {63,62,0,0} };
static const signed char gpluck[8] = { 50, 57, 62, 66, 57, 62, 69, 62 };
static float duduk(float *ph, float *f, float target, float *lvl, float on) {      /* shared with the boiler room, where the tune comes back */
    *f += (target - *f) * 0.0009f; *lvl += (on - *lvl) * 0.0004f;
    *ph += *f / 44100.0f; WRAP(*ph); float p = *ph;
    return (fsin(p) + fsin(p * 2) * 0.34f + fsin(p * 3) * 0.2f + fsin(p * 5) * 0.05f) * *lvl;
}
static float garden_music(float tempo) {
    static float t_step, ph[6], df = 440, dl, vib; static int step, held = 69;
    float sps = 60.0f / tempo / 2; t_step += 1.0f / 44100.0f;
    if (t_step >= sps) { t_step -= sps; step = (step + 1) % 64; }
    int s8 = step % 8, bar = step / 8; float u = t_step / sps, m = 0;
    ph[0] += hz[38] / 44100.0f; WRAP(ph[0]); ph[1] += hz[45] / 44100.0f; WRAP(ph[1]);          /* the drone: D and A, breathing */
    vib += 0.11f / 44100.0f; WRAP(vib);
    m += (fsin(ph[0]) * 0.2f + fsin(ph[1]) * 0.11f + fsin(ph[0] * 2) * 0.05f) * (0.85f + 0.15f * fsin(vib));
    { int note = gtune[bar][s8 / 2]; if (note) held = note;                                     /* the reed */
      float want = hz[held] * (1 + 0.006f * fsin(vib * 48)); m += duduk(&ph[2], &df, want, &dl, (note || s8 / 2 == 1) ? 1.0f : 0.55f) * 0.2f; }
    if (s8 % 2 == 0 || bar % 4 == 3) { float e = 1 - u; e *= e * e; ph[3] += hz[(int)gpluck[(s8 + bar) % 8] + 12] / 44100.0f; WRAP(ph[3]);   /* a plucked string */
        m += (saw(ph[3]) * 0.3f + fsin(ph[3]) * 0.7f) * e * 0.09f; }
    if (s8 == 0 || s8 == 3 || s8 == 6) { float e = 1 - u; ph[4] += (62 + 40 * e * e) / 44100.0f; WRAP(ph[4]); m += fsin(ph[4]) * e * e * (s8 ? 0.16f : 0.26f); }   /* hand drum */
    return m * 0.9f;
}
/* ---- the boiler room: techno. A kick on every beat and a rolling bass from the start; hats, a clap, chord stabs and finally the
   garden's reed tune come in as the fight heats up (music_heat). No sinf() here. ---- */
static volatile float mus_heat;
void music_heat(float h) { mus_heat = h < 0 ? 0 : h > 1 ? 1 : h; }
static const signed char bbass[16] = { 0, 0, 12, 0, 0, 3, 0, 12, 0, 0, 12, 0, 5, 0, 3, 7 };
static const signed char broot[4] = { 0, 0, -4, -2 };                       /* Dm Dm Bb C */
static float boiler_music(float tempo) {
    static float t_step, ph[8], blp, hlp, df = 440, dl, kt = 9; static int step;
    float sps = 60.0f / tempo / 4, h = mus_heat; t_step += 1.0f / 44100.0f; kt += 1.0f / 44100.0f;
    if (t_step >= sps) { t_step -= sps; step = (step + 1) % 256; if (step % 4 == 0) kt = 0; }
    int s16 = step % 16, bar = step / 16, root = 38 + broot[(bar / 4) % 4]; float u = t_step / sps, m = 0;
    if (kt < 0.22f) { float e = 1 - kt / 0.22f; ph[0] += (46 + 170 * e * e * e) / 44100.0f; WRAP(ph[0]); m += fsin(ph[0]) * e * 0.75f; }          /* kick */
    { float e = 1 - u * 0.8f, duck = step % 4 == 0 ? 0.35f : 1.0f;                                                                              /* bass: a saw through a filter that opens with the heat */
      ph[1] += hz[root + bbass[s16]] / 44100.0f; WRAP(ph[1]); blp += (saw(ph[1]) - blp) * (0.05f + 0.2f * h + 0.12f * e); m += blp * e * duck * 0.42f; }
    { float n = noise(); hlp += (n - hlp) * 0.4f; float hi = n - hlp;                                                                           /* hats and a clap */
      if (h > 0.1f && step % 4 == 2) m += hi * (1 - u) * 0.13f;
      if (h > 0.5f && (step & 1)) m += hi * (1 - u) * (1 - u) * 0.06f;
      if (h > 0.25f && s16 % 8 == 4 && u < 0.6f) m += (hi * 0.6f + hlp * 0.8f) * (1 - u / 0.6f) * 0.2f; }
    if (h > 0.45f && (s16 == 3 || s16 == 6 || s16 == 11 || s16 == 14)) { float e = 1 - u; e *= e; static const signed char st[3] = { 24, 27, 31 };   /* stabs */
        for (int k = 0; k < 3; k++) { ph[2 + k] += hz[root + st[k]] / 44100.0f; WRAP(ph[2 + k]); m += (saw(ph[2 + k]) + sq(ph[2 + k] * 1.005f) * 0.5f) * e * 0.05f; } }
    if (h > 0.75f) { int note = gtune[(bar / 2) % 8][(s16 / 4)]; static int held = 69; if (note) held = note;                                  /* her tune, an octave up, over all of it */
        m += duduk(&ph[5], &df, hz[held + 12], &dl, 1.0f) * 0.13f + sq(ph[5] * 0.5f) * dl * 0.03f; }
    else dl *= 0.9995f;
    return m * 0.95f;
}
static void mix(short *out, int frames) {
    static float t_beat; static int beat; static float ph[5]; static float radio_lp; static int cur;
    static const float bpm[13] = { 0, 92, 66, 176, 92, 76, 138, 100, 152, 76, 136, 66, 132 };
    int track = mus_track;
    if (track != cur) { cur = track; beat = 0; t_beat = 0; }
    for (int i = 0; i < frames; i++) {
        float m = 0;
        if (track == MUS_PIPES || track == MUS_FOREMAN) m = pipes_music(track, bpm[track]);
        else if (track == MUS_METRO || track == MUS_CHIEF) m = metro_music(track, bpm[track]);
        else if (track == MUS_ICE || track == MUS_ATAMAN) m = ice_music(track, bpm[track]);
        else if (track == MUS_GARDEN) m = garden_music(bpm[track]);
        else if (track == MUS_BOILER) m = boiler_music(bpm[track]);
        else if (track) {
            float spb = 60.0f / bpm[track]; t_beat += 1.0f / 44100.0f;
            if (t_beat >= spb) { t_beat -= spb; beat = (beat + 1) % 48; }
            int bar = beat / 3, b3 = beat % 3; const signed char *c = chord[prog[bar]]; float u = t_beat / spb;
            float bass = 0, acc = 0, mel = 0;
            if (b3 == 0) { ph[0] += hz[(int)c[0]] / 44100.0f; WRAP(ph[0]); float tri = fabsf(saw(ph[0])) * 2 - 1; bass = tri * (1 - u) * 0.5f; }
            if (b3 != 0 && track != MUS_CELLAR) {                      /* oom-PAH-PAH on a reedy accordion */
                float env = u < 0.5f ? 1 - u * 1.4f : 0.3f * (1 - u);
                for (int k = 0; k < 3; k++) { ph[1 + k] += hz[(int)c[1 + k]] / 44100.0f; WRAP(ph[1 + k]); acc += (saw(ph[1 + k]) * 0.6f + sq(ph[1 + k] * 1.003f) * 0.4f); }
                acc *= env * 0.11f;
            }
            int note = tune[bar][b3];
            if (track == MUS_CELLAR && (bar % 4 >= 2)) note = 0;      /* the cellar tune leaves gaps */
            if (note) {                                               /* tremolo-picked string */
                ph[4] += hz[note - (track == MUS_CELLAR ? 12 : 0)] / 44100.0f; WRAP(ph[4]);
                float trem = track == MUS_MOMO ? 1 : 0.55f + 0.45f * sq(t_beat * 13);
                mel = (saw(ph[4]) * 0.5f + sq(ph[4]) * 0.2f) * (1 - u * 0.7f) * trem * 0.28f;
            }
            m = bass + acc + mel;
            if (track == MUS_RADIO) {                                 /* small speaker + crackle */
                radio_lp += (m - radio_lp) * 0.08f; m = (m - radio_lp) * 0.9f + noise() * 0.012f;
                if ((nz >> 20) % 4000 == 0) m += 0.25f;
            }
            if (track == MUS_CELLAR) m *= 0.7f;
        }
        int s = (int)(m * 9000);
        for (int v = 0; v < 8; v++) { Voice *vc = (Voice *)&voices[v]; if (vc->buf && vc->pos < vc->len * 2) { s += vc->buf[vc->pos >> 1]; vc->pos++; } }
        if (s > 32767) s = 32767; if (s < -32768) s = -32768;
        out[i * 2] = out[i * 2 + 1] = (short)s;
    }
}
void snd_init(void) {
    for (int i = 0; i < 128; i++) hz[i] = 440.0f * powf(2.0f, (i - 69) / 12.0f);
    synth(S_DIG, 0.13f, f_dig); synth(S_BITE, 0.07f, f_bite); synth(S_HIT, 0.12f, f_hit); synth(S_SQUEAK, 0.2f, f_squeak);
    synth(S_PICK, 0.13f, f_pick); synth(S_HURT, 0.28f, f_hurt); synth(S_BARK, 0.24f, f_bark); synth(S_UI, 0.05f, f_ui);
    synth(S_HATCH, 0.45f, f_hatch); synth(S_MEOW, 0.6f, f_meow); synth(S_BOOM, 0.7f, f_boom); synth(S_SNIFF, 0.3f, f_sniff); synth(S_BUY, 0.3f, f_buy); synth(S_MATCH, 0.9f, f_match); synth(S_PUFF, 0.9f, f_puff); synth(S_HOWL, 1.6f, f_howl);
    synth(S_BELL, 0.5f, f_bell); synth(S_WHISTLE, 0.45f, f_whistle); synth(S_STAMP, 0.4f, f_stamp);
    synth(S_CRACK, 0.5f, f_crack); synth(S_SWISH, 0.35f, f_swish); synth(S_LANTERN, 0.6f, f_lantern); synth(S_ROAR, 0.7f, f_roar); synth(S_FOUND, 0.72f, f_found); synth(S_CRUNCH, 0.12f, f_crunch); synth(S_THUD, 0.24f, f_thud); synth(S_POP, 0.2f, f_pop); synth(S_HUH, 0.5f, f_huh);
    synth(S_STEAM, 0.6f, f_steam); synth(S_CLANK, 0.35f, f_clank); synth(S_SPLASH, 0.7f, f_splash);
    synth(S_WHINE, 0.6f, f_whine); synth(S_HISS, 0.72f, f_hiss); synth(S_SLAM, 0.72f, f_slam); synth(S_SCRATCH, 0.16f, f_scratch); synth(S_SLOWMO, 0.72f, f_slowmo);
    plat_audio_start(mix);
}
