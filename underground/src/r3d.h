/* r3d: the tiny renderer both builds share.
   The game only ever draws coloured (optionally textured) triangles through this API.
   r3d_gu.c implements it on the PSP's graphics chip; r3d_soft.c implements it in plain C for the desktop build. */
#ifndef R3D_H
#define R3D_H
#define SCR_W 480
#define SCR_H 272
/* Colours are 0xAABBGGRR, the PSP's native order. */
#define RGBA(r,g,b,a) ((unsigned)(((a)<<24)|((b)<<16)|((g)<<8)|(r)))
#define RGB(r,g,b) RGBA(r,g,b,255)
typedef struct { float u, v; unsigned color; float x, y, z; } Vtx;   /* layout the PSP expects */

void r_init(void);
void r_begin(unsigned clear);                 /* start a frame */
void r_end(void);                             /* finish the frame (the platform presents it) */
void r_camera(float fov_deg, const float eye[3], const float at[3]);   /* 3D mode: depth test + fog on */
extern float r_roll;                          /* tilts the next r_camera about its view axis (radians; 0 = level). For cutscenes */
void r_fog(float near_d, float far_d, unsigned color);
void r_2d(void);                              /* screen-space mode: x 0..480, y 0..272, no depth, no fog */
int  r_tex_create(int w, int h, const unsigned *rgba);   /* sizes must be powers of two; returns a handle */
void r_tex_update(int handle, const unsigned *rgba);   /* replace the pixels (same size); call between frames */
void r_tex(int handle);                       /* -1 = untextured */
void r_blend(int mode);                       /* 0 solid, 1 alpha blend, 2 additive (1 and 2 don't write depth) */
void r_tris(const Vtx *v, int count);         /* count = number of vertices, a multiple of 3 */
#ifndef __PSP__
unsigned *r_soft_pixels(void);                /* desktop only: the finished 480x272 frame */
#endif
#endif
