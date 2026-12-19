/* dev.c: the developer menu, for playtesting. Only in dev builds (DEV=1, the default in both Makefiles).
   Build with DEV=0 for the copy Anna gets: the menu, its hint on the title screen and Select all disappear.
   Open it with SELECT on the title screen, in the flat, or in the pause menu. */
#include <stdio.h>
#include <string.h>
#include "ug.h"

int dev_god, dev_oil, dev_speed;                                                       /* can't get hurt; lamp never runs out */

#if UG_DEV
enum { D_PRESET, D_CIGS, D_MOVES, D_TOOLS, D_PERMITS, D_SKATE, D_GOD, D_OIL, D_SPEED, D_MUTE, D_GO, D_SAVE, D_LOAD, D_CLOSE, D_COUNT };
static int row, preset, go, slot = 1; static float msg_t; static char msg[48];
#define N_PRESET 17
#define N_GO 32
static const char *presets[N_PRESET] = { "Brand new (wipe)", "Met Lupe", "Ready for Momo", "Cellar cleared", "Met Greg", "Ready for Foreman", "Pipes cleared", "Met Mercedes", "Ready for Inspector", "Metro cleared", "Met Sammy", "Ready for Ataman", "Ice cleared", "Met Anna", "Ready for Chairman", "Game finished", "Everything found" };
static const char *gos[N_GO] = { "The flat", "Cellar floor 1", "Cellar floor 2", "Cellar floor 3", "Momo", "Pipes floor 1", "Pipes floor 2", "Pipes floor 3", "The Foreman", "Metro floor 1", "Metro floor 2", "Metro floor 3", "The Chief Inspector", "Ice floor 1", "Ice floor 2", "Ice floor 3", "The Ice Ataman", "Garden floor 1", "Garden floor 2", "Garden floor 3", "The Chairman", "Window smoke", "Drain slide", "Handcar ride", "Ice slide", "The dive", "The ending", "Momo's entrance", "Foreman's entrance", "Chief's entrance", "Ataman's entrance", "Chairman's entrance" };
static const int tool_bits[5] = { UP_LAMP1, UP_SHOVEL1, UP_BOOTS, UP_LAMP2, UP_SHOVEL2 };       /* the order the row hands them out in */
static int tool_count(void) { int n = 0; for (int i = 0; i < 5; i++) if (sv.upgrades & tool_bits[i]) n++; return n; }
static const int move_bits[4] = { UP_COMBO, UP_POUNCE, UP_DODGE, UP_CHARGE }, permit_bits[4] = { UP_PERMIT, UP_WAIVER, UP_PASS, UP_NIGHT }, skate_bits[4] = { UP_ICEDASH, UP_JUMP, UP_SPIN, UP_KICK };
static int bit_count(const int *b, int n) { int c = 0; for (int i = 0; i < n; i++) if (sv.upgrades & b[i]) c++; return c; }
static void bit_set(const int *b, int n, int want) { if (want < 0) want = 0; if (want > n) want = n; for (int i = 0; i < n; i++) { sv.upgrades &= ~b[i]; if (i < want) sv.upgrades |= b[i]; } save_write(); sfx(S_UI); }

static void say_dev(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_t = 2.0f; }
static void apply_preset(int p) {
    memset(&sv, 0, sizeof sv);
    if (p >= 1) { sv.intro_seen = 1; sv.lupe = 1; sv.runs = 1; sv.best_floor = 2; sv.cigs = 30; }
    if (p >= 2) { sv.lupe = 4; sv.upgrades = UP_COMBO | UP_POUNCE | UP_DODGE | UP_CHARGE; sv.cigs = 120; sv.runs = 8; sv.best_floor = 3;
                  sv.lost_found = sv.lost_returned = (1 << LOST_WHISTLE) | (1 << LOST_PHOTO) | (1 << LOST_STUDBOOK); sv.kills = 90; sv.best_kills = 18; }
    if (p >= 3) { sv.momo_dead = 1; sv.ribbon_given = 1; sv.best_floor = 4; sv.lost_found = sv.lost_returned = (1 << LOST_LIGHTER) - 1; }
    if (p >= 4) { sv.greg = 1; sv.best_floor = 6; sv.runs = 12; sv.cigs = 90; }
    if (p >= 5) { sv.greg = 4; sv.best_floor = 7; sv.runs = 18; sv.cigs = 150; sv.upgrades |= UP_LAMP1 | UP_SHOVEL1 | UP_BOOTS;
                  sv.lost_found = sv.lost_returned = (1 << LOST_LIGHTER) - 1 + (1 << LOST_LIGHTER) + (1 << LOST_THERMOS) + (1 << LOST_GLASSES); sv.kills = 210; sv.best_kills = 26; }
    if (p >= 6) { sv.foreman_dead = 1; sv.greg_thanks = 1; sv.best_floor = 8; sv.upgrades |= UP_LAMP2 | UP_SHOVEL2; sv.lost_found = sv.lost_returned = (1 << LOST_GREENCARD) - 1; }
    if (p >= 7) { sv.merc = 1; sv.best_floor = 10; sv.runs = 24; sv.cigs = 120; }
    if (p >= 8) { sv.merc = 4; sv.best_floor = 11; sv.runs = 30; sv.cigs = 180; sv.upgrades |= UP_PERMIT | UP_WAIVER; sv.lost_found = sv.lost_returned = (1 << LOST_GREENCARD) - 1 + (1 << LOST_NOTARY) + (1 << LOST_PEN) + (1 << LOST_HEEL); sv.kills = 340; sv.best_kills = 31; }
    if (p >= 9) { sv.chief_dead = 1; sv.merc_thanks = 1; sv.best_floor = 12; sv.upgrades |= UP_PASS | UP_NIGHT; sv.lost_found = sv.lost_returned = (1 << LOST_BRACELET) - 1; }
    if (p >= 10) { sv.sammy = 1; sv.best_floor = 14; sv.runs = 36; sv.cigs = 120; }
    if (p >= 11) { sv.sammy = 4; sv.best_floor = 15; sv.runs = 42; sv.cigs = 200; sv.upgrades |= UP_ICEDASH | UP_JUMP; sv.lost_found = sv.lost_returned = (1 << LOST_BRACELET) - 1 + (1 << LOST_EARBUD) + (1 << LOST_GUARDS) + (1 << LOST_MEDAL); sv.kills = 480; sv.best_kills = 36; }
    if (p >= 12) { sv.ataman_dead = 1; sv.sammy_thanks = 1; sv.best_floor = 16; sv.upgrades |= UP_SPIN | UP_KICK; sv.lost_found = sv.lost_returned = (1 << LOST_CHAPMAN) - 1; }
    if (p >= 13) { sv.anna = 1; sv.card_given = 1; sv.best_floor = 18; sv.runs = 48; sv.cigs = 120; }
    if (p >= 14) { sv.anna = 4; sv.best_floor = 19; sv.runs = 54; sv.cigs = 200; sv.lost_found |= 1 << LOST_DUCK; sv.kills = 640; sv.best_kills = 41; }
    if (p >= 15) { sv.chair_dead = 1; sv.ending_seen = 1; sv.anna_thanks = 1; sv.best_floor = 20; sv.lost_found = sv.lost_returned = (1 << LOST_COUNT) - 1; sv.upgrades |= UP_ROSE;
                   sv.best_time[0] = 212; sv.best_time[1] = 388; sv.best_time[2] = 561; sv.best_time[3] = 745; sv.best_time[4] = 1004; }
    if (p >= 16) { sv.smoke_egg = 1; sv.cigs = 999; sv.upgrades |= UP_TEAL | UP_GOLD; }
    save_write();
}
static void slot_path(char *b, int n) { snprintf(b, 64, "save_dev%d.txt", n); }      /* next to save.txt */
static int copy_file(const char *from, const char *to) {
    FILE *a = fopen(from, "rb"); if (!a) return 0; FILE *b = fopen(to, "wb"); if (!b) { fclose(a); return 0; }
    char buf[512]; size_t n; while ((n = fread(buf, 1, sizeof buf, a)) > 0) fwrite(buf, 1, n, b);
    fclose(a); fclose(b); return 1;
}
void dev_open(void) { row = 0; msg_t = 0; sfx(S_UI); }
int dev_update(float dt) {                                                  /* returns 0 when the menu closes */
    if (msg_t > 0) msg_t -= dt;
    if (in.pressed & B_UP) { row = (row + D_COUNT - 1) % D_COUNT; sfx(S_UI); }
    if (in.pressed & B_DOWN) { row = (row + 1) % D_COUNT; sfx(S_UI); }
    int lr = (in.pressed & B_RIGHT) ? 1 : (in.pressed & B_LEFT) ? -1 : 0;
    if ((in.held & B_R) && (in.held & (B_LEFT | B_RIGHT))) lr = (in.held & B_RIGHT) ? 1 : -1;     /* hold R to scroll fast */
    int ok = in.pressed & B_CIRCLE;
    if (in.pressed & (B_CROSS | B_SELECT)) { sfx(S_UI); return 0; }
    switch (row) {
    case D_PRESET: if (lr && (in.pressed & (B_LEFT | B_RIGHT))) { preset = (preset + N_PRESET + lr) % N_PRESET; sfx(S_UI); }
                   if (ok) { apply_preset(preset); sfx(S_BUY); say_dev("Progress set and saved."); } break;
    case D_CIGS: if (lr) { sv.cigs += lr * 10; if (sv.cigs < 0) sv.cigs = 0; if (sv.cigs > 9990) sv.cigs = 9990; save_write(); } break;
    case D_MOVES: if (in.pressed & (B_LEFT | B_RIGHT)) bit_set(move_bits, 4, bit_count(move_bits, 4) + lr); break;
    case D_SKATE: if (in.pressed & (B_LEFT | B_RIGHT)) bit_set(skate_bits, 4, bit_count(skate_bits, 4) + lr); break;
    case D_PERMITS: if (in.pressed & (B_LEFT | B_RIGHT)) { bit_set(permit_bits, 4, bit_count(permit_bits, 4) + lr); sv.night_on = (sv.upgrades & UP_NIGHT) != 0; save_write(); } break;
    case D_TOOLS: if (in.pressed & (B_LEFT | B_RIGHT)) { int n = tool_count() + lr; if (n < 0) n = 0; if (n > 5) n = 5;
            sv.upgrades &= ~(UP_LAMP1 | UP_LAMP2 | UP_SHOVEL1 | UP_SHOVEL2 | UP_BOOTS); for (int i = 0; i < n; i++) sv.upgrades |= tool_bits[i]; save_write(); sfx(S_UI); } break;
    case D_GOD: if (ok || (in.pressed & (B_LEFT | B_RIGHT))) { dev_god ^= 1; sfx(S_UI); } break;
    case D_OIL: if (ok || (in.pressed & (B_LEFT | B_RIGHT))) { dev_oil ^= 1; sfx(S_UI); } break;
    case D_SPEED: if (ok || (in.pressed & (B_LEFT | B_RIGHT))) { dev_speed ^= 1; sfx(S_UI); } break;
    case D_MUTE: if (ok || (in.pressed & (B_LEFT | B_RIGHT))) { dev_mute ^= 1; music_refresh(); sfx(S_UI); } break;
    case D_GO: if (in.pressed & (B_LEFT | B_RIGHT)) { go = (go + N_GO + lr) % N_GO; sfx(S_UI); } if (ok) { sfx(S_HATCH); game_dev_go(go >= 27 ? go + 1 : go); return 0; } break;
    case D_SAVE: case D_LOAD: { char p[64];
        if (in.pressed & (B_LEFT | B_RIGHT)) { slot = (slot + 2 + lr) % 3 + 1; sfx(S_UI); }
        if (ok) { slot_path(p, slot); save_write();
            if (row == D_SAVE) { if (copy_file(plat_save_path(), p)) { sfx(S_BUY); snprintf(msg, sizeof msg, "Saved to slot %d.", slot); msg_t = 2; } else say_dev("Could not write the slot."); }
            else if (copy_file(p, plat_save_path())) { save_load(); sfx(S_BUY); snprintf(msg, sizeof msg, "Loaded slot %d.", slot); msg_t = 2; }
            else say_dev("That slot is empty."); }
        break; }
    case D_CLOSE: if (ok) { sfx(S_UI); return 0; } break;
    }
    return 1;
}
void dev_draw(void) {
    char b[64]; float x = 60, y = 4, w = 360;
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,140));
    ui_frame(x, y, w, 264, C_WASHI, C_SUMI); ui_rect(x, y, w, 20, C_TEAL); ui_text(x + 8, y + 2, "DEVELOPER", C_WASHI);
    ui_text(x + w - 8 - ui_text_w("not in Anna's copy"), y + 2, "not in Anna's copy", C_WASHI);
    for (int i = 0; i < D_COUNT; i++) { float ry = y + 22 + i * 15; unsigned tc = i == row ? C_WASHI : C_SUMI; const char *l = "", *v = "";
        switch (i) {
        case D_PRESET: l = "Progress"; v = presets[preset]; break;
        case D_CIGS: l = "Cigarettes"; snprintf(b, sizeof b, "%d", sv.cigs); v = b; break;
        case D_MOVES: { static const char *mn[5] = { "none", "combo", "combo, pounce", "combo, pounce, roll", "all four" }; l = "Lupe's moves"; v = mn[bit_count(move_bits, 4)]; break; }
        case D_SKATE: { static const char *kn[5] = { "none", "ice dash", "+ jump", "+ spin", "all four" }; l = "Sammy's moves"; v = kn[bit_count(skate_bits, 4)]; break; }
        case D_PERMITS: { static const char *pn[5] = { "none", "dog permit", "+ fine waiver", "+ transit pass", "all four" }; l = "Mercedes' permits"; v = pn[bit_count(permit_bits, 4)]; break; }
        case D_TOOLS: { static const char *tn[6] = { "none", "lamp", "lamp, shovel", "lamp, shovel, boots", "+ brass lamp", "all five" }; l = "Greg's tools"; v = tn[tool_count()]; break; }
        case D_GOD: l = "Can't get hurt"; v = dev_god ? "on" : "off"; break;
        case D_OIL: l = "Lamp never runs out"; v = dev_oil ? "on" : "off"; break;
        case D_SPEED: l = "Show speed (fps, triangles)"; v = dev_speed ? "on" : "off"; break;
        case D_MUTE: l = "Music"; v = dev_mute ? "off" : "on"; break;
        case D_GO: l = "Go to"; v = gos[go]; break;
        case D_SAVE: l = "Save progress to slot"; snprintf(b, sizeof b, "%d", slot); v = b; break;
        case D_LOAD: l = "Load progress from slot"; snprintf(b, sizeof b, "%d", slot); v = b; break;
        case D_CLOSE: l = "Close"; break; }
        if (i == row) ui_rect(x + 4, ry, w - 8, 15, C_TOMATO);
        ui_text_s(x + 10, ry, l, tc, 1);
        if (*v) { char t[64]; snprintf(t, sizeof t, i == row ? "< %s >" : "%s", v); ui_text_s(x + w - 10 - ui_text_w(t), ry, t, tc, 1); }
    }
    ui_text_s(x + 10, y + 247, msg_t > 0 ? msg : "○ do it   × close   left/right change", msg_t > 0 ? C_TEAL : C_GREY, 1);
}
#else
void dev_open(void) {}
int dev_update(float dt) { (void)dt; return 0; }
void dev_draw(void) {}
#endif
