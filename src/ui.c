/* The Lantern Market screens: boot, home, games, cutscenes, photographs, letters, closet, back room. */
#include "ui.h"
#include "gfx.h"
#include "data.h"
#include "plat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum { SC_BOOT, SC_HOME, SC_GAMES, SC_CUTS, SC_PHOTOS, SC_PHOTO, SC_LETTERS, SC_LETTER, SC_CLOSET, SC_LEAVING, SC_INGAME } Screen;

static const unsigned SCARVES[5] = { MUS, TOM, TEAL, ROSE, WASHI };
static const char *HATS[4] = { "none", "beret", "bow", "straw hat" };
static const char *TABS[TAB_COUNT] = { "All", "PSP", "Classics", "Homebrew" };
static const unsigned COVERS[5] = { TOM, MUS, TEAL, ROSE, INK };

typedef struct { const char *n, *name, *k, *label; unsigned c; int dark; Screen to; } HomeItem;
static const HomeItem HOME[6] = {
    {"01", "Games", "遊", "NO.01 · GAMES", TOM, 0, SC_GAMES},
    {"02", "Cutscenes", "映", "", TEAL, 0, SC_CUTS},
    {"03", "Photographs", "写", "", MUS, 1, SC_PHOTOS},
    {"04", "Letters", "文", "", ROSE, 1, SC_LETTERS},
    {"05", "Toffee's Closet", "衣", "", INK, 0, SC_CLOSET},
    {"06", "Toffee Underground", "犬", "", TOM, 0, SC_HOME},
};

static struct {
    Screen sc; Uint32 enter, sel_t;
    int home, tab, game, cut, photo, letter, letter_scroll, crow, scarf, hat;
    int back, back_i; Uint32 back_t;
    int shake; Uint32 shake_until;
    char msg[96]; float msg_x, msg_y; Uint32 msg_until;
    Uint32 walk_until, launch_t, saved_t, leave_t;
    Game *launching; char leaving_title[64], leaving_sub[200];
    int batt, chg; Clock clk;
} S;

int ui_games_tab, ui_games_sel; /* read by data_mark_played */

static Uint32 NOW;

/* ---------------- small helpers ---------------- */
static void go(Screen sc) { S.sc = sc; S.enter = NOW; S.sel_t = NOW; S.shake = -1; S.msg_until = 0; S.back = 0; }
static void say(const char *t, float x, float y, Uint32 ms) { snprintf(S.msg, sizeof S.msg, "%s", t); S.msg_x = x; S.msg_y = y; S.msg_until = NOW + ms; }
static void shake_at(int i) { S.shake = i; S.shake_until = NOW + 400; sfx(SFX_NO); }
static float shake_dx(int i) {
    if (S.shake != i || NOW >= S.shake_until) return 0;
    static const float f[5] = { -3, 3, -2, 2, 0 };
    return f[(400 - (S.shake_until - NOW)) * 5 / 400 % 5];
}
static int wrapi(int v, int n) { return n ? ((v % n) + n) % n : 0; }

static float ink_in(Uint32 since, float *dy) {
    float t = ease_out(since / 350.f);
    if (dy) *dy = 4 * (1 - t);
    return t;
}

static void stripe(void) { rect(0, 0, 180, 4, TOM, 1); rect(180, 0, 60, 4, MUS, 1); rect(240, 0, 60, 4, TEAL, 1); }
static void label(const char *t) { text(18, 14, t, 8, GREY, 1, 1.6f); }
static void hint(const char *t, unsigned col) { text(18, SCR_H - 6 - text_h(8), t, 8, col, 1, 0.6f); }

static void noren(float x0, float w, float y0) {
    float f = (1 - cosf(NOW / 5000.f * 6.2831853f)) / 2;  /* gentle sway, every 5 s */
    float shift = -1.6f * f;
    float pw = (w - 6) / 3;
    for (int p = 0; p < 3; p++) {
        float px = x0 + p * (pw + 3);
        SDL_Rect clip = { (int)(px + g_dx), (int)(y0 + g_dy), (int)pw, 30 };
        SDL_RenderSetClipRect(R, &clip);
        for (float sx = 0; sx < pw + 4; sx += 10) {
            unsigned c = ((int)(sx / 10) % 2 == 0) ? TOM : WASHI;
            float q[8] = { px + sx, y0, px + sx + 10, y0, px + sx + 10 + shift, y0 + 30, px + sx + shift, y0 + 30 };
            quad4(q, c, 1);
        }
        SDL_RenderSetClipRect(R, NULL);
    }
}

static void seal(float cx, float cy, float r, const char *k, unsigned bg, unsigned fg, Uint32 since) {
    float a; float s = stamp_anim(since, &a);
    circle(cx, cy, r * s, bg, a);
    text_center(cx, cy, k, (int)(r * 1.25f), fg, a, s);
}

static void ellipsize(const char *s, int size, float maxw, char *out, int n) {
    snprintf(out, n, "%s", s);
    if (text_w(out, size, 0) <= maxw) return;
    int len = (int)strlen(out);
    while (len > 0) {
        do { len--; } while (len > 0 && ((unsigned char)out[len] & 0xC0) == 0x80);
        out[len] = 0;
        char tmp[256]; snprintf(tmp, sizeof tmp, "%s…", out);
        if (text_w(tmp, size, 0) <= maxw) { snprintf(out, n, "%s", tmp); return; }
    }
}

static void bubble(void) {
    if (NOW >= S.msg_until) return;
    float w = text_w(S.msg, 8, 0) + 16, h = text_h(8) + 10;
    rect(S.msg_x, S.msg_y, w, h, INK, 1);
    text(S.msg_x + 8, S.msg_y + 5, S.msg, 8, WASHI, 1, 0);
}

/* ---------------- the dachshund ---------------- */
/* (ox, oy) is the dog's local origin; s = scale. Coordinates follow the mood-board SVG. */
static void dog(float ox, float oy, float s, float len, unsigned scarf, int hat, int sleep, int wag) {
#define X(v) (ox + (v) * s)
#define Y(v) (oy + ((v) + (sleep ? 5 : 0)) * s)
    float ex = 12 + len, hx = ex + 3;
    /* tail, wagging between two frames */
    float ang = (wag && (NOW / 150) % 2) ? -0.49f : 0;
    float tx[3] = { 14, 8, 4 }, ty[3] = { 10, 4, 6 };
    for (int i = 1; i < 3; i++) {
        float dx = tx[i] - 14, dy = ty[i] - 10;
        tx[i] = 14 + dx * cosf(ang) - dy * sinf(ang); ty[i] = 10 + dx * sinf(ang) + dy * cosf(ang);
    }
    qbez(X(tx[0]), Y(ty[0]), X(tx[1]), Y(ty[1]), X(tx[2]), Y(ty[2]), 2 * s, INK, 1);
    rrect(X(12), Y(8), len * s, 10 * s, 5 * s, INK, 1);
    if (!sleep) {
        rect(X(16), Y(17), 3 * s, 7 * s, INK, 1); rect(X(24), Y(17), 3 * s, 6 * s, INK, 1);
        rect(X(ex - 14), Y(17), 3 * s, 7 * s, INK, 1); rect(X(ex - 7), Y(17), 3 * s, 6 * s, INK, 1);
    }
    circle(X(hx), Y(8), 7 * s, INK, 1);
    ellipse(X(hx + 9), Y(11), 7 * s, 3.5f * s, INK, 1);
    ellipse(X(hx - 3), Y(11), 2.5f * s, 4.5f * s, EAR, 1);
    qbez(X(ex - 8), Y(6), X(ex - 2), Y(14), X(hx + 1), Y(6), 3 * s, scarf, 1);
    if (sleep) rect(X(hx), Y(6), 3 * s, 1 * s, WASHI, 1);
    else circle(X(hx + 2), Y(6), 1.2f * s, WASHI, 1);
    if (hat == 1) { ellipse(X(hx), Y(1.5f), 7.5f * s, 2.6f * s, TOM, 1); rect(X(hx - 0.5f), Y(-2), 1.6f * s, 2.4f * s, TOM, 1); }
    else if (hat == 2) {
        tri(X(hx - 7), Y(-2), X(hx - 2), Y(1.5f), X(hx - 7), Y(5), ROSE, 1);
        tri(X(hx + 3), Y(-2), X(hx - 2), Y(1.5f), X(hx + 3), Y(5), ROSE, 1);
        circle(X(hx - 2), Y(1.5f), 1.4f * s, TOM, 1);
    } else if (hat == 3) {
        ellipse(X(hx), Y(2), 11 * s, 2.2f * s, MUS, 1);
        rrect(X(hx - 5.5f), Y(-4), 11 * s, 6 * s, 2.5f * s, MUS, 1);
        rect(X(hx - 5.5f), Y(0), 11 * s, 1.6f * s, TOM, 1);
    }
    if (sleep) text(X(hx + 8), Y(-8), "z", (int)(7 * s + 1), GREY, 1, 0);
#undef X
#undef Y
}

static void batt_dog(void) {
    float len = roundf(30 + 54 * S.batt / 100.f);
    int sleep = S.batt < 15 && !S.chg;
    if (NOW < S.walk_until) { /* SELECT on home: the dog trots across */
        int step = (int)((3200 - (S.walk_until - NOW)) * 24 / 3200);
        float x = -140 + 640.f * step / 24;
        dog(x, 222, 1, 60, SCARVES[D.scarf], D.hat, 0, 1);
        return;
    }
    dog(14, 222, 1, len, SCARVES[D.scarf], D.hat, sleep, S.chg);
    char b[32]; snprintf(b, sizeof b, "%d%%%s", S.batt, S.chg ? " · charging" : sleep ? " · napping" : "");
    text(14 + len + 40, 229, b, 8, GREY, 1, 0);
}

/* ---------------- lantern panel ---------------- */
static const char *KAN[] = { "", "一", "二", "三", "四", "五", "六", "七", "八", "九", "十" };
static void kanji_num(int n, char *out) {
    out[0] = 0;
    if (n <= 10) { strcat(out, KAN[n]); return; }
    if (n >= 20) strcat(out, KAN[n / 10]);
    strcat(out, "十");
    if (n % 10) strcat(out, KAN[n % 10]);
}

static void lantern(void) {
    rect(300, 0, 180, 272, INK, 1);
    for (int i = 0; i < 9; i++) { /* December snow */
        float dur = 6000 + ((i * 7) % 5) * 1000, ph = fmodf((NOW + ((i * 13) % 7) * 1000) / dur, 1.f);
        rect(312 + i * 19, -10 + ph * 290, 2, 2, WASHI, 0.7f);
    }
    noren(300, 180, 0);
    float glow = 0.88f + 0.12f * (1 - cosf(NOW / 4000.f * 6.2831853f)) / 2;
    circle(390, 114, 58, TOM, glow);
    char d[64], m[16], dd[16]; kanji_num(S.clk.mon, m); kanji_num(S.clk.day, dd);
    snprintf(d, sizeof d, "%s月%s日", m, dd);
    float h = text_vert(382, 0, d, 16, WASHI, 0, 2.4f); /* measure */
    text_vert(382, 114 - h / 2, d, 16, WASHI, 1, 2.4f);
    char t[16]; snprintf(t, sizeof t, "%02d:%02d", S.clk.hour, S.clk.min);
    text(318, 272 - 30 - text_h(32), t, 32, WASHI, 1, 0);
    static const char *W[] = { "SUNDAY · 日曜日", "MONDAY · 月曜日", "TUESDAY · 火曜日", "WEDNESDAY · 水曜日", "THURSDAY · 木曜日", "FRIDAY · 金曜日", "SATURDAY · 土曜日" };
    text(318, 272 - 16 - text_h(8), W[S.clk.wday % 7], 8, MUS, 1, 1.6f);
}

/* ---------------- home ---------------- */
static int her_game_open(void) { return 1; }   /* line 06 is Toffee Underground, open from the start */
static void play_her_game(int shake_row) {
    if (!her_game_present()) { shake_at(shake_row); say("Toffee Underground isn't on the stick.", 150, 214, 2000); return; }
    sfx(SFX_OPEN); plat_launch(D.her_game, G_HOMEBREW);
    say("On the PSP the game starts here.", 150, 214, 2000);   /* only reached on the desktop build */
}

static void draw_home(void) {
    stripe();
    label("NO.01 · WINTER ISSUE");
    int h = S.clk.hour;
    const char *greet = h < 5 ? "Still up," : h < 12 ? "Good morning," : h < 17 ? "Good afternoon," : h < 22 ? "Good evening," : "Still up,";
    text(18, 30, greet, 16, INK, 1, 0);
    text(18, 50, D.name, 16, TOM, 1, 0);
    for (int i = 0; i < 6; i++) {
        const HomeItem *it = &HOME[i];
        int sel = i == S.home, lock = !it->name && !her_game_open();
        float y = 82 + i * 22, x = 18 + shake_dx(i);
        rect(x, y + 21, 262, 1, sel ? INK : LINE, 1);
        rect(x, y + 5, 4, 12, it->c, 1);
        text(x + 14, y + 11 - text_h(8) / 2.f, it->n, 8, sel && !lock ? (it->dark ? INK : it->c) : GREY, 1, 0);
        int size = sel ? 16 : 12;
        if (lock) {
            text(x + 36, y + 11 - text_h(12) / 2.f, "・・・", 12, GREY, 1, 3.6f);
            float w = text_w("coming soon", 8, 0);
            text(x + 262 - w - (sel ? 26 : 0), y + 11 - text_h(8) / 2.f, "coming soon", 8, GREY, 1, 0);
        } else {
            const char *nm = it->name ? it->name : "For you";
            text(x + 36, y + 11 - text_h(size) / 2.f, nm, size, sel ? (it->dark ? INK : it->c == LINE ? TOM : it->c) : INK, 1, 0);
        }
        if (sel) seal(x + 262 - 8, y + 11, 8, lock ? "？" : (it->name ? it->k : "愛"), lock ? GREY : (it->c == LINE ? TOM : it->c), it->dark ? INK : WASHI, NOW - S.sel_t);
    }
    batt_dog();
    hint("○ open · × back · START back room", SUB);
    lantern();
    bubble();
}

static void leave(const char *title, const char *sub) {
    snprintf(S.leaving_title, sizeof S.leaving_title, "%s", title);
    snprintf(S.leaving_sub, sizeof S.leaving_sub, "%s", sub);
    go(SC_LEAVING); S.leave_t = NOW;
}

static void update_home(const int *p) {
    if (p[B_UP] || p[B_DOWN]) { S.home = wrapi(S.home + (p[B_UP] ? -1 : 1), 6); S.sel_t = NOW; sfx(SFX_MOVE0 + S.home); }
    else if (p[B_O]) {
        const HomeItem *it = &HOME[S.home];
        if (!it->name) {
            if (her_game_open()) { sfx(SFX_OPEN); plat_launch(D.her_game, G_HOMEBREW); }
            else { shake_at(S.home); say("Not yet. A little longer.", 150, 214, 1800); }
        } else if (S.home == 5) play_her_game(S.home);
        else { sfx(SFX_OPEN); sfx(SFX_STAMP); go(it->to);
            if (it->to == SC_CLOSET) { S.scarf = D.scarf; S.hat = D.hat; S.crow = 0; S.saved_t = 0; } }
    } else if (p[B_SELECT] && NOW >= S.walk_until) { S.walk_until = NOW + 3200; sfx(SFX_YIP2); }
}

/* ---------------- games ---------------- */
static Game *LIST[MAX_GAMES]; static int NLIST;
static void refresh_list(void) { NLIST = games_in_tab(S.tab, LIST, MAX_GAMES); if (S.game >= NLIST) S.game = NLIST ? NLIST - 1 : 0; }
static int game_index(Game *g) { return (int)(g - D.games); }

static void meta(Game *g, char *out, int n) {
    if (g->locked) { snprintf(out, n, "made for you · not yet"); return; }
    const char *k = g->kind == G_PS1 ? "PlayStation classic" : g->kind == G_HOMEBREW ? "homebrew" : "PSP game";
    char pl[48];
    if (!g->played) snprintf(pl, sizeof pl, "new");
    else {
        int d = today_stamp() - g->played;
        if (d <= 0) snprintf(pl, sizeof pl, "played today");
        else if (d == 1) snprintf(pl, sizeof pl, "played yesterday");
        else if (d < 14) snprintf(pl, sizeof pl, "played %d days ago", d);
        else snprintf(pl, sizeof pl, "played %d weeks ago", d / 7);
    }
    snprintf(out, n, "%s · %s", k, pl);
}

static void draw_games(void) {
    stripe();
    label("NO.01 · GAMES");
    float x = 18;
    for (int i = 0; i < TAB_COUNT; i++) {
        float w = text(x, 30, TABS[i], 12, i == S.tab ? TOM : GREY, 1, 0);
        if (i == S.tab) rect(x, 30 + text_h(12), w, 1, TOM, 1);
        x += w + 12;
    }
    float lw = text_w("L ◀ ▶ R", 8, 0);
    text(280 - lw, 34, "L ◀ ▶ R", 8, GREY, 1, 0);

    int off = S.game - 3; if (off > NLIST - 8) off = NLIST - 8; if (off < 0) off = 0;
    for (int j = 0; j < 8 && off + j < NLIST; j++) {
        int i = off + j; Game *g = LIST[i]; int sel = i == S.game;
        float y = 52 + j * 22, rx = 18 + shake_dx(i);
        rect(rx, y + 21, 262, 1, sel ? INK : LINE, 1);
        if (g->locked) rect(rx, y + 5, 4, 12, LINE, 1); else if (sel) rect(rx, y + 5, 4, 12, TOM, 1);
        char num[8]; snprintf(num, sizeof num, "%02d", i + 1);
        text(rx + 14, y + 11 - text_h(8) / 2.f, num, 8, GREY, 1, 0);
        if (g->locked) text(rx + 36, y + 11 - text_h(12) / 2.f, "・・・", 12, GREY, 1, 3.6f);
        else { char t[128]; ellipsize(g->title, 12, 262 - 36 - 16, t, sizeof t);
            text(rx + 36, y + 11 - text_h(12) / 2.f, t, 12, sel ? TOM : INK, 1, 0); }
        if (g->fav) circle(rx + 262 - 6, y + 11, 4, ROSE, 1);
    }
    if (NLIST == 0) text(18, 60, "Nothing on this shelf yet.", 12, GREY, 1, 0);
    hint("○ play · △ keep close · × home", SUB);

    rect(300, 0, 180, 272, INK, 1);
    noren(300, 180, 0);
    if (NLIST) {
        Game *g = LIST[S.game];
        float cx = 318 + shake_dx(S.game);
        if (g->locked) {
            for (int i = 0; i < 144; i += 6) { rect(cx + i, 44, 3, 1, GREY, 1); rect(cx + i, 123, 3, 1, GREY, 1); }
            for (int i = 0; i < 80; i += 6) { rect(cx, 44 + i, 1, 3, GREY, 1); rect(cx + 143, 44 + i, 1, 3, GREY, 1); }
            text_center(cx + 72, 84, "？", 32, GREY, 1, 1);
        } else {
            game_icon(g);
            float a; float s = stamp_anim(NOW - S.sel_t, &a);
            float w = 144 * s, h = 80 * s, bx = cx + 72 - w / 2, by = 84 - h / 2;
            if (g->icon) blit(g->icon, bx, by, w, h, a);
            else {
                unsigned c = COVERS[game_index(g) % 5];
                rect(bx, by, w, h, c, a);
                if (c == INK) { rect(bx, by, w, 1, GREY, a); rect(bx, by + h - 1, w, 1, GREY, a); rect(bx, by, 1, h, GREY, a); rect(bx + w - 1, by, 1, h, GREY, a); }
                char ini[8]; int l = 1; while (g->title[l] && ((unsigned char)g->title[l] & 0xC0) == 0x80) l++;
                memcpy(ini, g->title, l); ini[l] = 0;
                text_center(bx + w / 2, by + h / 2, ini, 32, (c == MUS || c == ROSE) ? INK : WASHI, a, s);
            }
        }
        const char *lines[3]; char buf[256];
        int n = wrap(g->title, 12, 150, buf, sizeof buf, lines, 2);
        for (int i = 0; i < n; i++) text(318, 136 + i * 16, lines[i], 12, WASHI, 1, 0);
        char m[96]; meta(g, m, sizeof m);
        n = wrap(m, 8, 150, buf, sizeof buf, lines, 3);
        for (int i = 0; i < n; i++) text(318, 172 + i * 12, lines[i], 8, MUS, 1, 0.6f);
        if (g->fav) seal(456, 124, 11, "好", ROSE, INK, NOW - S.sel_t);
    }
    bubble();

    if (S.launching) { /* colour iris, stamp, then the PSP hands over to the game */
        Uint32 t = NOW - S.launch_t;
        int step = t >= 600 ? 6 : (int)(t * 6 / 600);
        unsigned c = S.launching->icon ? TOM : COVERS[game_index(S.launching) % 5];
        if (c == INK) c = TOM;
        circle(390, 100, 560.f * step / 6, c, 1);
        if (t >= 450) seal(240, 136, 24, "遊", INK, WASHI, t - 450);
        if (t >= 700) {
            char s[128]; snprintf(s, sizeof s, "STARTING %s", S.launching->title);
            for (char *q = s; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
            float w = text_w(s, 8, 1.6f), a = ink_in(t - 700, NULL);
            text(240 - w / 2, 172, s, 8, (c == MUS || c == ROSE) ? INK : WASHI, a, 1.6f);
        }
    }
}

static void update_games(const int *p) {
    if (S.launching) {
        if (NOW - S.launch_t >= 1900) {
            Game *g = S.launching;
            ui_games_tab = S.tab; ui_games_sel = S.game;
            data_mark_played(g);
            plat_launch(g->path, g->kind);     /* does not return on the PSP */
            S.launching = NULL; go(SC_INGAME);
            snprintf(S.leaving_title, sizeof S.leaving_title, "%s is running.", g->title);
        }
        return;
    }
    if (p[B_UP] || p[B_DOWN]) { S.game = wrapi(S.game + (p[B_UP] ? -1 : 1), NLIST); S.sel_t = NOW; sfx(SFX_MOVE0 + S.game % 8); }
    else if (p[B_L] || p[B_R] || p[B_LEFT] || p[B_RIGHT]) {
        S.tab = wrapi(S.tab + ((p[B_L] || p[B_LEFT]) ? -1 : 1), TAB_COUNT); S.game = 0; S.sel_t = NOW;
        refresh_list(); sfx(SFX_MOVE0 + S.tab + 2);
    }
    else if (p[B_TRI] && NLIST && !LIST[S.game]->locked) { LIST[S.game]->fav ^= 1; S.sel_t = NOW; sfx(SFX_STAMP); data_save(); }
    else if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); }
    else if (p[B_O] && NLIST) {
        Game *g = LIST[S.game];
        if (g->locked) { shake_at(S.game); say("This one is still being made.", 140, 150, 1800); }
        else { S.launching = g; S.launch_t = NOW; sfx(SFX_OPEN); }
    }
}

/* ---------------- photographs ---------------- */
static void photo_cover(Photo *p, float x, float y, float w, float h, int contain) {
    photo_load(p);
    if (!p->t) { /* a quiet stand-in scene when the file can't be shown */
        rect(x, y, w, h, LINE, 1); circle(x + w * .7f, y + h * .32f, h * .14f, WASHI, 1);
        SDL_Rect clip = { (int)(x + g_dx), (int)(y + g_dy), (int)w, (int)h }; SDL_RenderSetClipRect(R, &clip);
        ellipse(x + w * .25f, y + h * 1.02f, w * .45f, h * .4f, GREY, 1);
        SDL_RenderSetClipRect(R, NULL);
        return;
    }
    float sw = p->w, sh = p->h, r = w / h, pr = sw / sh;
    if (contain) {
        float dw = w, dh = h;
        if (pr > r) dh = w / pr; else dw = h * pr;
        blit(p->t, x + (w - dw) / 2, y + (h - dh) / 2, dw, dh, 1);
        return;
    }
    SDL_Rect src = { 0, 0, (int)sw, (int)sh };
    if (pr > r) { src.w = (int)(sh * r); src.x = (int)((sw - src.w) / 2); }
    else { src.h = (int)(sw / r); src.y = (int)((sh - src.h) / 2); }
    SDL_SetTextureAlphaMod(p->t, (Uint8)(g_alpha * 255));
    SDL_FRect d = { x + g_dx, y + g_dy, w, h };
    SDL_RenderCopyF(R, p->t, &src, &d);
}

static void draw_photos(void) {
    stripe();
    label("NO.03 · PHOTOGRAPHS · CONTACT SHEET");
    if (!D.nphotos) {
        text(18, 40, "No photographs yet.", 12, INK, 1, 0);
        text(18, 60, "They go in PSP/LANTERN/photos on the memory stick.", 8, GREY, 1, 0);
    } else {
        int selrow = S.photo / 4, first = selrow - 1; if (first < 0) first = 0;
        for (int i = first * 4; i < D.nphotos && i < first * 4 + 8; i++) {
            int col = i % 4, row = i / 4 - first, sel = i == S.photo;
            float x = 18 + col * 112, y = 34 + row * 78 - (sel ? 2 : 0);
            rect(x - 1, y - 1, 110, 70, sel ? TOM : LINE, 1);
            rect(x, y, 108, 68, sel ? TOM : WASHI, 1);
            photo_cover(&D.photos[i], x + 3, y + 3, 102, 62, 0);
        }
        text(18, 194, D.photos[S.photo].cap, 12, INK, 1, 0);
    }
    hint("○ look closer · × home", SUB);
}

static void draw_photo(void) {
    gfx_clear(INK);
    Photo *p = &D.photos[S.photo];
    rect(84, 22, 312, 212, WASHI, 1);
    photo_cover(p, 90, 28, 300, 180, 1);
    text(92, 22 + 212 - 6 - text_h(12), p->cap, 12, INK, 1, 0);
    char c[16]; snprintf(c, sizeof c, "%d / %d", S.photo + 1, D.nphotos);
    text(84 + 312 - 8 - text_w(c, 8, 0), 22 + 212 - 8 - text_h(8), c, 8, GREY, 1, 0);
    hint("◀ ▶ turn · × back to the sheet", LINE);
}

static void update_photos(const int *p) {
    int n = D.nphotos;
    if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); return; }
    if (!n) return;
    if (p[B_LEFT] || p[B_RIGHT]) { S.photo = wrapi(S.photo + (p[B_LEFT] ? -1 : 1), n); sfx(SFX_MOVE0 + S.photo % 8); }
    else if (p[B_UP] || p[B_DOWN]) { int v = S.photo + (p[B_UP] ? -4 : 4); if (v >= 0 && v < n) S.photo = v; else if (p[B_DOWN] && S.photo / 4 < (n - 1) / 4) S.photo = n - 1; sfx(SFX_MOVE0 + S.photo % 8); }
    else if (p[B_O]) { sfx(SFX_OPEN); go(SC_PHOTO); }
}
static void update_photo(const int *p) {
    if (p[B_LEFT] || p[B_RIGHT] || p[B_L] || p[B_R]) { S.photo = wrapi(S.photo + ((p[B_LEFT] || p[B_L]) ? -1 : 1), D.nphotos); sfx(SFX_MOVE0 + S.photo % 8); S.enter = NOW; }
    else if (p[B_X]) { sfx(SFX_BACK); go(SC_PHOTOS); }
}

/* ---------------- cutscenes: the ones she has seen in Toffee Underground, played again by the game ---------------- */
static void film(float x, float y, int sel) {   /* a little strip of film */
    rect(x, y, 22, 15, INK, 1);
    rect(x + 4, y + 3, 14, 9, sel ? TEAL : GREY, 1);
    for (int i = 0; i < 4; i++) { rect(x + 1 + i * 5.5f, y + 1, 2, 1, WASHI, 1); rect(x + 1 + i * 5.5f, y + 13, 2, 1, WASHI, 1); }
}
static void draw_cuts(void) {
    stripe();
    label("NO.02 · CUTSCENES");
    rect(350, 40, 100, 140, TEAL, 0.9f);
    text_vert(392, 56, "映画", 16, INK, 1, 3.2f);
    char cnt[48]; snprintf(cnt, sizeof cnt, "%d of %d found", D.ncuts, D.cuts_total);
    float cw = text_w(cnt, 8, 0.8f); text(400 - cw / 2, 188, cnt, 8, INK, 1, 0.8f);
    if (D.ncuts < D.cuts_total) { char more[48]; snprintf(more, sizeof more, "%d more in the game", D.cuts_total - D.ncuts);
        float mw = text_w(more, 8, 0.8f); text(400 - mw / 2, 202, more, 8, GREY, 1, 0.8f); }
    if (!D.ncuts) {
        text(18, 40, "No cutscenes yet.", 12, INK, 1, 0);
        text(18, 60, "Play Toffee Underground to find them.", 8, GREY, 1, 0);
        text(18, 74, "Line 06 on the contents page.", 8, GREY, 1, 0);
        hint("× home", SUB); bubble(); return;
    }
    int off = S.cut - 5; if (off < 0) off = 0;
    for (int j = 0; j < 6 && off + j < D.ncuts; j++) {
        int i = off + j; Cut *c = &D.cuts[i]; int sel = i == S.cut;
        float y = 32 + j * 34, x = 18 + shake_dx(i);
        rect(x, y + 33, 300, 1, sel ? INK : LINE, 1);
        film(x, y + 9, sel);
        char t[96]; ellipsize(c->title, 12, 260, t, sizeof t);
        text(x + 32, y + 4, t, 12, sel ? TEAL : INK, 1, 0);
        text(x + 32, y + 20, "Toffee Underground", 8, GREY, 1, 0);
    }
    hint("○ play · × home", SUB);
    bubble();
}
static void update_cuts(const int *p) {
    if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); return; }
    if (!D.ncuts) return;
    if (p[B_UP] || p[B_DOWN]) { S.cut = wrapi(S.cut + (p[B_UP] ? -1 : 1), D.ncuts); sfx(SFX_MOVE0 + S.cut % 8); }
    else if (p[B_O]) {
        if (!her_game_present()) { shake_at(S.cut); say("Toffee Underground isn't on the stick.", 150, 58 + (S.cut < 5 ? S.cut : 5) * 34, 2000); return; }
        sfx(SFX_OPEN); data_play_cut(S.cut); plat_launch(D.her_game, G_HOMEBREW);
        say("On the PSP the game plays it, then comes back here.", 150, 58 + (S.cut < 5 ? S.cut : 5) * 34, 2400);   /* desktop only */
    }
}

/* ---------------- letters ---------------- */
static const char *MONTHS[] = { "", "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static void stamp_to_date(int st, int *y, int *m, int *d) { /* inverse of day_stamp */
    st += 719468; int era = (st >= 0 ? st : st - 146096) / 146097; unsigned doe = (unsigned)(st - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; int yy = (int)yoe + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); unsigned mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1); *m = (int)(mp < 10 ? mp + 3 : mp - 9); *y = yy + (*m <= 2);
}
static int letter_locked(Letter *l) { return l->opens && today_stamp() < l->opens; }

static void envelope(float x, float y, int sel, int locked) {
    rect(x, y, 22, 15, INK, 1);
    rect(x + 1, y + 1, 20, 13, sel ? WASHI : 0xebe4d6, 1);
    thickline(x + 1, y + 1, x + 11, y + 8, 1, INK, 1);
    thickline(x + 21, y + 1, x + 11, y + 8, 1, INK, 1);
    circle(x + 11, y + 8, 3, locked ? GREY : ROSE, 1);
}

static void draw_letters(void) {
    stripe();
    label("NO.04 · LETTERS");
    rect(350, 40, 100, 140, ROSE, 0.9f);
    text_vert(392, 56, "手紙", 16, INK, 1, 3.2f);
    if (!D.nletters) {
        text(18, 40, "No letters yet.", 12, INK, 1, 0);
        text(18, 60, "They go in PSP/LANTERN/letters.", 8, GREY, 1, 0);
    }
    int off = S.letter - 5; if (off < 0) off = 0;
    for (int j = 0; j < 6 && off + j < D.nletters; j++) {
        int i = off + j; Letter *l = &D.letters[i]; int sel = i == S.letter;
        float y = 32 + j * 34, x = 18 + shake_dx(i);
        rect(x, y + 33, 300, 1, sel ? INK : LINE, 1);
        envelope(x, y + 9, sel, letter_locked(l));
        char t[128]; ellipsize(l->title, 12, 260, t, sizeof t);
        text(x + 32, y + 4, t, 12, sel ? TOM : INK, 1, 0);
        text(x + 32, y + 20, l->note[0] ? l->note : (letter_locked(l) ? "sealed" : "read anytime"), 8, GREY, 1, 0);
    }
    hint("○ open · × home", SUB);
    bubble();
}

static void draw_letter(void) {
    gfx_clear(INK);
    Letter *l = &D.letters[S.letter];
    Uint32 t = NOW - S.enter;
    int step = t >= 350 ? 5 : (int)(t * 5 / 350);
    float save = g_dy; g_dy += 254 * (1 - step / 5.f);
    rect(70, 18, 340, 236, WASHI, 1);
    char note[80]; snprintf(note, sizeof note, "%s", l->note[0] ? l->note : "a letter");
    for (char *q = note; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    text(92, 36, note, 8, GREY, 1, 1.6f);
    text(92, 50, l->title, 16, TOM, 1, 0);
    letter_body(l);
    static char buf[8192]; const char *lines[200];
    int n = l->body ? wrap(l->body, 12, 296, buf, sizeof buf, lines, 200) : 0;
    int vis = 8;
    if (S.letter_scroll > n - vis) S.letter_scroll = n - vis > 0 ? n - vis : 0;
    for (int i = 0; i < vis && S.letter_scroll + i < n; i++) text(92, 76 + i * 19, lines[S.letter_scroll + i], 12, INK, 1, 0);
    if (t >= 350) seal(70 + 340 - 20 - 13, 18 + 236 - 18 - 13, 13, "愛", ROSE, INK, t - 350);
    g_dy = save;
    hint(n > vis ? "▲▼ read on · × fold it back" : "× fold it back", LINE);
}

static void update_letters(const int *p) {
    if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); return; }
    if (!D.nletters) return;
    if (p[B_UP] || p[B_DOWN]) { S.letter = wrapi(S.letter + (p[B_UP] ? -1 : 1), D.nletters); sfx(SFX_MOVE0 + S.letter % 8); }
    else if (p[B_O]) {
        Letter *l = &D.letters[S.letter];
        if (letter_locked(l)) {
            int y, m, d; stamp_to_date(l->opens, &y, &m, &d);
            char s[64]; snprintf(s, sizeof s, "Sealed until %d %s.", d, MONTHS[m]);
            shake_at(S.letter); say(s, 150, 58 + (S.letter < 5 ? S.letter : 5) * 34, 1800);
        } else { sfx(SFX_OPEN); S.letter_scroll = 0; go(SC_LETTER); }
    }
}
static void update_letter(const int *p) {
    if (p[B_X]) { sfx(SFX_BACK); go(SC_LETTERS); }
    else if (p[B_DOWN]) S.letter_scroll++;
    else if (p[B_UP] && S.letter_scroll > 0) S.letter_scroll--;
}

/* ---------------- closet ---------------- */
static void draw_closet(void) {
    stripe();
    label("NO.05 · CLOSET · TODAY'S LOOK");
    dog(30, 52 + 8 * 2.6f, 2.6f, 58, SCARVES[S.scarf], S.hat, 0, 1);
    float x = 286, y = 40;
    for (int r = 0; r < 2; r++) {
        float ry = y + r * 26;
        rect(x, ry + 25, 176, 1, S.crow == r ? INK : LINE, 1);
        if (S.crow == r) rect(x, ry + 7, 4, 12, TOM, 1);
        text(x + 12, ry + 13 - text_h(12) / 2.f, r ? "Hat" : "Scarf", 12, INK, 1, 0);
        if (r == 0) for (int i = 0; i < 5; i++) {
            float sx = x + 64 + i * 18, sy = ry + 7;
            if (i == S.scarf) rect(sx - 3, sy - 3, 18, 18, INK, 1); else rect(sx - 1, sy - 1, 14, 14, LINE, 1);
            if (i == S.scarf) rect(sx - 1, sy - 1, 14, 14, WASHI, 1);
            rect(sx, sy, 12, 12, SCARVES[i], 1);
        } else { char h[48]; snprintf(h, sizeof h, "◀ %s ▶", HATS[S.hat]); text(x + 64, ry + 13 - text_h(12) / 2.f, h, 12, TOM, 1, 0); }
    }
    const char *lines[4]; char buf[256];
    int n = wrap("The look you save is what the little battery dog wears on the home page.", 8, 170, buf, sizeof buf, lines, 4);
    for (int i = 0; i < n; i++) text(290, 110 + i * 13, lines[i], 8, GREY, 1, 0);
    if (S.saved_t) { seal(420, 170, 20, "衣", TOM, WASHI, NOW - S.saved_t); text(290, 164, "Saved.", 8, TOM, ink_in(NOW - S.saved_t, NULL), 0); }
    hint("◀ ▶ change · ○ wear it · × home", SUB);
}
static void update_closet(const int *p) {
    if (p[B_UP] || p[B_DOWN]) { S.crow ^= 1; sfx(SFX_MOVE0 + S.crow); }
    else if (p[B_LEFT] || p[B_RIGHT]) {
        int d = p[B_LEFT] ? -1 : 1;
        if (S.crow == 0) S.scarf = wrapi(S.scarf + d, 5); else S.hat = wrapi(S.hat + d, 4);
        S.saved_t = 0; sfx(SFX_MOVE0 + (S.scarf + S.hat) % 8);
    } else if (p[B_O]) { D.scarf = S.scarf; D.hat = S.hat; data_save(); S.saved_t = NOW; sfx(SFX_STAMP); sfx(SFX_YIP); }
    else if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); }
}

/* ---------------- back room (START) ---------------- */
static void draw_back(void) {
    rect(0, 0, SCR_W, SCR_H, INK, 0.5f);
    Uint32 t = NOW - S.back_t; int step = t >= 280 ? 4 : (int)(t * 4 / 280);
    float save = g_dx; g_dx += 212 * (1 - step / 4.f);
    float x = 268;
    rect(x, 0, 212, 272, INK, 1);
    noren(x, 212, 0);
    if (S.back == 2) {
        float a = ink_in(t, NULL);
        text(x + 18, 44, "Made by Danny", 12, WASHI, a, 0);
        float w = text(x + 18, 62, "for ", 12, WASHI, a, 0);
        w += text(x + 18 + w, 62, D.name, 12, TOM, a, 0);
        text(x + 18 + w, 62, ".", 12, WASHI, a, 0);
        const char *lines[6]; char buf[300];
        int n = wrap("Winter 2026. Lantern Market, issue no.01. Everything here was drawn for you.", 8, 176, buf, sizeof buf, lines, 6);
        for (int i = 0; i < n; i++) text(x + 18, 96 + i * 13, lines[i], 8, LINE, a, 0.6f);
        seal(x + 150 + 17, 200 + 17, 17, "灯", TOM, WASHI, t);
        text(x + 18, 272 - 8 - text_h(8), "× back", 8, LINE, 1, 0);
    } else {
        static const char *it[3][2] = { {"Classic menu", "Wi-Fi, settings, the PSP music player"}, {"Sleep", "the lantern dims"}, {"About this PSP", ""} };
        text(x + 18, 40, "Back room", 16, WASHI, 1, 0);
        float y = 66;
        for (int i = 0; i < 3; i++) {
            float h = 5 + text_h(12) + (it[i][1][0] ? text_h(8) : 0) + 5;
            text(x + 18, y + 5, it[i][0], 12, i == S.back_i ? MUS : WASHI, 1, 0);
            if (it[i][1][0]) text(x + 18, y + 5 + text_h(12), it[i][1], 8, GREY, 1, 0);
            rect(x + 18, y + h - 1, 176, 1, i == S.back_i ? WASHI : EAR, 1);
            y += h;
        }
        text(x + 18, 272 - 8 - text_h(8), "○ go · × or START close", 8, LINE, 1, 0);
    }
    g_dx = save;
}
static void update_back(const int *p) {
    if (S.back == 2) { if (p[B_X]) { S.back = 1; S.back_t = NOW - 280; sfx(SFX_BACK); } return; }
    if (p[B_START] || p[B_X]) { S.back = 0; sfx(SFX_BACK); }
    else if (p[B_UP] || p[B_DOWN]) { S.back_i = wrapi(S.back_i + (p[B_UP] ? -1 : 1), 3); sfx(SFX_MOVE0 + 4 + S.back_i); }
    else if (p[B_O]) {
        sfx(SFX_OPEN);
        if (S.back_i == 0) leave("The classic PSP menu", "Wi-Fi, system settings and the built-in music player live here.");
        else if (S.back_i == 1) { S.back = 0; plat_sleep(); }
        else { S.back = 2; S.back_t = NOW; }
    }
}

/* ---------------- boot, leaving, desktop placeholder ---------------- */
static void draw_boot(void) {
    Uint32 t = NOW - S.enter;
    gfx_clear(INK);
    if (t > 900) { int step = t >= 1400 ? 4 : (int)((t - 900) * 4 / 500); float s = g_dy; g_dy -= 30 * (1 - step / 4.f); noren(0, 480, 0); g_dy = s; }
    if (t > 200) circle(240, 120, 50, TOM, clamp01((t - 200) / 800.f));
    if (t > 1400) seal(240, 120, 20, "灯", WASHI, INK, t - 1400);
    if (t > 1900) {
        char s[64]; snprintf(s, sizeof s, "for %s", D.name);
        float dy, a = ink_in(t - 1900, &dy), w = text_w(s, 12, 2.4f);
        text(240 - w / 2, 184 + dy, s, 12, WASHI, a, 2.4f);
    }
    if (t > 2200) { float a = clamp01((t - 2200) / 400.f); rect(190, 214, 60, 3, TOM, a); rect(250, 214, 20, 3, MUS, a); rect(270, 214, 20, 3, TEAL, a); }
}

static void draw_center_note(const char *title, const char *sub, int glow) {
    gfx_clear(0x000000);
    if (glow) circle(240, 110, 5, TOM, 0.88f + 0.12f * (1 - cosf(NOW / 4000.f * 6.2831853f)) / 2);
    float w = text_w(title, 12, 0);
    text(240 - w / 2, 118, title, 12, WASHI, 1, 0);
    const char *lines[4]; char buf[300];
    int n = wrap(sub, 8, 340, buf, sizeof buf, lines, 4);
    for (int i = 0; i < n; i++) { float lw = text_w(lines[i], 8, 0.8f); text(240 - lw / 2, 140 + i * 13, lines[i], 8, GREY, 1, 0.8f); }
}

/* ---------------- main entry points ---------------- */
void ui_init(Uint32 now) {
    NOW = now;
    memset(&S, 0, sizeof S);
    S.shake = -1;
    if (D.resume && D.resume_tab == -2) { /* back from replaying a cutscene */
        S.cut = D.resume_idx >= 0 && D.resume_idx < D.ncuts ? D.resume_idx : 0; S.home = 1;
        go(SC_CUTS);
    } else if (D.resume) { /* back from a game: skip the boot and land on the shelf */
        S.tab = D.resume_tab >= 0 && D.resume_tab < TAB_COUNT ? D.resume_tab : 0;
        refresh_list();
        S.game = D.resume_idx >= 0 && D.resume_idx < NLIST ? D.resume_idx : 0;
        go(SC_GAMES);
    } else { go(SC_BOOT); sfx(SFX_BOOT); }
    refresh_list();
}

void ui_update(const int *p, Uint32 now) {
    NOW = now;
    S.batt = plat_battery(&S.chg);
    plat_clock(&S.clk);
    if (S.sc == SC_BOOT) {
        int any = 0; for (int i = 0; i < B_COUNT; i++) any |= p[i];
        if (any || now - S.enter > 3300) go(SC_HOME);
        return;
    }
    if (S.sc == SC_LEAVING) {
        if (now - S.leave_t > 1200 && plat_is_psp()) plat_exit_xmb();
        if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); }
        return;
    }
    if (S.sc == SC_INGAME) { if (p[B_X]) { sfx(SFX_BACK); go(SC_GAMES); } return; }
    if (S.launching) { update_games(p); return; }
    if (S.back) { update_back(p); return; }
    if (p[B_START] && S.sc != SC_PHOTO && S.sc != SC_LETTER) { S.back = 1; S.back_i = 0; S.back_t = now; sfx(SFX_OPEN); return; }
    switch (S.sc) {
    case SC_HOME: update_home(p); break;
    case SC_GAMES: update_games(p); break;
    case SC_CUTS: update_cuts(p); break;
    case SC_PHOTOS: update_photos(p); break;
    case SC_PHOTO: update_photo(p); break;
    case SC_LETTERS: update_letters(p); break;
    case SC_LETTER: update_letter(p); break;
    case SC_CLOSET: update_closet(p); break;
    default: break;
    }
}

void ui_draw(Uint32 now) {
    NOW = now;
    gfx_clear(WASHI);
    float dy; g_alpha = ink_in(now - S.enter, &dy); g_dy = dy; g_dx = 0;
    switch (S.sc) {
    case SC_BOOT: g_alpha = 1; g_dy = 0; draw_boot(); break;
    case SC_HOME: draw_home(); break;
    case SC_GAMES: draw_games(); break;
    case SC_CUTS: draw_cuts(); break;
    case SC_PHOTOS: draw_photos(); break;
    case SC_PHOTO: gfx_clear(INK); draw_photo(); break;
    case SC_LETTERS: draw_letters(); break;
    case SC_LETTER: g_alpha = 1; g_dy = 0; draw_letter(); break;
    case SC_CLOSET: draw_closet(); break;
    case SC_LEAVING: gfx_clear(0); draw_center_note(S.leaving_title, plat_is_psp() ? "One moment." : S.leaving_sub, 0); break;
    case SC_INGAME: gfx_clear(0); draw_center_note(S.leaving_title, "On the PSP the game takes over here. Quitting it from HOME lands her back on this shelf. Press × to come back.", 0); break;
    }
    g_alpha = 1; g_dy = 0;
    if (S.back) draw_back();
}
