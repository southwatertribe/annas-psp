/* Desktop build: keyboard controls plus a scripted mode for automated screenshots.
   LANTERN_SCRIPT="w3500,s:home,down,o,w600,s:games,quit"  LANTERN_SHOTS=dir
   LANTERN_TIME="2026-12-15 18:30"  LANTERN_BATT=82  LANTERN_CHG=0 */
#ifndef __PSP__
#include "plat.h"
#include <SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *script; static Uint32 wait_until;
static char pending_shot[128];
static int batt = 82, chg = 0;

int plat_init(void) {
    script = getenv("LANTERN_SCRIPT");
    if (getenv("LANTERN_BATT")) batt = atoi(getenv("LANTERN_BATT"));
    if (getenv("LANTERN_CHG")) chg = atoi(getenv("LANTERN_CHG"));
    return 0;
}
int plat_is_psp(void) { return 0; }
unsigned plat_ms_now(void) { return SDL_GetTicks(); }

static int btn_by_name(const char *n) {
    static const char *names[] = {"up","down","left","right","o","x","tri","sq","l","r","start","select"};
    for (int i = 0; i < B_COUNT; i++) if (strcmp(n, names[i]) == 0) return i;
    return -1;
}

/* run script tokens until a wait; returns 0 on quit */
static int step_script(int *pressed, Uint32 now) {
    if (!script || now < wait_until || pending_shot[0]) return 1;
    while (*script) {
        char tok[128]; int n = 0;
        while (*script && *script != ',' && n < 127) tok[n++] = *script++;
        tok[n] = 0; if (*script == ',') script++;
        if (tok[0] == 'w' && tok[1] >= '0' && tok[1] <= '9') { wait_until = now + atoi(tok + 1); return 1; }
        if (strncmp(tok, "s:", 2) == 0) { strcpy(pending_shot, tok + 2); return 1; }
        if (strncmp(tok, "bat:", 4) == 0) { batt = atoi(tok + 4); continue; }
        if (strncmp(tok, "chg:", 4) == 0) { chg = atoi(tok + 4); continue; }
        if (strcmp(tok, "quit") == 0) return 0;
        int b = btn_by_name(tok);
        if (b >= 0) { pressed[b] = 1; wait_until = now + 120; return 1; }
        fprintf(stderr, "script: unknown token %s\n", tok);
    }
    return 1;
}

int plat_poll(int *pressed, Uint32 now) {
    memset(pressed, 0, sizeof(int) * B_COUNT);
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) return 0;
        if (e.type == SDL_KEYDOWN) {
            int b = -1;
            switch (e.key.keysym.sym) {
            case SDLK_UP: b = B_UP; break; case SDLK_DOWN: b = B_DOWN; break;
            case SDLK_LEFT: b = B_LEFT; break; case SDLK_RIGHT: b = B_RIGHT; break;
            case SDLK_k: case SDLK_RETURN: b = B_O; break;
            case SDLK_j: case SDLK_BACKSPACE: b = B_X; break;
            case SDLK_i: b = B_TRI; break; case SDLK_u: b = B_SQ; break;
            case SDLK_q: b = B_L; break; case SDLK_e: b = B_R; break;
            case SDLK_SPACE: b = B_START; break;
            case SDLK_LSHIFT: case SDLK_RSHIFT: b = B_SELECT; break;
            case SDLK_ESCAPE: return 0;
            }
            if (b >= 0 && (!e.key.repeat || b <= B_RIGHT)) pressed[b] = 1;
        }
    }
    return step_script(pressed, now);
}

void plat_before_present(SDL_Renderer *r, Uint32 now) {
    (void)now;
    if (!pending_shot[0]) return;
    const char *dir = getenv("LANTERN_SHOTS"); char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir ? dir : ".", pending_shot);
    int w, h; SDL_GetRendererOutputSize(r, &w, &h);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    IMG_SavePNG(s, path);
    SDL_FreeSurface(s);
    pending_shot[0] = 0;
}

int plat_battery(int *charging) { if (charging) *charging = chg; return batt; }

void plat_clock(Clock *c) {
    const char *ft = getenv("LANTERN_TIME");
    if (ft) { sscanf(ft, "%d-%d-%d %d:%d", &c->year, &c->mon, &c->day, &c->hour, &c->min);
        struct tm tmv = {0}; tmv.tm_year = c->year - 1900; tmv.tm_mon = c->mon - 1; tmv.tm_mday = c->day; tmv.tm_hour = 12;
        mktime(&tmv); c->wday = tmv.tm_wday; return; }
    time_t t = time(NULL); struct tm *tm = localtime(&t);
    c->year = tm->tm_year + 1900; c->mon = tm->tm_mon + 1; c->day = tm->tm_mday;
    c->wday = tm->tm_wday; c->hour = tm->tm_hour; c->min = tm->tm_min;
}

const char *plat_ms(void) { const char *m = getenv("LANTERN_MS"); return m ? m : "./ms0/"; }
const char *plat_root(void) { static char p[512]; snprintf(p, sizeof p, "%sPSP/LANTERN/", plat_ms()); return p; }

void plat_launch(const char *path, GameKind kind) { printf("[launch] kind=%d %s\n", kind, path); }
void plat_exit_xmb(void) { printf("[exit to XMB]\n"); }
void plat_sleep(void) { printf("[sleep]\n"); }
#endif
