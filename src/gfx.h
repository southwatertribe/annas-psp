/* Drawing helpers for the 480x272 Lantern Market launcher. */
#ifndef GFX_H
#define GFX_H
#include <SDL.h>

#define SCR_W 480
#define SCR_H 272

/* palette */
#define INK   0x1c1b22
#define WASHI 0xf3ede1
#define TOM   0xe4472f
#define MUS   0xf2b632
#define TEAL  0x2a8c82
#define ROSE  0xf2a7b5
#define GREY  0x8c8579
#define LINE  0xcfc7b8
#define SUB   0x45414a
#define EAR   0x3d3944

extern SDL_Renderer *R;
extern float g_alpha;   /* global fade multiplier, 0..1 */
extern float g_dx, g_dy; /* global offset (for ink-in / slides) */

int  gfx_init(SDL_Renderer *r, const char *fontpath);
void gfx_quit(void);
void gfx_clear(unsigned col);

void rect(float x, float y, float w, float h, unsigned col, float a);
void rrect(float x, float y, float w, float h, float rad, unsigned col, float a);
void ellipse(float cx, float cy, float rx, float ry, unsigned col, float a);
void circle(float cx, float cy, float r, unsigned col, float a);
void ring(float cx, float cy, float r, float th, unsigned col, float a);
void tri(float x1, float y1, float x2, float y2, float x3, float y3, unsigned col, float a);
void quad4(const float *xy, unsigned col, float a); /* 4 points, clockwise */
void thickline(float x1, float y1, float x2, float y2, float th, unsigned col, float a);
void qbez(float x0, float y0, float cx, float cy, float x1, float y1, float th, unsigned col, float a);

/* Text. size in px; spacing = extra letter spacing in px. Returns width drawn.
   The glyphs ◀ ▶ are drawn as small triangles (the font lacks them). */
float text(float x, float y, const char *s, int size, unsigned col, float a, float spacing);
float text_w(const char *s, int size, float spacing);
int   text_h(int size);
void  text_center(float cx, float cy, const char *s, int size, unsigned col, float a, float scale);
float text_vert(float x, float y, const char *s, int size, unsigned col, float a, float spacing);
/* word wrap: fills lines (pointers into buf) and returns count */
int   wrap(const char *s, int size, float maxw, char *buf, int bufsz, const char **lines, int maxlines);

/* textures */
SDL_Texture *tex_from_file(const char *path, int *w, int *h);
SDL_Texture *tex_from_mem(const void *data, int len, int *w, int *h);
void blit(SDL_Texture *t, float x, float y, float w, float h, float a);

/* animation helpers */
float clamp01(float v);
float ease_out(float t);
/* stamp: 3 stepped frames over 300 ms. returns scale; *alpha gets alpha */
float stamp_anim(Uint32 since, float *alpha);

#endif
