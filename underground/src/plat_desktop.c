/* Desktop side of plat.h (macOS / Linux, SDL2). Opens a 2x window, maps the keyboard to PSP buttons.
   For automated screenshots set UG_SCRIPT, e.g.
     UG_SCRIPT="w60,h:right:30,p:square,s:shot1" ./underground
   w<N> wait N frames | h:<button>:<N> hold a button N frames | p:<button> tap | s:<name> save shots/<name>.ppm
   With a script the game runs with no window and no sound, as fast as it can, then quits. */
#ifndef __PSP__
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat.h"
#include "r3d.h"

static SDL_Window *win; static SDL_Renderer *ren; static SDL_Texture *tex;
static const char *script; static int s_wait, s_hold_frames; static unsigned s_hold, s_tap;
static struct { const char *n; unsigned b; } names[] = { {"up",B_UP},{"down",B_DOWN},{"left",B_LEFT},{"right",B_RIGHT},
    {"cross",B_CROSS},{"circle",B_CIRCLE},{"square",B_SQUARE},{"triangle",B_TRIANGLE},{"l",B_L},{"r",B_R},
    {"start",B_START},{"select",B_SELECT},{"lr",B_L|B_R},{"lrt",B_L|B_R|B_TRIANGLE},{"upright",B_UP|B_RIGHT},
    {"upleft",B_UP|B_LEFT},{"downright",B_DOWN|B_RIGHT},{"downleft",B_DOWN|B_LEFT},{0,0} };
static unsigned btn(const char *s, int n) {
    for (int i = 0; names[i].n; i++) if ((int)strlen(names[i].n) == n && !strncmp(names[i].n, s, n)) return names[i].b;
    return 0;
}
void plat_init(void) {
    script = getenv("UG_SCRIPT");
    if (script) { SDL_Init(SDL_INIT_TIMER); return; }
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER);
    win = SDL_CreateWindow("Toffee Underground", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCR_W * 2, SCR_H * 2, SDL_WINDOW_RESIZABLE);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, SCR_W, SCR_H);
}
static void shot(const char *name, int n) {
    char path[256]; snprintf(path, sizeof path, "shots/%.*s.ppm", n, name);
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SCR_W, SCR_H);
    unsigned *p = r_soft_pixels();
    for (int i = 0; i < SCR_W * SCR_H; i++) { unsigned char c[3] = { p[i] & 255, p[i] >> 8 & 255, p[i] >> 16 & 255 }; fwrite(c, 1, 3, f); }
    fclose(f);
}
static int script_step(Input *in) {
    static unsigned prev;
    s_tap = 0;
    while (s_wait == 0 && s_hold_frames == 0) {
        if (!*script) return 0;
        const char *e = strchr(script, ','); int n = e ? (int)(e - script) : (int)strlen(script);
        if (script[0] == 'w') s_wait = atoi(script + 1);
        else if (script[0] == 's') shot(script + 2, n - 2);
        else if (script[0] == 'p') { s_tap = btn(script + 2, n - 2); s_wait = 2; }
        else if (script[0] == 'h') { const char *c2 = memchr(script + 2, ':', n - 2); s_hold = btn(script + 2, (int)(c2 - script - 2)); s_hold_frames = atoi(c2 + 1); }
        script += n + (e ? 1 : 0);
    }
    unsigned h = s_tap;
    if (s_hold_frames > 0) { h |= s_hold; s_hold_frames--; } else if (s_wait > 0) s_wait--;
    in->held = h; in->pressed = h & ~prev; prev = h; in->ax = in->ay = 0;
    return 1;
}
int plat_poll(Input *in) {
    static unsigned prev;
    if (script) return script_step(in);
    SDL_Event e; while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) return 0;
    const Uint8 *k = SDL_GetKeyboardState(0); unsigned h = 0;
    if (k[SDL_SCANCODE_UP]) h |= B_UP;       if (k[SDL_SCANCODE_DOWN]) h |= B_DOWN;
    if (k[SDL_SCANCODE_LEFT]) h |= B_LEFT;   if (k[SDL_SCANCODE_RIGHT]) h |= B_RIGHT;
    if (k[SDL_SCANCODE_J] || k[SDL_SCANCODE_BACKSPACE]) h |= B_CROSS;
    if (k[SDL_SCANCODE_K] || k[SDL_SCANCODE_RETURN]) h |= B_CIRCLE;
    if (k[SDL_SCANCODE_U]) h |= B_SQUARE;    if (k[SDL_SCANCODE_I]) h |= B_TRIANGLE;
    if (k[SDL_SCANCODE_Q]) h |= B_L;         if (k[SDL_SCANCODE_W]) h |= B_R;
    if (k[SDL_SCANCODE_SPACE]) h |= B_START; if (k[SDL_SCANCODE_TAB]) h |= B_SELECT;
    if (k[SDL_SCANCODE_ESCAPE]) return 0;
    in->held = h; in->pressed = h & ~prev; prev = h; in->ax = in->ay = 0;
    return 1;
}
float plat_dt(void) { return 1.0f / 60.0f; }
void lantern_snap(const unsigned *px, int stride); int lantern_snap_wanted(void);
void plat_present(void) {
    if (lantern_snap_wanted()) lantern_snap(r_soft_pixels(), SCR_W);       /* a photo for the launcher */
    if (script) return;
    SDL_UpdateTexture(tex, 0, r_soft_pixels(), SCR_W * 4);
    SDL_RenderClear(ren); SDL_RenderCopy(ren, tex, 0, 0); SDL_RenderPresent(ren);
    static Uint32 last; Uint32 now = SDL_GetTicks();            /* cap at 60 fps even if vsync is off or faster */
    if (now - last < 16) SDL_Delay(16 - (now - last));
    last = SDL_GetTicks();
}
static void (*g_mix)(short *, int);
static void audio_cb(void *ud, Uint8 *stream, int len) { g_mix((short *)stream, len / 4); }
void plat_audio_start(void (*mix)(short *, int)) {
    if (script) return;
    g_mix = mix;
    SDL_AudioSpec want = { 0 }; want.freq = 44100; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = audio_cb;
    if (SDL_OpenAudio(&want, 0) == 0) SDL_PauseAudio(0);
}
const char *plat_save_path(void) { return "save.txt"; }
void plat_quit(void) { exit(0); }
#endif
