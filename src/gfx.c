#include "gfx.h"
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

SDL_Renderer *R;
float g_alpha = 1.f, g_dx = 0, g_dy = 0;

#define NSIZES 64
static TTF_Font *fonts[NSIZES];
static char fontfile[256];

static TTF_Font *font(int size) {
    if (size < 4) size = 4;
    if (size >= NSIZES) size = NSIZES - 1;
    if (!fonts[size]) {
        fonts[size] = TTF_OpenFont(fontfile, size);
        if (fonts[size]) TTF_SetFontHinting(fonts[size], TTF_HINTING_NONE);
    }
    return fonts[size];
}

/* ---------- text texture cache ---------- */
typedef struct { char *s; int size; SDL_Texture *t; float w, h; Uint32 used; } Entry;

/* DotGothic16 is drawn on a 16 px grid and only looks right at 16, 32, 48...
   Other sizes are rendered at the next multiple of 16 and scaled down smoothly. */
static int src_size(int size) { int r = (size + 15) / 16 * 16; return r < 16 ? 16 : r; }
#define CACHE 512
static Entry cache[CACHE];
static Uint32 tick;

static unsigned hash(const char *s, int size) {
    unsigned h = 2166136261u ^ (unsigned)size;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static Entry *get_text(const char *s, int size) {
    unsigned h = hash(s, size) % CACHE;
    tick++;
    for (int i = 0; i < 8; i++) {
        Entry *e = &cache[(h + i) % CACHE];
        if (e->s && e->size == size && strcmp(e->s, s) == 0) { e->used = tick; return e; }
    }
    /* pick an empty or the least recently used slot in the probe window */
    Entry *best = NULL;
    for (int i = 0; i < 8; i++) {
        Entry *e = &cache[(h + i) % CACHE];
        if (!e->s) { best = e; break; }
        if (!best || e->used < best->used) best = e;
    }
    if (best->s) { free(best->s); SDL_DestroyTexture(best->t); best->s = NULL; best->t = NULL; }
    int rs = src_size(size);
    TTF_Font *f = font(rs);
    if (!f || !*s) return NULL;
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface *surf = TTF_RenderUTF8_Blended(f, s, white);
    if (!surf) return NULL;
    best->t = SDL_CreateTextureFromSurface(R, surf);
    if (rs != size) SDL_SetTextureScaleMode(best->t, SDL_ScaleModeLinear);
    best->w = surf->w * (float)size / rs; best->h = surf->h * (float)size / rs;
    SDL_FreeSurface(surf);
    best->s = strdup(s); best->size = size; best->used = tick;
    return best;
}

int gfx_init(SDL_Renderer *r, const char *fontpath) {
    R = r;
    strncpy(fontfile, fontpath, sizeof fontfile - 1);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    if (TTF_Init() < 0) return -1;
    return font(16) ? 0 : -1;
}

void gfx_quit(void) {
    for (int i = 0; i < CACHE; i++) if (cache[i].s) { free(cache[i].s); SDL_DestroyTexture(cache[i].t); }
    for (int i = 0; i < NSIZES; i++) if (fonts[i]) TTF_CloseFont(fonts[i]);
    TTF_Quit();
}

static SDL_Color colr(unsigned col, float a) {
    SDL_Color c = { (col >> 16) & 255, (col >> 8) & 255, col & 255, (Uint8)(clamp01(a * g_alpha) * 255) };
    return c;
}

void gfx_clear(unsigned col) {
    SDL_SetRenderDrawColor(R, (col >> 16) & 255, (col >> 8) & 255, col & 255, 255);
    SDL_RenderClear(R);
}

/* Rectangles go through the same triangle path as every other shape: on the PSP renderer a
   FillRect drawn straight after RenderGeometry was being dropped. */
void rect(float x, float y, float w, float h, unsigned col, float a) {
    SDL_Color c = colr(col, a);
    if (!c.a || w <= 0 || h <= 0) return;
    x += g_dx; y += g_dy;
    SDL_Vertex v[4] = { {{x, y}, c, {0, 0}}, {{x + w, y}, c, {0, 0}}, {{x + w, y + h}, c, {0, 0}}, {{x, y + h}, c, {0, 0}} };
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    SDL_RenderGeometry(R, NULL, v, 4, idx, 6);
}

#define MAXV 128
static SDL_Vertex vb[MAXV * 3];

void ellipse(float cx, float cy, float rx, float ry, unsigned col, float a) {
    SDL_Color c = colr(col, a);
    if (!c.a || rx <= 0 || ry <= 0) return;
    int seg = (int)(rx + ry) + 8; if (seg > 48) seg = 48; if (seg < 10) seg = 10;
    cx += g_dx; cy += g_dy;
    int n = 0;
    for (int i = 0; i < seg; i++) {
        float a0 = (float)i / seg * 6.2831853f, a1 = (float)(i + 1) / seg * 6.2831853f;
        vb[n].position.x = cx; vb[n].position.y = cy; vb[n++].color = c;
        vb[n].position.x = cx + cosf(a0) * rx; vb[n].position.y = cy + sinf(a0) * ry; vb[n++].color = c;
        vb[n].position.x = cx + cosf(a1) * rx; vb[n].position.y = cy + sinf(a1) * ry; vb[n++].color = c;
    }
    SDL_RenderGeometry(R, NULL, vb, n, NULL, 0);
}

void circle(float cx, float cy, float r, unsigned col, float a) { ellipse(cx, cy, r, r, col, a); }

void ring(float cx, float cy, float r, float th, unsigned col, float a) {
    SDL_Color c = colr(col, a);
    if (!c.a) return;
    int seg = 40; cx += g_dx; cy += g_dy;
    int n = 0; float r2 = r - th;
    for (int i = 0; i < seg; i++) {
        float a0 = (float)i / seg * 6.2831853f, a1 = (float)(i + 1) / seg * 6.2831853f;
        float p[4][2] = { {cx + cosf(a0) * r, cy + sinf(a0) * r}, {cx + cosf(a1) * r, cy + sinf(a1) * r},
                          {cx + cosf(a1) * r2, cy + sinf(a1) * r2}, {cx + cosf(a0) * r2, cy + sinf(a0) * r2} };
        int idx[6] = {0, 1, 2, 0, 2, 3};
        for (int k = 0; k < 6; k++) { vb[n].position.x = p[idx[k]][0]; vb[n].position.y = p[idx[k]][1]; vb[n++].color = c; }
    }
    SDL_RenderGeometry(R, NULL, vb, n, NULL, 0);
}

void tri(float x1, float y1, float x2, float y2, float x3, float y3, unsigned col, float a) {
    SDL_Color c = colr(col, a);
    if (!c.a) return;
    SDL_Vertex v[3] = { {{x1 + g_dx, y1 + g_dy}, c, {0, 0}}, {{x2 + g_dx, y2 + g_dy}, c, {0, 0}}, {{x3 + g_dx, y3 + g_dy}, c, {0, 0}} };
    SDL_RenderGeometry(R, NULL, v, 3, NULL, 0);
}

void quad4(const float *p, unsigned col, float a) {
    tri(p[0], p[1], p[2], p[3], p[4], p[5], col, a);
    tri(p[0], p[1], p[4], p[5], p[6], p[7], col, a);
}

void thickline(float x1, float y1, float x2, float y2, float th, unsigned col, float a) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.001f) return;
    float nx = -dy / l * th / 2, ny = dx / l * th / 2;
    float p[8] = { x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny };
    quad4(p, col, a);
}

void qbez(float x0, float y0, float cx, float cy, float x1, float y1, float th, unsigned col, float a) {
    float px = x0, py = y0;
    const int N = 10;
    for (int i = 1; i <= N; i++) {
        float t = (float)i / N, u = 1 - t;
        float x = u * u * x0 + 2 * u * t * cx + t * t * x1;
        float y = u * u * y0 + 2 * u * t * cy + t * t * y1;
        thickline(px, py, x, y, th, col, a);
        circle(x, y, th / 2, col, a); /* round joins */
        px = x; py = y;
    }
}

void rrect(float x, float y, float w, float h, float rad, unsigned col, float a) {
    if (rad * 2 > h) rad = h / 2;
    if (rad * 2 > w) rad = w / 2;
    rect(x + rad, y, w - 2 * rad, h, col, a);
    rect(x, y + rad, rad, h - 2 * rad, col, a);
    rect(x + w - rad, y + rad, rad, h - 2 * rad, col, a);
    circle(x + rad, y + rad, rad, col, a);
    circle(x + w - rad, y + rad, rad, col, a);
    circle(x + rad, y + h - rad, rad, col, a);
    circle(x + w - rad, y + h - rad, rad, col, a);
}

/* ---------- text ---------- */
int text_h(int size) { int rs = src_size(size); TTF_Font *f = font(rs); return f ? (int)(TTF_FontHeight(f) * size / rs + 0.5f) : size; }

static int utf8_len(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
static int is_arrow(const char *p) { /* ◀ E2 97 80, ▶ E2 96 B6 */
    const unsigned char *u = (const unsigned char *)p;
    if (u[0] == 0xE2 && u[1] == 0x97 && u[2] == 0x80) return -1;
    if (u[0] == 0xE2 && u[1] == 0x96 && u[2] == 0xB6) return 1;
    return 0;
}

/* draw (or measure when draw==0) a run with no arrows */
static float run(float x, float y, const char *s, int len, int size, unsigned col, float a, float spacing, int draw) {
    char tmp[512];
    if (len <= 0) return 0;
    if (len > 511) len = 511;
    if (spacing == 0) {
        memcpy(tmp, s, len); tmp[len] = 0;
        Entry *e = get_text(tmp, size);
        if (!e) return 0;
        if (draw) {
            SDL_Color c = colr(col, a);
            SDL_SetTextureColorMod(e->t, c.r, c.g, c.b);
            SDL_SetTextureAlphaMod(e->t, c.a);
            SDL_FRect d = { roundf(x + g_dx), roundf(y + g_dy), e->w, e->h };
            SDL_RenderCopyF(R, e->t, NULL, &d);
        }
        return e->w;
    }
    float w = 0;
    for (int i = 0; i < len;) {
        int l = utf8_len((unsigned char)s[i]);
        float cw = run(x + w, y, s + i, l, size, col, a, 0, draw);
        if (s[i] == ' ') cw = size * 0.5f;
        w += cw + spacing;
        i += l;
    }
    return w - spacing;
}

static float text_impl(float x, float y, const char *s, int size, unsigned col, float a, float spacing, int draw) {
    float w = 0;
    const char *start = s, *p = s;
    while (*p) {
        int ar = is_arrow(p);
        if (ar) {
            w += run(x + w, y, start, (int)(p - start), size, col, a, spacing, draw);
            float ts = size * 0.55f, cy = y + text_h(size) / 2.f, x0 = x + w + 1;
            if (draw) {
                if (ar < 0) tri(x0 + ts, cy - ts / 2, x0 + ts, cy + ts / 2, x0, cy, col, a);
                else        tri(x0, cy - ts / 2, x0 + ts, cy, x0, cy + ts / 2, col, a);
            }
            w += ts + 2;
            p += 3; start = p;
        } else p += utf8_len((unsigned char)*p);
    }
    w += run(x + w, y, start, (int)(p - start), size, col, a, spacing, draw);
    return w;
}

float text(float x, float y, const char *s, int size, unsigned col, float a, float spacing) {
    return text_impl(x, y, s, size, col, a, spacing, 1);
}
float text_w(const char *s, int size, float spacing) { return text_impl(0, 0, s, size, 0, 0, spacing, 0); }

void text_center(float cx, float cy, const char *s, int size, unsigned col, float a, float scale) {
    Entry *e = get_text(s, size);
    if (!e) return;
    SDL_Color c = colr(col, a);
    SDL_SetTextureColorMod(e->t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(e->t, c.a);
    float w = e->w * scale, h = e->h * scale;
    SDL_FRect d = { cx - w / 2 + g_dx, cy - h / 2 + g_dy, w, h };
    SDL_RenderCopyF(R, e->t, NULL, &d);
}

float text_vert(float x, float y, const char *s, int size, unsigned col, float a, float spacing) {
    float yy = y;
    for (const char *p = s; *p;) {
        int l = utf8_len((unsigned char)*p);
        char tmp[8]; memcpy(tmp, p, l); tmp[l] = 0;
        float cw = text_w(tmp, size, 0);
        text(x + (size - cw) / 2, yy, tmp, size, col, a, 0);
        yy += size + spacing;
        p += l;
    }
    return yy - y;
}

int wrap(const char *s, int size, float maxw, char *buf, int bufsz, const char **lines, int maxlines) {
    int n = 0, bi = 0;
    const char *p = s;
    while (*p && n < maxlines) {
        /* one paragraph line at a time */
        char line[512]; int li = 0; int lastsp = -1; const char *lastsp_p = NULL;
        const char *q = p;
        while (*q && *q != '\n') {
            int l = utf8_len((unsigned char)*q);
            if (li + l >= 511) break;
            memcpy(line + li, q, l); line[li + l] = 0;
            if (text_w(line, size, 0) > maxw && li > 0) {
                if (lastsp > 0) { li = lastsp; q = lastsp_p + 1; }
                break;
            }
            if (*q == ' ') { lastsp = li; lastsp_p = q; }
            li += l; q += l;
        }
        line[li] = 0;
        if (bi + li + 1 > bufsz) break;
        memcpy(buf + bi, line, li + 1);
        lines[n++] = buf + bi; bi += li + 1;
        p = q;
        if (*p == '\n') p++;
    }
    return n;
}

/* ---------- textures ---------- */
SDL_Texture *tex_from_file(const char *path, int *w, int *h) {
    SDL_Surface *s = IMG_Load(path);
    if (!s) return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(R, s);
    if (w) *w = s->w;
    if (h) *h = s->h;
    SDL_FreeSurface(s);
    return t;
}

SDL_Texture *tex_from_mem(const void *data, int len, int *w, int *h) {
    SDL_RWops *rw = SDL_RWFromConstMem(data, len);
    SDL_Surface *s = IMG_Load_RW(rw, 1);
    if (!s) return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(R, s);
    if (w) *w = s->w;
    if (h) *h = s->h;
    SDL_FreeSurface(s);
    return t;
}

void blit(SDL_Texture *t, float x, float y, float w, float h, float a) {
    if (!t) return;
    SDL_SetTextureAlphaMod(t, (Uint8)(clamp01(a * g_alpha) * 255));
    SDL_FRect d = { x + g_dx, y + g_dy, w, h };
    SDL_RenderCopyF(R, t, NULL, &d);
}

float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
float ease_out(float t) { t = clamp01(t); return 1 - (1 - t) * (1 - t); }

float stamp_anim(Uint32 since, float *alpha) {
    if (since < 100) { if (alpha) *alpha = 0.35f; return 1.6f; }
    if (since < 200) { if (alpha) *alpha = 1; return 0.92f; }
    if (alpha) *alpha = 1;
    return 1.f;
}
