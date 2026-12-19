/* Desktop renderer: a small software rasteriser with a depth buffer, perspective-correct
   textures, alpha/additive blending and distance fog. It mimics what r3d_gu.c asks the PSP to do. */
#ifndef __PSP__
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "r3d.h"

typedef struct { int w, h; unsigned *px; } Tex;
static Tex texs[32]; static int ntex;
static unsigned fb[SCR_W * SCR_H]; static float zb[SCR_W * SCR_H];
static float M[16];                       /* view-projection, column major */
static int cur_tex = -1, blend, is2d;
static float fog_n = 10, fog_f = 30; static unsigned fog_c;

unsigned *r_soft_pixels(void) { return fb; }
void r_init(void) {}
void r_begin(unsigned clear) {
    for (int i = 0; i < SCR_W * SCR_H; i++) { fb[i] = clear; zb[i] = 1e30f; }
    blend = 0; cur_tex = -1;
}
void r_end(void) {}
static void mul(float *o, const float *a, const float *b) {
    float r[16];
    for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) {
        float s = 0; for (int k = 0; k < 4; k++) s += a[k * 4 + rr] * b[c * 4 + k];
        r[c * 4 + rr] = s;
    }
    memcpy(o, r, sizeof r);
}
float r_roll;
void r_camera(float fov, const float eye[3], const float at[3]) {
    float f[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] };
    float l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); f[0] /= l; f[1] /= l; f[2] /= l;
    float s[3] = { -f[2], 0, f[0] };                       /* f x up(0,1,0) */
    l = sqrtf(s[0] * s[0] + s[2] * s[2]); s[0] /= l; s[2] /= l;
    float u[3] = { s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0] };
    if (r_roll != 0) { float c = cosf(r_roll), sn = sinf(r_roll); for (int i = 0; i < 3; i++) { float a = s[i], b = u[i]; s[i] = a * c + b * sn; u[i] = b * c - a * sn; } }
    float V[16] = { s[0], u[0], -f[0], 0,  s[1], u[1], -f[1], 0,  s[2], u[2], -f[2], 0,
        -(s[0] * eye[0] + s[1] * eye[1] + s[2] * eye[2]), -(u[0] * eye[0] + u[1] * eye[1] + u[2] * eye[2]),
        f[0] * eye[0] + f[1] * eye[1] + f[2] * eye[2], 1 };
    float n = 0.25f, fa = 80.0f, t = 1.0f / tanf(fov * 3.14159265f / 360.0f), asp = (float)SCR_W / SCR_H;
    float P[16] = { t / asp, 0, 0, 0,  0, t, 0, 0,  0, 0, (fa + n) / (n - fa), -1,  0, 0, 2 * fa * n / (n - fa), 0 };
    mul(M, P, V); is2d = 0;
}
void r_fog(float n, float f, unsigned c) { fog_n = n; fog_f = f; fog_c = c; }
void r_2d(void) {
    float O[16] = { 2.0f / SCR_W, 0, 0, 0,  0, -2.0f / SCR_H, 0, 0,  0, 0, -1, 0,  -1, 1, 0, 1 };
    memcpy(M, O, sizeof O); is2d = 1;
}
int r_tex_create(int w, int h, const unsigned *rgba) {
    Tex *t = &texs[ntex]; t->w = w; t->h = h; t->px = malloc(w * h * 4); memcpy(t->px, rgba, w * h * 4);
    return ntex++;
}
void r_tex_update(int h, const unsigned *rgba) { memcpy(texs[h].px, rgba, texs[h].w * texs[h].h * 4); }
void r_tex(int h) { cur_tex = h; }
void r_blend(int m) { blend = m; }

typedef struct { float x, y, z, w, u, v, r, g, b, a; } CV;
static CV lerpcv(const CV *a, const CV *b, float t) {
    CV o; const float *pa = &a->x, *pb = &b->x; float *po = &o.x;
    for (int i = 0; i < 10; i++) po[i] = pa[i] + (pb[i] - pa[i]) * t;
    return o;
}
static void raster(const CV *a, const CV *b, const CV *c) {
    float sx[3], sy[3], iw[3]; const CV *p[3] = { a, b, c };
    for (int i = 0; i < 3; i++) {
        iw[i] = 1.0f / p[i]->w;
        sx[i] = (p[i]->x * iw[i] * 0.5f + 0.5f) * SCR_W; sy[i] = (0.5f - p[i]->y * iw[i] * 0.5f) * SCR_H;
    }
    float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
    if (fabsf(area) < 1e-6f) return;
    int x0 = (int)floorf(fminf(sx[0], fminf(sx[1], sx[2]))), x1 = (int)ceilf(fmaxf(sx[0], fmaxf(sx[1], sx[2])));
    int y0 = (int)floorf(fminf(sy[0], fminf(sy[1], sy[2]))), y1 = (int)ceilf(fmaxf(sy[0], fmaxf(sy[1], sy[2])));
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > SCR_W) x1 = SCR_W; if (y1 > SCR_H) y1 = SCR_H;
    Tex *t = cur_tex >= 0 ? &texs[cur_tex] : 0;
    float fr = (fog_c & 255), fg = (fog_c >> 8 & 255), fbl = (fog_c >> 16 & 255), inv = 1.0f / area;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = ((sx[1] - px) * (sy[2] - py) - (sx[2] - px) * (sy[1] - py)) * inv;
        float w1 = ((sx[2] - px) * (sy[0] - py) - (sx[0] - px) * (sy[2] - py)) * inv;
        float w2 = 1.0f - w0 - w1;
        if (w0 < 0 || w1 < 0 || w2 < 0) continue;
        float q0 = w0 * iw[0], q1 = w1 * iw[1], q2 = w2 * iw[2], q = q0 + q1 + q2, wv = 1.0f / q;
        int idx = y * SCR_W + x;
        if (!is2d) { if (wv >= zb[idx]) continue; }
        q0 *= wv; q1 *= wv; q2 *= wv;
        float r = a->r * q0 + b->r * q1 + c->r * q2, g = a->g * q0 + b->g * q1 + c->g * q2;
        float bl = a->b * q0 + b->b * q1 + c->b * q2, al = a->a * q0 + b->a * q1 + c->a * q2;
        if (t) {
            float u = a->u * q0 + b->u * q1 + c->u * q2, v = a->v * q0 + b->v * q1 + c->v * q2;
            int tx = (int)floorf(u * t->w) & (t->w - 1), ty = (int)floorf(v * t->h) & (t->h - 1);
            unsigned tc = t->px[ty * t->w + tx];
            r *= (tc & 255) / 255.0f; g *= (tc >> 8 & 255) / 255.0f; bl *= (tc >> 16 & 255) / 255.0f; al *= (tc >> 24) / 255.0f;
        }
        if (al < 2.0f) continue;
        if (!is2d) {
            float f = (wv - fog_n) / (fog_f - fog_n); if (f < 0) f = 0; if (f > 1) f = 1;
            if (blend == 2) { r *= 1 - f; g *= 1 - f; bl *= 1 - f; }
            else { r += (fr - r) * f; g += (fg - g) * f; bl += (fbl - bl) * f; }
        }
        unsigned d = fb[idx]; float dr = d & 255, dg = d >> 8 & 255, db = d >> 16 & 255, k = al / 255.0f;
        if (blend == 1) { r = dr + (r - dr) * k; g = dg + (g - dg) * k; bl = db + (bl - db) * k; }
        else if (blend == 2) { r = dr + r * k; g = dg + g * k; bl = db + bl * k; }
        else if (!is2d) zb[idx] = wv;
        if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
        fb[idx] = 0xff000000u | ((unsigned)bl << 16) | ((unsigned)g << 8) | (unsigned)r;
    }
}
void r_tris(const Vtx *v, int n) {
    for (int i = 0; i + 2 < n; i += 3) {
        CV in[3], out[6]; int no = 0;
        for (int k = 0; k < 3; k++) {
            const Vtx *p = &v[i + k]; CV *c = &in[k];
            c->x = M[0] * p->x + M[4] * p->y + M[8] * p->z + M[12];
            c->y = M[1] * p->x + M[5] * p->y + M[9] * p->z + M[13];
            c->z = M[2] * p->x + M[6] * p->y + M[10] * p->z + M[14];
            c->w = M[3] * p->x + M[7] * p->y + M[11] * p->z + M[15];
            c->u = p->u; c->v = p->v;
            c->r = p->color & 255; c->g = p->color >> 8 & 255; c->b = p->color >> 16 & 255; c->a = p->color >> 24;
        }
        if (is2d) { raster(&in[0], &in[1], &in[2]); continue; }
        for (int k = 0; k < 3; k++) {                     /* clip against the near plane */
            const CV *a = &in[k], *b = &in[(k + 1) % 3];
            float da = a->w - 0.25f, db = b->w - 0.25f;
            if (da >= 0) out[no++] = *a;
            if ((da >= 0) != (db >= 0)) out[no++] = lerpcv(a, b, da / (da - db));
        }
        for (int k = 1; k + 1 < no; k++) raster(&out[0], &out[k], &out[k + 1]);
    }
}
#endif
