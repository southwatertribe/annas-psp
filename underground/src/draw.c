/* draw.c: everything visual that is not the level itself.
   - makes the small grainy textures in code (no image files to ship)
   - lamp lighting: every vertex colour is its base colour times the light reaching that point
   - boxes -> low-poly models (Toffee, rats, Momo, Lupe, Chispa)
   - particles (dust, chunks, smoke, rings, dropped hats) and floating popups
   - 2D: text in DotGothic16 from a baked atlas, panels, portraits, film grain */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "ug.h"
#include "assets.h"

int T_SOIL, T_FLOOR, T_BRICK, T_WOOD, T_PAPER, T_DOT, T_GRAIN, T_FONT, T_LUPE, T_MOMO, T_GREG, T_FOREMAN, T_TILE, T_RUST, T_MERC, T_CHIEF, T_SAMMY, T_ATAMAN, T_ANNA, T_CHAIR;
static int T_ART, T_SPR, art_loaded = -1;                                           /* one texture, refilled with whichever lost thing is on screen */

/* ---------------- textures ---------------- */
static unsigned th(unsigned x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; x ^= x >> 15; return x; }
static int tclamp(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static unsigned grey(int v) { v = tclamp(v); return RGB(v, v, v); }
static void make_textures(void) {
    static unsigned px[256 * 128];
    int x, y;
    /* soil: clumps, dark specks, a few pale pebbles */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        int v = 196 + (int)(th((x / 4) * 73 + (y / 4) * 911) % 40) - 20 + (int)(th(x * 131 + y * 7919) % 36) - 18;
        unsigned s = th(x * 17 + y * 6151 + 5);
        if (s % 41 == 0) v -= 70; if (s % 97 == 0) v += 50;
        px[y * 64 + x] = grey(v);
    }
    T_SOIL = r_tex_create(64, 64, px);
    /* packed-earth floor: flatter, with cracks */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        int v = 205 + (int)(th(x * 57 + y * 3331 + 9) % 28) - 14;
        if (th((x / 2) * 7 + (y / 2) * 1013) % 53 == 0) v -= 60;
        if ((x + (int)(th(y / 8) % 16)) % 32 == 0 && th(y * 3 + x) % 3) v -= 45;
        px[y * 64 + x] = grey(v);
    }
    T_FLOOR = r_tex_create(64, 64, px);
    /* brick */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        int row = y / 16, xx = (x + (row & 1) * 16) & 63, v = 190 + (int)(th((xx / 32) * 31 + row * 517) % 40) - 20 + (int)(th(x * 91 + y * 4447) % 20) - 10;
        if (y % 16 == 0 || xx % 32 == 0) v = 95 + (int)(th(x + y * 64) % 20);
        px[y * 64 + x] = grey(v);
    }
    T_BRICK = r_tex_create(64, 64, px);
    /* wood planks */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        int v = 200 + (int)(th((x / 16) * 77) % 30) - 15 + (int)(th(x * 3 + (y / 3) * 977) % 16) - 8;
        if (x % 16 == 0) v -= 70; if ((y + (x / 16) * 23) % 64 == 0) v -= 50;
        px[y * 64 + x] = grey(v);
    }
    T_WOOD = r_tex_create(64, 64, px);
    /* wallpaper: stripes with a small diamond motif, worn */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        int v = (x / 8) % 2 ? 214 : 190, dx = (x % 16) - 8, dy = (y % 16) - 8;
        if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) < 3) v += 30;
        v += (int)(th(x * 13 + y * 2203) % 22) - 11;
        if (th((x / 3) + (y / 3) * 211) % 61 == 0) v -= 40;
        px[y * 64 + x] = grey(v);
    }
    T_PAPER = r_tex_create(64, 64, px);
    /* soft dot for smoke, dust and glows */
    for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) {
        float d = sqrtf((x - 15.5f) * (x - 15.5f) + (y - 15.5f) * (y - 15.5f)) / 15.5f, a = d >= 1 ? 0 : (1 - d) * (1 - d);
        px[y * 32 + x] = RGBA(255, 255, 255, (int)(a * 255));
    }
    T_DOT = r_tex_create(32, 32, px);
    /* film grain */
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
        unsigned s = th(x * 7 + y * 12289 + 3); int v = (s & 1) ? 255 : 0;
        px[y * 64 + x] = RGBA(v, v, v, 40 + (s >> 8) % 120);
    }
    T_GRAIN = r_tex_create(64, 64, px);
    /* font atlas: 1 bit per pixel -> white with alpha */
    for (y = 0; y < 128; y++) for (x = 0; x < 256; x++) {
        int bit = font_bits[y * 32 + x / 8] >> (7 - (x & 7)) & 1;
        px[y * 256 + x] = bit ? 0xffffffffu : 0x00ffffffu;
    }
    T_FONT = r_tex_create(256, 128, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_lupe[pix_lupe[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_LUPE = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_momo[pix_momo[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_MOMO = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_greg[pix_greg[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_GREG = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_foreman[pix_foreman[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_FOREMAN = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_mercedes[pix_mercedes[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_MERC = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_chief[pix_chief[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_CHIEF = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_sammy[pix_sammy[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_SAMMY = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_ataman[pix_ataman[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_ATAMAN = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_anna[pix_anna[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_ANNA = r_tex_create(64, 64, px);
    for (int i = 0; i < 4096; i++) { const unsigned char *c = &pal_chairman[pix_chairman[i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
    T_CHAIR = r_tex_create(64, 64, px);
    /* Old Pipes floor: small square tiles, chipped, with dark grout and wet streaks */
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int v = 214 + (int)(th((x / 16) * 37 + (y / 16) * 1291) % 26) - 13 + (int)(th(x * 29 + y * 5813) % 14) - 7;
        if (x % 16 == 0 || y % 16 == 0) v = 110 + (int)(th(x * 3 + y) % 20);
        if (th((x / 4) * 11 + (y / 4) * 977 + 3) % 47 == 0) v -= 50;                 /* chips */
        if ((x * 3 + y) % 64 < 3 && th(y) % 2) v -= 25;                                /* streaks */
        px[y * 64 + x] = grey(v);
    }
    T_TILE = r_tex_create(64, 64, px);
    /* Old Pipes walls: big rusty-stained bricks, drips running down */
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int row = y / 11, xx = (x + (row & 1) * 11) % 64, v = 188 + (int)(th((xx / 22) * 41 + row * 733) % 50) - 25 + (int)(th(x * 97 + y * 3889) % 24) - 12;
        if (y % 11 == 0 || xx % 22 == 0) v = 80 + (int)(th(x + y * 64) % 20);
        if ((th(x / 2 + 99) % 9 == 0) && (int)(th(x / 2 + 7) % 64) < y) v -= 35;         /* rust runs */
        px[y * 64 + x] = grey(v);
    }
    T_RUST = r_tex_create(64, 64, px);
    T_ART = r_tex_create(64, 64, px);
    {   /* every lost thing as a sprite for the levels: its card drawing with the paper cut away and an ink outline round it, 8 to a row */
        static unsigned spr[512 * 256]; memset(spr, 0, sizeof spr);
        for (int id = 0; id < ART_COUNT && id < 32; id++) { int ox = (id % 8) * 64, oy = (id / 8) * 64;
            #define SOLID(x, y) ((x) >= 0 && (y) >= 0 && (x) < 64 && (y) < 64 && art_pix[id][(y) * 64 + (x)] != 0 && art_pix[id][(y) * 64 + (x)] != 2 && art_pix[id][(y) * 64 + (x)] != 3)
            for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { unsigned *o = &spr[(oy + y) * 512 + ox + x];
                if (SOLID(x, y)) { const unsigned char *c = &art_pal[id][art_pix[id][y * 64 + x] * 3]; *o = RGB(c[0], c[1], c[2]); }
                else if (SOLID(x - 1, y) || SOLID(x + 1, y) || SOLID(x, y - 1) || SOLID(x, y + 1)) *o = RGB(31,26,23); }
            #undef SOLID
        }
        T_SPR = r_tex_create(512, 256, spr);
    }
}
void ui_thing_art(int id, float x, float y, float size) {
    if (id < 0 || id >= ART_COUNT) return;
    if (id != art_loaded) {                                                 /* only redraws the texture when the card changes */
        static unsigned px[4096];
        for (int i = 0; i < 4096; i++) { const unsigned char *c = &art_pal[id][art_pix[id][i] * 3]; px[i] = RGB(c[0], c[1], c[2]); }
        d_flush(); r_tex_update(T_ART, px); art_loaded = id;
    }
    ui_image(T_ART, x, y, size, size, 0xffffffffu);
}

/* ---------------- vertex batch ---------------- */
#define VB_MAX 3072
static Vtx vb[VB_MAX]; static int vn; static int b_tex = -1, b_blend;
int g_vstat;
void d_flush(void) { g_vstat += vn; if (vn) { r_tex(b_tex); r_blend(b_blend); r_tris(vb, vn); vn = 0; } }
void d_tex(int t) { if (t != b_tex) { d_flush(); b_tex = t; } }
void d_blend(int m) { if (m != b_blend) { d_flush(); b_blend = m; } }
static Vtx *vput(float x, float y, float z, float u, float v, unsigned c) {
    Vtx *p = &vb[vn++]; p->x = x; p->y = y; p->z = z; p->u = u; p->v = v; p->color = c; return p;
}
static void need(int n) { if (vn + n > VB_MAX) d_flush(); }

/* ---------------- lighting ---------------- */
typedef struct { float x, y, z, inv_r2, r, g, b; } Light;
static Light lights[8]; static int nlights; static float amb[3];
void lights_reset(float r, float g, float b) { amb[0] = r; amb[1] = g; amb[2] = b; nlights = 0; }
void light_add(float x, float y, float z, float radius, float r, float g, float b) {
    if (nlights >= 8 || radius <= 0.01f) return;
    Light *l = &lights[nlights++]; l->x = x; l->y = y; l->z = z; l->inv_r2 = 1.0f / (radius * radius); l->r = r; l->g = g; l->b = b;
}
float d_light_k = 1;                                                        /* scales all light on what is drawn next: a boss intro darkens the room but not the boss */
unsigned lit(float x, float y, float z, unsigned base, float face) {
    float r = amb[0], g = amb[1], b = amb[2];
    for (int i = 0; i < nlights; i++) {
        Light *l = &lights[i];
        float dx = x - l->x, dy = y - l->y, dz = z - l->z, a = 1.0f - (dx * dx + dy * dy + dz * dz) * l->inv_r2;
        if (a <= 0) continue;
        a *= a; r += l->r * a; g += l->g * a; b += l->b * a;
    }
    face *= d_light_k;
    int ir = (int)((base & 255) * r * face), ig = (int)((base >> 8 & 255) * g * face), ib = (int)((base >> 16 & 255) * b * face);
    if (ir > 255) ir = 255; if (ig > 255) ig = 255; if (ib > 255) ib = 255;
    return (base & 0xff000000u) | (ib << 16) | (ig << 8) | ir;
}
void d_quad(const float p[4][3], unsigned base, float face, float u0, float v0, float u1, float v1) {
    unsigned c[4]; need(6);
    for (int i = 0; i < 4; i++) c[i] = lit(p[i][0], p[i][1], p[i][2], base, face);
    vput(p[0][0], p[0][1], p[0][2], u0, v0, c[0]); vput(p[1][0], p[1][1], p[1][2], u1, v0, c[1]); vput(p[2][0], p[2][1], p[2][2], u1, v1, c[2]);
    vput(p[0][0], p[0][1], p[0][2], u0, v0, c[0]); vput(p[2][0], p[2][1], p[2][2], u1, v1, c[2]); vput(p[3][0], p[3][1], p[3][2], u0, v1, c[3]);
}
void d_quad_raw(const float p[4][3], unsigned c) {
    need(6);
    vput(p[0][0], p[0][1], p[0][2], 0, 0, c); vput(p[1][0], p[1][1], p[1][2], 1, 0, c); vput(p[2][0], p[2][1], p[2][2], 1, 1, c);
    vput(p[0][0], p[0][1], p[0][2], 0, 0, c); vput(p[2][0], p[2][1], p[2][2], 1, 1, c); vput(p[3][0], p[3][1], p[3][2], 0, 1, c);
}

/* ---------------- boxes ---------------- */
static float pv_x, pv_y, pv_z, pv_c = 1, pv_s, pv_k = 1; static int pv_flash;
void d_pivot(float x, float y, float z, float yaw, float scale) { pv_x = x; pv_y = y; pv_z = z; pv_c = cosf(yaw); pv_s = sinf(yaw); pv_k = scale; }
static void box(float cx, float cy, float cz, float sx, float sy, float sz, unsigned color, int glow) {
    static const signed char F[5][4][3] = {
        {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},      /* top */
        {{1,-1,-1},{1,-1,1},{1,1,1},{1,1,-1}},      /* +x */
        {{-1,-1,-1},{-1,-1,1},{-1,1,1},{-1,1,-1}},  /* -x */
        {{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}},      /* +z */
        {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1}} };/* -z */
    static const float shade[5] = { 1.0f, 0.82f, 0.6f, 0.74f, 0.55f };
    float w[8][3]; int i = 0;
    if (pv_flash == 2) color = (color & 0xff000000u) | (RGB(176,216,240) & 0x00ffffffu);   /* frozen solid */
    else if (pv_flash) color = (color & 0xff000000u) | 0x00ffffffu;
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) for (int c = -1; c <= 1; c += 2, i++) {
        float lx = cx + a * sx * 0.5f, ly = cy + b * sy * 0.5f, lz = cz + c * sz * 0.5f;
        w[i][0] = pv_x + (lx * pv_c - lz * pv_s) * pv_k; w[i][1] = pv_y + ly * pv_k; w[i][2] = pv_z + (lx * pv_s + lz * pv_c) * pv_k;
    }
    for (int f = 0; f < 5; f++) {
        float q[4][3];
        for (int k = 0; k < 4; k++) { int id = ((F[f][k][0] > 0) << 2) | ((F[f][k][1] > 0) << 1) | (F[f][k][2] > 0); memcpy(q[k], w[id], sizeof q[k]); }
        if (glow) d_quad_raw(q, color); else d_quad(q, color, shade[f], 0, 0, 1, 1);
    }
}
void d_box(float cx, float cy, float cz, float sx, float sy, float sz, unsigned c) { box(cx, cy, cz, sx, sy, sz, c, 0); }
void d_box_glow(float cx, float cy, float cz, float sx, float sy, float sz, unsigned c) { box(cx, cy, cz, sx, sy, sz, c, 1); }

/* ---------------- camera, billboards ---------------- */
static float cam_e[3], cam_r[3], cam_u[3], cam_f[3], cam_t;
void d_cam_set(float fov, const float eye[3], const float at[3]) {
    float f[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] }, l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    f[0] /= l; f[1] /= l; f[2] /= l;
    float s[3] = { -f[2], 0, f[0] }; l = sqrtf(s[0] * s[0] + s[2] * s[2]); s[0] /= l; s[2] /= l;
    cam_u[0] = s[1] * f[2] - s[2] * f[1]; cam_u[1] = s[2] * f[0] - s[0] * f[2]; cam_u[2] = s[0] * f[1] - s[1] * f[0];
    if (r_roll != 0) { float c = cosf(r_roll), sn = sinf(r_roll); for (int i = 0; i < 3; i++) { float a = s[i], b = cam_u[i]; s[i] = a * c + b * sn; cam_u[i] = b * c - a * sn; } }   /* a tilted camera (r3d.h) */
    memcpy(cam_e, eye, sizeof cam_e); memcpy(cam_r, s, sizeof s); memcpy(cam_f, f, sizeof f);
    cam_t = 1.0f / tanf(fov * 3.14159265f / 360.0f);
    d_flush(); r_camera(fov, eye, at);
}
int world_to_screen(float x, float y, float z, float *sx, float *sy) {
    float rx = x - cam_e[0], ry = y - cam_e[1], rz = z - cam_e[2];
    float cz = rx * cam_f[0] + ry * cam_f[1] + rz * cam_f[2]; if (cz < 0.3f) return 0;
    *sx = SCR_W / 2 + (rx * cam_r[0] + ry * cam_r[1] + rz * cam_r[2]) / cz * cam_t * (SCR_H / 2);
    *sy = SCR_H / 2 - (rx * cam_u[0] + ry * cam_u[1] + rz * cam_u[2]) / cz * cam_t * (SCR_H / 2);
    return 1;
}
void d_billboard(float x, float y, float z, float size, unsigned color) {
    float h = size * 0.5f, q[4][3];
    for (int i = 0; i < 4; i++) {
        float a = (i == 0 || i == 3) ? -h : h, b = (i < 2) ? h : -h;
        q[i][0] = x + cam_r[0] * a + cam_u[0] * b; q[i][1] = y + cam_r[1] * a + cam_u[1] * b; q[i][2] = z + cam_r[2] * a + cam_u[2] * b;
    }
    d_quad_raw(q, color);
}

void d_thing_sprite(int id, float x, float y, float z, float size, unsigned c) {   /* a lost thing standing in a level, always facing the camera */
    if (id < 0 || id >= ART_COUNT) return;
    float h = size * 0.5f, u0 = (id % 8) / 8.0f, v0 = (id / 8) / 4.0f, u1 = u0 + 0.125f, v1 = v0 + 0.25f, q[4][3];
    for (int i = 0; i < 4; i++) { float a = (i == 0 || i == 3) ? -h : h, b = (i < 2) ? h : -h;
        q[i][0] = x + cam_r[0] * a + cam_u[0] * b; q[i][1] = y + cam_r[1] * a + cam_u[1] * b; q[i][2] = z + cam_r[2] * a + cam_u[2] * b; }
    d_tex(T_SPR); need(6);
    vput(q[0][0], q[0][1], q[0][2], u0, v0, c); vput(q[1][0], q[1][1], q[1][2], u1, v0, c); vput(q[2][0], q[2][1], q[2][2], u1, v1, c);
    vput(q[0][0], q[0][1], q[0][2], u0, v0, c); vput(q[2][0], q[2][1], q[2][2], u1, v1, c); vput(q[3][0], q[3][1], q[3][2], u0, v1, c);
}

/* ---------------- models ---------------- */
#define BROWN RGB(160,88,44)
#define BROWN_D RGB(104,54,30)
void m_toffee(float x, float y, float z, float yaw, float walk, int pose) {
    float sw = pose == 3 ? 0 : sinf(walk) * 0.09f, bite = pose == 1 ? 0.16f : 0, tilt = pose == 2 ? 0.16f : pose == 3 ? 0.08f : 0;   /* pose 3: wagging, head up, puzzled */
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, 0.78f);
    d_box(0, 0.42f, 0, 1.1f, 0.34f, 0.36f, BROWN);
    d_box(0.73f + bite, 0.62f + tilt, 0, 0.34f, 0.30f, 0.30f, BROWN);
    d_box(0.97f + bite, 0.56f + tilt, 0, 0.22f, 0.16f, 0.18f, RGB(176,104,58));
    d_box(1.10f + bite, 0.60f + tilt, 0, 0.06f, 0.08f, 0.08f, RGB(25,18,16));
    d_box(0.67f + bite, 0.58f + tilt, 0.18f, 0.18f, 0.30f, 0.05f, BROWN_D);
    d_box(0.67f + bite, 0.58f + tilt, -0.18f, 0.18f, 0.30f, 0.05f, BROWN_D);
    d_box(0.50f, 0.48f, 0, 0.12f, 0.40f, 0.42f, C_TOMATO);                 /* scarf */
    d_box(0.40f + sw, 0.13f, 0.12f, 0.10f, 0.26f, 0.10f, BROWN_D); d_box(0.40f - sw, 0.13f, -0.12f, 0.10f, 0.26f, 0.10f, BROWN_D);
    d_box(-0.40f - sw, 0.13f, 0.12f, 0.10f, 0.26f, 0.10f, BROWN_D); d_box(-0.40f + sw, 0.13f, -0.12f, 0.10f, 0.26f, 0.10f, BROWN_D);
    if (pose == 3) { float w = sinf(walk); d_box(-0.62f, 0.62f, w * 0.10f, 0.14f, 0.07f, 0.07f, BROWN); d_box(-0.78f, 0.68f, w * 0.24f, 0.18f, 0.06f, 0.06f, BROWN); }   /* a whole-tail wag */
    else d_box(-0.70f, 0.56f + sinf(walk * 2) * 0.03f, 0, 0.32f, 0.06f, 0.06f, BROWN);
    d_box_glow(0.84f + bite, 0.70f + tilt, 0.155f, 0.05f, 0.05f, 0.02f, RGB(20,14,12));   /* eyes */
    d_box_glow(0.84f + bite, 0.70f + tilt, -0.155f, 0.05f, 0.05f, 0.02f, RGB(20,14,12));
    if (pose == 2) {                                                        /* the papirosa */
        d_box(1.22f, 0.72f, 0, 0.22f, 0.03f, 0.03f, C_WASHI);
        d_box_glow(1.34f, 0.72f, 0, 0.04f, 0.04f, 0.04f, RGB(255,120,40));
    }
}
void m_toffee_sill(float x, float y, float z, float lean, float ear, int flags, float ember) { m_toffee_sit(x, y, z, -1.5708f, lean, ear, flags, ember); }
void m_toffee_sit(float x, float y, float z, float yaw, float lean, float ear, int flags, float ember) {
    /* sat up. Local x = forward, y = up; yaw -pi/2 faces -z (out of the window). lean pushes the head further forward. */
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, 0.78f);
    d_box(-0.40f, 0.17f, 0, 0.56f, 0.34f, 0.40f, BROWN);                   /* haunches on the sill */
    d_box(-0.06f, 0.36f, 0, 0.44f, 0.52f, 0.36f, BROWN);                   /* long body, sat up */
    d_box(0.26f + lean * 0.5f, 0.62f, 0, 0.42f, 0.32f, 0.34f, BROWN);      /* chest leaning out */
    d_box(0.40f + lean * 0.5f, 0.28f, 0.11f, 0.10f, 0.52f, 0.10f, BROWN_D);/* front paws on the outer sill */
    float hx = 0.58f + lean + ((flags & 8) ? 0.06f : 0), hy = 0.90f + ((flags & 16) ? 0.10f : 0);
    if (flags & (2 | 32)) { d_box(0.46f + lean * 0.7f, 0.58f, -0.11f, 0.30f, 0.10f, 0.10f, BROWN_D);   /* right paw up at the snout (2: holding a match, 32: empty-pawed) */
        if (flags & 2) { d_box(hx + 0.62f, hy - 0.24f, 0.04f, 0.035f, 0.20f, 0.035f, RGB(232,214,170)); d_box(hx + 0.62f, hy - 0.13f, 0.04f, 0.05f, 0.05f, 0.05f, RGB(150,40,30)); } }
    else d_box(0.40f + lean * 0.5f, 0.28f, -0.11f, 0.10f, 0.52f, 0.10f, BROWN_D);
    d_box(-0.38f, 0.07f, 0.21f, 0.30f, 0.14f, 0.10f, BROWN_D); d_box(-0.38f, 0.07f, -0.21f, 0.30f, 0.14f, 0.10f, BROWN_D);
    d_box(-0.72f, 0.10f, 0.08f, 0.30f, 0.06f, 0.06f, BROWN);              /* tail along the sill */
    d_box(0.24f + lean * 0.5f, 0.74f, 0, 0.14f, 0.40f, 0.44f, C_TOMATO);   /* scarf */
    d_box(hx, hy, 0, 0.34f, 0.30f, 0.30f, BROWN);                          /* head */
    if (flags & 16) {                                                       /* howling: snout to the moon, jaw open */
        d_box(hx + 0.14f, hy + 0.20f, 0, 0.18f, 0.24f, 0.18f, RGB(176,104,58));
        d_box(hx + 0.18f, hy + 0.34f, 0, 0.08f, 0.06f, 0.08f, RGB(25,18,16));
        d_box(hx + 0.26f, hy + 0.06f, 0, 0.16f, 0.07f, 0.14f, RGB(150,80,46)); d_box_glow(hx + 0.24f, hy + 0.12f, 0, 0.08f, 0.06f, 0.1f, RGB(120,30,40));
    } else {
        d_box(hx + 0.24f, hy - 0.06f + ((flags & 8) ? 0.03f : 0), 0, 0.22f, 0.12f, 0.18f, RGB(176,104,58));   /* snout */
        d_box(hx + 0.24f, hy - 0.13f - ((flags & 8) ? 0.06f : 0), 0, 0.20f, 0.05f, 0.16f, RGB(150,80,46));   /* jaw (drops on a bark) */
        if (flags & 8) d_box_glow(hx + 0.24f, hy - 0.10f, 0, 0.16f, 0.05f, 0.12f, RGB(120,30,40));
        d_box(hx + 0.37f, hy - 0.02f + ((flags & 8) ? 0.03f : 0), 0, 0.06f, 0.08f, 0.08f, RGB(25,18,16));   /* nose */
    }
    d_box(hx - 0.06f, hy - 0.04f + ear * 0.03f, 0.18f, 0.18f, 0.30f, 0.05f, BROWN_D);   /* ears, lifted by the wind */
    d_box(hx - 0.06f, hy - 0.04f - ear * 0.03f, -0.18f, 0.18f, 0.30f, 0.05f, BROWN_D);
    d_box_glow(hx + 0.11f, hy + 0.08f, 0.155f, 0.05f, 0.05f, 0.02f, RGB(20,14,12));
    d_box_glow(hx + 0.11f, hy + 0.08f, -0.155f, 0.05f, 0.05f, 0.02f, RGB(20,14,12));
    if (flags & 1) {                                                        /* the papirosa: paper tube, a little card mouthpiece, the ember */
        d_box(hx + 0.50f, hy - 0.10f, 0.06f, 0.30f, 0.045f, 0.045f, C_WASHI);
        d_box(hx + 0.37f, hy - 0.10f, 0.06f, 0.06f, 0.05f, 0.05f, RGB(214,190,150));
        if (ember > 0) { int e = 120 + (int)(ember * 135); d_box_glow(hx + 0.67f, hy - 0.10f, 0.06f, 0.05f, 0.055f, 0.055f, RGB(255, e > 255 ? 255 : e / 2 + 40, 30)); }
    }
}
void m_rat(float x, float z, float yaw, float walk, int type, int flash, int stunned, int carrying, float wind) {
    static const unsigned jacket[RAT_TYPES] = { RGB(92,104,62), RGB(52,64,104), RGB(124,62,48), RGB(46,78,150), RGB(110,112,104), RGB(36,44,84), RGB(150,60,90), RGB(206,120,48), RGB(60,130,150), RGB(96,98,108), RGB(50,44,46) };
    unsigned fur = RGB(128,122,124), pink = RGB(226,150,160);
    float sw = sinf(walk) * 0.07f, bob = fabsf(sinf(walk)) * 0.03f;
    d_tex(-1); d_blend(0); d_pivot(x, bob, z, yaw, 0.95f); pv_flash = flash;
    d_box(0, 0.30f, 0, 0.50f, 0.36f, 0.34f, fur);
    d_box(-0.02f, 0.31f, 0, 0.36f, 0.40f, 0.40f, jacket[type]);            /* padded jacket */
    d_box(0.34f, 0.52f, 0, 0.36f, 0.34f, 0.40f, fur);                      /* big head */
    d_box(0.57f, 0.46f, 0, 0.16f, 0.14f, 0.16f, RGB(170,160,160));
    d_box(0.66f, 0.48f, 0, 0.05f, 0.06f, 0.06f, pink);
    d_box(0.26f, 0.80f, 0.19f, 0.05f, 0.14f, 0.14f, pink); d_box(0.26f, 0.80f, -0.19f, 0.05f, 0.14f, 0.14f, pink);
    if (type == RAT_PLUMBER) {                                              /* flat cap and overall straps instead of the ushanka */
        d_box(0.34f, 0.72f, 0, 0.38f, 0.08f, 0.42f, RGB(40,52,90)); d_box(0.56f, 0.69f, 0, 0.16f, 0.03f, 0.36f, RGB(40,52,90));
        d_box(0.08f, 0.38f, 0.12f, 0.06f, 0.36f, 0.05f, RGB(200,190,150)); d_box(0.08f, 0.38f, -0.12f, 0.06f, 0.36f, 0.05f, RGB(200,190,150));
    } else if (type == RAT_VALVE) {                                         /* welding goggles pushed up on a knitted cap */
        d_box(0.32f, 0.73f, 0, 0.38f, 0.10f, 0.42f, RGB(150,60,50));
        d_box_glow(0.50f, 0.70f, 0.1f, 0.04f, 0.08f, 0.1f, RGB(90,170,160)); d_box_glow(0.50f, 0.70f, -0.1f, 0.04f, 0.08f, 0.1f, RGB(90,170,160));
    } else if (type == RAT_INSPECT) {                                       /* peaked cap with a red band, brass buttons */
        d_box(0.32f, 0.74f, 0, 0.44f, 0.08f, 0.48f, RGB(36,44,84)); d_box(0.34f, 0.70f, 0, 0.40f, 0.05f, 0.44f, C_TOMATO); d_box(0.58f, 0.69f, 0, 0.14f, 0.03f, 0.34f, RGB(20,20,26));
        d_box_glow(0.17f, 0.36f, 0, 0.02f, 0.05f, 0.05f, C_MUSTARD); d_box_glow(0.17f, 0.24f, 0, 0.02f, 0.05f, 0.05f, C_MUSTARD);
    } else if (type == RAT_SLED) {                                          /* a red bobble hat */
        d_box(0.32f, 0.73f, 0, 0.38f, 0.12f, 0.42f, RGB(196,52,44)); d_box(0.32f, 0.69f, 0, 0.40f, 0.04f, 0.44f, C_WASHI); d_box(0.30f, 0.83f, 0, 0.12f, 0.1f, 0.12f, C_WASHI);
    } else if (type == RAT_CLERK) {                                         /* a grey trilby, a red armband, sleeve protectors */
        d_box(0.32f, 0.73f, 0, 0.44f, 0.04f, 0.48f, RGB(70,72,84)); d_box(0.32f, 0.79f, 0, 0.30f, 0.10f, 0.32f, RGB(70,72,84)); d_box(0.32f, 0.76f, 0, 0.31f, 0.03f, 0.33f, RGB(30,30,36));
        d_box(0.0f, 0.42f, 0.2f, 0.14f, 0.08f, 0.04f, C_TOMATO);
    } else if (type == RAT_STOKER) {                                        /* soot-black cap, leather apron, goggles */
        d_box(0.32f, 0.73f, 0, 0.40f, 0.08f, 0.44f, RGB(30,28,30)); d_box(0.16f, 0.3f, 0, 0.04f, 0.36f, 0.36f, RGB(110,70,44));
        d_box_glow(0.52f, 0.60f, 0, 0.03f, 0.08f, 0.3f, RGB(250,150,60));
    } else if (type == RAT_BUSK) {                                          /* a beret, at an angle */
        d_box(0.30f, 0.73f, 0.04f, 0.40f, 0.07f, 0.46f, RGB(40,36,40)); d_box(0.30f, 0.78f, 0.04f, 0.06f, 0.05f, 0.06f, RGB(40,36,40));
    } else {
        d_box(0.32f, 0.72f, 0, 0.40f, 0.10f, 0.44f, RGB(60,48,44));        /* ushanka */
        d_box(0.30f, 0.58f, 0.22f, 0.22f, 0.20f, 0.04f, RGB(60,48,44)); d_box(0.30f, 0.58f, -0.22f, 0.22f, 0.20f, 0.04f, RGB(60,48,44));
        d_box_glow(0.50f, 0.72f, 0, 0.03f, 0.06f, 0.06f, C_TOMATO);        /* cap badge */
    }
    d_box_glow(0.525f, 0.57f, 0.11f, 0.02f, 0.09f, 0.09f, RGB(235,230,210)); d_box_glow(0.525f, 0.57f, -0.11f, 0.02f, 0.09f, 0.09f, RGB(235,230,210));
    d_box_glow(0.535f, 0.545f, 0.11f, 0.02f, 0.04f, 0.04f, RGB(20,16,16)); d_box_glow(0.535f, 0.545f, -0.11f, 0.02f, 0.04f, 0.04f, RGB(20,16,16));
    d_box(0.10f + sw, 0.07f, 0.12f, 0.14f, 0.14f, 0.10f, pink); d_box(0.10f - sw, 0.07f, -0.12f, 0.14f, 0.14f, 0.10f, pink);
    d_box(-0.44f, 0.18f, sw, 0.40f, 0.05f, 0.05f, pink);
    if (type == RAT_JAM) d_box(0.30f, 0.34f, 0.26f, 0.14f, 0.18f, 0.14f, RGB(170,40,60));       /* jam jar in hand */
    if (type == RAT_GRUNT) d_box(0.42f, 0.40f, 0.26f, 0.40f, 0.05f, 0.05f, RGB(150,150,156));   /* ladle */
    if (type == RAT_PLUMBER) {                                              /* the wrench: raised high while winding up */
        float up = wind; d_box(0.30f - up * 0.25f, 0.45f + up * 0.55f, 0.28f, 0.10f + (1 - up) * 0.36f, 0.06f + up * 0.36f, 0.06f, RGB(150,150,160));
        d_box(0.30f - up * 0.25f + (1 - up) * 0.2f, 0.45f + up * 0.75f, 0.28f, 0.12f, 0.12f, 0.12f, RGB(120,120,130)); }
    if (type == RAT_VALVE) d_box(0.36f, 0.40f, 0.26f, 0.06f, 0.26f, 0.26f, RGB(200,60,50));      /* a valve wheel under its arm */
    if (type == RAT_INSPECT) {                                              /* ticket book in one hand; the whistle goes up when he is about to fine you */
        d_box(0.34f, 0.36f, 0.26f, 0.16f, 0.2f, 0.04f, C_WASHI);
        if (wind > 0) d_box_glow(0.62f, 0.50f, 0.06f, 0.1f, 0.05f, 0.05f, RGB(214,214,224)); }
    if (type == RAT_BUSK) { float sq = 0.16f + sinf(walk * 0.5f + g_time * 6) * 0.05f;   /* a little accordion, squeezed in and out */
        d_box(0.30f, 0.36f, 0, 0.14f, 0.22f, sq * 2 + 0.1f, RGB(190,50,60)); d_box(0.31f, 0.36f, 0, 0.15f, 0.2f, sq * 2, C_WASHI);
        d_box(0.30f, 0.36f, sq + 0.08f, 0.16f, 0.24f, 0.05f, RGB(40,36,40)); d_box(0.30f, 0.36f, -sq - 0.08f, 0.16f, 0.24f, 0.05f, RGB(40,36,40)); }
    if (type == RAT_FISHER) { float sp = wind > 0 ? sinf(g_time * 40) * 0.04f : 0;   /* an ice auger, levelled like a lance; it spins up before he lunges */
        d_box(0.5f, 0.42f + sp, 0.27f, 0.9f, 0.05f, 0.05f, RGB(150,150,160)); for (int k = 0; k < 3; k++) d_box(0.7f + k * 0.1f, 0.42f + sp, 0.27f, 0.04f, 0.16f - k * 0.03f, 0.16f - k * 0.03f, RGB(190,200,214));
        d_box(0.1f, 0.47f, 0.27f, 0.05f, 0.14f, 0.05f, RGB(196,52,44)); }
    if (type == RAT_SLED) { d_box(0, 0.09f, 0, 0.9f, 0.05f, 0.5f, RGB(150,104,62)); d_box(0, 0.03f, 0.22f, 1.0f, 0.04f, 0.04f, RGB(214,120,150)); d_box(0, 0.03f, -0.22f, 1.0f, 0.04f, 0.04f, RGB(214,120,150));
        d_box(0.5f, 0.1f, 0, 0.06f, 0.14f, 0.5f, RGB(150,104,62)); }                /* a little wooden sled, on somebody's skate guards */
    if (type == RAT_CLERK) { d_box(0.34f, 0.36f, 0.26f, 0.18f, 0.22f, 0.04f, C_WASHI); d_box_glow(0.34f, 0.40f, 0.285f, 0.1f, 0.06f, 0.01f, C_TOMATO); }   /* a form, already stamped */
    if (type == RAT_STOKER) {                                               /* a coal shovel: raised high while winding up, the coals on it glowing */
        float up = wind; d_box(0.30f - up * 0.25f, 0.45f + up * 0.55f, 0.28f, 0.10f + (1 - up) * 0.4f, 0.05f + up * 0.4f, 0.05f, RGB(120,84,54));
        d_box(0.30f - up * 0.25f + (1 - up) * 0.28f, 0.45f + up * 0.8f, 0.28f, 0.2f, 0.06f, 0.2f, RGB(90,90,100)); d_box_glow(0.30f - up * 0.25f + (1 - up) * 0.28f, 0.50f + up * 0.8f, 0.28f, 0.12f, 0.06f, 0.12f, RGB(255,140,50)); }
    if (carrying) d_box(0.1f, 0.95f, 0, 0.2f, 0.12f, 0.14f, C_WASHI);
    pv_flash = 0;
    if (stunned) for (int i = 0; i < 3; i++) {
        float a = g_time * 6 + i * 2.094f;
        d_box_glow(0.3f + cosf(a) * 0.3f, 1.05f, sinf(a) * 0.3f, 0.07f, 0.07f, 0.07f, C_MUSTARD);
    }
}
void m_momo(float x, float y, float z, float yaw, float t, int pose, int flash) {
    /* Momo is a Maine Coon: long heavy body, a big white ruff, tall tufted ears, a square muzzle, a huge plumed tail.
       Black and grey with silver flecks, white chin, chest and belly, green eyes. */
    unsigned blk = RGB(34,33,38), gry = RGB(84,84,92), gry_l = RGB(128,128,136), fleck = RGB(170,170,178), w = RGB(236,232,224), pink = RGB(196,120,128);
    int hiss = pose == 4;                                                   /* the boss intro: jaw wide, fangs, ears flat, hackles and tail up */
    float sw = hiss ? 0 : sinf(t * 6) * 0.1f, rear = pose == 1 ? 0.35f : 0, k = pose == 3 ? 2.0f + t * 0.9f : 2.0f, r3 = rear * 0.3f, r6 = rear * 0.6f;
    float tw = sinf(t * 2.2f) * 0.18f;                                       /* the tail sweeps slowly */
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k); pv_flash = flash;
    d_box(-0.05f, 0.56f + r3, 0, 1.40f, 0.70f, 0.86f, gry);                /* long body */
    d_box(-0.05f, 0.88f + r3, 0, 1.30f, 0.16f, 0.70f, blk);                /* dark saddle down the back */
    d_box(-0.05f, 0.24f + r3, 0, 1.10f, 0.12f, 0.70f, w);                  /* white belly */
    for (int i = 0; i < 4; i++) { float bx = -0.55f + i * 0.34f;           /* tabby bands down the sides */
        d_box(bx, 0.66f + r3, 0.44f, 0.08f, 0.36f, 0.02f, blk); d_box(bx, 0.66f + r3, -0.44f, 0.08f, 0.36f, 0.02f, blk); }
    static const float fl[7][3] = { { -0.4f, 0.74f, 0.44f }, { 0.1f, 0.52f, 0.44f }, { -0.2f, 0.84f, -0.44f }, { 0.3f, 0.70f, -0.44f }, { -0.62f, 0.50f, -0.44f }, { 0.42f, 0.86f, 0.3f }, { -0.3f, 0.97f, -0.1f } };
    for (int i = 0; i < 7; i++) d_box(fl[i][0], fl[i][1] + r3, fl[i][2], 0.06f, 0.06f, 0.03f, fleck);   /* silver flecks */
    d_box(0.50f, 0.78f + r6, 0, 0.30f, 0.62f, 0.98f, gry_l);               /* the ruff: a mane round the neck, layered so it reads as fur */
    d_box(0.40f, 0.72f + r6, 0, 0.20f, 0.52f, 0.92f, gry);
    d_box(0.58f, 0.46f + r6, 0, 0.22f, 0.30f, 0.78f, gry_l);
    d_box(0.64f, 0.56f + r6, 0, 0.18f, 0.56f, 0.64f, w);                   /* white chest */
    d_box(0.80f, 1.00f + rear, 0, 0.56f, 0.54f, 0.70f, gry);               /* head */
    d_box(0.80f, 1.25f + rear, 0, 0.36f, 0.06f, 0.50f, blk);               /* the M on the forehead */
    d_box(0.80f, 1.06f + rear, 0.37f, 0.30f, 0.30f, 0.06f, gry_l); d_box(0.80f, 1.06f + rear, -0.37f, 0.30f, 0.30f, 0.06f, gry_l);   /* cheek fluff */
    if (!hiss) { d_box(1.12f, 0.88f + rear, 0, 0.16f, 0.26f, 0.42f, w);    /* square white muzzle and chin */
        d_box(1.06f, 0.73f + rear, 0, 0.18f, 0.10f, 0.30f, w); }
    if (hiss) {
        d_box(1.12f, 0.94f, 0, 0.16f, 0.14f, 0.44f, w);                    /* top lip pulled back */
        d_box_glow(1.09f, 0.70f, 0, 0.14f, 0.34f, 0.40f, RGB(112,16,28));  /* the inside of the mouth, wide open */
        d_box(1.06f, 0.50f, 0, 0.22f, 0.08f, 0.36f, w);                    /* jaw dropped */
        d_box_glow(1.13f, 0.57f, 0, 0.12f, 0.05f, 0.18f, RGB(222,104,118)); /* tongue */
        for (int sd = -1; sd <= 1; sd += 2) { d_box_glow(1.185f, 0.78f, 0.14f * sd, 0.04f, 0.17f, 0.07f, RGB(252,250,242)); d_box_glow(1.165f, 0.60f, 0.12f * sd, 0.035f, 0.11f, 0.05f, RGB(252,250,242)); }   /* fangs */
        for (int i = 0; i < 5; i++) d_box(-0.55f + i * 0.26f, 1.02f, 0, 0.12f, 0.16f + (i & 1) * 0.06f, 0.30f, blk);   /* hackles up along the spine */
    }
    d_box(1.21f, 0.97f + rear, 0, 0.04f, 0.07f, 0.10f, pink);              /* nose */
    for (int sd = -1; sd <= 1; sd += 2) {                                   /* tall ears with lynx tufts */
        if (hiss) { d_box(0.58f, 1.30f, 0.30f * sd, 0.26f, 0.10f, 0.22f, gry); d_box(0.46f, 1.33f, 0.36f * sd, 0.16f, 0.07f, 0.12f, gry); d_box(0.36f, 1.36f, 0.40f * sd, 0.12f, 0.04f, 0.04f, blk); }   /* ears pinned flat */
        else {
        d_box(0.70f, 1.36f + rear, 0.22f * sd, 0.12f, 0.22f, 0.24f, gry);  /* wide at the base, narrow at the tip */
        d_box(0.70f, 1.52f + rear, 0.22f * sd, 0.10f, 0.14f, 0.13f, gry);
        d_box(0.77f, 1.40f + rear, 0.22f * sd, 0.02f, 0.18f, 0.12f, pink);
        d_box(0.70f, 1.68f + rear, 0.22f * sd, 0.04f, 0.18f, 0.04f, blk); }
        d_box_glow(1.08f, 1.08f + rear, 0.18f * sd, 0.02f, 0.12f, 0.16f, RGB(120,210,90));    /* green eyes */
        d_box_glow(1.09f, 1.08f + rear, 0.18f * sd, 0.02f, 0.12f, 0.04f, RGB(14,14,14));
        d_box(1.10f, 1.17f + rear, 0.18f * sd, 0.03f, 0.04f, 0.20f, blk);  /* scowling brows */
        d_box(1.13f, 0.90f + rear, 0.24f * sd, 0.01f, 0.01f, 0.30f, RGB(250,250,250));      /* whiskers */
    }
    d_box_glow(0.74f, 0.70f + r6, 0, 0.08f, 0.12f, 0.12f, C_MUSTARD);      /* his bell, on a collar lost in the ruff */
    d_box(0.48f + sw, 0.14f + rear, 0.28f, 0.24f, 0.28f, 0.22f, gry); d_box(0.48f - sw, 0.14f + rear * 1.6f, -0.28f, 0.24f, 0.28f, 0.22f, gry);   /* legs */
    d_box(-0.50f - sw, 0.14f, 0.28f, 0.26f, 0.28f, 0.24f, gry); d_box(-0.50f + sw, 0.14f, -0.28f, 0.26f, 0.28f, 0.24f, gry);
    d_box(0.56f + sw, 0.04f + rear, 0.28f, 0.30f, 0.08f, 0.24f, w); d_box(0.56f - sw, 0.04f + rear * 1.6f, -0.28f, 0.30f, 0.08f, 0.24f, w);   /* big white snowshoe paws */
    d_box(-0.44f - sw, 0.04f, 0.28f, 0.30f, 0.08f, 0.26f, w); d_box(-0.44f + sw, 0.04f, -0.28f, 0.30f, 0.08f, 0.26f, w);
    float pf = hiss ? 1.5f : 1.0f;                                          /* bottle-brush tail */
    d_box(-0.86f, 0.86f, tw * 0.4f, 0.34f, 0.26f * pf, 0.30f * pf, gry);   /* the plume: thick at the root, up and over */
    d_box(-1.08f, 1.12f, tw * 0.7f, 0.26f * pf, 0.40f, 0.36f * pf, gry_l);
    d_box(-1.10f, 1.44f, tw, 0.30f * pf, 0.30f, 0.40f * pf, gry);
    d_box(-1.02f, 1.62f + (hiss ? 0.1f : 0), tw * 1.2f, 0.24f * pf, 0.18f * pf, 0.30f * pf, blk);
    for (int i = 0; i < 3; i++) d_box(-1.08f, 1.0f + i * 0.2f, tw * (0.6f + i * 0.2f), 0.32f, 0.05f, 0.42f, blk);   /* rings on the tail */
    pv_flash = 0;
}
void m_lupe(float x, float z, float yaw, int sitting) {
    unsigned skin = RGB(196,140,100), jacket = RGB(74,48,34), jeans = RGB(52,60,84), hair = RGB(150,150,150);
    float h = sitting ? -0.45f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, 0, z, yaw, 1.0f);
    if (sitting) { d_box(0.25f, 0.50f, 0.13f, 0.5f, 0.2f, 0.2f, jeans); d_box(0.25f, 0.50f, -0.13f, 0.5f, 0.2f, 0.2f, jeans);
                   d_box(0.48f, 0.25f, 0.13f, 0.18f, 0.5f, 0.2f, jeans); d_box(0.48f, 0.25f, -0.13f, 0.18f, 0.5f, 0.2f, jeans); }
    else { d_box(0, 0.42f, 0.13f, 0.22f, 0.84f, 0.2f, jeans); d_box(0, 0.42f, -0.13f, 0.22f, 0.84f, 0.2f, jeans); }
    d_box(0, 1.18f + h, 0, 0.34f, 0.70f, 0.60f, jacket);
    d_box(0.10f, 1.22f + h, 0, 0.18f, 0.5f, 0.2f, C_WASHI);
    d_box(0.02f, 1.10f + h, 0.37f, 0.2f, 0.62f, 0.16f, jacket); d_box(0.02f, 1.10f + h, -0.37f, 0.2f, 0.62f, 0.16f, jacket);
    d_box(0.02f, 1.72f + h, 0, 0.34f, 0.36f, 0.34f, skin);
    d_box(0.0f, 1.94f + h, 0, 0.38f, 0.10f, 0.38f, hair);
    d_box_glow(0.2f, 1.76f + h, 0.09f, 0.02f, 0.04f, 0.07f, RGB(20,16,16)); d_box_glow(0.2f, 1.76f + h, -0.09f, 0.02f, 0.04f, 0.07f, RGB(20,16,16));
    d_box(0.30f, 1.63f + h, 0.05f, 0.18f, 0.025f, 0.025f, C_WASHI);        /* cigarette */
    d_box_glow(0.40f, 1.63f + h, 0.05f, 0.03f, 0.03f, 0.03f, RGB(255,120,40));
    d_box_glow(0.18f, 1.46f + h, 0, 0.02f, 0.03f, 0.3f, C_MUSTARD);       /* chain */
}
void m_greg(float x, float z, float yaw, int sitting, float t) {
    unsigned skin = RGB(214,160,120), vest = RGB(60,90,150), stripe = RGB(240,234,214), trousers = RGB(70,66,72), cap = RGB(80,70,64);
    float h = sitting ? -0.42f : 0, breathe = sinf(t * 1.6f) * 0.02f;
    d_tex(-1); d_blend(0); d_pivot(x, 0, z, yaw, 1.05f);
    if (sitting) { d_box(0.25f, 0.50f, 0.17f, 0.56f, 0.24f, 0.26f, trousers); d_box(0.25f, 0.50f, -0.17f, 0.56f, 0.24f, 0.26f, trousers);
                   d_box(0.50f, 0.25f, 0.17f, 0.2f, 0.5f, 0.24f, trousers); d_box(0.50f, 0.25f, -0.17f, 0.2f, 0.5f, 0.24f, trousers); }
    else { d_box(0, 0.42f, 0.17f, 0.26f, 0.84f, 0.26f, trousers); d_box(0, 0.42f, -0.17f, 0.26f, 0.84f, 0.26f, trousers); }
    d_box(0.02f, 1.16f + h, 0, 0.56f + breathe, 0.74f, 0.80f, stripe);     /* big belly in a telnyashka */
    for (int k = 0; k < 4; k++) d_box(0.03f, 0.92f + h + k * 0.15f, 0, 0.57f + breathe, 0.05f, 0.81f, RGB(40,62,110));
    d_box(-0.04f, 1.18f + h, 0.30f, 0.50f, 0.72f, 0.2f, vest); d_box(-0.04f, 1.18f + h, -0.30f, 0.50f, 0.72f, 0.2f, vest);   /* work vest */
    d_box(0.0f, 1.10f + h, 0.48f, 0.24f, 0.60f, 0.18f, vest); d_box(0.0f, 1.10f + h, -0.48f, 0.24f, 0.60f, 0.18f, vest);   /* arms */
    d_box(0.03f, 1.80f + h, 0, 0.44f, 0.52f, 0.46f, skin);                 /* long, heavy head */
    d_box(0.05f, 1.63f + h, 0, 0.45f, 0.20f, 0.50f, RGB(176,150,132));     /* jowls, grey with stubble */
    d_box(0.03f, 2.09f + h, 0, 0.48f, 0.08f, 0.50f, cap); d_box(0.28f, 2.06f + h, 0, 0.18f, 0.04f, 0.44f, cap);   /* kepka */
    d_box_glow(0.26f, 1.88f + h, 0.1f, 0.02f, 0.02f, 0.08f, RGB(30,24,20)); d_box_glow(0.26f, 1.88f + h, -0.1f, 0.02f, 0.02f, 0.08f, RGB(30,24,20));
    d_box(0.36f, 1.66f + h, 0.08f, 0.2f, 0.03f, 0.03f, C_WASHI); d_box_glow(0.47f, 1.66f + h, 0.08f, 0.03f, 0.03f, 0.03f, RGB(255,120,40));
    d_box(0.27f, 1.36f + h, -0.2f, 0.03f, 0.1f, 0.24f, C_WASHI); d_box_glow(0.29f, 1.36f + h, -0.2f, 0.01f, 0.04f, 0.18f, C_TOMATO);   /* name patch (the portrait spells out GRISH) */
}
void m_foreman(float x, float y, float z, float yaw, float t, int pose, int flash) {
    unsigned fur = RGB(128,122,124), pink = RGB(226,150,160), vest = RGB(236,120,40);
    float k = pose == 3 ? 2.2f + t * 0.9f : 2.2f, sw = sinf(t * 7) * 0.06f, up = pose == 1 ? 1 : 0;
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k); pv_flash = flash;
    d_box(0, 0.34f, 0, 0.62f, 0.44f, 0.46f, fur);
    d_box(-0.02f, 0.36f, 0, 0.48f, 0.48f, 0.52f, vest); d_box(-0.02f, 0.30f, 0, 0.49f, 0.06f, 0.53f, RGB(255,220,120));   /* vest, reflective stripe */
    d_box(0.40f, 0.62f, 0, 0.42f, 0.40f, 0.46f, fur);                      /* head */
    d_box(0.66f, 0.54f, 0, 0.18f, 0.16f, 0.18f, RGB(170,160,160)); d_box(0.76f, 0.57f, 0, 0.06f, 0.07f, 0.07f, pink);
    d_box(0.70f, 0.47f, 0.03f, 0.03f, 0.06f, 0.03f, C_WASHI); d_box(0.70f, 0.47f, -0.03f, 0.03f, 0.06f, 0.03f, C_WASHI);   /* buck teeth */
    d_box(0.30f, 0.90f, 0.25f, 0.05f, 0.18f, 0.18f, pink); d_box(0.30f, 0.90f, -0.25f, 0.05f, 0.18f, 0.18f, pink);
    d_box(0.40f, 0.86f, 0, 0.44f, 0.08f, 0.34f, RGB(242,182,50)); d_box(0.38f, 0.94f, 0, 0.30f, 0.08f, 0.28f, RGB(242,182,50)); d_box(0.38f, 0.99f, 0, 0.32f, 0.03f, 0.07f, RGB(206,146,30));   /* hard hat, with a ridge */
    d_box(0.30f, 0.84f, 0.27f, 0.04f, 0.03f, 0.18f, C_WASHI); d_box(0.30f, 0.84f, -0.27f, 0.04f, 0.03f, 0.18f, C_WASHI);   /* Greg's cigarettes behind both ears */
    d_box_glow(0.60f, 0.68f, 0.12f, 0.02f, 0.03f, 0.1f, RGB(20,16,16)); d_box_glow(0.60f, 0.68f, -0.12f, 0.02f, 0.03f, 0.1f, RGB(20,16,16));
    d_box(0.12f + sw, 0.08f, 0.15f, 0.16f, 0.16f, 0.12f, pink); d_box(0.12f - sw, 0.08f, -0.15f, 0.16f, 0.16f, 0.12f, pink);
    d_box(-0.52f, 0.2f, sw, 0.46f, 0.06f, 0.06f, pink);
    /* the giant pipe wrench: on the shoulder, raised overhead on a wind-up */
    if (pose == 2) { d_box(0.46f, 0.50f, 0.32f, 0.06f, 0.06f, 0.50f, RGB(150,150,160)); }
    else { d_box(0.20f + up * 0.1f, 0.70f + up * 0.45f, 0.34f, 0.08f + (1 - up) * 0.2f, 0.62f, 0.08f, RGB(150,150,160));
           d_box(0.20f + up * 0.1f, 1.02f + up * 0.45f, 0.34f, 0.22f, 0.14f, 0.14f, RGB(120,120,130)); }
    pv_flash = 0;
}
void m_mercedes(float x, float z, float yaw, int sitting) {
    unsigned skin = RGB(206,150,112), coat = RGB(92,96,110), coat_d = RGB(64,68,82), hair = RGB(44,34,34), red = RGB(170,36,44);
    float h = sitting ? -0.45f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, 0, z, yaw, 1.0f);
    if (sitting) { d_box(0.25f, 0.50f, 0.10f, 0.5f, 0.16f, 0.16f, coat_d); d_box(0.25f, 0.50f, -0.10f, 0.5f, 0.16f, 0.16f, coat_d);
                   d_box(0.48f, 0.27f, 0.10f, 0.13f, 0.46f, 0.14f, skin); d_box(0.48f, 0.27f, -0.10f, 0.13f, 0.46f, 0.14f, skin);
                   d_box(0.52f, 0.04f, 0.10f, 0.22f, 0.08f, 0.12f, red); d_box(0.52f, 0.04f, -0.10f, 0.22f, 0.08f, 0.12f, red); }
    else { d_box(0, 0.30f, 0.10f, 0.13f, 0.5f, 0.14f, skin); d_box(0, 0.30f, -0.10f, 0.13f, 0.5f, 0.14f, skin);
           d_box(0.04f, 0.05f, 0.10f, 0.24f, 0.1f, 0.12f, red); d_box(0.04f, 0.05f, -0.10f, 0.24f, 0.1f, 0.12f, red); }     /* the red heels */
    d_box(0, 0.86f + h * 0.6f, 0, 0.34f, 0.66f, 0.50f, coat);              /* long coat */
    d_box(0, 1.30f + h, 0, 0.32f, 0.44f, 0.62f, coat);                    /* big shoulders */
    d_box(0.12f, 1.30f + h, 0, 0.12f, 0.36f, 0.16f, C_WASHI);
    d_box(0.02f, 1.12f + h, 0.36f, 0.16f, 0.56f, 0.13f, coat_d); d_box(0.02f, 1.12f + h, -0.36f, 0.16f, 0.56f, 0.13f, coat_d);
    d_box(0.02f, 1.72f + h, 0, 0.30f, 0.34f, 0.30f, skin);
    d_box(-0.02f, 1.88f + h, 0, 0.34f, 0.12f, 0.34f, hair); d_box(-0.2f, 1.86f + h, 0, 0.16f, 0.16f, 0.16f, hair);        /* hair pulled back into a bun */
    d_box_glow(0.18f, 1.76f + h, 0.08f, 0.02f, 0.05f, 0.09f, RGB(235,235,240)); d_box_glow(0.18f, 1.76f + h, -0.08f, 0.02f, 0.05f, 0.09f, RGB(235,235,240));   /* glasses */
    d_box_glow(0.185f, 1.64f + h, 0, 0.02f, 0.03f, 0.1f, red);
    d_box_glow(0.04f, 1.66f + h, 0.17f, 0.03f, 0.08f, 0.02f, C_MUSTARD); d_box_glow(0.04f, 1.66f + h, -0.17f, 0.03f, 0.08f, 0.02f, C_MUSTARD);                 /* hoops */
    if (sitting) { d_box(0.2f, 0.66f, 0, 0.3f, 0.22f, 0.44f, RGB(150,70,60)); d_box(0.2f, 0.80f, 0.06f, 0.2f, 0.06f, 0.26f, C_WASHI); }                         /* briefcase on her knees */
    else { d_box(0.06f, 0.62f, 0.48f, 0.34f, 0.28f, 0.1f, RGB(150,70,60)); d_box(0.06f, 0.78f, 0.48f, 0.26f, 0.05f, 0.08f, C_WASHI); }                          /* in her hand, papers sticking out */
}
void m_chief(float x, float y, float z, float yaw, float t, int pose, int flash) {
    unsigned fur = RGB(128,122,124), pink = RGB(226,150,160), navy = RGB(36,44,84);
    float k = pose == 3 ? 2.3f + t * 0.9f : 2.3f, sw = sinf(t * 7) * 0.06f, up = pose == 1 ? 1 : 0;
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k); pv_flash = flash;
    d_box(0, 0.34f, 0, 0.60f, 0.44f, 0.46f, fur);
    d_box(-0.02f, 0.36f, 0, 0.48f, 0.50f, 0.52f, navy);                    /* uniform, brass buttons, epaulettes */
    for (int i = 0; i < 3; i++) d_box_glow(0.23f, 0.22f + i * 0.13f, 0, 0.02f, 0.05f, 0.05f, C_MUSTARD);
    d_box(-0.02f, 0.63f, 0.24f, 0.3f, 0.04f, 0.12f, C_MUSTARD); d_box(-0.02f, 0.63f, -0.24f, 0.3f, 0.04f, 0.12f, C_MUSTARD);
    d_box(0.40f, 0.62f, 0, 0.42f, 0.40f, 0.44f, fur);                      /* head */
    d_box(0.66f, 0.54f, 0, 0.18f, 0.16f, 0.18f, RGB(170,160,160)); d_box(0.76f, 0.57f, 0, 0.06f, 0.07f, 0.07f, pink);
    d_box(0.30f, 0.90f, 0.26f, 0.05f, 0.18f, 0.16f, pink); d_box(0.30f, 0.90f, -0.26f, 0.05f, 0.18f, 0.16f, pink);
    d_box(0.38f, 0.91f, 0, 0.50f, 0.08f, 0.54f, RGB(196,200,214)); d_box(0.38f, 0.955f, 0, 0.40f, 0.02f, 0.44f, RGB(222,226,236)); d_box(0.40f, 0.84f, 0, 0.46f, 0.07f, 0.50f, C_TOMATO); d_box(0.66f, 0.83f, 0, 0.18f, 0.03f, 0.40f, RGB(20,20,26));   /* peaked cap, red band */
    d_box_glow(0.63f, 0.90f, 0, 0.03f, 0.09f, 0.10f, C_MUSTARD); d_box(-0.02f, 0.26f, 0, 0.50f, 0.05f, 0.54f, RGB(20,20,26)); d_box_glow(0.235f, 0.26f, 0, 0.02f, 0.07f, 0.09f, C_MUSTARD);   /* cap badge, belt and buckle */
    d_box_glow(0.62f, 0.68f, -0.12f, 0.02f, 0.12f, 0.12f, RGB(200,214,230)); d_box_glow(0.60f, 0.68f, 0.12f, 0.02f, 0.03f, 0.1f, RGB(20,16,16));   /* monocle */
    d_box(0.12f + sw, 0.08f, 0.15f, 0.16f, 0.16f, 0.12f, pink); d_box(0.12f - sw, 0.08f, -0.15f, 0.16f, 0.16f, 0.12f, pink);
    d_box(-0.52f, 0.2f, sw, 0.46f, 0.06f, 0.06f, pink);
    /* the DENIED stamp: carried at his side, raised high before it comes down; the ticket punch jabs forward */
    d_box(0.24f, 0.44f + up * 0.75f, 0.36f, 0.10f, 0.30f, 0.10f, RGB(120,70,44)); d_box(0.24f, 0.28f + up * 0.75f, 0.36f, 0.26f, 0.10f, 0.26f, RGB(170,36,44));
    d_box(0.34f + (pose == 2 ? 0.4f : 0), 0.44f, -0.34f, 0.30f, 0.07f, 0.07f, RGB(170,170,180));
    pv_flash = 0;
}
void m_sammy(float x, float z, float yaw, int sitting) {                    /* big mint hoodie, black tights, messy bun, earbuds */
    unsigned skin = RGB(232,184,150), hood = RGB(120,206,186), hood_d = RGB(86,170,152), hair = RGB(110,60,44), tights = RGB(40,40,52);
    float h = sitting ? -0.45f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, 0, z, yaw, 1.0f);
    if (sitting) { d_box(0.25f, 0.50f, 0.10f, 0.5f, 0.15f, 0.15f, tights); d_box(0.25f, 0.50f, -0.10f, 0.5f, 0.15f, 0.15f, tights);
                   d_box(0.48f, 0.30f, 0.10f, 0.13f, 0.42f, 0.14f, tights); d_box(0.48f, 0.30f, -0.10f, 0.13f, 0.42f, 0.14f, tights);
                   for (int s = -1; s <= 1; s += 2) { d_box(0.52f, 0.12f, 0.10f * s, 0.26f, 0.18f, 0.14f, C_WASHI); d_box(0.52f, 0.02f, 0.10f * s, 0.34f, 0.03f, 0.03f, RGB(170,170,180)); } }   /* skates on */
    else { d_box(0, 0.32f, 0.10f, 0.13f, 0.5f, 0.14f, tights); d_box(0, 0.32f, -0.10f, 0.13f, 0.5f, 0.14f, tights);
           d_box(0.04f, 0.06f, 0.10f, 0.26f, 0.12f, 0.14f, C_WASHI); d_box(0.04f, 0.06f, -0.10f, 0.26f, 0.12f, 0.14f, C_WASHI); }                                  /* trainers */
    d_box(0, 1.00f + h * 0.8f, 0, 0.40f, 0.80f, 0.62f, hood);              /* the hoodie: two sizes too big */
    d_box(0, 0.64f + h * 0.8f, 0, 0.42f, 0.10f, 0.64f, hood_d);
    d_box(-0.16f, 1.38f + h, 0, 0.2f, 0.2f, 0.44f, hood_d);                /* hood, down */
    d_box(0.04f, 1.05f + h, 0.38f, 0.18f, 0.6f, 0.15f, hood); d_box(0.04f, 1.05f + h, -0.38f, 0.18f, 0.6f, 0.15f, hood);
    d_box(0.2f, 0.92f + h, 0, 0.04f, 0.2f, 0.3f, hood_d);                  /* front pocket */
    d_box(0.02f, 1.68f + h, 0, 0.30f, 0.34f, 0.30f, skin);
    d_box(-0.02f, 1.84f + h, 0, 0.34f, 0.12f, 0.34f, hair); d_box(-0.06f, 1.98f + h, 0, 0.18f, 0.18f, 0.18f, hair);       /* messy bun, on top */
    d_box(-0.12f, 1.70f + h, 0, 0.12f, 0.3f, 0.34f, hair);
    d_box_glow(0.04f, 1.68f + h, 0.16f, 0.06f, 0.07f, 0.03f, C_WASHI); d_box_glow(0.04f, 1.68f + h, -0.16f, 0.06f, 0.07f, 0.03f, C_WASHI);                    /* earbuds */
    d_box_glow(0.18f, 1.72f + h, 0.07f, 0.02f, 0.04f, 0.05f, RGB(40,30,30)); d_box_glow(0.18f, 1.72f + h, -0.07f, 0.02f, 0.04f, 0.05f, RGB(40,30,30));
    d_box_glow(0.18f, 1.60f + h, 0, 0.02f, 0.02f, 0.1f, RGB(170,70,70));
    if (!sitting) { d_box(-0.2f, 1.1f, 0.3f, 0.12f, 0.3f, 0.22f, C_WASHI); d_box(-0.2f, 0.93f, 0.3f, 0.03f, 0.04f, 0.3f, RGB(170,170,180));                        /* skates hung over her shoulder */
                    d_box(-0.2f, 1.1f, -0.1f, 0.12f, 0.3f, 0.22f, C_WASHI); d_box(-0.2f, 0.93f, -0.1f, 0.03f, 0.04f, 0.3f, RGB(170,170,180)); }
}
void m_ataman(float x, float y, float z, float yaw, float t, int pose, int flash) {
    unsigned fur = RGB(128,122,124), pink = RGB(226,150,160), coat = RGB(124,92,66), fleece = RGB(236,232,222), hat = RGB(70,50,40);
    float k = 2.5f, sw = pose == 3 ? 0 : sinf(t * 5) * 0.08f, lean = pose == 1 ? 0.1f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k); pv_flash = pose == 3 ? 2 : flash;
    d_box(lean, 0.36f, 0, 0.62f, 0.46f, 0.48f, fur);
    d_box(lean - 0.02f, 0.38f, 0, 0.50f, 0.52f, 0.54f, coat);              /* sheepskin coat, fleece at the hem and collar */
    d_box(lean - 0.02f, 0.15f, 0, 0.52f, 0.08f, 0.56f, fleece); d_box(lean + 0.12f, 0.64f, 0, 0.3f, 0.08f, 0.5f, fleece);
    d_box(lean + 0.20f, 0.38f, 0, 0.06f, 0.4f, 0.1f, fleece);
    d_box(lean + 0.40f, 0.64f, 0, 0.42f, 0.40f, 0.46f, fur);               /* head */
    d_box(lean + 0.66f, 0.56f, 0, 0.18f, 0.16f, 0.18f, RGB(170,160,160)); d_box(lean + 0.76f, 0.59f, 0, 0.06f, 0.07f, 0.07f, pink);
    d_box(lean + 0.66f, 0.50f, 0, 0.1f, 0.06f, 0.5f, fleece);               /* a moustache frozen stiff */
    d_box(lean + 0.30f, 0.80f, 0.27f, 0.05f, 0.16f, 0.16f, pink); d_box(lean + 0.30f, 0.80f, -0.27f, 0.05f, 0.16f, 0.16f, pink);
    d_box(lean + 0.38f, 0.96f, 0, 0.46f, 0.24f, 0.50f, hat); d_box(lean + 0.38f, 1.09f, 0, 0.40f, 0.03f, 0.44f, C_TOMATO);   /* papakha with a red top */
    d_box_glow(lean + 0.62f, 0.94f, 0, 0.02f, 0.08f, 0.08f, C_MUSTARD);
    d_box_glow(lean + 0.615f, 0.70f, 0.11f, 0.02f, 0.07f, 0.09f, RGB(200,224,240)); d_box_glow(lean + 0.615f, 0.70f, -0.11f, 0.02f, 0.07f, 0.09f, RGB(200,224,240));
    d_box(0.12f + sw, 0.09f, 0.15f, 0.18f, 0.14f, 0.12f, RGB(60,56,60)); d_box(0.12f - sw, 0.09f, -0.15f, 0.18f, 0.14f, 0.12f, RGB(60,56,60));   /* boots on blades */
    d_box(0.14f + sw, 0.015f, 0.15f, 0.36f, 0.03f, 0.03f, RGB(200,206,216)); d_box(0.14f - sw, 0.015f, -0.15f, 0.36f, 0.03f, 0.03f, RGB(200,206,216));
    d_box(-0.52f, 0.2f, sw, 0.46f, 0.06f, 0.06f, pink);
    if (pose == 2) { float a = t * 14;                                      /* drilling: the auger straight down, spinning */
        d_box(0.5f, 0.5f, 0.3f, 0.06f, 1.0f, 0.06f, RGB(150,150,160)); d_box(0.5f, 1.0f, 0.3f, 0.3f, 0.05f, 0.05f, RGB(196,52,44));
        for (int i = 0; i < 3; i++) d_box(0.5f + cosf(a + i * 2.1f) * 0.07f, 0.12f + i * 0.14f, 0.3f + sinf(a + i * 2.1f) * 0.07f, 0.2f, 0.04f, 0.2f, RGB(200,206,216)); }
    else {                                                                  /* carried like a lance */
        d_box(lean + 0.5f, 0.44f, 0.36f, 1.1f, 0.06f, 0.06f, RGB(150,150,160)); d_box(lean - 0.02f, 0.5f, 0.36f, 0.05f, 0.2f, 0.05f, RGB(196,52,44));
        for (int i = 0; i < 4; i++) d_box(lean + 0.7f + i * 0.1f, 0.44f, 0.36f, 0.04f, 0.22f - i * 0.04f, 0.22f - i * 0.04f, RGB(200,206,216)); }
    pv_flash = 0;
}
float m_anna_y;                                                             /* lifts her off the floor (the window scene: she is up on the step by the sill) */
void m_anna(float x, float z, float yaw, int pose) {                        /* brown hair with bangs, a big dark jacket, cargo trousers, chunky trainers, headphones */
    unsigned skin = RGB(236,190,160), jacket = RGB(44,44,56), jacket_l = RGB(70,70,86), hair = RGB(96,58,40), cargo = RGB(132,128,104);
    float h = pose ? -0.45f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, m_anna_y, z, yaw, 1.0f);
    if (pose) { d_box(0.25f, 0.50f, 0.11f, 0.5f, 0.17f, 0.17f, cargo); d_box(0.25f, 0.50f, -0.11f, 0.5f, 0.17f, 0.17f, cargo);
                d_box(0.48f, 0.28f, 0.11f, 0.15f, 0.44f, 0.16f, cargo); d_box(0.48f, 0.28f, -0.11f, 0.15f, 0.44f, 0.16f, cargo);
                d_box(0.54f, 0.07f, 0.11f, 0.3f, 0.14f, 0.18f, C_WASHI); d_box(0.54f, 0.07f, -0.11f, 0.3f, 0.14f, 0.18f, C_WASHI); }
    else { d_box(0, 0.34f, 0.11f, 0.16f, 0.5f, 0.17f, cargo); d_box(0, 0.34f, -0.11f, 0.16f, 0.5f, 0.17f, cargo);
           d_box(0.09f, 0.4f, 0.21f, 0.1f, 0.14f, 0.04f, RGB(112,108,88)); d_box(0.09f, 0.4f, -0.21f, 0.1f, 0.14f, 0.04f, RGB(112,108,88));         /* cargo pockets */
           d_box(0.05f, 0.07f, 0.11f, 0.3f, 0.14f, 0.18f, C_WASHI); d_box(0.05f, 0.07f, -0.11f, 0.3f, 0.14f, 0.18f, C_WASHI); }                      /* chunky trainers */
    d_box(0, 1.02f + h * 0.8f, 0, 0.40f, 0.78f, 0.64f, jacket);             /* the jacket: a size too big */
    d_box(0, 0.66f + h * 0.8f, 0, 0.42f, 0.08f, 0.66f, jacket_l); d_box(0.2f, 1.1f + h * 0.8f, 0, 0.03f, 0.5f, 0.12f, C_WASHI);
    if (pose == 1) { d_box(0.26f, 1.16f + h, 0.36f, 0.5f, 0.15f, 0.15f, jacket); d_box(0.52f, 1.18f + h, 0.36f, 0.1f, 0.1f, 0.1f, skin);     /* an arm out to the camera on its tripod */
                     }
    else if (pose >= 3) { float o = pose == 3 ? 0.34f : 0.2f, y = pose == 3 ? 1.22f : 1.08f;     /* 3: on her knees, arms wide open; 4: holding a dog */
        for (int sd = -1; sd <= 1; sd += 2) { d_box(0.26f, y + h, sd * o, 0.46f, 0.14f, 0.14f, jacket); d_box(0.52f, y + h + 0.02f, sd * (o - 0.02f), 0.1f, 0.1f, 0.1f, skin); } }
    else d_box(0.04f, 1.05f + h, 0.38f, 0.18f, 0.6f, 0.15f, jacket);
    if (pose < 3) d_box(0.04f, 1.05f + h, -0.38f, 0.18f, 0.6f, 0.15f, jacket);
    d_box(0.24f, 1.0f + h * 0.8f, 0, 0.12f, 0.16f, 0.24f, RGB(30,30,36)); d_box(0.32f, 1.0f + h * 0.8f, 0, 0.08f, 0.11f, 0.11f, RGB(120,120,134));   /* her camera, on its strap */
    d_box(0.0f, 1.44f + h, 0, 0.34f, 0.07f, 0.4f, RGB(120,120,134));        /* headphones round her neck */
    d_box(0.0f, 1.44f + h, 0.2f, 0.14f, 0.14f, 0.07f, C_TOMATO); d_box(0.0f, 1.44f + h, -0.2f, 0.14f, 0.14f, 0.07f, C_TOMATO);
    d_box(0.02f, 1.70f + h, 0, 0.30f, 0.34f, 0.30f, skin);
    d_box(-0.02f, 1.86f + h, 0, 0.36f, 0.12f, 0.36f, hair);                 /* hair to the shoulders */
    d_box(-0.13f, 1.64f + h, 0, 0.12f, 0.42f, 0.36f, hair); d_box(0.0f, 1.62f + h, 0.17f, 0.24f, 0.4f, 0.05f, hair); d_box(0.0f, 1.62f + h, -0.17f, 0.24f, 0.4f, 0.05f, hair);
    d_box(0.16f, 1.81f + h, 0, 0.05f, 0.1f, 0.3f, hair);                    /* bangs, cut straight */
    d_box_glow(0.175f, 1.71f + h, 0.07f, 0.02f, 0.04f, 0.05f, RGB(40,28,24)); d_box_glow(0.175f, 1.71f + h, -0.07f, 0.02f, 0.04f, 0.05f, RGB(40,28,24));
}
void m_stoker(float x, float y, float z, float yaw, float t, int pose, int flash, int rider) {   /* a salamander as long as a tram seat; cold blue while the Chairman rides it, warm once the boiler is lit */
    int warm = !rider; unsigned body = warm ? RGB(70,40,30) : RGB(34,44,64), belly = warm ? RGB(236,120,50) : RGB(90,170,230), glow = warm ? RGB(255,190,90) : RGB(160,214,250);
    float k = 1.9f, w = pose == 4 ? 0 : t * (pose == 3 ? 14 : 6), wob = pose == 3 ? sinf(t * 22) * 0.05f : 0;
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k); pv_flash = flash;
    for (int i = 0; i < 5; i++) { float sx = 0.5f - i * 0.34f, sz = sinf(w + i * 0.9f) * 0.08f + wob, r = i == 0 ? 0.5f : 0.46f - i * 0.03f;       /* the body, in five swaying pieces */
        d_box(sx, 0.26f, sz, 0.38f, 0.3f, r, body); d_box_glow(sx, 0.13f, sz, 0.3f, 0.05f, r * 0.7f, belly);
        if (i > 0 && i < 4) d_box_glow(sx, 0.42f, sz, 0.1f, 0.03f, r * 0.5f, glow); }                                                                /* cracks along the spine */
    for (int i = 0; i < 4; i++) { float sx = -1.2f - i * 0.26f, sz = sinf(w + 4.5f + i * 0.9f) * (pose == 2 ? 0.02f : 0.14f), ty = pose == 2 ? 0.3f + i * 0.2f : 0.2f;   /* the tail; it lifts before a sweep */
        d_box(sx, ty, sz, 0.3f, 0.18f - i * 0.03f, 0.26f - i * 0.05f, body); }
    { float hy = pose == 1 ? 0.42f : pose == 4 ? 0.2f : 0.32f, jaw = pose == 1 ? 0.14f : 0.03f;                                                      /* the head: lifted and open when it breathes in */
      d_box(0.92f, hy, wob, 0.5f, 0.26f, 0.46f, body); d_box(1.22f, hy - 0.02f, wob, 0.22f, 0.18f, 0.36f, body); d_box(1.0f, hy - 0.14f - jaw, wob, 0.6f, 0.07f, 0.38f, belly);
      if (pose == 1) d_box_glow(1.2f, hy - 0.1f, wob, 0.2f, 0.12f, 0.24f, glow);
      d_box_glow(1.02f, hy + 0.12f, wob + 0.2f, 0.1f, 0.07f, 0.07f, pose == 4 ? body : glow); d_box_glow(1.02f, hy + 0.12f, wob - 0.2f, 0.1f, 0.07f, 0.07f, pose == 4 ? body : glow); }
    for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 0.5f : -0.5f, sd = (i & 2) ? 1.0f : -1.0f, st = pose == 4 ? 0 : sinf(w + i * 1.57f) * 0.1f;      /* four splayed legs */
        d_box(sx + st, 0.12f, sd * 0.36f, 0.14f, 0.14f, 0.34f, body); d_box(sx + st + 0.06f, 0.04f, sd * 0.52f, 0.24f, 0.07f, 0.16f, body); }
    if (rider) {                                                            /* the Chairman, on a little red saddle: grey suit, sash, karakul hat, gavel */
        unsigned fur = RGB(150,144,146), suit = RGB(96,98,108); float ry = 0.42f, rw = wob * 2;
        d_box(0.0f, ry + 0.03f, rw, 0.4f, 0.06f, 0.5f, RGB(196,44,48));
        d_box(0.0f, ry + 0.24f, rw, 0.3f, 0.36f, 0.32f, suit); d_box(0.04f, ry + 0.26f, rw, 0.3f, 0.08f, 0.34f, RGB(196,44,48));
        d_box_glow(0.16f, ry + 0.34f, rw - 0.08f, 0.02f, 0.06f, 0.12f, C_MUSTARD);
        d_box(0.08f, ry + 0.54f, rw, 0.28f, 0.26f, 0.3f, fur); d_box(0.26f, ry + 0.5f, rw, 0.14f, 0.12f, 0.14f, RGB(200,200,210)); d_box(0.33f, ry + 0.52f, rw, 0.04f, 0.05f, 0.05f, RGB(226,150,160));
        d_box(0.04f, ry + 0.74f, rw + 0.16f, 0.04f, 0.12f, 0.12f, RGB(226,150,160)); d_box(0.04f, ry + 0.74f, rw - 0.16f, 0.04f, 0.12f, 0.12f, RGB(226,150,160));
        d_box(0.08f, ry + 0.72f, rw, 0.3f, 0.12f, 0.32f, RGB(40,40,48)); d_box_glow(0.24f, ry + 0.72f, rw, 0.02f, 0.06f, 0.06f, C_TOMATO);
        d_box_glow(0.225f, ry + 0.62f, rw, 0.02f, 0.05f, 0.26f, RGB(20,20,24));                                                                    /* the eyebrows */
        float ga = pose == 3 ? 0.3f : 0;                                                                                                            /* gavel: up, unless he is clutching his hat */
        d_box(0.12f, ry + 0.5f + (1 - ga) * 0.3f, rw + 0.26f, 0.05f, 0.4f, 0.05f, RGB(120,84,54)); d_box(0.12f, ry + 0.72f + (1 - ga) * 0.3f, rw + 0.26f, 0.2f, 0.12f, 0.12f, RGB(96,60,40));
    }
    pv_flash = 0;
    if (pose == 3) for (int i = 0; i < 3; i++) { float a = t * 6 + i * 2.094f; d_box_glow(0.5f + cosf(a) * 0.4f, 1.3f, sinf(a) * 0.4f, 0.09f, 0.09f, 0.09f, C_MUSTARD); }
}
void m_tram(float x, float z, float alpha) {                                 /* a see-through tram car, lit from inside */
    int a = (int)(alpha * 255); if (a <= 0) return; if (a > 255) a = 255;
    d_pivot(x, 0, z, 0, 1);
    d_box_glow(0, 0.75f, 0, 3.4f, 1.1f, 0.9f, RGBA(120,220,210,a * 90 / 255));
    d_box_glow(0, 1.34f, 0, 3.2f, 0.1f, 0.8f, RGBA(200,250,240,a * 150 / 255));
    for (int i = 0; i < 4; i++) d_box_glow(-1.2f + i * 0.8f, 0.9f, 0.46f, 0.5f, 0.4f, 0.02f, RGBA(250,250,220,a * 200 / 255));
    d_box_glow(1.72f, 0.5f, 0, 0.04f, 0.2f, 0.3f, RGBA(255,255,230,a)); d_box_glow(-1.72f, 0.5f, 0, 0.04f, 0.2f, 0.3f, RGBA(255,255,230,a));
}
void m_chispa_sit(float x, float y, float z, float yaw, float turn, float lean, int flags, float ember, float wag) {
    /* Chispa, the Xolo pup, sat up: hairless grey, big ears, Lupe's mustard collar. turn swings the head (radians), lean pushes it forward.
       flags: 1 a papirosa in her mouth, 2 jaw open (a cough, a woof) */
    unsigned c = RGB(84,78,86), ear = RGB(124,100,112); float k = 0.72f;
    d_tex(-1); d_blend(0); d_pivot(x, y, z, yaw, k);
    d_box(-0.2f, 0.16f, 0, 0.36f, 0.30f, 0.38f, c);                      /* haunches */
    d_box(0.04f, 0.42f, 0, 0.26f, 0.48f, 0.26f, c);                       /* chest, sat up */
    d_box(0.2f, 0.2f, 0.08f, 0.07f, 0.40f, 0.07f, c); d_box(0.2f, 0.2f, -0.08f, 0.07f, 0.40f, 0.07f, c);
    d_box(-0.02f, 0.04f, 0.19f, 0.28f, 0.08f, 0.08f, c); d_box(-0.02f, 0.04f, -0.19f, 0.28f, 0.08f, 0.08f, c);
    d_box(0.1f, 0.64f, 0, 0.22f, 0.07f, 0.30f, C_MUSTARD);                /* collar */
    d_box(-0.44f, 0.05f, sinf(wag) * 0.12f, 0.26f, 0.04f, 0.04f, c);     /* tail, sweeping */
    float cy = cosf(yaw), sy = sinf(yaw), bx = 0.12f, hy = 0.8f;          /* the head on its own pivot, so it can turn */
    d_pivot(x + (bx * cy) * k, y, z + (bx * sy) * k, yaw + turn, k);
    float hx = 0.06f + lean; int cry = flags & 4;                           /* crying: head hung, ears down, eyes shut */
    if (cry) hy -= 0.1f;
    d_box(hx, hy, 0, 0.26f, 0.24f, 0.24f, c);
    d_box(hx + 0.17f, hy - 0.05f + ((flags & 2) ? 0.02f : 0), 0, 0.14f, 0.10f, 0.12f, RGB(92,86,92));
    if (flags & 2) { d_box(hx + 0.16f, hy - 0.13f, 0, 0.12f, 0.04f, 0.10f, RGB(80,74,80)); d_box_glow(hx + 0.16f, hy - 0.1f, 0, 0.1f, 0.03f, 0.08f, RGB(120,30,40)); }
    d_box(hx + 0.25f, hy - 0.03f, 0, 0.04f, 0.05f, 0.06f, RGB(25,18,16));
    if (cry) { d_box(hx - 0.06f, hy + 0.06f, 0.19f, 0.07f, 0.10f, 0.22f, ear); d_box(hx - 0.06f, hy + 0.06f, -0.19f, 0.07f, 0.10f, 0.22f, ear);
        d_box_glow(hx + 0.132f, hy + 0.04f, 0.08f, 0.01f, 0.015f, 0.07f, RGB(20,14,12)); d_box_glow(hx + 0.132f, hy + 0.04f, -0.08f, 0.01f, 0.015f, 0.07f, RGB(20,14,12)); }
    else { d_box(hx - 0.04f, hy + 0.2f, 0.1f, 0.05f, 0.26f, 0.11f, ear); d_box(hx - 0.04f, hy + 0.2f, -0.1f, 0.05f, 0.26f, 0.11f, ear);
    d_box_glow(hx + 0.1f, hy + 0.05f, 0.09f, 0.04f, 0.04f, 0.02f, RGB(20,14,12)); d_box_glow(hx + 0.1f, hy + 0.05f, -0.09f, 0.04f, 0.04f, 0.02f, RGB(20,14,12)); }
    if (flags & 1) { d_box(hx + 0.31f, hy - 0.09f, 0.04f, 0.2f, 0.035f, 0.035f, C_WASHI); d_box(hx + 0.22f, hy - 0.09f, 0.04f, 0.04f, 0.04f, 0.04f, RGB(214,190,150));
        if (ember > 0) { int e = 120 + (int)(ember * 135); d_box_glow(hx + 0.42f, hy - 0.09f, 0.04f, 0.04f, 0.045f, 0.045f, RGB(255, e > 255 ? 255 : e / 2 + 40, 30)); } }
}
void m_chispa(float x, float z, float yaw, float walk) {
    unsigned c = RGB(70,64,70); float sw = sinf(walk) * 0.06f;
    d_tex(-1); d_blend(0); d_pivot(x, fabsf(sinf(walk)) * 0.05f, z, yaw, 0.6f);
    d_box(0, 0.36f, 0, 0.6f, 0.26f, 0.26f, c); d_box(0.4f, 0.56f, 0, 0.26f, 0.26f, 0.24f, c);
    d_box(0.58f, 0.52f, 0, 0.14f, 0.12f, 0.12f, RGB(90,84,90));
    d_box(0.36f, 0.80f, 0.12f, 0.06f, 0.26f, 0.12f, RGB(110,90,100)); d_box(0.36f, 0.80f, -0.12f, 0.06f, 0.26f, 0.12f, RGB(110,90,100));
    d_box(0.2f + sw, 0.12f, 0.09f, 0.07f, 0.24f, 0.07f, c); d_box(0.2f - sw, 0.12f, -0.09f, 0.07f, 0.24f, 0.07f, c);
    d_box(-0.2f - sw, 0.12f, 0.09f, 0.07f, 0.24f, 0.07f, c); d_box(-0.2f + sw, 0.12f, -0.09f, 0.07f, 0.24f, 0.07f, c);
    d_box(-0.4f, 0.5f, 0, 0.2f, 0.04f, 0.04f, c);
    d_box(0.24f, 0.42f, 0, 0.06f, 0.28f, 0.28f, C_MUSTARD);
}

/* ---------------- particles ---------------- */
enum { P_DUST = 1, P_CHUNK, P_SMOKE, P_HAT, P_RING, P_SRING, P_DROP, P_FLASH };
typedef struct { int type; float x, y, z, vx, vy, vz, life, max, size; unsigned color; } Part;
#define MAXP 150
static Part parts[MAXP];
typedef struct { float x, y, z, life; char text[32]; unsigned color; } Popup;
static Popup pops[6];
static Part *palloc(void) {
    Part *best = &parts[0];
    for (int i = 0; i < MAXP; i++) { if (parts[i].life <= 0) return &parts[i]; if (parts[i].life < best->life) best = &parts[i]; }
    return best;
}
typedef struct { float x, z, r, rot, life; unsigned color; } Splat;      /* stains on the floor: blood, mostly */
#define MAXS 40
static Splat splats[MAXS]; static int splat_next;
void fx_reset(void) { memset(parts, 0, sizeof parts); memset(pops, 0, sizeof pops); memset(splats, 0, sizeof splats); }
void fx_splat(float x, float z, float r, unsigned color) {
    Splat *s = &splats[splat_next]; splat_next = (splat_next + 1) % MAXS;
    s->x = x; s->z = z; s->r = r; s->rot = frand() * 6.283f; s->life = 14.0f + frand() * 4; s->color = color;
}
void fx_spray(float x, float y, float z, float dx, float dz, int n, float speed, unsigned color) {   /* droplets thrown along (dx, dz); each leaves a spot where it lands */
    float l = sqrtf(dx * dx + dz * dz); if (l > 0.001f) { dx /= l; dz /= l; }
    for (int i = 0; i < n; i++) { Part *p = palloc(); p->type = P_DROP; p->x = x; p->y = y; p->z = z;
        float s = speed * (0.4f + frand() * 0.8f), a = (frand() - 0.5f) * (l > 0.001f ? 1.3f : 6.283f), c = cosf(a), sn = sinf(a);
        float ux = l > 0.001f ? dx * c - dz * sn : cosf(a), uz = l > 0.001f ? dx * sn + dz * c : sinf(a);
        p->vx = ux * s; p->vz = uz * s; p->vy = 1.2f + frand() * 2.6f; p->life = p->max = 1.5f; p->size = 0.05f + frand() * 0.07f; p->color = color; }
}
void fx_flash(float x, float y, float z, float size, unsigned color) {     /* the white pop where a hit lands */
    Part *p = palloc(); p->type = P_FLASH; p->x = x; p->y = y; p->z = z; p->life = p->max = 0.1f; p->size = size; p->color = color;
}
void fx_dust(float x, float y, float z, int n, unsigned color) {
    for (int i = 0; i < n; i++) { Part *p = palloc(); p->type = P_DUST; p->x = x + frand() * 0.6f - 0.3f; p->y = y + frand() * 0.5f; p->z = z + frand() * 0.6f - 0.3f;
        p->vx = frand() * 1.6f - 0.8f; p->vy = 0.4f + frand() * 1.0f; p->vz = frand() * 1.6f - 0.8f; p->life = p->max = 0.5f + frand() * 0.5f; p->size = 0.35f + frand() * 0.35f; p->color = color; }
}
void fx_chunks(float x, float y, float z, int n, unsigned color) {
    for (int i = 0; i < n; i++) { Part *p = palloc(); p->type = P_CHUNK; p->x = x; p->y = y + 0.3f; p->z = z;
        float a = frand() * 6.283f, s = 1.5f + frand() * 3.5f; p->vx = cosf(a) * s; p->vz = sinf(a) * s; p->vy = 2.5f + frand() * 3.5f;
        p->life = p->max = 1.2f + frand() * 1.2f; p->size = 0.08f + frand() * 0.12f; p->color = color; }
}
void fx_smoke(float x, float y, float z) {
    Part *p = palloc(); p->type = P_SMOKE; p->x = x; p->y = y; p->z = z; p->vx = frand() * 0.2f - 0.1f; p->vy = 0.5f; p->vz = frand() * 0.2f - 0.1f;
    p->life = p->max = 1.6f; p->size = 0.14f; p->color = RGB(200,196,190);
}
void fx_ring(float x, float z, float max_r, unsigned color) {
    Part *p = palloc(); p->type = P_RING; p->x = x; p->y = 0.06f; p->z = z; p->vx = max_r; p->life = p->max = 0.45f; p->color = color;
}
void fx_smoke_ring(float x, float y, float z, float vx, float vy, float vz) {
    Part *p = palloc(); p->type = P_SRING; p->x = x; p->y = y; p->z = z; p->vx = vx; p->vy = vy; p->vz = vz;
    p->life = p->max = 3.2f; p->size = 0.07f; p->color = RGB(244,242,248);
}
void fx_hat(float x, float z) {
    Part *p = palloc(); p->type = P_HAT; p->x = x; p->y = 0; p->z = z; p->vx = frand() * 6.28f; p->life = p->max = 6.0f; p->color = RGB(60,48,44);
}
void fx_popup(float x, float z, const char *text, unsigned color) { fx_popup_at(x, 1.2f, z, text, color); }
void fx_popup_at(float x, float y, float z, const char *text, unsigned color) {
    Popup *b = &pops[0]; for (int i = 0; i < 6; i++) if (pops[i].life < b->life) b = &pops[i];
    b->x = x; b->y = y; b->z = z; b->life = 1.6f; b->color = color; snprintf(b->text, sizeof b->text, "%s", text);
}
void fx_update(float dt) {
    for (int i = 0; i < MAXP; i++) { Part *p = &parts[i]; if (p->life <= 0) continue;
        p->life -= dt;
        if (p->type == P_CHUNK) { p->vy -= 14 * dt; p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
            if (p->y < p->size * 0.5f) { p->y = p->size * 0.5f; p->vy *= -0.35f; p->vx *= 0.6f; p->vz *= 0.6f; } }
        else if (p->type == P_DROP) { p->vy -= 16 * dt; p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
            if (p->y < 0.03f) { if (!level_solid((int)p->x, (int)p->z)) fx_splat(p->x, p->z, 0.06f + p->size * 1.6f, p->color); p->life = 0; } }
        else if (p->type == P_SRING) { p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt; p->vx *= 0.985f; p->vz *= 0.985f; p->vy += dt * 0.04f; p->size += dt * 0.16f; }
        else if (p->type == P_DUST || p->type == P_SMOKE) { p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt; p->vx *= 0.94f; p->vz *= 0.94f; p->size += dt * 0.35f; }
    }
    for (int i = 0; i < 6; i++) if (pops[i].life > 0) pops[i].life -= dt;
    for (int i = 0; i < MAXS; i++) if (splats[i].life > 0) splats[i].life -= dt;
}
void fx_draw_solid(void) {
    d_tex(-1); d_blend(0);
    for (int i = 0; i < MAXP; i++) { Part *p = &parts[i]; if (p->life <= 0) continue;
        if (p->type == P_DROP) { d_pivot(p->x, p->y, p->z, p->life * 7, 1); d_box(0, 0, 0, p->size, p->size, p->size, p->color); }
        else if (p->type == P_CHUNK) { float k = p->life < 0.4f ? p->life / 0.4f : 1; d_pivot(p->x, p->y, p->z, p->life * 5, k); d_box(0, 0, 0, p->size, p->size, p->size, p->color); }
        else if (p->type == P_HAT) { float k = p->life < 1 ? p->life : 1; d_pivot(p->x, 0, p->z, p->vx, k); d_box(0, 0.06f, 0, 0.4f, 0.12f, 0.44f, p->color); d_box_glow(0.19f, 0.07f, 0, 0.03f, 0.06f, 0.06f, C_TOMATO); }
    }
}
void fx_draw_blend(void) {
    d_tex(-1); d_blend(1);
    for (int i = 0; i < MAXS; i++) { Splat *s = &splats[i]; if (s->life <= 0) continue;   /* two turned squares make a rough eight-pointed blot */
        int a = (int)(s->life < 3 ? s->life / 3 * 200 : 200); unsigned c = (lit(s->x, 0.02f, s->z, s->color, 1) & 0xffffff) | ((unsigned)a << 24);
        for (int k = 0; k < 2; k++) { float r = s->r * (k ? 0.8f : 1.0f), a0 = s->rot + k * 0.785f;
            float q[4][3]; for (int j = 0; j < 4; j++) { float an = a0 + j * 1.5708f; q[j][0] = s->x + cosf(an) * r; q[j][1] = 0.02f + k * 0.002f; q[j][2] = s->z + sinf(an) * r; }
            d_quad_raw(q, c); } }
    d_tex(T_DOT); d_blend(1);
    for (int i = 0; i < MAXP; i++) { Part *p = &parts[i]; if (p->life <= 0) continue;
        if (p->type == P_DUST || p->type == P_SMOKE) {
            int a = (int)(p->life / p->max * (p->type == P_SMOKE ? 110 : 150));
            d_billboard(p->x, p->y, p->z, p->size, (lit(p->x, p->y, p->z, p->color, 1) & 0xffffff) | ((unsigned)a << 24));
        } else if (p->type == P_SRING) {                                    /* a smoke ring: puffs round a circle that widens as it drifts */
            float u = 1 - p->life / p->max, a = (u < 0.08f ? u / 0.08f : 1 - (u - 0.08f) / 0.92f) * 225, wob = sinf(u * 9) * 0.015f;
            for (int k = 0; k < 14; k++) { float ang = k * 0.4488f;
                d_billboard(p->x + cosf(ang) * (p->size + wob), p->y + sinf(ang) * p->size * 0.8f, p->z + sinf(ang) * 0.03f, 0.08f + p->size * 0.6f, (p->color & 0xffffff) | ((unsigned)a << 24)); }
        } }
    d_tex(-1);
    for (int i = 0; i < MAXP; i++) { Part *p = &parts[i]; if (p->life <= 0 || p->type != P_RING) continue;
        float t = 1 - p->life / p->max, r0 = p->vx * t, r1 = r0 + 0.18f; unsigned c = (p->color & 0xffffff) | ((unsigned)((1 - t) * 200) << 24);
        for (int s = 0; s < 16; s++) { float a0 = s * 0.3927f, a1 = a0 + 0.3927f;
            float q[4][3] = { { p->x + cosf(a0) * r0, p->y, p->z + sinf(a0) * r0 }, { p->x + cosf(a1) * r0, p->y, p->z + sinf(a1) * r0 },
                              { p->x + cosf(a1) * r1, p->y, p->z + sinf(a1) * r1 }, { p->x + cosf(a0) * r1, p->y, p->z + sinf(a0) * r1 } };
            d_quad_raw(q, c); } }
    d_tex(T_DOT); d_blend(2);
    for (int i = 0; i < MAXP; i++) { Part *p = &parts[i]; if (p->life <= 0 || p->type != P_FLASH) continue;
        float u = p->life / p->max; d_billboard(p->x, p->y, p->z, p->size * (1.4f - u * 0.4f), (p->color & 0xffffff) | ((unsigned)(u * 255) << 24)); }
    d_tex(-1); d_blend(0);
}
void fx_draw_2d(void) {
    for (int i = 0; i < 6; i++) { Popup *b = &pops[i]; float sx, sy; if (b->life <= 0) continue;
        if (!world_to_screen(b->x, b->y, b->z, &sx, &sy)) continue;
        sy -= (1.6f - b->life) * 14; int w = ui_text_w(b->text);
        if (sx < w / 2 + 6) sx = w / 2 + 6; if (sx > SCR_W - w / 2 - 6) sx = SCR_W - w / 2 - 6;
        ui_rect(sx - w / 2 - 4, sy - 2, w + 8, 20, C_WASHI); ui_text(sx - w / 2, sy, b->text, b->color);
    }
}

/* ---------------- 2D ---------------- */
void ui_rect(float x, float y, float w, float h, unsigned c) {
    d_tex(-1); need(6);
    vput(x, y, 0, 0, 0, c); vput(x + w, y, 0, 0, 0, c); vput(x + w, y + h, 0, 0, 0, c);
    vput(x, y, 0, 0, 0, c); vput(x + w, y + h, 0, 0, 0, c); vput(x, y + h, 0, 0, 0, c);
}
void ui_quad(const float p[4][2], unsigned c) {                             /* any four corners, in order round the edge */
    d_tex(-1); need(6);
    vput(p[0][0], p[0][1], 0, 0, 0, c); vput(p[1][0], p[1][1], 0, 0, 0, c); vput(p[2][0], p[2][1], 0, 0, 0, c);
    vput(p[0][0], p[0][1], 0, 0, 0, c); vput(p[2][0], p[2][1], 0, 0, 0, c); vput(p[3][0], p[3][1], 0, 0, 0, c);
}
void ui_slash(float x0, float y0, float x1, float y1, float w, unsigned c) {   /* a claw mark: a stroke w wide in the middle, tapering to a point at both ends */
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) return;
    float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f, mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
    float p[4][2] = { { x0, y0 }, { mx + nx, my + ny }, { x1, y1 }, { mx - nx, my - ny } }; ui_quad(p, c);
}
void ui_frame(float x, float y, float w, float h, unsigned fill, unsigned border) { ui_rect(x, y, w, h, border); ui_rect(x + 1, y + 1, w - 2, h - 2, fill); }
void ui_image(int tex, float x, float y, float w, float h, unsigned c) {
    d_tex(tex); need(6);
    vput(x, y, 0, 0, 0, c); vput(x + w, y, 0, 1, 0, c); vput(x + w, y + h, 0, 1, 1, c);
    vput(x, y, 0, 0, 0, c); vput(x + w, y + h, 0, 1, 1, c); vput(x, y + h, 0, 0, 1, c);
}
static int glyph(const unsigned char **s) {            /* decode one UTF-8 character -> atlas index, -1 at end */
    const unsigned char *p = *s; unsigned c = *p; if (!c) return -1;
    if (c < 0x80) p++; else if (c < 0xE0) { c = ((c & 31) << 6) | (p[1] & 63); p += 2; } else { c = ((c & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
    *s = p;
    if (c >= 32 && c < 127) return (int)c - 32;
    for (int i = 0; i < FONT_COUNT - FONT_ASCII; i++) if (font_extra[i] == c) return FONT_ASCII + i;
    return '?' - 32;
}
float ui_text_s(float x, float y, const char *str, unsigned color, float k) {
    const unsigned char *s = (const unsigned char *)str; int g;
    d_tex(T_FONT); d_blend(1);
    while ((g = glyph(&s)) >= 0) {
        float u0 = (g % 16) / 16.0f, v0 = (g / 16) / 8.0f, u1 = u0 + 1 / 16.0f, v1 = v0 + 1 / 8.0f, w = 16 * k;
        if (g != 0) { need(6);
            vput(x, y, 0, u0, v0, color); vput(x + w, y, 0, u1, v0, color); vput(x + w, y + w, 0, u1, v1, color);
            vput(x, y, 0, u0, v0, color); vput(x + w, y + w, 0, u1, v1, color); vput(x, y + w, 0, u0, v1, color); }
        x += font_w[g] * k;
    }
    return x;
}
float ui_text(float x, float y, const char *s, unsigned c) { return ui_text_s(x, y, s, c, 1); }
int ui_text_w(const char *str) { const unsigned char *s = (const unsigned char *)str; int g, w = 0; while ((g = glyph(&s)) >= 0) w += font_w[g]; return w; }
void ui_text_c(float cx, float y, const char *s, unsigned c) { ui_text(cx - ui_text_w(s) / 2, y, s, c); }
void ui_text_wrap(float x, float y, float w, const char *str, int max_chars, unsigned color) {
    char line[128]; int n = 0, shown = 0; const char *s = str; float lw = 0;
    while (*s && shown < max_chars) {
        const char *e = s; int ww = 0, chars = 0;                       /* measure the next word */
        while (*e && *e != ' ' && *e != '\n') e++;
        char word[64]; int wl = (int)(e - s); if (wl > 63) wl = 63; memcpy(word, s, wl); word[wl] = 0; ww = ui_text_w(word);
        if (lw + ww > w && n > 0) { line[n] = 0; ui_text(x, y, line, color); y += 18; n = 0; lw = 0; }
        for (const unsigned char *p = (const unsigned char *)word; *p && shown < max_chars; ) {   /* copy whole UTF-8 characters */
            int len = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : 3; memcpy(line + n, p, len); n += len; p += len; shown++; chars++;
        }
        (void)chars; lw += ww; s = e;
        if (*s == ' ') { line[n++] = ' '; lw += 8; s++; shown++; }
        else if (*s == '\n') { line[n] = 0; ui_text(x, y, line, color); y += 18; n = 0; lw = 0; s++; }
    }
    line[n] = 0; if (n) ui_text(x, y, line, color);
}
void ui_grain(void) {
    float ox = frand(), oy = frand(); unsigned c = RGBA(255, 255, 255, 26);
    d_tex(T_GRAIN); d_blend(1); need(6);
    vput(0, 0, 0, ox, oy, c); vput(SCR_W, 0, 0, ox + 3.75f, oy, c); vput(SCR_W, SCR_H, 0, ox + 3.75f, oy + 2.125f, c);
    vput(0, 0, 0, ox, oy, c); vput(SCR_W, SCR_H, 0, ox + 3.75f, oy + 2.125f, c); vput(0, SCR_H, 0, ox, oy + 2.125f, c);
    d_flush();
}
void d_init(void) { make_textures(); }
