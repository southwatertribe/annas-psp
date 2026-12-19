/* Lantern Market: a custom launcher for Anna's PSP. */
#include <SDL.h>
#include <SDL_image.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "gfx.h"
#include "plat.h"
#include "data.h"
#include "ui.h"

/* ---------- sound ----------
   A tiny mixer of our own instead of SDL_mixer: we only ever play short WAVs, and SDL_mixer brought its
   Ogg, MP3 and MOD decoders along (about 0.5 MB more to load at power-on). Sounds are stored at the
   device rate (44100 Hz stereo); our WAVs are 22050 Hz mono, so each sample is doubled when loading. */
typedef struct { Sint16 *pcm; Uint32 frames; } Sound;
typedef struct { const Sound *s; Uint32 pos; } Voice;
#define VOICES 12
static Sound sounds[SFX_COUNT];
static Voice voices[VOICES];
static SDL_AudioDeviceID audio_dev;

static void mix_cb(void *u, Uint8 *stream, int len) {
    (void)u;
    Sint16 *out = (Sint16 *)stream; int frames = len / 4;
    static int acc[4096];
    if (frames > 2048) frames = 2048;
    memset(acc, 0, frames * 2 * sizeof(int));
    for (int v = 0; v < VOICES; v++) {
        Voice *vo = &voices[v]; if (!vo->s) continue;
        Uint32 n = vo->s->frames - vo->pos; if (n > (Uint32)frames) n = frames;
        const Sint16 *p = vo->s->pcm + vo->pos * 2;
        for (Uint32 i = 0; i < n * 2; i++) acc[i] += p[i] * 3 / 4;        /* 3/4 volume, as before */
        vo->pos += n; if (vo->pos >= vo->s->frames) vo->s = NULL;
    }
    for (int i = 0; i < frames * 2; i++) { int x = acc[i]; out[i] = (Sint16)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
}

void sfx(int id) {
    if (!audio_dev || id < 0 || id >= SFX_COUNT || !sounds[id].pcm) return;
    SDL_LockAudioDevice(audio_dev);
    for (int v = 0; v < VOICES; v++) if (!voices[v].s) { voices[v].s = &sounds[id]; voices[v].pos = 0; break; }
    SDL_UnlockAudioDevice(audio_dev);
}

static void load_wav(Sound *snd, const char *path) {
    SDL_AudioSpec spec; Uint8 *buf; Uint32 len;
    if (!SDL_LoadWAV(path, &spec, &buf, &len)) return;
    if (spec.format == AUDIO_S16LSB && spec.channels == 1 && spec.freq == 22050) {
        Uint32 n = len / 2; Sint16 *in = (Sint16 *)buf, *out = SDL_malloc(n * 8);
        if (out) {
            for (Uint32 i = 0; i < n; i++) {
                Sint16 a = in[i], b = i + 1 < n ? in[i + 1] : a, m = (Sint16)((a + b) / 2);
                out[i * 4] = out[i * 4 + 1] = a; out[i * 4 + 2] = out[i * 4 + 3] = m;
            }
            snd->pcm = out; snd->frames = n * 2;
        }
    } else {    /* any other WAV: let SDL convert it (slower, but still works) */
        SDL_AudioCVT cvt;
        if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, AUDIO_S16LSB, 2, 44100) >= 0) {
            cvt.len = len; cvt.buf = SDL_malloc(len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
            if (cvt.buf) { memcpy(cvt.buf, buf, len); if (SDL_ConvertAudio(&cvt) == 0) { snd->pcm = (Sint16 *)cvt.buf; snd->frames = cvt.len_cvt / 4; } else SDL_free(cvt.buf); }
        }
    }
    SDL_FreeWAV(buf);
}

static void load_sounds(int rest) {   /* rest == 0: open audio + the boot chime; 1: everything else */
    static const char *names[SFX_COUNT] = { "move0", "move1", "move2", "move3", "move4", "move5", "move6", "move7",
        "open", "back", "no", "yip", "yip2", "stamp", "boot" };
    if (!rest) {
        SDL_AudioSpec want = {0}, got;
        want.freq = 44100; want.format = AUDIO_S16LSB; want.channels = 2; want.samples = 1024; want.callback = mix_cb;
        audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &got, 0);
        if (!audio_dev) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return; }
        SDL_PauseAudioDevice(audio_dev, 0);
    }
    if (!audio_dev) return;
    for (int i = 0; i < SFX_COUNT; i++) {
        if ((i == SFX_BOOT) == rest) continue;
        char p[512]; snprintf(p, sizeof p, "%ssfx/%s.wav", plat_root(), names[i]);
        load_wav(&sounds[i], p);
    }
}

/* Boot timing: one line per start appended to PSP/LANTERN/boot_log.txt (ms since the system timer started) */
static unsigned bt[8]; static int nbt; static unsigned slowest, slowest_at;
static void mark(void) { if (nbt < 8) bt[nbt++] = plat_ms_now(); }
static void write_boot_log(void) {
    char p[512]; snprintf(p, sizeof p, "%sboot_log.txt", plat_root());
    FILE *f = fopen(p, "a"); if (!f) return;
    Clock c; plat_clock(&c);
    fprintf(f, "%04d-%02d-%02d %02d:%02d main %u ms | sdl %u font %u sound %u data %u ui %u first frame %u | total in launcher %u ms | slowest frame in the next 8 s: %u ms at +%u ms\n",
        c.year, c.mon, c.day, c.hour, c.min, bt[0], bt[1] - bt[0], bt[2] - bt[1], bt[3] - bt[2], bt[4] - bt[3], bt[5] - bt[4], bt[6] - bt[5], bt[6] - bt[0], slowest, slowest_at);
    fclose(f);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    mark();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    plat_init();
    int scale = plat_is_psp() ? 1 : (getenv("LANTERN_SCALE") ? atoi(getenv("LANTERN_SCALE")) : 2);
    SDL_Window *win = SDL_CreateWindow("Lantern Market", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCR_W * scale, SCR_H * scale, 0);
    SDL_Renderer *r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!r) r = SDL_CreateRenderer(win, -1, 0);
    if (scale != 1) SDL_RenderSetLogicalSize(r, SCR_W, SCR_H);

    char fontpath[512]; snprintf(fontpath, sizeof fontpath, "%sfont.bin", plat_root());
    mark();
    if (gfx_init(r, fontpath) < 0) { fprintf(stderr, "font missing: %s\n", fontpath); return 1; }
    mark();
    load_sounds(0);
    mark();
    data_load();
    mark();
    ui_init(SDL_GetTicks());
    mark();
    int frames = 0, logged = 0; unsigned last_frame = 0;

    int pressed[B_COUNT];
    for (;;) {
        Uint32 now = SDL_GetTicks();
        if (!plat_poll(pressed, now)) break;
        ui_update(pressed, now);
        ui_draw(now);
        plat_before_present(r, now);
        SDL_RenderPresent(r);
        Uint32 fend = plat_ms_now();
        if (++frames == 1) { mark(); load_sounds(1); }
        else if (fend - bt[6] < 8000) { if (fend - last_frame > slowest) { slowest = fend - last_frame; slowest_at = fend - bt[6]; } }
        else if (!logged) { logged = 1; write_boot_log(); }
        last_frame = fend;
        if (!plat_is_psp()) SDL_Delay(1); /* vsync paces the PSP */
    }
    gfx_quit();
    if (audio_dev) SDL_CloseAudioDevice(audio_dev);
    SDL_Quit();
    return 0;
}
