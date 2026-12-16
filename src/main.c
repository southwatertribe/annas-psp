/* Lantern Market: a custom launcher for Anna's PSP. */
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include "gfx.h"
#include "plat.h"
#include "data.h"
#include "ui.h"

static Mix_Chunk *sounds[SFX_COUNT];
static int audio_ok;

void sfx(int id) {
    if (audio_ok && id >= 0 && id < SFX_COUNT && sounds[id]) Mix_PlayChannel(-1, sounds[id], 0);
}

static void load_sounds(void) {
    static const char *names[SFX_COUNT] = { "move0", "move1", "move2", "move3", "move4", "move5", "move6", "move7",
        "open", "back", "no", "yip", "yip2", "stamp", "boot" };
    if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024) < 0) { fprintf(stderr, "audio: %s\n", Mix_GetError()); return; }
    Mix_AllocateChannels(12);
    audio_ok = 1;
    for (int i = 0; i < SFX_COUNT; i++) {
        char p[512]; snprintf(p, sizeof p, "%ssfx/%s.wav", plat_root(), names[i]);
        sounds[i] = Mix_LoadWAV(p);
        if (sounds[i]) Mix_VolumeChunk(sounds[i], MIX_MAX_VOLUME * 3 / 4);
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    plat_init();
    int scale = plat_is_psp() ? 1 : (getenv("LANTERN_SCALE") ? atoi(getenv("LANTERN_SCALE")) : 2);
    SDL_Window *win = SDL_CreateWindow("Lantern Market", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCR_W * scale, SCR_H * scale, 0);
    SDL_Renderer *r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!r) r = SDL_CreateRenderer(win, -1, 0);
    if (scale != 1) SDL_RenderSetLogicalSize(r, SCR_W, SCR_H);

    char fontpath[512]; snprintf(fontpath, sizeof fontpath, "%sfont.ttf", plat_root());
    if (gfx_init(r, fontpath) < 0) { fprintf(stderr, "font missing: %s\n", fontpath); return 1; }
    load_sounds();
    data_load();
    ui_init(SDL_GetTicks());

    int pressed[B_COUNT];
    for (;;) {
        Uint32 now = SDL_GetTicks();
        if (!plat_poll(pressed, now)) break;
        ui_update(pressed, now);
        ui_draw(now);
        plat_before_present(r, now);
        SDL_RenderPresent(r);
        if (!plat_is_psp()) SDL_Delay(1); /* vsync paces the PSP */
    }
    gfx_quit();
    if (audio_ok) Mix_CloseAudio();
    SDL_Quit();
    return 0;
}
