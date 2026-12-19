/* lantern.c: what the game shares with the Lantern launcher, through files in ms0:/PSP/LANTERN/.
   - underground_scenes.txt  the cutscenes she has seen ("total N", then "id|Title" per line); the launcher's
                             02 Cutscenes page lists them and asks for one by writing:
   - underground_play.txt    one scene id. Read and deleted at start; the game plays that scene and quits back
                             to the launcher, without touching the save.
   - photos/7x Name.png      a few moments, saved from the screen the first time they happen (Photographs page)
   - letters/90 From Danny.txt  the letter from the ending, once she has read it (Letters page)
   On the desktop build all of this goes to $UG_LANTERN (nothing is written if it isn't set). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ug.h"
#ifdef __PSP__
#include <pspiofilemgr.h>
#else
#include <sys/stat.h>
#endif

const Scene scenes[SCENE_COUNT] = {
    { "intro",    "The heat went out" },
    { "window",   "A quiet smoke" },
    { "chispa",   "A smoke with Chispa" },
    { "drain",    "Down the drain" },
    { "handcar",  "The handcar" },
    { "icechute", "The ice chute" },
    { "dive",     "The dive" },
    { "reunion",  "Found you" },
    { "heat",     "The heat comes up" },
    { "roof",     "Sunrise on the roof" },
    { "letter",   "The letter" },
    { "credits",  "Credits" },
    { "momo",     "Momo" },
    { "foreman",  "Foreman" },
    { "chief",    "Chief Inspector" },
    { "ataman",   "Ice Ataman" },
    { "chairman", "Chairman" },
};
int ug_replay = -1;                                                         /* scene being replayed for the launcher, or -1 */

static const char *dir(void) {
#ifdef __PSP__
    return "ms0:/PSP/LANTERN/";
#else
    static char b[256]; const char *e = getenv("UG_LANTERN"); if (!e || !*e) return 0;
    snprintf(b, sizeof b, "%s%s", e, e[strlen(e) - 1] == '/' ? "" : "/"); return b;
#endif
}
static int path(char *out, int n, const char *rel) { const char *d = dir(); if (!d) return 0; snprintf(out, n, "%s%s", d, rel); return 1; }
static void make_dir(const char *rel) {
    char p[256]; if (!path(p, sizeof p, rel)) return;
#ifdef __PSP__
    sceIoMkdir(p, 0777);
#else
    mkdir(p, 0777);
#endif
}
static int exists(const char *p) { FILE *f = fopen(p, "rb"); if (!f) return 0; fclose(f); return 1; }

static void write_scenes(void) {
    char p[256]; if (!path(p, sizeof p, "underground_scenes.txt")) return;
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "total %d\n", SCENE_COUNT);
    for (int i = 0; i < SCENE_COUNT; i++) if (sv.scenes >> i & 1) fprintf(f, "%s|%s\n", scenes[i].id, scenes[i].title);
    fclose(f);
}
void lantern_scene(int id) {
    if (id < 0 || id >= SCENE_COUNT || ug_replay >= 0 || (sv.scenes >> id & 1)) return;
    sv.scenes |= 1 << id; save_write(); write_scenes();
}
void lantern_sync(void) {                                                   /* at start: count what an older save has already seen */
    int s = sv.scenes;
    if (sv.intro_seen) s |= 1 << SC_INTRO;
    if (sv.smoke_egg) s |= 1 << SC_WINDOW;
    if (sv.momo_dead) s |= 1 << SC_MOMO;
    if (sv.foreman_dead) s |= 1 << SC_FOREMAN;
    if (sv.chief_dead) s |= 1 << SC_CHIEF;
    if (sv.ataman_dead) s |= 1 << SC_ATAMAN;
    if (sv.chair_dead) s |= 1 << SC_CHAIRMAN;
    if (sv.greg > 0) s |= 1 << SC_DRAIN;
    if (sv.merc > 0) s |= 1 << SC_HANDCAR;
    if (sv.sammy > 0) s |= 1 << SC_ICECHUTE;
    if (sv.anna > 0) s |= (1 << SC_DIVE) | (1 << SC_REUNION);
    if (sv.ending_seen) s |= (1 << SC_HEAT) | (1 << SC_ROOF) | (1 << SC_LETTER) | (1 << SC_CREDITS);
    if (s != sv.scenes) { sv.scenes = s; save_write(); }
    write_scenes();
    if (sv.ending_seen) lantern_letter();
}
int lantern_play_request(void) {
    char p[256]; if (!path(p, sizeof p, "underground_play.txt")) return -1;
    FILE *f = fopen(p, "r"); if (!f) return -1;
    char id[32] = ""; if (fscanf(f, "%31s", id) != 1) id[0] = 0; fclose(f);
#ifdef __PSP__
    sceIoRemove(p);
#else
    remove(p);
#endif
    for (int i = 0; i < SCENE_COUNT; i++) if (!strcmp(id, scenes[i].id)) return i;
    return -1;
}

/* ---------------- photos: the frame as an uncompressed PNG (stored deflate blocks, so no zlib needed) ---------------- */
static unsigned crc_tab[256];
static unsigned crc(unsigned c, const unsigned char *b, int n) {
    if (!crc_tab[1]) for (unsigned i = 0; i < 256; i++) { unsigned v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_tab[i] = v; }
    c = ~c; while (n--) c = crc_tab[(c ^ *b++) & 255] ^ (c >> 8); return ~c;
}
static void be32(unsigned char *p, unsigned v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *type, const unsigned char *d, unsigned n) {
    unsigned char h[8]; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f);
    unsigned c = crc(0, (const unsigned char *)type, 4); if (n) { fwrite(d, 1, n, f); c = crc(c, d, n); }
    unsigned char t[4]; be32(t, c); fwrite(t, 1, 4, f);
}
static void png_write(const char *file, const unsigned *px, int stride, int w, int h) {   /* px: 0xAABBGGRR */
    int row = 1 + w * 3; unsigned raw_n = (unsigned)row * h;
    unsigned char *raw = malloc(raw_n); if (!raw) return;
    for (int y = 0; y < h; y++) { unsigned char *r = raw + y * row; r[0] = 0;
        for (int x = 0; x < w; x++) { unsigned p = px[y * stride + x]; r[1 + x * 3] = p & 255; r[2 + x * 3] = p >> 8 & 255; r[3 + x * 3] = p >> 16 & 255; } }
    unsigned nblk = (raw_n + 65534) / 65535, zn = 2 + raw_n + nblk * 5 + 4;
    unsigned char *z = malloc(zn); if (!z) { free(raw); return; }
    unsigned zi = 0, a = 1, b = 0; z[zi++] = 0x78; z[zi++] = 0x01;
    for (unsigned off = 0; off < raw_n; off += 65535) {
        unsigned n = raw_n - off > 65535 ? 65535 : raw_n - off;
        z[zi++] = off + n >= raw_n; z[zi++] = n & 255; z[zi++] = n >> 8; z[zi++] = ~n & 255; z[zi++] = (~n >> 8) & 255;
        memcpy(z + zi, raw + off, n); zi += n;
    }
    for (unsigned i = 0; i < raw_n; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    be32(z + zi, (b << 16) | a); zi += 4;
    FILE *f = fopen(file, "wb");
    if (f) { static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
        unsigned char ih[13]; be32(ih, w); be32(ih + 4, h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
        chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, zi); chunk(f, "IEND", 0, 0); fclose(f); }
    free(z); free(raw);
}
static char snap_file[256];
void lantern_photo(const char *name) {                                     /* asks for this frame to be saved, once ever */
    char rel[128], p[256]; snprintf(rel, sizeof rel, "photos/%s.png", name);
    if (ug_replay >= 0 || !path(p, sizeof p, rel) || exists(p)) return;
    make_dir("photos"); snprintf(snap_file, sizeof snap_file, "%s", p);
}
void lantern_snap(const unsigned *px, int stride) {                        /* called by the renderer with the finished frame */
    if (!snap_file[0]) return;
    png_write(snap_file, px, stride, SCR_W, SCR_H); snap_file[0] = 0;
}
int lantern_snap_wanted(void) { return snap_file[0] != 0; }

void lantern_letter(void) {
    char p[256]; if (!path(p, sizeof p, "letters/90 From Danny.txt") || exists(p)) return;
    make_dir("letters");
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "title: From Danny\nnote: from the bottom of the boiler room\n---\nI hope you had fun with this game \xF0\x9F\x99\x82\n\nMerry Christmas\n\nFrom Danny\n");
    fclose(f);
}
