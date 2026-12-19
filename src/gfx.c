#include "gfx.h"
#include <zlib.h>
#include <SDL_image.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

SDL_Renderer *R;
float g_alpha = 1.f, g_dx = 0, g_dy = 0;

/* ---------- the baked font ----------
   font.bin holds every glyph of DotGothic16 (our font.ttf cut) pre-rendered at 16 and 32 px, plus the
   fi/fl ligatures, so the launcher doesn't need FreeType + HarfBuzz (about 2.5 MB off the PSP file, which
   loads at roughly 1.5 MB/s). Made by tools/bake_font.sh from data/font.ttf; strings come out pixel-identical
   to what SDL_ttf drew. Format: "LFZ1", raw length, zlib data of: "LFN1", then per size: height, count,
   glyphs {cp u32, adv/w/h/pad s16, alpha w*h}, ligature count, ligatures {a u32, b u32, adv/w/h/pad, alpha}. */
typedef struct { unsigned cp; short adv, w, h; const unsigned char *a; } Glyph;
typedef struct { unsigned a, b; Glyph g; } Lig;
typedef struct { int height, n, nl; Glyph *g; Lig *l; } Face;
static Face faces[2];       /* 16 px, 32 px */
static unsigned char *fontdata;

static int load_font(const char *path) {
    SDL_RWops *rw = SDL_RWFromFile(path, "rb"); if (!rw) return -1;
    Sint64 len = SDL_RWsize(rw); unsigned char *z = malloc(len > 0 ? len : 1);
    if (len < 8 || SDL_RWread(rw, z, 1, len) != (size_t)len || memcmp(z, "LFZ1", 4)) { SDL_RWclose(rw); free(z); return -1; }
    SDL_RWclose(rw);
    uLongf raw = z[4] | z[5] << 8 | z[6] << 16 | (unsigned)z[7] << 24;
    fontdata = malloc(raw);
    int ok = uncompress(fontdata, &raw, z + 8, (uLong)(len - 8)) == Z_OK; free(z);
    if (!ok || memcmp(fontdata, "LFN1", 4)) return -1;
    const unsigned char *p = fontdata + 4;
#define RD32(v) do { memcpy(&(v), p, 4); p += 4; } while (0)
    for (int s = 0; s < 2; s++) {
        Face *f = &faces[s];
        RD32(f->height); RD32(f->n);
        f->g = calloc(f->n, sizeof(Glyph));
        for (int i = 0; i < f->n; i++) {
            Glyph *g = &f->g[i]; short h[4];
            RD32(g->cp); memcpy(h, p, 8); p += 8; g->adv = h[0]; g->w = h[1]; g->h = h[2];
            g->a = p; p += g->w * g->h;
        }
        RD32(f->nl);
        f->l = calloc(f->nl ? f->nl : 1, sizeof(Lig));
        for (int i = 0; i < f->nl; i++) {
            Lig *l = &f->l[i]; short h[4];
            RD32(l->a); RD32(l->b); memcpy(h, p, 8); p += 8; l->g.adv = h[0]; l->g.w = h[1]; l->g.h = h[2];
            l->g.a = p; p += l->g.w * l->g.h;
        }
    }
#undef RD32
    return 0;
}

static const Glyph *find_glyph(const Face *f, unsigned cp) {   /* glyphs are sorted by code point */
    int lo = 0, hi = f->n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (f->g[m].cp == cp) return &f->g[m]; if (f->g[m].cp < cp) lo = m + 1; else hi = m - 1; }
    return NULL;
}
static unsigned next_cp(const unsigned char **pp) {
    const unsigned char *p = *pp; unsigned c; int l;
    if (*p < 0x80) { c = *p; l = 1; } else if (*p < 0xE0) { c = (*p & 31) << 6 | (p[1] & 63); l = 2; }
    else if (*p < 0xF0) { c = (*p & 15) << 12 | (p[1] & 63) << 6 | (p[2] & 63); l = 3; }
    else { c = (*p & 7) << 18 | (p[1] & 63) << 12 | (p[2] & 63) << 6 | (p[3] & 63); l = 4; }
    for (int i = 1; i < l; i++) if (!p[i]) { l = i; break; }
    *pp = p + l; return c;
}
/* lay out a string: glyphs and their x positions; returns the width SDL_ttf would have given */
static int layout(const Face *f, const char *s, const Glyph **gs, int *xs, int max, int *count) {
    const unsigned char *p = (const unsigned char *)s; int x = 0, mw = 0, n = 0;
    while (*p) {
        unsigned c = next_cp(&p); const Glyph *g = NULL;
        if (*p) for (int i = 0; i < f->nl; i++) if (f->l[i].a == c && f->l[i].b == *p) { g = &f->l[i].g; p++; break; }
        if (!g) g = find_glyph(f, c);
        if (!g) continue;                        /* not in the font: draws as nothing, as before */
        if (n < max) { gs[n] = g; xs[n] = x; n++; }
        if (x + g->w > mw) mw = x + g->w;
        x += g->adv;
    }
    *count = n;
    return x > mw ? x : mw;
}

static SDL_Surface *render_string(const Face *f, const char *s) {
    static const Glyph *gs[512]; static int xs[512]; int n;
    int W = layout(f, s, gs, xs, 512, &n), H = f->height;
    if (W <= 0) return NULL;
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) return NULL;
    SDL_FillRect(surf, NULL, 0x00FFFFFFu);
    for (int i = 0; i < n; i++) {
        const Glyph *g = gs[i];
        for (int y = 0; y < g->h && y < H; y++) {
            Uint32 *row = (Uint32 *)((Uint8 *)surf->pixels + y * surf->pitch);
            for (int x = 0; x < g->w; x++) {
                int X = xs[i] + x; if (X < 0 || X >= W) continue;
                unsigned a = g->a[y * g->w + x];
                if (a > row[X] >> 24) row[X] = a << 24 | 0xFFFFFFu;
            }
        }
    }
    return surf;
}

/* ---------- text texture cache ---------- */
typedef struct { char *s; int size; SDL_Texture *t; float w, h; Uint32 used; } Entry;

/* DotGothic16 is drawn on a 16 px grid and only looks right at 16, 32, 48...
   Other sizes are drawn from the 16 or 32 px glyphs and scaled down smoothly. */
static int src_size(int size) { return size > 16 ? 32 : 16; }
static const Face *face_for(int rs) { return &faces[rs == 32 ? 1 : 0]; }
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
    if (!*s || !faces[0].n) return NULL;
    SDL_Surface *surf = render_string(face_for(rs), s);
    if (!surf) return NULL;
    best->t = SDL_CreateTextureFromSurface(R, surf);
    SDL_SetTextureBlendMode(best->t, SDL_BLENDMODE_BLEND);
    if (rs != size) SDL_SetTextureScaleMode(best->t, SDL_ScaleModeLinear);
    best->w = surf->w * (float)size / rs; best->h = surf->h * (float)size / rs;
    SDL_FreeSurface(surf);
    best->s = strdup(s); best->size = size; best->used = tick;
    return best;
}

int gfx_init(SDL_Renderer *r, const char *fontpath) {
    R = r;
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    return load_font(fontpath);
}

void gfx_quit(void) {
    for (int i = 0; i < CACHE; i++) if (cache[i].s) { free(cache[i].s); SDL_DestroyTexture(cache[i].t); }
    for (int s = 0; s < 2; s++) { free(faces[s].g); free(faces[s].l); }
    free(fontdata);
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
int text_h(int size) { int rs = src_size(size); const Face *f = face_for(rs); return f->height ? (int)(f->height * size / rs + 0.5f) : size; }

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
