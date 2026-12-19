/* PSP renderer: hands the triangles to the PSP's graphics chip through sceGu. */
#ifdef __PSP__
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <malloc.h>
#include <string.h>
#include <math.h>
#include "r3d.h"

#define BUF_W 512
static unsigned int __attribute__((aligned(16))) list[262144 * 2];   /* 2 MB: commands + this frame's vertices */
typedef struct { int w, h; unsigned *px; } Tex;
static Tex texs[32]; static int ntex; static int cur_tex = -2;

void r_init(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)0x88000, BUF_W);
    sceGuDepthBuffer((void *)0x110000, BUF_W);
    sceGuOffset(2048 - SCR_W / 2, 2048 - SCR_H / 2);
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_W, SCR_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuShadeModel(GU_SMOOTH);
    sceGuDisable(GU_CULL_FACE);
    sceGuEnable(GU_CLIP_PLANES);
    sceGuAlphaFunc(GU_GREATER, 1, 0xff);
    sceGuEnable(GU_ALPHA_TEST);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuTexScale(1.0f, 1.0f); sceGuTexOffset(0.0f, 0.0f);
    sceGuFinish(); sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}
void r_begin(unsigned clear) {
    sceGuStart(GU_DIRECT, list);
    sceGuClearColor(clear); sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    cur_tex = -2; r_tex(-1); r_blend(0);
}
void lantern_snap(const unsigned *px, int stride); int lantern_snap_wanted(void);
static void *drawbuf = (void *)0;                                           /* VRAM offset of the buffer being drawn */
void r_end(void) {
    sceGuFinish(); sceGuSync(0, 0);
    if (lantern_snap_wanted()) lantern_snap((const unsigned *)(0x44000000u + (unsigned)drawbuf), BUF_W);   /* a photo for the launcher, read back uncached */
    sceDisplayWaitVblankStart();
    drawbuf = sceGuSwapBuffers();
}
float r_roll;
void r_camera(float fov, const float eye[3], const float at[3]) {
    ScePspFVector3 e = { eye[0], eye[1], eye[2] }, a = { at[0], at[1], at[2] }, up = { 0, 1, 0 };
    if (r_roll != 0) {                                    /* a tilted camera: the same side/up vectors as r3d_soft.c, turned about the view axis */
        float f[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] }, l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); f[0] /= l; f[1] /= l; f[2] /= l;
        float s[3] = { -f[2], 0, f[0] }; l = sqrtf(s[0] * s[0] + s[2] * s[2]); s[0] /= l; s[2] /= l;
        float u[3] = { s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0] }, c = cosf(r_roll), sn = sinf(r_roll);
        up.x = u[0] * c - s[0] * sn; up.y = u[1] * c - s[1] * sn; up.z = u[2] * c - s[2] * sn;
    }
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumPerspective(fov, (float)SCR_W / SCR_H, 0.25f, 80.0f);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&e, &a, &up);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuEnable(GU_DEPTH_TEST); sceGuEnable(GU_FOG);
}
void r_fog(float n, float f, unsigned c) { sceGuFog(n, f, c); }
void r_2d(void) {
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumOrtho(0, SCR_W, SCR_H, 0, -1, 1);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_FOG);
}
int r_tex_create(int w, int h, const unsigned *rgba) {
    Tex *t = &texs[ntex]; t->w = w; t->h = h; t->px = memalign(16, w * h * 4);
    memcpy(t->px, rgba, w * h * 4);
    sceKernelDcacheWritebackInvalidateAll();
    return ntex++;
}
void r_tex_update(int h, const unsigned *rgba) {
    memcpy(texs[h].px, rgba, texs[h].w * texs[h].h * 4);
    sceKernelDcacheWritebackInvalidateAll(); sceGuTexFlush(); cur_tex = -2;
}
void r_tex(int h) {
    if (h == cur_tex) return;
    cur_tex = h;
    if (h < 0) { sceGuDisable(GU_TEXTURE_2D); return; }
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, texs[h].w, texs[h].h, texs[h].w, texs[h].px);
}
void r_blend(int m) {
    if (m == 0) { sceGuDisable(GU_BLEND); sceGuDepthMask(GU_FALSE); return; }
    sceGuEnable(GU_BLEND); sceGuDepthMask(GU_TRUE);       /* on the PSP, "mask true" means: don't write depth */
    if (m == 1) sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    else sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_FIX, 0, 0xffffffff);
}
void r_tris(const Vtx *v, int n) {
    if (n < 3) return;
    Vtx *m = (Vtx *)sceGuGetMemory(n * sizeof(Vtx));
    memcpy(m, v, n * sizeof(Vtx));
    sceGumDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, n, 0, m);
}
#endif
