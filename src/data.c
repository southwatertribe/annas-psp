#include "data.h"
#include "gfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <zlib.h>

Data D;

int day_stamp(int y, int m, int d) { /* days since 1970-01-01 */
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int)doe - 719468;
}
int today_stamp(void) { Clock c; plat_clock(&c); return day_stamp(c.year, c.mon, c.day); }
static int parse_date(const char *s) {
    int y, m, d;
    if (sscanf(s, "%d-%d-%d", &y, &m, &d) == 3) return day_stamp(y, m, d);
    return 0;
}

static void path_join(char *out, size_t n, const char *a, const char *b) { snprintf(out, n, "%s%s", a, b); }
static int ends_with(const char *s, const char *ext) {
    size_t a = strlen(s), b = strlen(ext);
    return a >= b && strcasecmp(s + a - b, ext) == 0;
}
static void trim(char *s) {
    char *e = s + strlen(s);
    while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
}

/* ---------- PARAM.SFO ---------- */
static int sfo_get(const unsigned char *b, unsigned len, const char *key, char *out, int outsz) {
    if (len < 20 || memcmp(b, "\0PSF", 4) != 0) return 0;
    unsigned kt = b[8] | b[9] << 8 | b[10] << 16 | (unsigned)b[11] << 24;
    unsigned dt = b[12] | b[13] << 8 | b[14] << 16 | (unsigned)b[15] << 24;
    unsigned n  = b[16] | b[17] << 8 | b[18] << 16 | (unsigned)b[19] << 24;
    for (unsigned i = 0; i < n && 20 + i * 16 + 16 <= len; i++) {
        const unsigned char *e = b + 20 + i * 16;
        unsigned ko = e[0] | e[1] << 8, l = e[4] | e[5] << 8 | e[6] << 16, doff = e[12] | e[13] << 8 | e[14] << 16;
        if (kt + ko >= len || dt + doff + l > len) continue;
        if (strcmp((const char *)b + kt + ko, key) == 0) {
            int c = (int)l < outsz - 1 ? (int)l : outsz - 1;
            memcpy(out, b + dt + doff, c); out[c] = 0;
            return 1;
        }
    }
    return 0;
}

/* ---------- ISO / CSO reading ---------- */
typedef struct { FILE *f; int cso; unsigned bsize, align, nblocks; unsigned *idx; unsigned char *blk, *cbuf; int cur; } Img;

static int img_open(Img *im, const char *path) {
    memset(im, 0, sizeof *im); im->cur = -1;
    im->f = fopen(path, "rb");
    if (!im->f) return 0;
    unsigned char h[24];
    if (fread(h, 1, 24, im->f) == 24 && memcmp(h, "CISO", 4) == 0) {
        im->cso = 1;
        unsigned long long total = 0; for (int i = 0; i < 8; i++) total |= (unsigned long long)h[8 + i] << (8 * i);
        im->bsize = h[16] | h[17] << 8 | h[18] << 16 | (unsigned)h[19] << 24;
        im->align = h[21];
        if (!im->bsize || im->bsize > 65536) { fclose(im->f); return 0; }
        im->nblocks = (unsigned)((total + im->bsize - 1) / im->bsize);
        im->idx = malloc((im->nblocks + 1) * 4);
        fseek(im->f, 24, SEEK_SET);
        if (fread(im->idx, 4, im->nblocks + 1, im->f) != im->nblocks + 1) { fclose(im->f); free(im->idx); return 0; }
        im->blk = malloc(im->bsize); im->cbuf = malloc(im->bsize * 2 + 64);
    }
    return 1;
}
static void img_close(Img *im) { if (im->f) fclose(im->f); free(im->idx); free(im->blk); free(im->cbuf); memset(im, 0, sizeof *im); }

static int cso_block(Img *im, unsigned b) {
    if ((int)b == im->cur) return 1;
    if (b >= im->nblocks) return 0;
    unsigned a = im->idx[b], z = im->idx[b + 1];
    int plain = a >> 31;
    unsigned long long pos = (unsigned long long)(a & 0x7fffffff) << im->align;
    unsigned long long end = (unsigned long long)(z & 0x7fffffff) << im->align;
    unsigned clen = (unsigned)(end - pos);
    if (clen > im->bsize * 2 + 64) clen = im->bsize * 2 + 64;
    fseek(im->f, (long)pos, SEEK_SET);
    if (plain) { if (fread(im->blk, 1, im->bsize, im->f) < 1) return 0; }
    else {
        size_t got = fread(im->cbuf, 1, clen, im->f);
        z_stream s; memset(&s, 0, sizeof s);
        if (inflateInit2(&s, -15) != Z_OK) return 0;
        s.next_in = im->cbuf; s.avail_in = (unsigned)got; s.next_out = im->blk; s.avail_out = im->bsize;
        int r = inflate(&s, Z_FINISH); inflateEnd(&s);
        if (r != Z_STREAM_END && r != Z_OK && r != Z_BUF_ERROR) return 0;
    }
    im->cur = (int)b;
    return 1;
}

static int img_read(Img *im, unsigned long long off, void *dst, unsigned len) {
    if (!im->cso) { fseek(im->f, (long)off, SEEK_SET); return fread(dst, 1, len, im->f) == len; }
    unsigned char *d = dst;
    while (len) {
        unsigned b = (unsigned)(off / im->bsize), o = (unsigned)(off % im->bsize);
        if (!cso_block(im, b)) return 0;
        unsigned n = im->bsize - o; if (n > len) n = len;
        memcpy(d, im->blk + o, n); d += n; off += n; len -= n;
    }
    return 1;
}

/* find a name in an ISO9660 directory extent. returns 1 and fills lba/size */
static int iso_find(Img *im, unsigned dlba, unsigned dsize, const char *name, unsigned *lba, unsigned *size) {
    unsigned char sec[2048];
    for (unsigned s = 0; s * 2048 < dsize; s++) {
        if (!img_read(im, (unsigned long long)(dlba + s) * 2048, sec, 2048)) return 0;
        for (unsigned p = 0; p < 2048;) {
            unsigned rl = sec[p];
            if (!rl) break;
            unsigned nl = sec[p + 32];
            char nm[64]; unsigned c = nl < 63 ? nl : 63; memcpy(nm, sec + p + 33, c); nm[c] = 0;
            char *semi = strchr(nm, ';'); if (semi) *semi = 0;
            if (strcasecmp(nm, name) == 0) {
                *lba = sec[p + 2] | sec[p + 3] << 8 | sec[p + 4] << 16 | (unsigned)sec[p + 5] << 24;
                *size = sec[p + 10] | sec[p + 11] << 8 | sec[p + 12] << 16 | (unsigned)sec[p + 13] << 24;
                return 1;
            }
            p += rl;
        }
    }
    return 0;
}

static void scan_iso(const char *path) {
    if (D.ngames >= MAX_GAMES) return;
    Img im; if (!img_open(&im, path)) return;
    unsigned char pvd[2048]; unsigned glba, gsize, lba, size;
    Game *g = &D.games[D.ngames]; memset(g, 0, sizeof *g);
    if (img_read(&im, 16 * 2048, pvd, 2048) && memcmp(pvd + 1, "CD001", 5) == 0) {
        unsigned rlba = pvd[158] | pvd[159] << 8 | pvd[160] << 16 | (unsigned)pvd[161] << 24;
        unsigned rsize = pvd[166] | pvd[167] << 8 | pvd[168] << 16 | (unsigned)pvd[169] << 24;
        if (iso_find(&im, rlba, rsize, "PSP_GAME", &glba, &gsize)) {
            if (iso_find(&im, glba, gsize, "PARAM.SFO", &lba, &size) && size < 65536) {
                unsigned char *b = malloc(size);
                if (img_read(&im, (unsigned long long)lba * 2048, b, size)) sfo_get(b, size, "TITLE", g->title, sizeof g->title);
                free(b);
            }
            if (iso_find(&im, glba, gsize, "ICON0.PNG", &lba, &size)) { g->icon_off = lba * 2048; g->icon_len = size; }
        }
    }
    img_close(&im);
    if (!g->title[0]) { /* fall back to the file name */
        const char *b = strrchr(path, '/'); b = b ? b + 1 : path;
        snprintf(g->title, sizeof g->title, "%s", b); char *dot = strrchr(g->title, '.'); if (dot) *dot = 0;
    }
    snprintf(g->path, sizeof g->path, "%s", path);
    g->kind = G_ISO; g->tab = TAB_PSP; g->cso = ends_with(path, ".cso");
    D.ngames++;
}

static void scan_pbp(const char *path, const char *folder) {
    if (D.ngames >= MAX_GAMES) return;
    FILE *f = fopen(path, "rb"); if (!f) return;
    unsigned char h[40];
    if (fread(h, 1, 40, f) != 40 || memcmp(h, "\0PBP", 4) != 0) { fclose(f); return; }
    unsigned off[8]; for (int i = 0; i < 8; i++) off[i] = h[8 + i * 4] | h[9 + i * 4] << 8 | h[10 + i * 4] << 16 | (unsigned)h[11 + i * 4] << 24;
    Game *g = &D.games[D.ngames]; memset(g, 0, sizeof *g);
    char cat[8] = "";
    unsigned sl = off[1] - off[0];
    if (sl > 0 && sl < 65536) {
        unsigned char *b = malloc(sl); fseek(f, off[0], SEEK_SET);
        if (fread(b, 1, sl, f) == sl) { sfo_get(b, sl, "TITLE", g->title, sizeof g->title); sfo_get(b, sl, "CATEGORY", cat, sizeof cat); }
        free(b);
    }
    fclose(f);
    if (strcmp(cat, "MS") == 0 || strcasecmp(folder, "UPDATE") == 0) return; /* updaters, save data */
    if (!g->title[0]) snprintf(g->title, sizeof g->title, "%s", folder);
    snprintf(g->path, sizeof g->path, "%s", path);
    g->icon_off = off[1]; g->icon_len = off[2] - off[1];
    if (strcmp(cat, "ME") == 0) { g->kind = G_PS1; g->tab = TAB_CLASSIC; }
    else if (strcmp(cat, "EG") == 0) { g->kind = G_PSN; g->tab = TAB_PSP; }
    else { g->kind = G_HOMEBREW; g->tab = TAB_HOMEBREW; }
    D.ngames++;
}

/* PSP's sceIoDopen is happiest without a trailing slash */
static DIR *open_dir(const char *d) {
    char t[512]; snprintf(t, sizeof t, "%s", d);
    size_t n = strlen(t); if (n > 1 && t[n - 1] == '/' && t[n - 2] != ':') t[n - 1] = 0;
    return opendir(t);
}

static int cmp_game(const void *a, const void *b) { return strcasecmp(((const Game *)a)->title, ((const Game *)b)->title); }

static void scan_games(void) {
    char dir[512], p[512];
    D.ngames = 0;
    /* ISOs: ms0:/ISO and one level of sub-folders */
    path_join(dir, sizeof dir, plat_ms(), "ISO/");
    DIR *d = open_dir(dir); struct dirent *e;
    if (d) {
        while ((e = readdir(d))) {
            if (e->d_name[0] == '.') continue;
            snprintf(p, sizeof p, "%s%s", dir, e->d_name);
            if (ends_with(e->d_name, ".iso") || ends_with(e->d_name, ".cso")) scan_iso(p);
            else {
                DIR *d2 = open_dir(p); struct dirent *e2;
                if (d2) {
                    while ((e2 = readdir(d2))) {
                        if (e2->d_name[0] == '.') continue;
                        char p2[600]; snprintf(p2, sizeof p2, "%s/%s", p, e2->d_name);
                        if (ends_with(e2->d_name, ".iso") || ends_with(e2->d_name, ".cso")) scan_iso(p2);
                    }
                    closedir(d2);
                }
            }
        }
        closedir(d);
    }
    /* EBOOTs: homebrew, PS1 classics, PSN games */
    path_join(dir, sizeof dir, plat_ms(), "PSP/GAME/");
    d = open_dir(dir);
    if (d) {
        while ((e = readdir(d))) {
            if (e->d_name[0] == '.' || strcasecmp(e->d_name, "LANTERN") == 0) continue; /* skip ourselves */
            snprintf(p, sizeof p, "%s%s/EBOOT.PBP", dir, e->d_name);
            if (D.her_game[0] && strcasecmp(p, D.her_game) == 0) continue; /* her game has its own slot */
            struct stat st; if (stat(p, &st) == 0) scan_pbp(p, e->d_name);
        }
        closedir(d);
    }
    qsort(D.games, D.ngames, sizeof(Game), cmp_game);
}

int games_in_tab(int tab, Game **out, int max) {
    int n = 0;
    for (int i = 0; i < D.ngames && n < max; i++) {
        Game *g = &D.games[i];
        if (g->locked) { if (tab == TAB_ALL) out[n++] = g; continue; }
        if (tab == TAB_ALL || g->tab == tab) out[n++] = g;
    }
    return n;
}

void game_icon(Game *g) {
    if (g->icon_tried || g->locked) return;
    g->icon_tried = 1;
    if (!g->icon_len || g->icon_len > 512 * 1024) return;
    unsigned char *b = malloc(g->icon_len); int ok = 0;
    if (g->kind == G_ISO) { Img im; if (img_open(&im, g->path)) { ok = img_read(&im, g->icon_off, b, g->icon_len); img_close(&im); } }
    else { FILE *f = fopen(g->path, "rb"); if (f) { fseek(f, g->icon_off, SEEK_SET); ok = fread(b, 1, g->icon_len, f) == g->icon_len; fclose(f); } }
    if (ok) g->icon = tex_from_mem(b, g->icon_len, &g->icon_w, &g->icon_h);
    free(b);
}

/* ---------- photos and letters ---------- */
static int cmp_str(const void *a, const void *b) { return strcasecmp((const char *)a, (const char *)b); }

static void caption_from(const char *file, char *cap, int n) {
    const char *s = file;
    while (isdigit((unsigned char)*s)) s++;
    while (*s == ' ' || *s == '-' || *s == '_' || *s == '.') s++;
    if (!*s) s = file;
    snprintf(cap, n, "%s", s);
    char *dot = strrchr(cap, '.'); if (dot) *dot = 0;
}

static void scan_photos(void) {
    char dir[512]; path_join(dir, sizeof dir, plat_root(), "photos/");
    static char names[MAX_PHOTOS][256]; int n = 0;
    DIR *d = open_dir(dir); struct dirent *e;
    if (d) { while ((e = readdir(d)) && n < MAX_PHOTOS) {
        if (e->d_name[0] == '.') continue;
        if (ends_with(e->d_name, ".jpg") || ends_with(e->d_name, ".jpeg") || ends_with(e->d_name, ".png"))
            snprintf(names[n++], 256, "%s", e->d_name);
    } closedir(d); }
    qsort(names, n, 256, cmp_str);
    D.nphotos = n;
    for (int i = 0; i < n; i++) {
        Photo *p = &D.photos[i]; memset(p, 0, sizeof *p);
        snprintf(p->file, sizeof p->file, "%s%s", dir, names[i]);
        caption_from(names[i], p->cap, sizeof p->cap);
    }
}

void photo_load(Photo *p) {
    if (p->tried) return;
    p->tried = 1;
    struct stat st;
    if (stat(p->file, &st) != 0 || st.st_size > 1500 * 1024) return; /* big camera files would run the PSP out of memory */
    p->t = tex_from_file(p->file, &p->w, &p->h);
}

static void scan_letters(void) {
    char dir[512]; path_join(dir, sizeof dir, plat_root(), "letters/");
    static char names[MAX_LETTERS][256]; int n = 0;
    DIR *d = open_dir(dir); struct dirent *e;
    if (d) { while ((e = readdir(d)) && n < MAX_LETTERS) {
        if (e->d_name[0] != '.' && ends_with(e->d_name, ".txt")) snprintf(names[n++], 256, "%s", e->d_name);
    } closedir(d); }
    qsort(names, n, 256, cmp_str);
    D.nletters = 0;
    for (int i = 0; i < n; i++) {
        Letter *l = &D.letters[D.nletters]; memset(l, 0, sizeof *l);
        snprintf(l->file, sizeof l->file, "%s%s", dir, names[i]);
        caption_from(names[i], l->title, sizeof l->title);
        FILE *f = fopen(l->file, "r"); if (!f) continue;
        char line[256];
        while (fgets(line, sizeof line, f)) {
            trim(line);
            if (strcmp(line, "---") == 0) break;
            if (strncasecmp(line, "title:", 6) == 0) { char *v = line + 6; while (*v == ' ') v++; snprintf(l->title, sizeof l->title, "%s", v); }
            else if (strncasecmp(line, "note:", 5) == 0) { char *v = line + 5; while (*v == ' ') v++; snprintf(l->note, sizeof l->note, "%s", v); }
            else if (strncasecmp(line, "opens:", 6) == 0) l->opens = parse_date(line + 6 + strspn(line + 6, " "));
        }
        fclose(f);
        D.nletters++;
    }
}

void letter_body(Letter *l) {
    if (l->body) return;
    FILE *f = fopen(l->file, "r"); if (!f) return;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz > 32768) sz = 32768;
    char *all = calloc(1, sz + 1); fread(all, 1, sz, f); fclose(f);
    char *body = strstr(all, "\n---"); /* skip the header block if there is one */
    if (body) { body = strchr(body + 1, '\n'); body = body ? body + 1 : all + sz; } else body = all;
    l->body = strdup(body);
    /* drop carriage returns */
    char *w = l->body; for (char *r = l->body; *r; r++) if (*r != '\r') *w++ = *r; *w = 0;
    free(all);
}

/* ---------- config and save ---------- */
static void load_config(void) {
    char p[512]; path_join(p, sizeof p, plat_root(), "config.txt");
    strcpy(D.name, "Anna");
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        trim(line);
        if (line[0] == '#' || !line[0]) continue;
        char *v = strchr(line, ' '); if (!v) continue; *v++ = 0; while (*v == ' ') v++;
        if (!strcmp(line, "name")) snprintf(D.name, sizeof D.name, "%s", v);
        else if (!strcmp(line, "her_game")) snprintf(D.her_game, sizeof D.her_game, "%s", v);
        else if (!strcmp(line, "her_game_unlock")) D.her_game_unlock = parse_date(v);
    }
    fclose(f);
}
static void default_her_game(void) {   /* home line 06: Toffee Underground, unless config.txt names another path */
    if (!D.her_game[0]) path_join(D.her_game, sizeof D.her_game, plat_ms(), "PSP/GAME/UNDERGROUND/EBOOT.PBP");
}
int her_game_present(void) { struct stat st; return stat(D.her_game, &st) == 0; }

/* ---------- cutscenes: Toffee Underground lists the ones she has seen ---------- */
static void scan_cuts(void) {
    char p[512]; path_join(p, sizeof p, plat_root(), "underground_scenes.txt");
    D.ncuts = 0; D.cuts_total = 12;
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[160];
    while (fgets(line, sizeof line, f)) {
        trim(line);
        if (!strncmp(line, "total ", 6)) { D.cuts_total = atoi(line + 6); continue; }
        char *bar = strchr(line, '|'); if (!bar || D.ncuts >= MAX_CUTS) continue; *bar = 0;
        Cut *c = &D.cuts[D.ncuts++];
        snprintf(c->id, sizeof c->id, "%s", line); snprintf(c->title, sizeof c->title, "%s", bar + 1);
    }
    fclose(f);
    if (D.cuts_total < D.ncuts) D.cuts_total = D.ncuts;
}

static void load_save(void) {
    char p[512]; path_join(p, sizeof p, plat_root(), "save.txt");
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        trim(line);
        if (!strncmp(line, "scarf ", 6)) D.scarf = atoi(line + 6);
        else if (!strncmp(line, "hat ", 4)) D.hat = atoi(line + 4);
        else if (!strncmp(line, "resume ", 7)) { D.resume = 1; sscanf(line + 7, "%d %d", &D.resume_tab, &D.resume_idx); }
        else if (!strncmp(line, "fav ", 4) || !strncmp(line, "played ", 7)) {
            int played = line[0] == 'p'; char *path = line + (played ? 7 : 4); int stamp = 0;
            if (played) { char *sp = strchr(path, ' '); if (!sp) continue; stamp = atoi(path); path = sp + 1; }
            for (int i = 0; i < D.ngames; i++) if (!strcmp(D.games[i].path, path)) { if (played) D.games[i].played = stamp; else D.games[i].fav = 1; }
        }
    }
    fclose(f);
}

static int save_resume = 0, save_tab, save_idx;
void data_save(void) {
    char p[512]; path_join(p, sizeof p, plat_root(), "save.txt");
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "scarf %d\nhat %d\n", D.scarf, D.hat);
    for (int i = 0; i < D.ngames; i++) {
        Game *g = &D.games[i]; if (g->locked) continue;
        if (g->fav) fprintf(f, "fav %s\n", g->path);
        if (g->played) fprintf(f, "played %d %s\n", g->played, g->path);
    }
    if (save_resume) fprintf(f, "resume %d %d\n", save_tab, save_idx);
    fclose(f);
}

void data_play_cut(int i) {
    if (i < 0 || i >= D.ncuts) return;
    char p[512]; path_join(p, sizeof p, plat_root(), "underground_play.txt");
    FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", D.cuts[i].id); fclose(f); }
    save_resume = 1; save_tab = -2; save_idx = i;   /* tab -2: come back to the Cutscenes page */
    data_save();
    save_resume = 0;
}

void data_mark_played(Game *g) {
    extern int ui_games_tab, ui_games_sel;
    g->played = today_stamp();
    save_resume = 1; save_tab = ui_games_tab; save_idx = ui_games_sel;
    data_save();
    save_resume = 0;
}

void data_load(void) {
    memset(&D, 0, sizeof D);
    load_config();
    default_her_game();
    scan_cuts();
    scan_games();
    scan_photos();
    scan_letters();
    load_save();
    if (D.scarf < 0 || D.scarf > 4) D.scarf = 0;
    if (D.hat < 0 || D.hat > 3) D.hat = 0;
    if (D.resume) data_save(); /* consume the resume marker */
}
