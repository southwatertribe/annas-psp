/* game.c: the screens around a run. Title, intro cards, Toffee's flat (the hub), Lupe's lessons, the shelf,
   the pocket-item choice, pause, the end-of-run summary, the ending (four scenes), the records page, and the dialogue box that sits on top of everything. */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ug.h"

enum { G_TITLE, G_INTRO, G_FLAT, G_SHOP, G_SHELF, G_RUN, G_PERK, G_PAUSE, G_OVER, G_DEV, G_DIG, G_ENDING, G_RECORDS };
static int dev_back;
static int shelf_sel, card_open;                                            /* the shelf of found things */                                                        /* where the developer menu returns to */
static int state, sel;
static float fade; static int fade_dir; static void (*fade_fn)(void);
static float shk;
void shake(float a) { if (a > shk) shk = a; }
float shake_x(void) { return (frand() - 0.5f) * shk; }
float shake_y(void) { return (frand() - 0.5f) * shk; }
static void fade_to(void (*fn)(void)) { if (!fade_dir) { fade_dir = 1; fade_fn = fn; } }

/* ---------------- dialogue ---------------- */
static const Line *dl; static int dn, di; static float dchars; static void (*ddone)(void);
void dialog(const Line *lines, int n, void (*done)(void)) { dl = lines; dn = n; di = 0; dchars = 0; ddone = done; }
int dialog_busy(void) { return dl != 0; }
static int utf8_len(const char *s) { int n = 0; for (; *s; s++) if ((*s & 0xC0) != 0x80) n++; return n; }
static void dialog_update(float dt) {
    dchars += dt * 42;
    if (in.pressed & (B_CIRCLE | B_CROSS)) {
        if (dchars < utf8_len(dl[di].text)) dchars = 999;
        else { sfx(S_UI); dchars = 0; if (++di >= dn) { void (*f)(void) = ddone; dl = 0; ddone = 0; if (state == G_RUN) run_music(); if (f) f(); } }
    }
}
/* before a neighbour talks about a lost thing, a line saying what Toffee just gave them (who = HAND_WHO + the thing's id: dialog_draw shows its picture) */
#define HAND_WHO 100
static const char *const hand_name[LOST_COUNT] = { "the whistle", "the old photograph", "the champion ribbon", "the stud book", "the lighter", "the thermos", "the boiler logbook",
    "the reading glasses", "the lottery ticket", "the green card", "the notary stamp", "the lucky pen", "the broken heel", "the postcard", "the friendship bracelet", "the left earbud",
    "the skate guards", "the silver medal", "the lucky scrunchie", "the Chapmans", "the rubber duck", "the Elorea perfume", "the Miyagi record" };
static void dialog_draw(void) {
    const Line *l = &dl[di]; float x = 12, y = 186, w = SCR_W - 24, h = 78, tx = x + 12;
    ui_frame(x, y, w, h, C_WASHI, C_SUMI);
    if (l->who >= HAND_WHO) {                                               /* "Handed the whistle to Lupe.": the thing's picture, the thing's name in tomato */
        int i = l->who - HAND_WHO; ui_frame(x + 8, y + 7, 66, 66, C_WASHI, C_SUMI); ui_thing_art(i, x + 9, y + 8, 64);
        ui_rect(x + 82, y - 10, ui_text_w("Handed over") + 16, 20, C_SUMI); ui_text(x + 90, y - 8, "Handed over", C_WASHI);
        const char *nm = hand_name[i], *to = l->text + 7 + strlen(nm); float cx = ui_text(x + 84, y + 12, "Handed ", C_SUMI);
        cx = ui_text(cx, y + 12, nm, C_TOMATO); ui_text(cx, y + 12, to, C_SUMI);
        if ((int)(g_time * 3) & 1) ui_text(x + w - 22, y + h - 20, "○", C_TOMATO);
        return; }
    if (l->who) {
        int tex = l->who == 1 ? T_LUPE : l->who == 3 ? T_GREG : l->who == 4 ? T_FOREMAN : l->who == 5 ? T_MERC : l->who == 6 ? T_CHIEF : l->who == 7 ? T_SAMMY : l->who == 8 ? T_ATAMAN : l->who == 9 ? T_ANNA : l->who == 10 ? T_CHAIR : T_MOMO;
        ui_frame(x + 8, y + 7, 66, 66, C_SUMI, C_SUMI); ui_image(tex, x + 9, y + 8, 64, 64, 0xffffffffu);
        const char *name = l->who == 1 ? (sv.lupe > 0 || di > 2 ? "Lupe" : "???") : l->who == 3 ? (sv.greg == 1 && state == G_RUN && di < 4 ? "???" : "Greg") : l->who == 4 ? "The Foreman" : l->who == 5 ? (sv.merc == 1 && state == G_RUN && di < 4 ? "???" : "Mercedes") : l->who == 6 ? "The Chief Inspector" : l->who == 7 ? (sv.sammy == 1 && state == G_RUN && di < 4 ? "???" : "Sammy") : l->who == 8 ? "The Ice Ataman" : l->who == 9 ? "Anna" : l->who == 10 ? "The Chairman" : "Momo";
        int nw = ui_text_w(name);
        ui_rect(x + 82, y - 10, nw + 16, 20, C_TOMATO); ui_text(x + 90, y - 8, name, C_WASHI);
        tx = x + 84;
    }
    ui_text_wrap(tx, y + 12, x + w - 14 - tx, l->text, (int)dchars, l->who ? C_SUMI : RGB(92,84,84));
    if (dchars >= utf8_len(l->text) && ((int)(g_time * 3) & 1)) ui_text(x + w - 22, y + h - 20, "○", C_TOMATO);
}

/* ---------------- the flat ---------------- */
static struct { float x, z, yaw, walk, idle, sc, puff, x0, z0; int stamp_new, next_ring; } tf = { 4.5f, 4.2f };
static float stamp_t, flat_t; static const char *prompt;
static struct { const Line *l; int n; } pending[24]; static int npending;
static const Line L_WHISTLE[] = { {1, "My whistle. Where did you— never mind. Good girl."}, {0, "Lupe hands over ten cigarettes."} };
static const Line L_PHOTO[] = { {0, "Lupe looks at the photograph for a long second. She drags on her cigarette."}, {1, "…Bitch."}, {0, "She pockets it anyway. Ten cigarettes for the trouble."} };
static const Line L_RIBBON[] = { {1, "Best in Show, Guadalajara, '79. I thought the rats ate it."}, {0, "Lupe hands over ten cigarettes."} };
static const Line L_STUD[] = { {1, "Thirty years of bloodlines. You're not in here."}, {1, "You should be."}, {0, "Lupe hands over ten cigarettes."} };
static const Line L_AFTER_MOMO[] = { {1, "Chispa! Ven acá, mi niña."}, {1, "…"}, {1, "Best dog I ever met. Don't let it go to your head."},
    {0, "She pins her old champion ribbon on Toffee's scarf. One more bone of health, for good."},
    {0, "Somewhere below, a radiator ticks. The first floor is warm again."}, {0, "Under the cellar the drain is open now. The Old Pipes are down there."} };
static const Line L_LIGHTER[] = { {3, "My lighter!"}, {0, "He turns it over. \"To Greg, from the boiler crew, 1987.\" He lights a cigarette with it at once, to check."}, {3, "Still works. Here, ten for you."} };
static const Line L_THERMOS[] = { {3, "The thermos. Still warm? Still warm."}, {3, "That's not my tea in there, mind. I take two sugars. That's five at least."}, {0, "He drinks it anyway. Ten cigarettes."} };
static const Line L_LOGBOOK[] = { {3, "The logbook. Thirty-nine years of… what's this at the back?"}, {0, "Rat drawings of a large man asleep in a chair."}, {3, "…That's very good, actually. Look at the chins."}, {0, "Ten cigarettes, and he keeps the drawings."} };
static const Line L_GLASSES[] = { {3, "My glasses! Now I can…"}, {0, "He puts them on and looks at Toffee for a while."}, {3, "Huh. A dachshund. All this time I thought you were a long cat."}, {0, "Ten cigarettes."} };
static const Line L_TICKET[] = { {3, "The Sportloto ticket. Six numbers. I circled every one twice."}, {3, "You know what I'm going to do with it? All of it to the animal shelter on Lenina Street."},
    {3, "…And a truck. A nice one."}, {0, "He counts out ten cigarettes with great dignity."} };
static const Line L_GREG_VISIT[] = { {3, "So this is where you live. Good radiators. Cold, but good."}, {3, "Bring me cigarettes and I'll fix up your kit. Lamp, shovel, boots. Bring me my things and I'll owe you."} };
static const Line L_AFTER_FOREMAN[] = { {3, "You hear that? Knocking. That's hot water, little one. Second floor's warm."}, {0, "Toffee drops the wrench at his feet. It is as long as she is."},
    {3, "Forty years I've had this wrench."}, {3, "…I only closed my eyes for a minute. You tell them that."}, {0, "He scratches Toffee behind the ear with one enormous finger."},
    {0, "Across the yard, more windows are lit tonight."}, {0, "That is the end of the Old Pipes. Behind the brick wall is the Metro. That comes next."} };
static const Line L_GREENCARD[] = { {0, "Mercedes takes the green card in both hands. She breathes out for what looks like the first time in weeks."}, {5, "Here it is. Here it is."},
    {0, "She reads the name. Then she looks at Toffee. Then at the name again."}, {5, "You know her. Of course you do."},
    {5, "Then it goes with you. When you find her, you put it in her hand yourself."}, {0, "She tucks the card into Toffee's scarf and counts out ten cigarettes."} };
static const Line L_NOTARY[] = { {5, "My stamp. Certified true copy."}, {0, "She stamps Toffee's ear, very gently. It does not leave a mark."}, {5, "There. Now you're official. Ten cigarettes."} };
static const Line L_PEN[] = { {5, "My pen! Forty-one cases. Forty-one wins."}, {5, "It's not superstition. It's a statistic."}, {0, "Ten cigarettes, counted twice."} };
static const Line L_HEEL[] = { {5, "The heel."}, {0, "She takes the other shoe out of her bag. She has been carrying it this whole time."}, {5, "Greg says he can glue anything. We'll see. Ten cigarettes."} };
static const Line L_POSTCARD[] = { {5, "Ah. This I would have missed."}, {0, "She turns it over and reads the back, though she knows it by heart."}, {5, "Pink stone. Two peaks. One day I'll go and see it. Ten cigarettes, little one."} };
static const Line L_MERC_VISIT[] = { {5, "So this is the flat. No heat, one lamp, a dog. I've had worse offices."}, {5, "Bring me cigarettes and I'll put your papers in order. Bring me my things and I'll owe you."} };
static const Line L_AFTER_CHIEF[] = { {5, "Third floor is warm. I checked the radiator myself. Then I checked it in writing."}, {0, "She sets the Chief Inspector's stamp on the shelf, turned to APPROVED."},
    {5, "My client has waited four years for one card. One stamp. That's all it ever is."}, {5, "Four years from now she won't even remember the waiting. That's how you know it worked."},
    {0, "She scratches Toffee under the chin, once, like signing something."},
    {0, "That is the end of the Metro. Past the turnstiles the stairs are white with ice. The Frozen Spring comes next."} };
static const Line L_BRACELET[] = { {7, "No way."}, {0, "She ties it back on with her teeth, one-handed, like she has done it a hundred times."},
    {7, "The other half's on her wrist. When you see it, you'll know."}, {0, "Ten cigarettes. Sammy holds them at arm's length."} };
static const Line L_EARBUD[] = { {7, "My left earbud! I've been listening to half of everything."}, {0, "She puts it in. Her shoulders drop. Something with a lot of bass."},
    {7, "Ten. Don't smoke them all at once. Or do. I'm not your coach. Wait. I am."} };
static const Line L_GUARDS[] = { {7, "Skate guards. Good. I've been walking around on my blades like an animal."}, {7, "No offence."}, {0, "Ten cigarettes."} };
static const Line L_MEDAL[] = { {7, "Oh. That."}, {7, "Second place. I fell on the last jump. Got up. Finished."}, {7, "I like it better than the gold ones."}, {0, "Ten cigarettes."} };
static const Line L_SCRUNCHIE[] = { {7, "My lucky scrunchie. I've landed every jump in this thing."}, {0, "She redoes her bun in four seconds flat."}, {7, "Ten. Thanks, Toff."} };
static const Line L_SAMMY_VISIT[] = { {7, "Nice place. Cold. I like cold."}, {7, "Bring me cigarettes and I'll trade them to the fishers for wax. I'll teach you to move. Bring me my stuff and I owe you."} };
static const Line L_AFTER_ATAMAN[] = { {7, "Fourth floor's warm. I took my hoodie off for the first time since November."}, {0, "On the window, the frost flowers are melting."},
    {7, "The lake's filling back up. Good ice by morning."}, {7, "You're going further down, aren't you. That's where she went."}, {7, "Go find her. She's waiting at the bottom."},
    {0, "That is the end of the Frozen Spring. Under the lake there is a garden. That comes last."} };
static const Line L_CHAPMAN[] = { {9, "My Chapmans!"}, {0, "She counts them. Four. She looks at Toffee."}, {9, "There were five."}, {0, "Toffee looks at the window."},
    {9, "…Fine. One was yours. Here, ten of the ordinary ones, for the delivery."} };
static const Line L_ELOREA[] = { {9, "My perfume. I thought it was gone for good."}, {0, "She sprays it once on her wrist, then once behind Toffee's ear."}, {9, "There. Now we both smell expensive."}, {0, "Ten cigarettes."} };
static const Line L_MIYAGI[] = { {9, "Old Days! Is it scratched?"}, {0, "She slides it half out of the sleeve and tilts it to the light. Not a mark."}, {9, "Tonight. Window open, loud."}, {0, "Ten cigarettes."} };
static const Line L_DUCK[] = { {9, "The duck!"}, {0, "She squeezes it. It squeaks. Somewhere under the floor, a rat faints."}, {9, "He goes back on the dashboard of the Jeep. He has work to do."},
    {0, "Ten cigarettes. And from now on the duck may turn up in the dirt, if Toffee wants company on a dig."} };
static const Line L_AFTER_CHAIR[] = { {0, "The flat is warm. The radiator ticks as if it is counting."}, {9, "Home."},
    {0, "Anna hangs her jacket on the nail by the door, where it has always gone."}, {9, "You kept the place nice. You dug a hole in the floor. But nice."},
    {0, "She props a big print against the wall: the block, every window lit. Then she looks at the lamp on Toffee's collar for a while."}, {9, "I have filters for that, you know."},
    {0, "The whole block is warm. At the hole, the night shift is open now: every guardian back at his post, for anyone who wants to do it again, faster."} };
static const Line L_FIRST_VISIT[] = { {1, "You made it back."}, {1, "Bring me cigarettes and I'll teach you to fight. Bring me my things and I'll owe you."} };
static void next_pending(void) { if (npending > 0) { npending--; const Line *l = pending[0].l; int n = pending[0].n; memmove(pending, pending + 1, sizeof pending[0] * npending); dialog(l, n, next_pending); } else save_write(); }
static void queue(const Line *l, int n) { if (npending < 24) { pending[npending].l = l; pending[npending].n = n; npending++; } }
static int lupe_visited, greg_visited, merc_visited, sammy_visited, shop_who, dig_from = 1;
#define SAMMY_MOVES (UP_ICEDASH | UP_SPIN | UP_JUMP | UP_KICK)
#define ANNA_X 11.0f
#define ANNA_Z 6.7f
#define LUPE_X 8.3f
#define LUPE_Z 2.4f
#define ROOM_W 13                                                           /* the flat: 13 x 9, back wall at z 0 (window, shelf), camera at the front */
#define ROOM_D 9
#define ANNA_HOME (sv.chair_dead && sv.ending_seen)
#define SAMMY_X 6.6f
#define SAMMY_Z 7.0f
#define MERC_PERMITS (UP_WAIVER | UP_PASS | UP_PERMIT | UP_NIGHT)
#define MERC_X 1.15f
#define BED_X 8.8f                                                         /* Chispa's bed: front right of the room, well clear of the hole */
#define BED_Z 7.95f
#define MERC_Z 3.1f
#define GREG_TOOLS (UP_LAMP1 | UP_LAMP2 | UP_SHOVEL1 | UP_SHOVEL2 | UP_BOOTS)
#define GREG_X 4.25f
#define GREG_Z 1.75f
/* ---------------- the way down past each guardian: what it takes and who sells it ---------------- */
int guardian_dead(int layer) { const int d[LAYER_COUNT] = { sv.momo_dead, sv.foreman_dead, sv.chief_dead, sv.ataman_dead, sv.chair_dead }; return layer >= 0 && layer < LAYER_COUNT && d[layer]; }
static const struct { int bit, who; } way[LAYER_COUNT] = { { 0, 0 }, { UP_SHOVEL2, 1 }, { UP_PERMIT, 2 }, { UP_JUMP, 3 }, { 0, 0 } };   /* who = shop_who of the neighbour who sells it */
int way_blocked(int layer) {                                                /* the guardian is gone, she has never been further, and she lacks the thing */
    if (layer < 0 || layer >= LAYER_COUNT || !way[layer].bit) return 0;
    return guardian_dead(layer) && !(sv.upgrades & way[layer].bit) && sv.best_floor <= BOSS_FLOOR(layer);
}
static int seller_home(int who) { return who == 1 ? sv.greg > 0 : who == 2 ? sv.merc > 0 : who == 3 ? sv.sammy > 0 : 0; }
static int way_for(int who) { for (int l = 0; l < LAYER_COUNT; l++) if (way[l].bit && way[l].who == who && way_blocked(l)) return l; return -1; }   /* the blocked layer this neighbour can open, or -1 */
static const Line L_WAY_GREG[] = { {3, "That brick arch past the Foreman? My own shovel goes through it. Seventy smokes, after the sharpened one."} };
static const Line L_WAY_MERC[] = { {5, "The turnstiles past the Chief want a dog permit. I can file one for you. Thirty-five."} };
static const Line L_WAY_SAMMY[] = { {7, "The Ataman's hole goes deeper than you can step. Train the jump with me. Forty-five."} };
static int way_told[LAYER_COUNT];                                          /* the neighbour says it once per sitting; the ! over their head stays */
static Line hand_line[LOST_COUNT]; static char hand_text[LOST_COUNT][72];
static const char *owner_short(int layer) { return layer == LAYER_GARDEN ? "Anna" : layer == LAYER_ICE ? "Sammy" : layer == LAYER_METRO ? "Mercedes" : layer == LAYER_PIPES ? "Greg" : "Lupe"; }
static void hand_over(int i) {
    snprintf(hand_text[i], sizeof hand_text[i], "Handed %s to %s.", hand_name[i], owner_short(things[i].layer));
    hand_line[i].who = HAND_WHO + i; hand_line[i].text = hand_text[i]; queue(&hand_line[i], 1);
}
static void enter_flat(void) {
    static const Line *ret[LOST_COUNT] = { L_WHISTLE, L_PHOTO, L_RIBBON, L_STUD, L_LIGHTER, L_THERMOS, L_LOGBOOK, L_GLASSES, L_TICKET, L_GREENCARD, L_NOTARY, L_PEN, L_HEEL, L_POSTCARD, L_BRACELET, L_EARBUD, L_GUARDS, L_MEDAL, L_SCRUNCHIE, L_CHAPMAN, L_DUCK, L_ELOREA, L_MIYAGI };
    static const int retn[LOST_COUNT] = { 2, 3, 2, 3, 3, 3, 4, 4, 4, 6, 3, 3, 3, 3, 4, 3, 3, 4, 3, 5, 4, 4, 4 };
    state = G_FLAT; music(MUS_FLAT); fx_reset(); tf.x = 4.6f; tf.z = 5.6f; tf.yaw = 0; tf.sc = 0; tf.idle = 0; npending = 0;
    if (sv.lupe > 0 && !lupe_visited && !sv.upgrades && !sv.lost_returned) { lupe_visited = 1; queue(L_FIRST_VISIT, 2); }
    if (sv.greg > 0 && !greg_visited && !(sv.upgrades & GREG_TOOLS) && !(sv.lost_returned >> LOST_LIGHTER)) { greg_visited = 1; queue(L_GREG_VISIT, 2); }
    if (sv.merc > 0 && !merc_visited && !(sv.upgrades & MERC_PERMITS) && !(sv.lost_returned >> LOST_GREENCARD)) { merc_visited = 1; queue(L_MERC_VISIT, 2); }
    if (sv.sammy > 0 && !sammy_visited && !(sv.upgrades & SAMMY_MOVES) && !(sv.lost_returned >> LOST_BRACELET)) { sammy_visited = 1; queue(L_SAMMY_VISIT, 2); }
    if (ANNA_HOME && !sv.anna_thanks) { queue(L_AFTER_CHAIR, N_LINES(L_AFTER_CHAIR)); sv.anna_thanks = 1; }
    for (int i = 0; i < LOST_COUNT; i++) {                                  /* hand back what she found, once its owner has moved into the flat */
        int owner_here = things[i].layer == LAYER_GARDEN ? ANNA_HOME : things[i].layer == LAYER_ICE ? sv.sammy > 0 : things[i].layer == LAYER_METRO ? sv.merc > 0 : things[i].layer == LAYER_PIPES ? sv.greg > 0 : sv.lupe > 0;
        if (owner_here && (sv.lost_found & (1 << i)) && !(sv.lost_returned & (1 << i)) && npending < 20) { hand_over(i); queue(ret[i], retn[i]); sv.lost_returned |= 1 << i; sv.cigs += 10; } }
    if (sv.momo_dead && !sv.ribbon_given) { queue(L_AFTER_MOMO, N_LINES(L_AFTER_MOMO)); sv.ribbon_given = 1; }
    if (sv.foreman_dead && !sv.greg_thanks) { queue(L_AFTER_FOREMAN, N_LINES(L_AFTER_FOREMAN)); sv.greg_thanks = 1; }
    if (sv.chief_dead && !sv.merc_thanks && npending < 24) { queue(L_AFTER_CHIEF, N_LINES(L_AFTER_CHIEF)); sv.merc_thanks = 1; }
    if (sv.ataman_dead && !sv.sammy_thanks && npending < 24) { queue(L_AFTER_ATAMAN, N_LINES(L_AFTER_ATAMAN)); sv.sammy_thanks = 1; }
    { static const Line *const wl[LAYER_COUNT] = { 0, L_WAY_GREG, L_WAY_MERC, L_WAY_SAMMY, 0 };
      for (int l = 1; l < 4; l++) if (way_blocked(l) && seller_home(way[l].who) && !way_told[l]) { queue(wl[l], 1); way_told[l] = 1; } }
    next_pending();
}
static void start_run(void) { state = G_RUN; run_start(dig_from); }
static void ending_start(int phase, int replay);
static void window_scene_start(void);
void game_dev_go(int where) {
    dl = 0; fade = 0; fade_dir = 0;
    if (where == 0) enter_flat();
    else if (where <= 20) { state = G_RUN; run_start(where); }
    else if (where == 22) { state = G_RUN; run_start(4); run_dev_slide(1); }
    else if (where == 23) { state = G_RUN; run_start(8); run_dev_slide(2); }
    else if (where == 24) { state = G_RUN; run_start(12); run_dev_slide(3); }
    else if (where == 25) { state = G_RUN; run_start(16); run_dev_slide(4); }
    else if (where == 26) ending_start(0, 1);
    else if (where >= 28 && where <= 32) { state = G_RUN; run_dev_boss_intro(where - 28); }
    else { enter_flat(); dl = 0; npending = 0; tf.x = 6.2f; tf.z = 1.3f; window_scene_start(); }
}
static unsigned hsh(int a, int b) { unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
/* ---------------- the secret: Toffee has a quiet smoke out of the window ----------------
   Timeline in seconds: hop up onto the sill, open the window, lean out, two barks and a howl at the moon (2.0-4.8),
   papirosa from behind the ear, strike a match,
   three long drags with a smoke ring each, flick the end away, close the window, hop down. Moving at any point
   after the hop makes her cough and hop straight down. */
#define WIN_X 6.82f                                                         /* where she sits: the right-hand half of the window */
#define SILL_Y 1.40f
#define SILL_Z 0.42f
#define SC_HOP 0.9f
#define SC_END 15.6f
static const float ring_t[3] = { 7.8f, 10.2f, 12.6f };
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float sc_lean(float t) {                                             /* how far her head is out of the window */
    float l = clamp01((t - 1.4f) / 0.6f) * 0.24f;
    for (int i = 0; i < 3; i++) { float u = (t - ring_t[i]) / 0.9f; if (u > 0 && u < 1) l += sinf(u * 3.14159f) * 0.1f; }
    return l * (1 - clamp01((t - 13.8f) / 0.6f));
}
static void sill_point(float lx, float ly, float lz, float *o) {           /* the sitting model's local point in the room */
    o[0] = WIN_X + lz * 0.78f; o[1] = SILL_Y + ly * 0.78f; o[2] = SILL_Z - lx * 0.78f;
}
static void ember_pos(float t, float *o) { sill_point(0.58f + sc_lean(t) + 0.67f, 0.80f, 0.06f, o); }
static float sc_ember(float t) {                                            /* glow of the tip: bright on each drag */
    if (t < 6.1f || t > 14.2f) return 0;
    float e = 0.35f; for (int i = 0; i < 3; i++) { float u = (t - (ring_t[i] - 1.1f)) / 1.0f; if (u > 0 && u < 1) e = 0.35f + sinf(u * 3.14159f) * 0.65f; }
    return e;
}
static float sc_window(float t) { return clamp01((t - SC_HOP) / 0.6f) * (1 - clamp01((t - 14.7f) / 0.6f)); }
static void window_scene_start(void) {
    tf.sc = 0.001f; tf.x0 = tf.x; tf.z0 = tf.z; tf.idle = 0; tf.puff = 0; tf.next_ring = 0; sfx(S_UI);
    if (!sv.smoke_egg) { sv.smoke_egg = 1; tf.stamp_new = 1; save_write(); }
    lantern_scene(SC_WINDOW);
}
static void window_scene(float dt, int moving) {
    float t0 = tf.sc, t = tf.sc += dt, e[3];
    if (moving && t > SC_HOP && t < 14.4f) {                                /* caught: cough, hide it, get down */
        float p[3]; sill_point(0.9f, 0.9f, 0, p); fx_popup_at(p[0], p[1] + 0.35f, p[2], "*cough*", C_SUMI); sfx(S_BARK);
        ember_pos(t, e); for (int i = 0; i < 4; i++) fx_smoke(e[0], e[1], e[2]);
        tf.sc = t = 14.7f; tf.next_ring = 3;
    }
    if (t0 < 1.6f && t >= 1.6f) sfx(S_UI);                                  /* window latch */
    { float h[3]; sill_point(0.9f + sc_lean(t), 1.2f, 0, h);              /* bark, bark, then howl at the moon */
      if ((t0 < 2.1f && t >= 2.1f) || (t0 < 2.5f && t >= 2.5f)) { sfx(S_BARK); fx_popup_at(h[0], h[1] + 0.35f, h[2], "Woof!", C_SUMI); }
      if (t0 < 3.0f && t >= 3.0f) { sfx(S_HOWL); fx_popup_at(h[0], h[1] + 0.35f, h[2], "Awoooooo!", C_SUMI); } }
    if (t0 < 5.3f && t >= 5.3f) sfx(S_MATCH);
    if (t0 < 8.6f && t >= 8.6f) lantern_photo("71 A quiet smoke");
    if (t > 6.1f && t < 14.2f && (tf.puff -= dt) <= 0) { tf.puff = 0.32f; ember_pos(t, e); fx_smoke(e[0], e[1] + 0.03f, e[2]); }
    if (tf.next_ring < 3 && t >= ring_t[tf.next_ring]) {                     /* breathe out a ring, out into the night */
        float m[3]; sill_point(0.58f + sc_lean(t) + 0.44f, 0.78f, 0, m);
        fx_smoke_ring(m[0], m[1], m[2] - 0.05f, -0.06f, 0.12f, -0.55f); sfx(S_PUFF); tf.next_ring++;
    }
    if (ANNA_HOME && (sv.lost_returned >> LOST_CHAPMAN & 1) && t > 6.6f && t < 14.0f) {                  /* Anna, at the other half of the window, with one of the chocolate ones */
        static float ap; if ((ap -= dt) <= 0) { ap = 0.45f; fx_smoke(5.62f, 2.72f, 0.2f); }
        if (t0 < 9.0f && t >= 9.0f) fx_popup_at(5.7f, 2.8f, 0.4f, "Chocolate.", C_SUMI); }
    if (t0 < 14.2f && t >= 14.2f) { ember_pos(t, e); for (int i = 0; i < 3; i++) fx_smoke(e[0], e[1], e[2]); }                  /* stubbed out on the tin sill */
    if (t >= SC_END && ug_replay >= 0) plat_quit();
    if (t >= SC_END) { tf.sc = 0; tf.x = WIN_X; tf.z = 1.6f; tf.yaw = 1.5708f; tf.idle = 0;
        if (tf.stamp_new) { tf.stamp_new = 0; stamp_t = 4; sfx(S_BUY); } }
}
static void window_scene_draw(void) {
    float t = tf.sc;
    if (t < SC_HOP) {                                                       /* hop up onto the sill */
        float u = t / SC_HOP, x = tf.x0 + (WIN_X - tf.x0) * u, z = tf.z0 + (SILL_Z + 0.1f - tf.z0) * u, y = SILL_Y * u + sinf(u * 3.14159f) * 0.7f;
        m_toffee(x, y, z, atan2f(SILL_Z - tf.z0, WIN_X - tf.x0), u * 12, 0); return; }
    if (t > 14.9f) {                                                        /* and down again */
        float u = clamp01((t - 14.9f) / (SC_END - 14.9f)), z = SILL_Z + (1.6f - SILL_Z) * u, y = SILL_Y * (1 - u) + sinf(u * 3.14159f) * 0.5f;
        m_toffee(WIN_X, y, z, 1.5708f, u * 12, 0); return; }
    int flags = (t > 4.8f && t < 14.2f ? 1 : 0) | (t > 5.2f && t < 6.6f ? 2 : 0) | (t > 5.4f && t < 6.6f ? 4 : 0)
              | ((t > 2.1f && t < 2.3f) || (t > 2.5f && t < 2.7f) ? 8 : 0) | (t > 3.0f && t < 4.6f ? 16 : 0);
    float lean = sc_lean(t), ember = sc_ember(t), ear = sinf(g_time * 7) * 0.6f + 0.4f, e[3];
    m_toffee_sill(WIN_X, SILL_Y, SILL_Z, lean, ear * clamp01(lean * 5), flags, ember);
    ember_pos(t, e);
    if (flags & 4) {                                                        /* the match flame */
        float f = 0.75f + 0.25f * sinf(g_time * 41) * sinf(g_time * 23);
        d_tex(T_DOT); d_blend(2); d_billboard(e[0] - 0.03f, e[1] - 0.02f, e[2] + 0.03f, 0.22f * f, RGBA(255,200,90,230)); d_billboard(e[0] - 0.03f, e[1] - 0.01f, e[2] + 0.03f, 0.7f * f, RGBA(255,150,60,90)); d_blend(0); d_tex(-1);
    }
    if (ember > 0) { d_tex(T_DOT); d_blend(2); d_billboard(e[0], e[1], e[2], 0.16f + ember * 0.2f, RGBA(255,110,40,(int)(80 + ember * 120))); d_blend(0); d_tex(-1); }
}
static void wall_tile(float x0, float y0, float z0, float x1, float y1, float z1, unsigned c, float face) {
    float q[4][3] = { { x0, y1, z0 }, { x1, y1, z1 }, { x1, y0, z1 }, { x0, y0, z0 } }; d_quad(q, c, face, 0, 0, 1, 1);
}
static void push_out(float x, float z, float r) { float dx = tf.x - x, dz = tf.z - z, d = sqrtf(dx * dx + dz * dz); if (d < r && d > 0.01f) { tf.x = x + dx / d * r; tf.z = z + dz / d * r; } }
/* Christmas in the flat: lights round the walls, a tree, presents, and a lounge corner (sofa, table, television, a lamp) */
static void bulbs(float x0, float z0, float x1, float z1, int n, float y, float sag, int seed) {   /* a string of lights, sagging between nails */
    static const unsigned col[5] = { RGB(255,90,70), RGB(255,206,80), RGB(80,220,200), RGB(255,150,190), RGB(130,230,110) };
    float px = x0, pz = z0, py = y;
    for (int i = 0; i <= n; i++) { float u = i / (float)n, bx = x0 + (x1 - x0) * u, bz = z0 + (z1 - z0) * u, by = y - sag * 4 * (fmodf(u * 4, 1.0f)) * (1 - fmodf(u * 4, 1.0f));
        if (i) { float w[4][3] = { { px, py + 0.012f, pz }, { bx, by + 0.012f, bz }, { bx, by - 0.012f, bz }, { px, py - 0.012f, pz } }; d_quad_raw(w, RGB(30,50,34)); }   /* the wire: one flat strip */
        int k = (i + seed) % 5, on = ((int)(g_time * 1.6f) + i) % 7 != 0;
        d_billboard(bx, by - 0.06f, bz, 0.1f, on ? col[k] : RGB(60,56,60));                     /* a bulb: one quad facing the camera */
        px = bx; pz = bz; py = by; }
}
static void bulb_glow(float x0, float z0, float x1, float z1, int n, float y, float sag, int seed) {   /* soft halos, drawn additive after the solid pass */
    static const unsigned col[5] = { RGBA(255,90,70,70), RGBA(255,206,80,70), RGBA(80,220,200,70), RGBA(255,150,190,70), RGBA(130,230,110,70) };
    for (int i = 0; i <= n; i++) { float u = i / (float)n, by = y - sag * 4 * (fmodf(u * 4, 1.0f)) * (1 - fmodf(u * 4, 1.0f));
        if (((int)(g_time * 1.6f) + i) % 7) d_billboard(x0 + (x1 - x0) * u, by - 0.06f, z0 + (z1 - z0) * u, 0.42f, col[(i + seed) % 5]); }
}
static void flat_decor(void) {
    d_tex(-1); d_pivot(0, 0, 0, 0, 1);
    bulbs(0.2f, 0.06f, 4.8f, 0.06f, 16, 3.8f, 0.14f, 0); bulbs(7.6f, 0.06f, 12.8f, 0.06f, 18, 3.8f, 0.14f, 2);    /* back wall, either side of the window */
    bulbs(5.0f, 0.1f, 7.4f, 0.1f, 8, 3.62f, 0.05f, 4);                                                           /* over the window */
    bulbs(0.06f, 0.3f, 0.06f, 8.6f, 24, 3.8f, 0.14f, 1); bulbs(12.94f, 0.3f, 12.94f, 8.6f, 24, 3.8f, 0.14f, 3);   /* side walls */
    /* the tree, in the corner */
    d_pivot(11.7f, 0, 1.3f, 0, 1);
    d_box(0, 0.2f, 0, 0.6f, 0.4f, 0.6f, RGB(150,60,44)); d_box(0, 0.42f, 0, 0.66f, 0.06f, 0.66f, RGB(200,170,90));   /* the pot */
    d_box(0, 0.6f, 0, 0.16f, 0.4f, 0.16f, RGB(90,60,40));
    static const float tier[5][3] = { { 0.9f, 1.8f, 0.5f }, { 1.3f, 1.45f, 0.5f }, { 1.75f, 1.1f, 0.5f }, { 2.2f, 0.78f, 0.48f }, { 2.6f, 0.44f, 0.4f } };   /* y, width, height */
    for (int i = 0; i < 5; i++) { d_box(0, tier[i][0], 0, tier[i][1], tier[i][2], tier[i][1], i & 1 ? RGB(40,104,64) : RGB(32,88,54));
        d_box(0, tier[i][0] - tier[i][2] * 0.42f, 0, tier[i][1] + 0.12f, 0.08f, tier[i][1] + 0.12f, RGB(26,74,46)); }   /* droopy branch tips */
    d_box_glow(0, 3.0f, 0, 0.24f, 0.24f, 0.08f, RGB(255,214,80)); d_box_glow(0, 3.0f, 0, 0.08f, 0.24f, 0.24f, RGB(255,214,80));   /* the star */
    static const float orn[12][3] = { { 0.8f, 0.95f, 0.5f }, { -0.7f, 0.9f, 0.6f }, { 0.2f, 1.2f, 0.82f }, { 0.65f, 1.5f, 0.3f }, { -0.5f, 1.4f, 0.55f }, { 0.1f, 1.85f, 0.62f },
                                      { 0.45f, 2.1f, 0.3f }, { -0.35f, 2.2f, 0.3f }, { 0.2f, 2.55f, 0.28f }, { -0.2f, 1.0f, -0.8f }, { 0.78f, 1.2f, -0.4f }, { -0.85f, 1.25f, 0.1f } };
    static const unsigned oc[4] = { C_TOMATO, C_MUSTARD, RGB(230,236,244), C_ROSE };
    for (int i = 0; i < 12; i++) { int tw = ((int)(g_time * 2.2f) + i * 3) % 5;
        if (i % 3 == 2) d_box_glow(orn[i][0], orn[i][1], orn[i][2], 0.09f, 0.09f, 0.09f, tw ? RGB(255,240,180) : RGB(120,110,80));   /* little lights on the tree */
        else d_box(orn[i][0], orn[i][1], orn[i][2], 0.16f, 0.16f, 0.16f, oc[i % 4]); }
    d_pivot(0, 0, 0, 0, 1);
    d_box(10.7f, 0.2f, 1.9f, 0.5f, 0.4f, 0.5f, C_TEAL); d_box(10.7f, 0.2f, 1.9f, 0.52f, 0.42f, 0.08f, C_MUSTARD); d_box(10.7f, 0.2f, 1.9f, 0.08f, 0.42f, 0.52f, C_MUSTARD);   /* presents */
    d_box(11.2f, 0.15f, 2.4f, 0.6f, 0.3f, 0.4f, C_WASHI); d_box(11.2f, 0.15f, 2.4f, 0.62f, 0.32f, 0.07f, C_TOMATO);
    d_box(12.4f, 0.18f, 2.3f, 0.36f, 0.36f, 0.36f, C_TOMATO); d_box(12.4f, 0.18f, 2.3f, 0.38f, 0.38f, 0.06f, C_WASHI);
    /* the lounge corner: a sofa along the right wall, a coffee table, a lamp */
    d_box(12.35f, 0.24f, 4.1f, 1.0f, 0.48f, 2.6f, RGB(92,70,110)); d_box(12.78f, 0.75f, 4.1f, 0.24f, 0.9f, 2.6f, RGB(84,62,100));   /* seat, back */
    d_box(12.35f, 0.42f, 2.75f, 1.0f, 0.36f, 0.22f, RGB(84,62,100)); d_box(12.35f, 0.42f, 5.45f, 1.0f, 0.36f, 0.22f, RGB(84,62,100));   /* arms */
    d_box(12.42f, 0.55f, 3.45f, 0.7f, 0.14f, 1.1f, RGB(110,86,130)); d_box(12.42f, 0.55f, 4.65f, 0.7f, 0.14f, 1.1f, RGB(110,86,130));   /* cushions */
    d_box(12.6f, 0.82f, 3.2f, 0.18f, 0.36f, 0.4f, C_TOMATO); d_box(12.6f, 0.82f, 5.0f, 0.18f, 0.36f, 0.4f, C_TEAL);                      /* throw pillows */
    d_box(12.35f, 0.6f, 4.6f, 0.9f, 0.04f, 0.8f, RGB(206,190,160));                                                                     /* a crocheted blanket */
    d_box(10.3f, 0.42f, 4.2f, 1.0f, 0.06f, 1.4f, RGB(120,80,52));                                                                       /* coffee table */
    for (int i = 0; i < 4; i++) d_box(10.3f + (i & 1 ? 0.42f : -0.42f), 0.2f, 4.2f + (i & 2 ? 0.62f : -0.62f), 0.06f, 0.4f, 0.06f, RGB(100,66,44));
    d_box(10.1f, 0.52f, 3.9f, 0.14f, 0.14f, 0.14f, C_WASHI); d_box(10.5f, 0.52f, 4.4f, 0.14f, 0.14f, 0.14f, C_TOMATO);                  /* two mugs */
    d_box(10.35f, 0.47f, 4.75f, 0.42f, 0.02f, 0.3f, RGB(220,214,200));                                                                  /* a newspaper */
    d_box(10.4f, 0.5f, 3.6f, 0.3f, 0.06f, 0.3f, RGB(200,140,60)); for (int i = 0; i < 3; i++) d_box(10.32f + i * 0.08f, 0.56f, 3.6f, 0.07f, 0.05f, 0.07f, RGB(236,140,40));   /* tangerines in a dish */
    d_box(12.4f, 1.1f, 6.6f, 0.06f, 2.2f, 0.06f, RGB(60,50,46)); d_box_glow(12.4f, 2.2f, 6.6f, 0.5f, 0.4f, 0.5f, RGB(250,186,120));        /* the lamp by the sofa */
    /* an old television on a little table against the back wall, a wreath over it */
    d_box(9.9f, 0.32f, 0.5f, 1.1f, 0.64f, 0.7f, RGB(110,74,50));
    d_box(9.9f, 0.98f, 0.46f, 0.9f, 0.68f, 0.7f, RGB(70,58,50)); d_box_glow(9.9f, 0.98f, 0.82f, 0.62f, 0.48f, 0.02f, RGB(90,110,130));
    d_box(10.15f, 1.45f, 0.4f, 0.03f, 0.4f, 0.03f, RGB(160,160,170)); d_box(9.65f, 1.45f, 0.4f, 0.03f, 0.4f, 0.03f, RGB(160,160,170));   /* rabbit ears */
    for (int i = 0; i < 10; i++) { float a = i * 0.628f; d_box(9.9f + cosf(a) * 0.36f, 2.6f + sinf(a) * 0.36f, 0.05f, 0.2f, 0.2f, 0.06f, i & 1 ? RGB(40,104,64) : RGB(30,84,52)); }
    d_box(9.9f, 2.26f, 0.07f, 0.22f, 0.16f, 0.04f, C_TOMATO);                                                                            /* its bow */
    /* a Soviet wall carpet on the left wall, and framed photos on the right */
    d_box(0.04f, 2.1f, 7.3f, 0.04f, 1.8f, 2.6f, RGB(150,40,44)); d_box(0.06f, 2.1f, 7.3f, 0.04f, 1.4f, 2.2f, RGB(196,140,70)); d_box(0.08f, 2.1f, 7.3f, 0.04f, 0.9f, 1.5f, RGB(40,60,110));
    d_box(0.09f, 2.1f, 7.3f, 0.04f, 0.4f, 0.4f, RGB(196,140,70));
    for (int i = 0; i < 3; i++) { float z = 3.2f + i * 0.9f, y = i == 1 ? 2.5f : 2.3f; d_box(12.96f, y, z, 0.04f, 0.6f, 0.5f, RGB(60,44,36)); d_box(12.93f, y, z, 0.02f, 0.46f, 0.36f, i == 0 ? RGB(150,170,190) : i == 1 ? RGB(220,190,150) : RGB(170,120,140)); }
}
/* ---------------- the other secret: a smoke with Chispa on the front step ----------------
   L + R + triangle next to her bed. Cut to the stoop of the block at night, snowing. Toffee hands Chispa a papirosa,
   strikes a match, lights Chispa's first, then her own. They smoke; Chispa coughs on her first drag, then leans on Toffee.
   They stub them out, Chispa woofs, back inside. ○ skips to the end. */
#define CH_END 16.0f
static struct { float x, z, yaw, walk, t, tx, tz; int mode; } chw = { 8.8f, 7.85f, 3.14f, 0, 4, 8.8f, 7.85f, 1 };   /* Chispa about the flat: 0 trotting, 1 sat on her bed, 2 sat where she is (Toffee came over) */
static void chispa_wander(float dt) {
    float dx = tf.x - chw.x, dz = tf.z - chw.z, near = dx * dx + dz * dz < 1.6f * 1.6f;
    if (near && chw.mode == 0) chw.mode = 2;                                /* stops to see what Toffee wants */
    if (!near && chw.mode == 2) { chw.mode = 0; chw.t = 0; }
    if (chw.mode == 2) { chw.yaw = atan2f(dz, dx); return; }
    if ((chw.t -= dt) <= 0) {                                              /* pick the next thing: a trot somewhere, or back to bed for a sit */
        if (chw.mode == 1 || frand() < 0.6f) { chw.mode = 0; chw.tx = 7.9f + frand() * 2.0f; chw.tz = 6.9f + frand() * 1.4f; chw.t = 3 + frand() * 4; }
        else { chw.mode = 0; chw.tx = BED_X; chw.tz = BED_Z - 0.1f; chw.t = 99; } }
    if (chw.mode == 0) {
        float ex = chw.tx - chw.x, ez = chw.tz - chw.z, d = sqrtf(ex * ex + ez * ez);
        if (d < 0.08f) { if (chw.t > 50) { chw.mode = 1; chw.t = 5 + frand() * 6; } else chw.t = fminf(chw.t, 0.6f + frand()); chw.tx = chw.x; chw.tz = chw.z; return; }
        float sp = 1.3f * dt; if (sp > d) sp = d;
        chw.x += ex / d * sp; chw.z += ez / d * sp; chw.yaw = atan2f(ez, ex); chw.walk += dt * 12; }
}
static float ch_t = -99, ch_out, ch_puff, ch_cpuff; static int ch_ring, ch_cring;
static const float ch_tring[3] = { 7.6f, 10.4f, 12.8f }, ch_cdrag[2] = { 8.8f, 11.6f };
#define CH_TX (-0.42f)
#define CH_CX 0.44f
#define CH_Z 0.45f
#define CH_Y 0.2f
static float ch_ease(float a, float b, float t) { return clamp01((t - a) / (b - a)); }
static void lpt(float x, float y, float z, float yaw, float k, float lx, float ly, float lz, float *o) {
    float c = cosf(yaw), s = sinf(yaw); o[0] = x + (lx * c - lz * s) * k; o[1] = y + ly * k; o[2] = z + (lx * s + lz * c) * k; }
typedef struct { float tyaw, tlean, tember, cturn, clean, cember; int tflags, cflags; } ChPose;
static ChPose ch_pose(float t) {
    ChPose p = { -1.5708f, 0, 0, 0, 0, 0, 0, 0 };
    float turn = ch_ease(3.4f, 3.8f, t) * (1 - ch_ease(4.9f, 5.3f, t));                       /* Toffee turns to Chispa with the match */
    p.tyaw = -1.5708f + turn * 0.55f; p.tlean = turn * 0.12f;
    if (t > 1.9f && t < 3.2f) p.tflags |= 32;                                               /* a papirosa from behind her ear */
    if (t > 3.3f && t < 6.1f) p.tflags |= 2;                                                /* the match */
    if (t > 5.0f && t < 13.9f) p.tflags |= 1;
    if ((t > 14.7f && t < 14.85f) || (t > 14.95f && t < 15.1f)) p.tflags |= 8;
    if (t > 5.9f && t < 13.9f) { p.tember = 0.35f; for (int i = 0; i < 3; i++) { float u = (t - (ch_tring[i] - 1.1f)) / 1.0f; if (u > 0 && u < 1) p.tember = 0.35f + sinf(u * 3.14159f) * 0.65f; } }
    if (t > 5.5f && t < 6.0f) p.tember = ch_ease(5.5f, 6.0f, t) * 0.9f;
    float cin = ch_ease(3.6f, 3.9f, t) * (1 - ch_ease(4.8f, 5.1f, t)), lean = ch_ease(12.0f, 12.6f, t) * (1 - ch_ease(13.5f, 13.9f, t));
    p.cturn = -0.45f * cin - 0.75f * lean; p.clean = 0.08f * cin;
    if (t > 3.2f && t < 13.9f) p.cflags |= 1;
    if ((t > 9.6f && t < 9.8f) || (t > 9.95f && t < 10.15f) || (t > 14.4f && t < 14.6f)) p.cflags |= 2;
    if (t > 4.5f && t < 13.9f) { p.cember = t < 4.9f ? ch_ease(4.5f, 4.9f, t) : 0.3f; for (int i = 0; i < 2; i++) { float u = (t - (ch_cdrag[i] - 0.8f)) / 0.8f; if (u > 0 && u < 1) p.cember = 0.3f + sinf(u * 3.14159f) * 0.7f; } }
    return p;
}
static void ch_tip_t(const ChPose *p, float *o) { lpt(CH_TX, CH_Y, CH_Z, p->tyaw, 0.78f, 0.58f + p->tlean + 0.67f, 0.80f, 0.06f, o); }
static void ch_match_t(const ChPose *p, float *o) { lpt(CH_TX, CH_Y, CH_Z, p->tyaw, 0.78f, 0.58f + p->tlean + 0.62f, 0.77f, 0.04f, o); }
static void ch_paw_t(const ChPose *p, float *o) { lpt(CH_TX, CH_Y, CH_Z, p->tyaw, 0.78f, 0.62f + p->tlean * 0.7f, 0.64f, -0.11f, o); }
static void ch_head_c(const ChPose *p, float lx, float ly, float lz, float *o) {          /* a point on Chispa's head pivot */
    float yaw = -1.5708f, b[3]; lpt(CH_CX, CH_Y, CH_Z, yaw, 0.72f, 0.12f, 0, 0, b); lpt(b[0], b[1], b[2], yaw + p->cturn, 0.72f, 0.06f + p->clean + lx, 0.8f + ly, lz, o); }
static void ch_tip_c(const ChPose *p, float *o) { ch_head_c(p, 0.42f, -0.09f, 0.04f, o); }
static void chispa_scene_start(void) { ch_t = -0.3f; ch_puff = ch_cpuff = 0; ch_ring = ch_cring = 0; sfx(S_UI); fx_reset(); lantern_scene(SC_CHISPA); }
static void chispa_scene(float dt) {
    float t0 = ch_t, t = ch_t += dt, e[3]; ChPose p = ch_pose(t);
    if (t > 1.0f && t < 14.0f && (in.pressed & (B_CIRCLE | B_CROSS))) { ch_t = t = 14.0f; ch_ring = 3; ch_cring = 2; }
    if (t0 < 0 && t >= 0) fx_reset();
    if (t0 < 1.2f && t >= 1.2f) { ch_head_c(&p, 0, 0.45f, 0, e); fx_popup_at(e[0], e[1], e[2], "♥", C_TOMATO); }
    if (t0 < 3.2f && t >= 3.2f) sfx(S_UI);
    if (t0 < 3.6f && t >= 3.6f) sfx(S_MATCH);
    if (t0 < 4.6f && t >= 4.6f) { ch_tip_c(&p, e); fx_smoke(e[0], e[1], e[2]); sfx(S_PUFF); }
    if (t0 < 5.8f && t >= 5.8f) { ch_tip_t(&p, e); fx_smoke(e[0], e[1], e[2]); }
    if (t0 < 6.1f && t >= 6.1f) { ch_match_t(&p, e); fx_smoke(e[0], e[1] + 0.05f, e[2]); }   /* shake the match out */
    if (p.tember > 0 && (ch_puff -= dt) <= 0) { ch_puff = 0.34f; ch_tip_t(&p, e); fx_smoke(e[0], e[1] + 0.03f, e[2]); }
    if (p.cember > 0 && (ch_cpuff -= dt) <= 0) { ch_cpuff = 0.4f; ch_tip_c(&p, e); fx_smoke(e[0], e[1] + 0.03f, e[2]); }
    if (ch_ring < 3 && t >= ch_tring[ch_ring]) { lpt(CH_TX, CH_Y, CH_Z, p.tyaw, 0.78f, 1.0f, 0.78f, 0, e); fx_smoke_ring(e[0], e[1], e[2], 0.0f, 0.14f, -0.5f); sfx(S_PUFF); ch_ring++; }
    if (ch_cring < 2 && t >= ch_cdrag[ch_cring]) { ch_head_c(&p, 0.3f, -0.05f, 0, e);
        if (ch_cring == 0) { for (int i = 0; i < 3; i++) fx_smoke(e[0], e[1], e[2]); }
        else { fx_smoke_ring(e[0], e[1], e[2], 0.05f, 0.12f, -0.4f); sfx(S_PUFF); }
        ch_cring++; }
    if (t0 < 9.6f && t >= 9.6f) { ch_head_c(&p, 0, 0.45f, 0, e); fx_popup_at(e[0], e[1], e[2], "kha! kha!", C_SUMI); sfx(S_SNIFF); }
    if (t0 < 12.9f && t >= 12.9f) lantern_photo("72 A smoke with Chispa");
    if (t0 < 12.4f && t >= 12.4f) { ch_head_c(&p, 0, 0.45f, 0, e); fx_popup_at(e[0], e[1], e[2], "♥", C_TOMATO); }
    if (t0 < 13.9f && t >= 13.9f) { ch_tip_t(&p, e); for (int i = 0; i < 3; i++) fx_smoke(e[0], 0.25f, e[2]); ch_tip_c(&p, e); for (int i = 0; i < 3; i++) fx_smoke(e[0], 0.25f, e[2]); }   /* stubbed out on the step */
    if (t0 < 14.4f && t >= 14.4f) { ch_head_c(&p, 0, 0.45f, 0, e); fx_popup_at(e[0], e[1], e[2], "Woof.", C_SUMI); sfx(S_BARK); }
    if (t0 < 14.7f && t >= 14.7f) { lpt(CH_TX, CH_Y, CH_Z, p.tyaw, 0.78f, 0.6f, 1.3f, 0, e); fx_popup_at(e[0], e[1], e[2], "Woof!", C_SUMI); sfx(S_BARK); }
    if (t >= CH_END && ug_replay >= 0) plat_quit();
    if (t >= CH_END) { ch_t = -99; ch_out = 0.35f; fx_reset(); tf.x = chw.x - 1.0f; tf.z = chw.z - 0.3f; tf.yaw = 0; tf.idle = 0; chw.mode = 2; }
}
static void stoop_draw(void) {
    float t = ch_t, e[3]; ChPose p = ch_pose(t);
    static const float eye[3] = { 2.3f, 1.3f, -2.5f }, at[3] = { 0.05f, 0.68f, 0.45f };
    r_begin(RGB(10,12,22)); r_fog(8, 22, RGB(10,12,22)); d_cam_set(38, eye, at);
    lights_reset(0.2f, 0.22f, 0.32f);
    light_add(0, 2.2f, 0.3f, 4.2f, 1.0f, 0.72f, 0.42f);                     /* the lamp over the door */
    light_add(-3.6f, 3.6f, -1.2f, 6.5f, 0.85f, 0.55f, 0.22f);              /* a sodium street lamp */
    float fl = 0.8f + 0.2f * sinf(g_time * 41) * sinf(g_time * 23), mf[3] = { 0, 0, 0 }; int flame = t > 3.6f && t < 6.0f;
    if (flame) { if (t > 3.8f && t < 4.9f) ch_tip_c(&p, mf); else if (t > 5.3f) ch_tip_t(&p, mf); else ch_match_t(&p, mf); light_add(mf[0], mf[1], mf[2] - 0.1f, 1.8f, 1.3f * fl, 0.85f * fl, 0.35f * fl); }
    if (p.tember > 0) { ch_tip_t(&p, e); light_add(e[0], e[1], e[2] - 0.05f, 0.5f + p.tember * 0.6f, 0.9f * p.tember, 0.35f * p.tember, 0.08f * p.tember); }
    if (p.cember > 0) { ch_tip_c(&p, e); light_add(e[0], e[1], e[2] - 0.05f, 0.4f + p.cember * 0.5f, 0.9f * p.cember, 0.35f * p.cember, 0.08f * p.cember); }
    d_blend(0); d_tex(-1);
    for (int z = -8; z < 2; z++) for (int x = -8; x < 8; x++) {             /* the courtyard: asphalt under old snow */
        unsigned h = hsh(x + 40, z + 40), c = h % 5 < 2 ? RGB(196,200,214) : h % 5 == 2 ? RGB(130,132,144) : RGB(74,74,82);
        float q[4][3] = { { x, 0, z }, { x + 1, 0, z }, { x + 1, 0, z + 1 }, { x, 0, z + 1 } }; d_quad(q, c, 1, 0, 0, 1, 1); }
    d_tex(T_PAPER);
    for (int y = 0; y < 4; y++) for (int x = -5; x < 6; x++) {              /* the panel block: big grey slabs, a window in each */
        unsigned h = hsh(x + 9, y + 3), c = (h >> 3) % 3 == 0 ? RGB(150,148,140) : (h >> 3) % 3 == 1 ? RGB(138,138,134) : RGB(160,156,146);
        float x0 = x * 1.6f, y0 = y * 1.4f, q[4][3] = { { x0, y0 + 1.36f, 1.2f }, { x0 + 1.56f, y0 + 1.36f, 1.2f }, { x0 + 1.56f, y0, 1.2f }, { x0, y0, 1.2f } };
        d_quad(q, c, 0.9f, 0, 0, 1, 1);
        if (y >= 1 && !(x == -1 || x == 0) ) { int lit = h % 3 != 0;
            d_box_glow(x0 + 0.8f, y0 + 0.7f, 1.17f, 0.7f, 0.62f, 0.02f, lit ? (h % 7 == 0 ? RGB(150,190,230) : RGB(250,196,110)) : RGB(30,34,50));
            d_box(x0 + 0.8f, y0 + 0.36f, 1.12f, 0.8f, 0.05f, 0.1f, RGB(200,204,214)); } }          /* snow on the sills */
    d_tex(-1);
    d_box(0, 1.05f, 1.17f, 1.1f, 2.1f, 0.06f, RGB(86,56,40)); d_box_glow(0, 1.6f, 1.13f, 0.5f, 0.3f, 0.02f, RGB(240,190,110));   /* the front door */
    d_box(0, 2.35f, 0.75f, 2.6f, 0.12f, 1.0f, RGB(120,120,118)); d_box(0, 2.43f, 0.75f, 2.6f, 0.05f, 1.0f, RGB(220,224,232));  /* the canopy, snow on top */
    d_box_glow(0, 2.26f, 0.65f, 0.28f, 0.05f, 0.2f, RGB(255,222,150));
    d_box(0, 0.1f, 0.6f, 2.8f, 0.2f, 1.2f, RGB(118,116,112)); d_box(-1.15f, 0.215f, 0.25f, 0.45f, 0.03f, 0.35f, RGB(214,218,228)); d_box(1.2f, 0.215f, 0.9f, 0.35f, 0.03f, 0.4f, RGB(214,218,228));   /* the step */
    d_box(-3.6f, 1.9f, -1.2f, 0.1f, 3.8f, 0.1f, RGB(50,50,56)); d_box(-3.35f, 3.8f, -1.2f, 0.6f, 0.08f, 0.1f, RGB(50,50,56)); d_box_glow(-3.1f, 3.72f, -1.2f, 0.36f, 0.08f, 0.22f, RGB(255,190,90));   /* street lamp */
    d_box(2.9f, 1.8f, 0.1f, 0.16f, 3.6f, 0.16f, RGB(222,220,212)); for (int i = 0; i < 4; i++) d_box(2.9f, 0.5f + i * 0.8f, 0.01f, 0.17f, 0.06f, 0.02f, RGB(30,30,30));   /* a birch */
    d_box(2.1f, 0.15f, -0.4f, 1.0f, 0.3f, 0.7f, RGB(214,218,228)); d_box(-2.3f, 0.12f, -0.2f, 0.9f, 0.24f, 0.6f, RGB(206,210,222));   /* snow banks */
    d_box(-1.5f, 0.4f, 0.9f, 0.45f, 0.8f, 0.45f, RGB(60,84,70)); d_box(-1.5f, 0.82f, 0.9f, 0.47f, 0.05f, 0.47f, RGB(214,218,228));   /* the bin */
    m_toffee_sit(CH_TX, CH_Y, CH_Z, p.tyaw, p.tlean, sinf(g_time * 3) * 0.3f, p.tflags, p.tember);
    m_chispa_sit(CH_CX, CH_Y, CH_Z, -1.5708f, p.cturn, p.clean, p.cflags, p.cember, g_time * (t > 12.0f && t < 13.9f ? 14 : 5));
    d_pivot(0, 0, 0, 0, 1);
    if (t > 2.4f && t < 3.2f) {                                              /* the papirosa, tossed over to Chispa */
        float a[3], b[3], u = ch_ease(2.4f, 3.2f, t); ch_paw_t(&p, a); ch_head_c(&p, 0.31f, -0.09f, 0.04f, b);
        d_box(a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u + sinf(u * 3.14159f) * 0.35f, a[2] + (b[2] - a[2]) * u, 0.12f, 0.025f, 0.025f, C_WASHI); }
    else if (t > 1.9f && t <= 2.4f) { float a[3]; ch_paw_t(&p, a); d_box(a[0], a[1] + 0.04f, a[2], 0.12f, 0.025f, 0.025f, C_WASHI); }
    fx_draw_solid();
    d_tex(T_DOT); d_blend(1);
    for (int i = 0; i < 70; i++) {                                           /* snow */
        unsigned h = hsh(i, 7); float sp = 0.35f + (h % 100) / 250.0f, off = (h >> 8) % 1000 / 100.0f;
        float y = 4.0f - fmodf(g_time * sp + off, 4.2f), x = -3.5f + (h >> 4) % 700 / 100.0f + sinf(g_time * 0.8f + i) * 0.15f, z = -2.0f + (h >> 12) % 300 / 100.0f;
        d_billboard(x, y, z, 0.05f, RGBA(240,242,250,210)); }
    d_blend(2);
    if (flame) { d_billboard(mf[0], mf[1] + 0.03f, mf[2] - 0.02f, 0.16f * fl, RGBA(255,200,90,230)); d_billboard(mf[0], mf[1] + 0.03f, mf[2] - 0.02f, 0.55f * fl, RGBA(255,150,60,90)); }
    d_billboard(0, 2.2f, 0.6f, 2.4f, RGBA(255,200,120,60)); d_billboard(-3.1f, 3.7f, -1.2f, 2.6f, RGBA(255,170,80,60));
    fx_draw_blend();
    d_blend(0); d_flush();
    r_2d();
    fx_draw_2d();
    float a = 1 - t / 0.35f, b = (t - (CH_END - 0.35f)) / 0.35f; if (b > a) a = b;
    if (a > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(clamp01(a) * 255)));
}
static int close_to(float x, float z, float r);
static void flat_draw(void) {
    if (ch_t >= 0) { stoop_draw(); return; }
    /* the window scene cuts (through a short blink) to a camera outside the building, looking back at her in the window */
    static const float eye0[3] = { 6.5f, 6.4f, 15.2f }, at0[3] = { 6.5f, 1.0f, 3.7f }, eye1[3] = { 8.4f, 2.5f, -2.6f }, at1[3] = { 6.6f, 2.05f, 0.1f };
    int outside = tf.sc > 1.05f && tf.sc < 14.8f;
    const float *eye = outside ? eye1 : eye0, *at = outside ? at1 : at0;
    int warm = sv.momo_dead + sv.foreman_dead + sv.chief_dead + sv.ataman_dead + sv.chair_dead * 2;                              /* how many floors of the block have heat again */
    r_begin(RGB(8,7,11)); r_fog(19, 36, RGB(8,7,11)); d_cam_set(44, eye, at);
    lights_reset(0.24f, 0.25f, 0.33f);
    light_add(8.0f, 2.8f, 5.0f, 6.0f, 0.42f, 0.34f, 0.28f);
    light_add(12.3f, 2.0f, 6.6f, 5.0f, 0.75f, 0.52f, 0.3f);              /* the lamp by the sofa */
    { float tw = 0.85f + 0.15f * sinf(g_time * 2.3f); light_add(11.6f, 1.8f, 1.6f, 4.6f, 0.75f * tw, 0.5f * tw, 0.32f * tw); }   /* the tree lights */
    light_add(0.9f, 2.3f, 1.3f, 7.5f, 1.05f, 0.78f, 0.46f);
    light_add(6.2f, 2.4f, 1.0f, 4.6f, 0.22f, 0.28f, 0.5f);
    if (warm) light_add(6.2f, 0.6f, 0.8f, 2.6f, 0.6f, 0.25f, 0.1f);
    light_add(6.8f, 3.2f, -1.6f, 3.2f, 0.22f, 0.27f, 0.45f);               /* moonlight through the window */
    if (tf.sc > 0) { float e[3]; ember_pos(tf.sc, e);
        if (tf.sc > 5.4f && tf.sc < 6.6f) light_add(e[0], e[1], e[2] + 0.1f, 1.7f, 1.3f, 0.85f, 0.35f);       /* match */
        else { float em = sc_ember(tf.sc); if (em > 0) light_add(e[0], e[1], e[2] + 0.05f, 0.5f + em * 0.6f, 0.9f * em, 0.35f * em, 0.08f * em); } }
    d_blend(0); d_tex(T_WOOD);
    for (int z = 0; z < ROOM_D; z++) for (int x = 0; x < ROOM_W; x++) { float f[4][3] = { { x, 0, z }, { x + 1, 0, z }, { x + 1, 0, z + 1 }, { x, 0, z + 1 } }; d_quad(f, RGB(150,104,70), 1, 0, 0, 1, 1); }
    d_tex(T_PAPER);
    for (int y = 0; y < 4; y++) { unsigned c = y == 0 ? RGB(92,104,100) : RGB(120,146,140);
        for (int x = 0; x < ROOM_W; x++) if (!(x >= 5 && x <= 7 && y >= 1)) wall_tile(x, y, 0, x + 1, y + 1, 0, c, 0.9f);
        if (y == 1) { wall_tile(5, 1, 0, 8, 1.4f, 0, c, 0.9f); wall_tile(5, 3.4f, 0, 8, 4, 0, c, 0.9f); wall_tile(7.4f, 1.4f, 0, 8, 3.4f, 0, c, 0.9f);
            wall_tile(5.0f, 1.4f, -0.3f, 5.0f, 3.4f, 0, c, 0.6f); wall_tile(7.4f, 3.4f, -0.3f, 7.4f, 1.4f, 0, c, 0.6f);   /* reveal: the wall is thick */
            float top[4][3] = { { 5.0f, 3.4f, 0 }, { 7.4f, 3.4f, 0 }, { 7.4f, 3.4f, -0.3f }, { 5.0f, 3.4f, -0.3f } }; d_quad(top, c, 0.5f, 0, 0, 1, 1); }
        for (int z = 0; z < ROOM_D; z++) { wall_tile(0, y, z, 0, y + 1, z + 1, c, 0.7f); wall_tile(ROOM_W, y, z + 1, ROOM_W, y + 1, z, c, 0.7f); } }
    d_tex(-1);
    /* outside: night sky, the moon, the blocks across the yard (more lit windows once the heat is back), falling snow.
       Drawn with far fog so it stays visible from the room camera. */
    d_flush(); r_fog(40, 80, RGB(8,7,11));
    { float q[4][3] = { { -4, 12, -9 }, { 16, 12, -9 }, { 16, 2.6f, -9 }, { -4, 2.6f, -9 } }; d_quad_raw(q, RGB(16,20,48));
      float h[4][3] = { { -4, 2.6f, -9 }, { 16, 2.6f, -9 }, { 16, -6, -9 }, { -4, -6, -9 } }; d_quad_raw(h, RGB(30,32,66)); }
    d_pivot(0, 0, 0, 0, 1); d_box_glow(8.3f, 5.3f, -8.6f, 0.62f, 0.62f, 0.05f, C_WASHI);
    for (int b = 0; b < 5; b++) { float bx = -0.6f + b * 2.6f, bw = 2.1f, top = 2.6f + (hsh(b, 3) % 100) / 30.0f, bz = -5.0f - (b & 1) * 0.8f;
        float q[4][3] = { { bx, top, bz }, { bx + bw, top, bz }, { bx + bw, -6, bz }, { bx, -6, bz } }; d_quad_raw(q, b & 1 ? RGB(30,34,62) : RGB(38,42,74));
        for (int r = 0; r < (int)((top + 6) / 0.42f); r++) for (int c = 0; c < 6; c++) { unsigned hh = hsh(b * 16 + c, r);
            int on = warm >= 3 ? (hh % 3 != 0) : warm >= 2 ? (hh % 2 == 0) : warm ? (hh % 3 == 0) : (hh % 9 == 0); if (!on) continue;
            float wx = bx + 0.14f + c * 0.32f, wy = -5.8f + r * 0.42f, w[4][3] = { { wx, wy + 0.2f, bz + 0.01f }, { wx + 0.16f, wy + 0.2f, bz + 0.01f }, { wx + 0.16f, wy, bz + 0.01f }, { wx, wy, bz + 0.01f } };
            d_quad_raw(w, (hh >> 8) % 3 ? RGB(250,200,110) : RGB(240,170,180)); } }
    d_tex(T_DOT); d_blend(2); d_billboard(8.3f, 5.3f, -8.5f, 2.6f, RGBA(150,170,230,60)); d_blend(1);
    for (int i = 0; i < 40; i++) { float fx = 4.2f + (hsh(i, 1) % 400) / 100.0f, fz = -0.4f - (hsh(i, 2) % 380) / 100.0f, sp = 0.35f + (hsh(i, 3) % 40) / 100.0f;
        float fy = 4.6f - fmodf(g_time * sp + (hsh(i, 4) % 600) / 100.0f, 6.0f); d_billboard(fx + sinf(g_time + i) * 0.08f, fy, fz, 0.06f, RGBA(230,232,240,170)); }
    d_blend(0); d_tex(-1); d_flush(); r_fog(14, 30, RGB(8,7,11));
    if (outside) {                                                          /* the outside of the block: concrete panels, other people's windows */
        static const float px[4] = { -4, 5.0f, 7.4f, 13 }, py[4] = { -4, 1.4f, 3.4f, 9 };
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { if (i == 1 && j == 1) continue;
            float q[4][3] = { { px[i], py[j + 1], -0.3f }, { px[i + 1], py[j + 1], -0.3f }, { px[i + 1], py[j], -0.3f }, { px[i], py[j], -0.3f } }; d_quad(q, RGB(150,152,160), 0.8f, 0, 0, 1, 1); }
        for (int s = -1; s <= 3; s++) { float y = 0.6f + s * 3.0f, q[4][3] = { { -4, y + 0.05f, -0.31f }, { 13, y + 0.05f, -0.31f }, { 13, y, -0.31f }, { -4, y, -0.31f } }; d_quad_raw(q, RGB(30,32,40)); }   /* panel seams, clear of her window */
        for (int s = -1; s <= 3; s++) { float x = 1.2f + s * 3.6f, y0 = (x > 4.9f && x < 7.5f) ? 3.4f : -4; float q[4][3] = { { x, 9, -0.31f }, { x + 0.05f, 9, -0.31f }, { x + 0.05f, y0, -0.31f }, { x, y0, -0.31f } }; d_quad_raw(q, RGB(30,32,40));
            if (y0 > 0) { float r[4][3] = { { x, 1.4f, -0.31f }, { x + 0.05f, 1.4f, -0.31f }, { x + 0.05f, -4, -0.31f }, { x, -4, -0.31f } }; d_quad_raw(r, RGB(30,32,40)); } }
        for (int fl = -1; fl <= 1; fl++) for (int c = 0; c < 4; c++) { if (fl == 0 && c == 2) continue;           /* the neighbours' windows */
            float wx = -2.6f + c * 3.0f + (c >= 2 ? 1.6f : 0), wy = 1.4f + fl * 3.0f; unsigned hh = hsh(c + 7, fl + 5);
            float f[4][3] = { { wx - 0.08f, wy + 2.08f, -0.32f }, { wx + 2.08f, wy + 2.08f, -0.32f }, { wx + 2.08f, wy - 0.08f, -0.32f }, { wx - 0.08f, wy - 0.08f, -0.32f } }; d_quad_raw(f, RGB(196,192,184));
            float g[4][3] = { { wx, wy + 2, -0.33f }, { wx + 2, wy + 2, -0.33f }, { wx + 2, wy, -0.33f }, { wx, wy, -0.33f } };
            d_quad_raw(g, (warm >= 3 ? hh % 7 != 0 : warm >= 2 ? hh % 4 != 0 : warm ? hh % 2 : hh % 4 == 0) ? RGB(200,150,80) : RGB(18,20,34)); }
    }
    d_pivot(0, 0, 0, 0, 1);
    d_box(6.2f, 1.36f, 0.44f, 2.8f, 0.08f, 0.88f, RGB(214,208,196)); d_box(6.2f, 3.45f, 0.08f, 2.7f, 0.12f, 0.16f, RGB(214,208,196));   /* deep inner sill */
    d_box(6.2f, 1.37f, -0.2f, 2.5f, 0.05f, 0.34f, RGB(120,124,132)); d_box(6.2f, 1.41f, -0.22f, 2.4f, 0.03f, 0.28f, RGB(220,224,232));   /* tin outer sill, snow on it */
    d_box(4.95f, 2.4f, 0.08f, 0.12f, 2.1f, 0.16f, RGB(214,208,196)); d_box(7.45f, 2.4f, 0.08f, 0.12f, 2.1f, 0.16f, RGB(214,208,196)); d_box(6.2f, 2.4f, 0.06f, 0.07f, 2.0f, 0.1f, RGB(214,208,196));
    float wo = tf.sc > 0 ? sc_window(tf.sc) : 0, wa = -wo * 1.75f;           /* right-hand sash, hinged at the right */
    d_pivot(7.4f, 0, 0.08f, wa, 1);
    d_box(-0.6f, 3.34f, 0, 1.2f, 0.08f, 0.08f, RGB(214,208,196)); d_box(-0.6f, 1.5f, 0, 1.2f, 0.08f, 0.08f, RGB(214,208,196));
    d_box(-1.14f, 2.42f, 0, 0.08f, 1.9f, 0.08f, RGB(214,208,196)); d_box(-0.06f, 2.42f, 0, 0.08f, 1.9f, 0.08f, RGB(214,208,196));
    d_pivot(0, 0, 0, 0, 1);
    for (int i = 0; i < 9; i++) d_box(5.1f + i * 0.27f, 0.6f, 0.26f, 0.17f, 0.76f, 0.2f, warm ? RGB(232,190,170) : RGB(190,188,182));       /* radiator */
    for (int s = -1; s < 3; s++) d_box(2.0f, 1.5f + s * 0.8f, 0.3f, 3.0f, 0.08f, 0.56f, RGB(120,80,52));                                       /* the shelf of found things */
    for (int i = 0; i < LOST_COUNT; i++) { int got = sv.lost_returned >> i & 1, row = things[i].layer, k = i - (row == 3 ? LOST_BRACELET : row == 2 ? LOST_GREENCARD : row ? LOST_LIGHTER : 0);   /* Lupe's on the middle shelf, Greg's on the bottom one */
        static const unsigned col[LOST_COUNT] = { RGB(190,190,200), RGB(230,220,190), RGB(60,90,190), RGB(130,60,50), RGB(214,170,70), RGB(60,120,80), RGB(84,96,92), RGB(150,170,190), RGB(240,220,150), RGB(120,190,130), RGB(150,100,60), RGB(50,80,180), RGB(200,40,50), RGB(236,170,170), RGB(228,71,47), RGB(243,237,225), RGB(240,120,150), RGB(200,204,214), RGB(150,110,200), RGB(110,66,44), RGB(246,204,60), RGB(238,240,240), RGB(28,28,30) };
        if (row == LAYER_GARDEN) continue;                                    /* Anna's two live on the windowsill, not the shelf */
        float sx = row ? 0.8f + k * 0.56f : 0.9f + k * 0.72f, sy = row == 3 ? 0.86f : row == 2 ? 3.27f : row ? 1.66f : 2.47f;
        d_box(sx, sy, 0.3f, i == 1 || i == LOST_LOGBOOK ? 0.3f : 0.22f, i == 3 || i == LOST_THERMOS ? 0.3f : 0.22f, 0.12f, got ? col[i] : RGB(36,32,36)); }
    if (sv.merc_thanks) { d_box(3.3f, 3.24f, 0.3f, 0.16f, 0.2f, 0.16f, RGB(120,84,54)); d_box(3.3f, 3.37f, 0.3f, 0.2f, 0.06f, 0.2f, RGB(60,150,140)); }   /* the stamp, turned to APPROVED */
    { float r1[4][3] = { { 4.6f, 0.01f, 2.8f }, { 10.8f, 0.01f, 2.8f }, { 10.8f, 0.01f, 6.4f }, { 4.6f, 0.01f, 6.4f } }; d_quad(r1, RGB(170,48,44), 1, 0, 0, 1, 1);
      float r2[4][3] = { { 4.9f, 0.02f, 3.1f }, { 10.5f, 0.02f, 3.1f }, { 10.5f, 0.02f, 6.1f }, { 4.9f, 0.02f, 6.1f } }; d_quad(r2, RGB(210,150,64), 1, 0, 0, 1, 1);
      float r3[4][3] = { { 5.2f, 0.03f, 3.4f }, { 10.2f, 0.03f, 3.4f }, { 10.2f, 0.03f, 5.8f }, { 5.2f, 0.03f, 5.8f } }; d_quad(r3, RGB(150,40,40), 1, 0, 0, 1, 1); }
    d_box(BED_X, 0.14f, BED_Z, 1.2f, 0.28f, 1.0f, RGB(140,100,60)); d_box(BED_X, 0.3f, BED_Z, 0.95f, 0.08f, 0.75f, C_TOMATO);                /* dog bed */
    flat_decor();
    d_box(0.7f, 1.2f, 1.2f, 0.07f, 2.4f, 0.07f, RGB(60,50,46)); d_box_glow(0.7f, 2.35f, 1.2f, 0.56f, 0.44f, 0.56f, RGB(250,196,110));        /* floor lamp */
    /* the hole under the floorboards */
    { float hq[4][3] = { { 1.3f, 0.02f, 4.7f }, { 2.5f, 0.02f, 4.7f }, { 2.5f, 0.02f, 5.9f }, { 1.3f, 0.02f, 5.9f } }; d_quad_raw(hq, RGB(4,3,5)); }
    d_box(1.0f, 0.06f, 5.3f, 0.5f, 0.1f, 1.3f, RGB(124,84,56)); d_box(1.9f, 0.14f, 6.2f, 1.0f, 0.28f, 0.5f, RGB(110,78,56));
    d_box(1.7f, 0.5f, 4.74f, 0.06f, 1.0f, 0.06f, RGB(120,90,60)); d_box(2.1f, 0.5f, 4.74f, 0.06f, 1.0f, 0.06f, RGB(120,90,60)); d_box(1.9f, 0.4f, 4.74f, 0.4f, 0.05f, 0.05f, RGB(120,90,60)); d_box(1.9f, 0.75f, 4.74f, 0.4f, 0.05f, 0.05f, RGB(120,90,60));
    if (sv.lupe > 0) m_lupe(LUPE_X, LUPE_Z, 2.2f, 0);
    if (sv.greg > 0) { m_greg(GREG_X, GREG_Z, 1.75f, 0, g_time);
        if (sv.greg_thanks) { d_pivot(GREG_X + 0.62f, 0, GREG_Z + 0.1f, 0.3f, 1); d_box(0, 0.5f, 0, 0.09f, 1.0f, 0.09f, RGB(150,150,156)); d_box(0.06f, 1.0f, 0, 0.26f, 0.2f, 0.1f, RGB(196,52,44)); } }   /* his wrench, back */
    if (sv.merc > 0) m_mercedes(MERC_X, MERC_Z, 0.35f, 0);
    if (sv.sammy > 0) m_sammy(SAMMY_X, SAMMY_Z, 2.3f, 0);
    if (ANNA_HOME) { int at_win = tf.sc > 6.0f && tf.sc < 14.4f && (sv.lost_returned >> LOST_CHAPMAN & 1);
        d_pivot(11.6f, 0, 5.95f, -0.5f, 1); d_box(-0.2f, 0.7f, 0, 0.06f, 1.4f, 0.06f, RGB(150,104,62)); d_box(0.2f, 0.7f, 0, 0.06f, 1.4f, 0.06f, RGB(150,104,62)); d_box(0, 1.1f, 0.06f, 0.7f, 0.7f, 0.05f, C_WASHI);       /* her big print on its stand: the block, with every window lit */
        d_box_glow(0, 1.05f, 0.09f, 0.4f, 0.5f, 0.01f, RGB(120,124,150)); for (int k = 0; k < 6; k++) d_box_glow(-0.12f + (k % 3) * 0.12f, 0.95f + (k / 3) * 0.18f, 0.1f, 0.06f, 0.08f, 0.01f, RGB(250,200,110));
        if (at_win) { m_anna_y = 0.42f; m_anna(5.7f, 0.5f, -1.5708f, 0); m_anna_y = 0; d_tex(T_DOT); d_blend(2); d_billboard(5.72f, 2.08f, 0.28f, 0.14f, RGBA(255,120,50,200)); d_blend(0); d_tex(-1); }
        else m_anna(ANNA_X, ANNA_Z, 2.2f, 0);
        d_pivot(0, 0, 0, 0, 1);
        if (sv.lost_returned >> LOST_DUCK & 1) { d_box(5.2f, 1.47f, 0.62f, 0.2f, 0.13f, 0.14f, RGB(246,204,60)); d_box(5.27f, 1.58f, 0.62f, 0.12f, 0.11f, 0.11f, RGB(246,204,60)); d_box(5.35f, 1.57f, 0.62f, 0.06f, 0.04f, 0.06f, RGB(236,120,40)); }   /* the duck, supervising */
        if (sv.lost_returned >> LOST_CHAPMAN & 1) d_box(5.5f, 1.44f, 0.66f, 0.16f, 0.06f, 0.11f, RGB(110,66,44));
        if (sv.lost_returned >> LOST_ELOREA & 1) { d_box(6.45f, 1.53f, 0.66f, 0.15f, 0.22f, 0.12f, RGB(238,240,240)); d_box(6.45f, 1.69f, 0.66f, 0.13f, 0.08f, 0.1f, RGB(34,32,34)); }   /* the perfume, */
        if (sv.lost_returned >> LOST_MIYAGI & 1) { d_box(6.8f, 1.6f, 0.66f, 0.34f, 0.34f, 0.04f, RGB(200,198,190)); d_box(6.9f, 1.62f, 0.62f, 0.3f, 0.3f, 0.03f, RGB(28,28,30)); } }   /* and the record leaning on the frame */
    if (sv.momo_dead) {                                                     /* trotting about, sat on her bed, or sat wagging hard at Toffee */
        float ex = chw.tx - chw.x, ez = chw.tz - chw.z; int moving = chw.mode == 0 && ex * ex + ez * ez > 0.01f;
        if (moving) m_chispa(chw.x, chw.z, chw.yaw, chw.walk);
        else { int onbed = fabsf(chw.x - BED_X) < 0.6f && fabsf(chw.z - BED_Z) < 0.55f; m_chispa_sit(chw.x, onbed ? 0.34f : 0, chw.z, chw.yaw, 0, 0, 0, 0, g_time * (chw.mode == 2 ? 16 : 3)); } }
    if (tf.sc > 0) window_scene_draw(); else m_toffee(tf.x, 0, tf.z, tf.yaw, tf.walk, 0);
    if (sv.ribbon_given && tf.sc <= 0) { d_pivot(tf.x, 0, tf.z, tf.yaw, 0.78f); d_box_glow(0.5f, 0.5f, 0.23f, 0.12f, 0.16f, 0.03f, RGB(60,90,190)); }
    fx_draw_solid();
    { float wa = tf.sc > 0 ? -sc_window(tf.sc) * 1.75f : 0, c = cosf(wa), sn = sinf(wa); unsigned gl = RGBA(150,180,230,34);   /* window glass */
      d_tex(-1); d_blend(1);
      float l[4][3] = { { 5.04f, 3.32f, 0.08f }, { 6.16f, 3.32f, 0.08f }, { 6.16f, 1.52f, 0.08f }, { 5.04f, 1.52f, 0.08f } }; d_quad_raw(l, gl);
      if (!sv.ataman_dead && !sv.chair_dead) { unsigned fr = RGBA(226,238,250,120);                /* frost flowers in the corners, until the Frozen Spring is saved */
          float a[4][3] = { { 5.04f, 2.1f, 0.075f }, { 5.5f, 1.52f, 0.075f }, { 5.04f, 1.52f, 0.075f }, { 5.04f, 1.52f, 0.075f } }; d_quad_raw(a, fr);
          float b[4][3] = { { 5.7f, 3.32f, 0.075f }, { 6.16f, 3.32f, 0.075f }, { 6.16f, 2.8f, 0.075f }, { 6.16f, 2.8f, 0.075f } }; d_quad_raw(b, fr);
          float e[4][3] = { { 5.04f, 3.32f, 0.075f }, { 5.34f, 3.32f, 0.075f }, { 5.04f, 3.0f, 0.075f }, { 5.04f, 3.0f, 0.075f } }; d_quad_raw(e, fr); }
      float x0 = 7.4f - 1.12f * c, z0 = 0.08f - 1.12f * sn, x1 = 7.4f - 0.08f * c, z1 = 0.08f - 0.08f * sn;
      float r[4][3] = { { x0, 3.32f, z0 }, { x1, 3.32f, z1 }, { x1, 1.52f, z1 }, { x0, 1.52f, z0 } }; d_quad_raw(r, gl); d_blend(0); }
    fx_draw_blend();
    d_tex(T_DOT); d_blend(2); d_billboard(0.7f, 2.35f, 1.3f, 3.2f, RGBA(255,180,90,70)); d_billboard(12.4f, 2.2f, 6.6f, 2.8f, RGBA(255,170,110,60));
    d_billboard(11.7f, 3.0f, 1.3f, 1.2f, RGBA(255,220,120,120)); d_billboard(11.7f, 1.6f, 1.6f, 3.6f, RGBA(255,200,140,30));
    if (!(tf.sc > 1.05f && tf.sc < 14.8f)) {                                /* halos on the string lights (not from the camera outside) */
        bulb_glow(0.2f, 0.06f, 4.8f, 0.06f, 16, 3.8f, 0.14f, 0); bulb_glow(7.6f, 0.06f, 12.8f, 0.06f, 18, 3.8f, 0.14f, 2); bulb_glow(5.0f, 0.1f, 7.4f, 0.1f, 8, 3.62f, 0.05f, 4);
        bulb_glow(0.06f, 0.3f, 0.06f, 8.6f, 24, 3.8f, 0.14f, 1); bulb_glow(12.94f, 0.3f, 12.94f, 8.6f, 24, 3.8f, 0.14f, 3); }
    d_blend(0); d_flush();
    r_2d();
    fx_draw_2d();
    if (tf.sc > 0) { float a = 1 - fabsf(tf.sc - 1.05f) / 0.2f, b = 1 - fabsf(tf.sc - 14.8f) / 0.2f; if (b > a) a = b;
        if (a > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(a * 255))); }
    if (ch_t > -1 && ch_t < 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(clamp01((ch_t + 0.3f) / 0.3f) * 255)));     /* into Chispa's smoke */
    if (ch_out > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(clamp01(ch_out / 0.35f) * 255)));
}
static void flat_hud(void) {
    if (ch_t > -1) return;
    char b[48]; snprintf(b, sizeof b, "%d", sv.cigs); int w = ui_text_w(b);
    ui_frame(SCR_W - 44 - w, 6, 38 + w, 22, C_SUMI, C_WASHI); ui_rect(SCR_W - 38 - w, 14, 14, 5, C_WASHI); ui_rect(SCR_W - 38 - w, 14, 4, 5, RGB(214,150,70)); ui_text(SCR_W - 14 - w, 9, b, C_MUSTARD);
    for (int who = 1; who <= 3 && tf.sc <= 0; who++) if (seller_home(who) && way_for(who) >= 0) {   /* a bobbing ! over whoever sells the way down */
        static const float hx[4] = { 0, GREG_X, MERC_X, SAMMY_X }, hz[4] = { 0, GREG_Z, MERC_Z, SAMMY_Z }, hy[4] = { 0, 2.35f, 2.05f, 1.75f }; float sx, sy;
        if (world_to_screen(hx[who], hy[who], hz[who], &sx, &sy)) { float b = sinf(flat_t * 5) * 3; sy += b;
            ui_rect(sx - 9, sy - 11, 18, 22, C_SUMI); ui_rect(sx - 7, sy - 9, 14, 18, C_MUSTARD); ui_text_c(sx, sy - 9, "!", C_SUMI); } }
    if (prompt) { int pw = ui_text_w(prompt); ui_rect(240 - pw / 2 - 8, SCR_H - 34, pw + 16, 22, C_TOMATO); ui_text_c(240, SCR_H - 31, prompt, C_WASHI); }
    if (stamp_t > 0) { ui_frame(150, 96, 180, 44, C_WASHI, C_TOMATO); ui_frame(153, 99, 174, 38, C_WASHI, C_TOMATO); ui_text_c(240, 102, "Don't tell Anna.", C_TOMATO); ui_text_c(240, 120, "(new stamp)", C_GREY); }
}
static int close_to(float x, float z, float r) { float dx = tf.x - x, dz = tf.z - z; return dx * dx + dz * dz < r * r; }
static void flat_update(float dt) {
    float mx = in.ax, mz = in.ay;
    if (in.held & B_LEFT) mx -= 1; if (in.held & B_RIGHT) mx += 1; if (in.held & B_UP) mz -= 1; if (in.held & B_DOWN) mz += 1;
    float ml = sqrtf(mx * mx + mz * mz); if (ml > 1) { mx /= ml; mz /= ml; }
    fx_update(dt); flat_t += dt; if (stamp_t > 0) stamp_t -= dt;
    int at_window = close_to(6.2f, 1.1f, 1.3f);
    if (tf.sc > 0) { window_scene(dt, ml > 0.1f); prompt = 0; return; }
    if (ch_out > 0) ch_out -= dt;
    if (ch_t > -1) { chispa_scene(dt); prompt = 0; return; }
    if (ml > 0.1f) {
        tf.yaw = atan2f(mz, mx); tf.walk += dt * 14; tf.idle = 0;
        tf.x += mx * 3.2f * dt; tf.z += mz * 3.2f * dt;
        if (tf.x < 0.9f) tf.x = 0.9f; if (tf.x > 11.5f) tf.x = 11.5f; if (tf.z < 1.0f) tf.z = 1.0f; if (tf.z > 8.3f) tf.z = 8.3f;
        push_out(11.7f, 1.3f, 1.25f); push_out(10.3f, 4.2f, 0.75f); if (tf.x > 11.0f && tf.z > 2.9f && tf.z < 5.3f) tf.x = 11.0f;   /* the tree, the coffee table, the sofa */
        push_out(9.9f, 0.5f, 0.75f);                                    /* the television */
        if (sv.momo_dead) { push_out(BED_X, BED_Z, 0.75f); push_out(chw.x, chw.z, 0.55f); }   /* Chispa's bed, and Chispa */
        if (sv.lupe > 0) push_out(LUPE_X, LUPE_Z, 0.75f);
        if (sv.greg > 0) { float dx = tf.x - GREG_X, dz = tf.z - GREG_Z, d = sqrtf(dx * dx + dz * dz); if (d < 0.85f && d > 0.01f) { tf.x = GREG_X + dx / d * 0.85f; tf.z = GREG_Z + dz / d * 0.85f; } }
        if (sv.merc > 0) { float dx = tf.x - MERC_X, dz = tf.z - MERC_Z, d = sqrtf(dx * dx + dz * dz); if (d < 0.7f && d > 0.01f) { tf.x = MERC_X + dx / d * 0.7f; tf.z = MERC_Z + dz / d * 0.7f; } }
        if (sv.sammy > 0) { float dx = tf.x - SAMMY_X, dz = tf.z - SAMMY_Z, d = sqrtf(dx * dx + dz * dz); if (d < 0.7f && d > 0.01f) { tf.x = SAMMY_X + dx / d * 0.7f; tf.z = SAMMY_Z + dz / d * 0.7f; } }
        if (ANNA_HOME) { float dx = tf.x - ANNA_X, dz = tf.z - ANNA_Z, d = sqrtf(dx * dx + dz * dz); if (d < 0.7f && d > 0.01f) { tf.x = ANNA_X + dx / d * 0.7f; tf.z = ANNA_Z + dz / d * 0.7f; } }
    } else tf.idle += dt;
    if (sv.momo_dead) chispa_wander(dt);
    if (sv.momo_dead && close_to(chw.x, chw.z, 1.4f) && (in.held & B_L) && (in.held & B_R) && (in.pressed & B_TRIANGLE)) { chispa_scene_start(); prompt = 0; return; }
    if (at_window && (tf.idle > 30 || ((in.held & B_L) && (in.held & B_R) && (in.pressed & B_TRIANGLE)))) { window_scene_start(); prompt = 0; return; }
    prompt = 0;
    if (close_to(1.9f, 5.3f, 1.0f)) { prompt = "○ dig";
        if (in.pressed & B_CIRCLE) { if (sv.greg > 0 || sv.momo_dead || sv.ending_seen) { sfx(S_UI); state = G_DIG; sel = 0; } else { sfx(S_HATCH); dig_from = 1; fade_to(start_run); } } }   /* once she knows the Pipes she can choose where to start */
    else if (ANNA_HOME && close_to(ANNA_X, ANNA_Z, 1.05f)) { prompt = "○ talk to Anna"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHOP; shop_who = 4; sel = 0; } }
    else if (sv.lupe > 0 && close_to(LUPE_X, LUPE_Z, 1.3f)) { prompt = "○ talk to Lupe"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHOP; shop_who = 0; sel = 0; } }
    else if (sv.greg > 0 && close_to(GREG_X, GREG_Z, 1.25f)) { prompt = "○ talk to Greg"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHOP; shop_who = 1; sel = 0; } }
    else if (sv.sammy > 0 && close_to(SAMMY_X, SAMMY_Z, 1.15f)) { prompt = "○ talk to Sammy"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHOP; shop_who = 3; sel = 0; } }
    else if (sv.momo_dead && close_to(chw.x, chw.z, 1.4f)) prompt = "L+R+△ a smoke with Chispa";
    else if (sv.merc > 0 && close_to(MERC_X, MERC_Z, 1.15f)) { prompt = "○ talk to Mercedes"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHOP; shop_who = 2; sel = 0; } }
    else if (close_to(2.0f, 1.0f, 1.3f)) { prompt = "○ look at the shelf"; if (in.pressed & B_CIRCLE) { sfx(S_UI); state = G_SHELF; card_open = 0; } }
    else if (at_window) prompt = "L+R+△ a quiet smoke";
}

/* ---------------- Lupe's lessons and Greg's workshop ---------------- */
typedef struct { int bit, cost, needs; const char *name, *desc; } Ware;      /* needs: a tool she must already have */
static const Ware moves[4] = {
    { UP_COMBO, 25, 0, "Bite combo", "The third quick bite hits hard." }, { UP_POUNCE, 40, 0, "Pounce", "× to leap through the rats." },
    { UP_DODGE, 40, 0, "Dodge roll", "○ to roll clear. Nothing can hurt you." }, { UP_CHARGE, 70, 0, "Charged bite", "Hold □, let go: one huge bite." } };
static const Ware tools[5] = {
    { UP_LAMP1, 30, 0, "Bigger oil tank", "A quarter more lamp oil." }, { UP_LAMP2, 60, UP_LAMP1, "Brass reservoir", "Half as much oil again." },
    { UP_SHOVEL1, 35, 0, "Sharpened shovel", "Dig faster." }, { UP_SHOVEL2, 70, UP_SHOVEL1, "Greg's own shovel", "Dig much faster. One day: brick." },
    { UP_BOOTS, 50, 0, "Steam boots", "No steam burns. No slow puddles." } };
static const Ware permits[4] = {
    { UP_WAIVER, 40, 0, "Fine waiver", "Inspectors fine you half as much." }, { UP_PASS, 60, 0, "Transit pass", "Keep 3/4 on a bad end, not half." },
    { UP_PERMIT, 35, 0, "Dog permit", "Turnstiles open for you." }, { UP_NIGHT, 30, 0, "Night permit", "Lamp burns fast. Smokes double." } };
static const Ware skating[4] = {
    { UP_ICEDASH, 40, 0, "Ice dash", "Roll further, ready sooner." }, { UP_SPIN, 50, 0, "Spin", "□ in a roll: bite all round." },
    { UP_JUMP, 45, 0, "Jump", "Pounce clears holes in the ice." }, { UP_KICK, 60, 0, "Wall kick", "Roll into a wall, bounce off it." } };
#define UP_LETTER (1 << 20)                                                  /* not an upgrade: the last row of Anna's list reads the letter again */
static const Ware colours[4] = {
    { UP_ROSE, 30, 0, "Rose filter", "The lamp burns pink." }, { UP_TEAL, 30, 0, "Teal filter", "The lamp burns sea green." },
    { UP_GOLD, 30, 0, "Gold filter", "The lamp burns like six o'clock." }, { UP_LETTER, 0, 0, "The letter", "Read it again." } };
static const char *shop_say;
static const Ware *const shop_wares[5] = { moves, tools, permits, skating, colours }; static const int shop_n[5] = { 4, 5, 4, 4, 4 };
static const char *const shop_txt[5][8] = {       /* header, greeting, has it, too poor, bought, word for owned, footer, locked */
    { "LUPE, 3B", "What'll it be, sausage?", "You know that one already.", "Come back with more smokes.", "Good. Again. Faster.", "learned", "○ learn   × back", "" },
    { "GREG, 1A", "What needs fixing, little one?", "Already done that one. Good work, if I say so.", "Not enough smokes, little one. I'm a working man.", "There. Good as Soviet. Better.", "done", "○ have it done   × back", "One thing at a time. The simple job first." },
    { "MERCEDES, 5C", "What do we need in writing?", "Already filed. In triplicate.", "The advice is free. The stamps are not.", "Signed, stamped, filed. Next.", "filed", "○ file it   × back", "" },
    { "SAMMY, 4D", "What are we working on?", "You've got that one. Looks good.", "Come back with more. Wax isn't free.", "Yes! Again. Bend your knees.", "got it", "○ train   × back", "" },
    { "ANNA", "Pick a colour. I'll fit the filter.", "", "Filters cost. Not much. But they cost.", "There. Go and look at it in the dark.", "off", "○ fit / on / off   × back", "" } };
static void shop_update(void) {
    const Ware *w = shop_wares[shop_who]; int n = shop_n[shop_who];
    if (in.pressed & B_UP) { sel = (sel + n - 1) % n; sfx(S_UI); } if (in.pressed & B_DOWN) { sel = (sel + 1) % n; sfx(S_UI); }
    if (in.pressed & B_CROSS) { state = G_FLAT; shop_say = 0; sfx(S_UI); }
    if ((in.pressed & B_CIRCLE) && shop_who == 4) {                         /* Anna: lamp colours are bought once, then switched on and off; the last row is the letter */
        if (w[sel].bit == UP_LETTER) { shop_say = 0; ending_start(2, 1); }
        else if (sv.upgrades & w[sel].bit) { sv.lamp_col = sv.lamp_col == sel + 1 ? 0 : sel + 1; shop_say = sv.lamp_col ? "That one. Good choice." : "Plain again. Classic."; sfx(S_LANTERN); save_write(); }
        else if (sv.cigs < w[sel].cost) { shop_say = shop_txt[4][3]; sfx(S_HIT); }
        else { sv.cigs -= w[sel].cost; sv.upgrades |= w[sel].bit; sv.lamp_col = sel + 1; shop_say = shop_txt[4][4]; sfx(S_LANTERN); sfx(S_BUY); save_write(); }
    } else if (in.pressed & B_CIRCLE) {
        if ((sv.upgrades & w[sel].bit) && w[sel].bit == UP_NIGHT) { sv.night_on ^= 1; shop_say = sv.night_on ? "Night permit on. Burn fast, earn double." : "Night permit off. Sensible."; sfx(S_UI); save_write(); }   /* hers to switch */
        else if (sv.upgrades & w[sel].bit) shop_say = shop_txt[shop_who][2];
        else if (w[sel].needs && !(sv.upgrades & w[sel].needs)) { shop_say = shop_txt[shop_who][7]; sfx(S_HIT); }
        else if (sv.cigs < w[sel].cost) { shop_say = shop_txt[shop_who][3]; sfx(S_HIT); }
        else { sv.cigs -= w[sel].cost; sv.upgrades |= w[sel].bit; if (w[sel].bit == UP_NIGHT) sv.night_on = 1; shop_say = shop_txt[shop_who][4]; sfx(shop_who == 1 ? S_CLANK : shop_who == 2 ? S_STAMP : shop_who == 3 ? S_SWISH : S_BUY); sfx(S_BUY); save_write(); }
    }
}
static void shop_draw(void) {
    const Ware *wr = shop_wares[shop_who]; int n = shop_n[shop_who]; float pitch = 38;
    float x = 196, y = n == 5 ? 12 : 34, w = 274, h = n == 5 ? 248 : 204; char b[32];
    ui_frame(x, y, w, h, C_WASHI, C_SUMI); ui_rect(x, y, w, 22, C_SUMI); ui_text(x + 8, y + 3, shop_txt[shop_who][0], C_WASHI);
    ui_frame(10, 34, 66, 66, C_SUMI, C_SUMI); ui_image(shop_who == 4 ? T_ANNA : shop_who == 3 ? T_SAMMY : shop_who == 2 ? T_MERC : shop_who ? T_GREG : T_LUPE, 11, 35, 64, 64, 0xffffffffu);
    ui_frame(10, 106, 176, 62, C_WASHI, C_SUMI); int wl = way_for(shop_who); static const char *const wsay[4] = { "", "My own shovel. That breaks the brick.", "The dog permit opens those turnstiles.", "The jump gets you down that hole." };
    ui_text_wrap(16, 110, 164, shop_say ? shop_say : wl >= 0 ? wsay[shop_who] : shop_txt[shop_who][1], 99, C_SUMI);
    for (int i = 0; i < n; i++) { float ry = y + 28 + i * pitch; int own = (sv.upgrades & wr[i].bit) || wr[i].bit == UP_LETTER, locked = wr[i].needs && !(sv.upgrades & wr[i].needs); unsigned tc = i == sel ? C_WASHI : locked ? C_GREY : C_SUMI;
        const char *ow = wr[i].bit == UP_NIGHT ? (sv.night_on ? "on" : "off") : wr[i].bit == UP_LETTER ? "read" : shop_who == 4 ? (sv.lamp_col == i + 1 ? "on" : "off") : shop_txt[shop_who][5];
        if (i == sel) ui_rect(x + 4, ry - 2, w - 8, pitch, C_TOMATO);
        ui_text(x + 10, ry, wr[i].name, tc);
        if (wl >= 0 && wr[i].bit == way[wl].bit) { static const char *const wd[4] = { "", "The way down: breaks the brick.", "The way down: opens turnstiles.", "The way down: clears the hole." };   /* the thing she needs to go on */
            ui_rect(x + 6, ry + 16, w - 12, 15, i == sel ? C_SUMI : C_MUSTARD); ui_text_s(x + 10, ry + 17, wd[shop_who], i == sel ? C_MUSTARD : C_SUMI, 1); }
        else ui_text_s(x + 10, ry + 17, wr[i].desc, i == sel ? C_WASHI : C_GREY, 1);
        if (own) ui_text(x + w - 10 - ui_text_w(ow), ry, ow, i == sel ? C_WASHI : C_TEAL);
        else { snprintf(b, sizeof b, "%d", wr[i].cost); int bw = ui_text_w(b); ui_text(x + w - 10 - bw, ry, b, tc); ui_rect(x + w - 30 - bw, ry + 6, 14, 5, tc); } }
    ui_text(x + 8, y + h - 20, (sv.upgrades & wr[sel].bit) && wr[sel].bit == UP_NIGHT ? "○ on / off   × back" : shop_txt[shop_who][6], C_SUMI);
}
/* ---------------- where to dig: from the top, or straight down Greg's service shaft ---------------- */
static int dig_boss[LAYER_COUNT];                                          /* per row: 1 = start in the beaten guardian's room */
static int dig_can_skip(int l) { return guardian_dead(l) && !(sv.night_shift && sv.ending_seen); }   /* the night shift is a race from the top */
static int dig_n(void) { return sv.anna > 0 ? 5 : sv.sammy > 0 ? 4 : sv.merc > 0 ? 3 : sv.greg > 0 ? 2 : 1; }
static void dig_update(void) {
    int n = dig_n(); static const int from[5] = { 1, 5, 9, 13, 17 };
    if ((in.pressed & B_SQUARE) && sv.ending_seen) { sv.night_shift ^= 1; sfx(sv.night_shift ? S_BELL : S_UI); save_write(); }
    if (in.pressed & B_TRIANGLE) { state = G_RECORDS; sfx(S_UI); return; }
    if (in.pressed & B_UP) { sel = (sel + n - 1) % n; sfx(S_UI); } if (in.pressed & B_DOWN) { sel = (sel + 1) % n; sfx(S_UI); }
    if (in.pressed & B_CROSS) { state = G_FLAT; sfx(S_UI); }
    if ((in.pressed & (B_LEFT | B_RIGHT)) && dig_can_skip(sel)) { dig_boss[sel] ^= 1; sfx(S_UI); }
    if (in.pressed & B_CIRCLE) { dig_from = dig_can_skip(sel) && dig_boss[sel] ? BOSS_FLOOR(sel) : from[sel]; sfx(S_HATCH); state = G_FLAT; fade_to(start_run); }
}
static void dig_draw(void) {
    static const char *name[5] = { "The Cellar", "The Old Pipes", "The Metro", "The Frozen Spring", "The Deep Garden" }, *desc[5] = { "From the top. Momo's room, then the drain.", "Greg's service shaft. Straight to the wet.", "Down the shaft and onto the handcar.", "Through the turnstiles and down the ice.", "Under the lake. Petals on the water." },
        *room[5] = { "Momo's room", "the Foreman", "the Chief", "the Ataman", "boiler room" },
        *bdesc[5] = { "Straight to Momo's room and the drain.", "Straight to the Foreman's office and the arch.", "Straight to the Chief's hall and the turnstiles.", "Straight to the Ataman's lake and his hole.", "Straight down to the boiler room." };
    int n = dig_n(), extra = sv.ending_seen ? 20 : 0; float pitch = n == 5 ? 34 : 38, x = 36, w = 408, h = 50 + n * pitch + extra, y = 136 - h / 2;
    ui_frame(x, y, w, h, C_WASHI, C_SUMI); ui_rect(x, y, w, 22, sv.night_shift && sv.ending_seen ? RGB(40,44,90) : C_SUMI); ui_text(x + 8, y + 3, sv.night_shift && sv.ending_seen ? "WHERE TO DIG?  (night shift)" : "WHERE TO DIG?", C_WASHI);
    for (int i = 0; i < n; i++) { float ry = y + 28 + i * pitch; if (i == sel) ui_rect(x + 4, ry - 2, w - 8, pitch, C_TOMATO);
        int boss = dig_can_skip(i) && dig_boss[i];
        ui_text(x + 12, ry, name[i], i == sel ? C_WASHI : C_SUMI); ui_text_s(x + 12, ry + 15, boss ? bdesc[i] : desc[i], i == sel ? C_WASHI : C_GREY, 1);
        if (dig_can_skip(i)) { const char *t = boss ? room[i] : "from the top"; char b[40]; snprintf(b, sizeof b, "< %s >", t); int tw = ui_text_w(b);
            if (boss) ui_rect(x + w - 16 - tw, ry - 1, tw + 8, 17, i == sel ? C_SUMI : C_MUSTARD);
            ui_text(x + w - 12 - tw, ry, b, boss ? (i == sel ? C_MUSTARD : C_SUMI) : (i == sel ? C_WASHI : C_GREY)); } }
    ui_text(x + 8, y + 30 + n * pitch, dig_can_skip(0) ? "○ dig   < > start   × back   △ records" : "○ dig   × back   △ records", C_SUMI);
    if (sv.ending_seen) ui_text_s(x + 8, y + 50 + n * pitch, sv.night_shift ? "□ night shift: ON. The guardians are back." : "□ night shift: off", sv.night_shift ? C_TOMATO : C_GREY, 1);
}
/* ---------------- records: what there is to beat ---------------- */
static void records_draw(void) {
    static const char *who[5] = { "Momo", "The Foreman", "The Chief Inspector", "The Ice Ataman", "The Chairman" }; const int dead[5] = { sv.momo_dead, sv.foreman_dead, sv.chief_dead, sv.ataman_dead, sv.chair_dead };
    char b[64]; float x = 60, y = 22, w = 360;
    ui_frame(x, y, w, 228, C_WASHI, C_SUMI); ui_rect(x, y, w, 22, C_SUMI); ui_text(x + 8, y + 3, "RECORDS", C_WASHI);
    ui_text_s(x + 12, y + 28, "Guardian", C_GREY, 1); ui_text_s(x + 190, y + 28, "Fastest dig", C_GREY, 1); ui_text_s(x + 296, y + 28, "Night", C_GREY, 1);
    for (int i = 0; i < 5; i++) { float ry = y + 46 + i * 22; int t = sv.best_time[i];
        ui_text(x + 12, ry, dead[i] ? who[i] : "? ? ?", dead[i] ? C_SUMI : C_GREY);
        if (t) snprintf(b, sizeof b, "%d:%02d", t / 60, t % 60); else snprintf(b, sizeof b, "-"); ui_text(x + 200, ry, b, t ? C_TOMATO : C_GREY);
        ui_text(x + 296, ry, (sv.ns_clear >> i & 1) ? "●" : "-", (sv.ns_clear >> i & 1) ? C_MUSTARD : C_GREY); }
    ui_rect(x + 10, y + 160, w - 20, 1, C_GREY);
    snprintf(b, sizeof b, "Digs: %d   Rats: %d   Most in one dig: %d", sv.runs, sv.kills, sv.best_kills); ui_text_s(x + 12, y + 166, b, C_SUMI, 1);
    snprintf(b, sizeof b, "Deepest: %s", sv.best_floor > 0 ? floor_name(sv.best_floor) : "not yet"); ui_text_s(x + 12, y + 182, b, C_SUMI, 1);
    ui_text_s(x + 12, y + 206, sv.ending_seen ? "Time: from the top of a dig to its guardian." : "More opens at the very bottom.", C_GREY, 1);
    ui_text(x + w - 10 - ui_text_w("× back"), y + 3, "× back", C_WASHI);
}
/* ---------------- the shelf of found things, and the card for each one ---------------- */
static int thing_seen(int i) { return (sv.lost_found | sv.lost_returned) >> i & 1; }
static void shelf_update(void) {
    if (card_open) {                                                        /* left/right turns to the next thing she has found */
        int d = (in.pressed & B_RIGHT) ? 1 : (in.pressed & B_LEFT) ? -1 : 0;
        if (d) for (int k = 1; k < LOST_COUNT; k++) { int j = (shelf_sel + d * k + LOST_COUNT * 4) % LOST_COUNT; if (thing_seen(j)) { shelf_sel = j; sfx(S_UI); break; } }
        if (in.pressed & (B_CROSS | B_CIRCLE)) { card_open = 0; sfx(S_UI); }
        return;
    }
    if (in.pressed & B_UP) { shelf_sel = (shelf_sel + LOST_COUNT - 1) % LOST_COUNT; sfx(S_UI); }
    if (in.pressed & B_DOWN) { shelf_sel = (shelf_sel + 1) % LOST_COUNT; sfx(S_UI); }
    if (in.pressed & (B_L | B_R | B_LEFT | B_RIGHT)) { int l = (things[shelf_sel].layer + ((in.pressed & (B_R | B_RIGHT)) ? 1 : LAYER_COUNT - 1)) % LAYER_COUNT;   /* turn to another neighbour's page */
        for (int i = 0; i < LOST_COUNT; i++) if (things[i].layer == l) { shelf_sel = i; break; } sfx(S_UI); }
    if (in.pressed & B_CIRCLE) { if (thing_seen(shelf_sel)) { card_open = 1; sfx(S_BUY); } else sfx(S_HIT); }
    if (in.pressed & B_CROSS) { state = G_FLAT; sfx(S_UI); }
}
void thing_card(int i, int popup, float t) {                                /* the card for one lost thing: on the shelf, or the moment she finds it */
    const Thing *th = &things[i]; int got = sv.lost_returned >> i & 1;
    float e = popup ? (t < 0.25f ? t / 0.25f : 1) : 1, x = 16, y = 12 + (1 - e) * (1 - e) * 60, w = 448, h = 248;
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(150 * e)));
    ui_frame(x, y, w, h, C_WASHI, C_SUMI); ui_rect(x, y, w, 24, popup ? C_TOMATO : C_SUMI);
    if (popup) { char b[64]; snprintf(b, sizeof b, "FOUND: %s", th->name); ui_text(x + 10, y + 4, b, C_WASHI); }
    else ui_text(x + 10, y + 4, th->name, C_WASHI);
    float bob = popup ? sinf(t * 3.2f) * 2 : 0;
    ui_frame(x + 10, y + 34, 140, 140, C_WASHI, C_SUMI); ui_frame(x + 13, y + 37, 134, 134, C_WASHI, C_SUMI);
    ui_thing_art(i, x + 16, y + 40 + bob, 128);
    ui_rect(x + 120, y + 160, 40, 18, C_TOMATO); ui_text_c(x + 140, y + 160, got ? "home" : "found", C_WASHI);   /* a little stamp */
    float cx = x + 166, cw = w - 178;
    ui_text_s(cx, y + 34, "Belongs to", C_GREY, 1); ui_text(cx, y + 50, th->owner, C_SUMI);
    ui_text_s(cx + 150, y + 34, "Found in", C_GREY, 1); ui_text(cx + 150, y + 50, th->found, C_SUMI);
    ui_rect(cx, y + 72, cw, 1, C_GREY);
    ui_text_wrap(cx, y + 80, cw, th->desc, 999, C_SUMI);
    ui_text_s(x + 10, y + h - 22, got ? "Back where it belongs." : "Toffee is carrying it home.", got ? C_TEAL : C_TOMATO, 1);
    if (popup) { if (t > 0.5f) { float pw = ui_text_w("○ continue") + 16; ui_rect(x + w - 10 - pw, y + h - 26, pw, 20, C_TOMATO); ui_text(x + w - 2 - pw, y + h - 24, "○ continue", C_WASHI); } }
    else ui_text_s(x + w - 10 - ui_text_w("left/right next   × back"), y + h - 22, "left/right next   × back", C_GREY, 1);
}
static void card_draw(void) { thing_card(shelf_sel, 0, 0); }
static void shelf_draw(void) {
    char b[64]; int n = 0;
    float x = 90, y = 30, w = 300;
    for (int i = 0; i < LOST_COUNT; i++) n += thing_seen(i);
    y = 6; ui_frame(x, y, w, 260, C_WASHI, C_SUMI); ui_rect(x, y, w, 22, C_SUMI); snprintf(b, sizeof b, "FOUND THINGS  %d / %d", n, LOST_COUNT); ui_text(x + 8, y + 3, b, C_WASHI);
    { static const char *pg[LAYER_COUNT] = { "The Cellar: Lupe's", "The Old Pipes: Greg's", "The Metro: Mercedes'", "The Frozen Spring: Sammy's", "The Deep Garden: Anna's" }; int page = things[shelf_sel].layer, r = 0;
      static const int known_mask[LAYER_COUNT] = { 1, 2, 4, 8, 16 }; int known = 1 | (sv.greg > 0 ? 2 : 0) | (sv.merc > 0 ? 4 : 0) | (sv.sammy > 0 ? 8 : 0) | (sv.anna > 0 ? 16 : 0);
      ui_text(x + 10, y + 28, (known & known_mask[page]) ? pg[page] : "? ? ?", C_TOMATO); ui_text(x + w - 10 - ui_text_w("L < > R"), y + 28, "L < > R", C_GREY);
      for (int i = 0; i < LOST_COUNT; i++) { if (things[i].layer != page) continue; int got = sv.lost_returned >> i & 1, seen = thing_seen(i), on = i == shelf_sel; float ry = y + 52 + r++ * 22;
        if (on) ui_rect(x + 4, ry - 1, w - 8, 20, seen ? C_TOMATO : C_GREY);
        ui_rect(x + 10, ry + 5, 6, 6, on ? C_WASHI : got ? C_TEAL : C_GREY); ui_text(x + 24, ry, seen ? things[i].name : "? ? ?", on ? C_WASHI : got ? C_SUMI : C_GREY);
        if (seen) ui_text(x + w - 10 - ui_text_w(got ? "home" : "carrying"), ry, got ? "home" : "carrying", on ? C_WASHI : got ? C_TEAL : C_TOMATO); } }
    ui_rect(x + 10, y + 192, w - 20, 1, C_GREY);
    snprintf(b, sizeof b, "Digs: %d   Rats: %d   Best dig: %d", sv.runs, sv.kills, sv.best_kills); ui_text_s(x + 10, y + 197, b, C_SUMI, 1);
    snprintf(b, sizeof b, "Deepest: %s", sv.best_floor > 0 ? floor_name(sv.best_floor) : "not yet"); ui_text_s(x + 10, y + 213, b, C_SUMI, 1);
    ui_text(x + 10, y + 236, "○ look   L/R page   × back", C_SUMI);
    if (card_open) card_draw();
}

/* ---------------- pocket items between floors ---------------- */
static int perk_opt[3];
void game_pick_perk(void) {
    if (ug_replay >= 0) plat_quit();                                        /* a ride replayed for the launcher ends here */
    int n = 0;
    while (n < 3) { int p = irand(PERK_COUNT), dup = 0; for (int i = 0; i < n; i++) if (perk_opt[i] == p) dup = 1;
        if (dup || ((run.perks & (1 << p)) && p != PERK_OIL && p != PERK_MARROW) || (p == PERK_DUCK && !((sv.lost_found | sv.lost_returned) >> LOST_DUCK & 1))) continue; perk_opt[n++] = p; }
    state = G_PERK; sel = 1;
}
static int chosen;
static void do_next_floor(void) { run_next_floor(chosen); state = G_RUN; }
static void perk_update(void) {
    if (in.pressed & B_LEFT) { sel = (sel + 2) % 3; sfx(S_UI); } if (in.pressed & B_RIGHT) { sel = (sel + 1) % 3; sfx(S_UI); }
    if (in.pressed & B_CIRCLE) { chosen = perk_opt[sel]; sfx(S_BUY); fade_to(do_next_floor); }
}
static void perk_draw(void) {
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,200));
    ui_text_c(240, 28, "Something in the dirt. Take one.", C_WASHI);
    for (int i = 0; i < 3; i++) { float x = 18 + i * 150, y = i == sel ? 62 : 72;
        ui_frame(x, y, 144, 140, C_WASHI, i == sel ? C_TOMATO : C_SUMI); if (i == sel) ui_frame(x + 2, y + 2, 140, 136, C_WASHI, C_TOMATO);
        ui_rect(x + 8, y + 8, 128, 20, i == sel ? C_TOMATO : C_SUMI); ui_text_wrap(x + 12, y + 10, 124, perk_name[perk_opt[i]], 99, C_WASHI);
        ui_text_wrap(x + 12, y + 44, 122, perk_desc[perk_opt[i]], 99, C_SUMI); }
    ui_text_c(240, 226, "○ take", C_WASHI);
}

/* ---------------- pause and the end of a run ---------------- */
static int over_reason, over_kept;
void game_run_over(int reason) {
    over_reason = reason; over_kept = reason == END_WIN ? run.cigs : (sv.upgrades & UP_PASS) ? (run.cigs * 3 + 3) / 4 : (run.cigs + 1) / 2;   /* Mercedes' transit pass */
    sv.cigs += over_kept; if (run.kills > sv.best_kills) sv.best_kills = run.kills;
    save_write(); state = G_OVER; music(MUS_NONE); sfx(reason == END_WIN ? S_BUY : S_HATCH);
}
static void over_draw(void) {
    static const char *title[4] = { "Dark.", "The lamp went out.", "Home again.", "Home again." }; char b[64];
    const char *tt = over_reason == END_WIN && run.boss_killed == 1 ? "Cellar cleared" : over_reason == END_WIN && run.boss_killed == 2 ? "Old Pipes cleared" : over_reason == END_WIN && run.boss_killed == 3 ? "Metro cleared" : over_reason == END_WIN && run.boss_killed == 4 ? "Frozen Spring cleared" : over_reason == END_WIN && run.boss_killed == 5 ? "Boiler room cleared" : title[over_reason];
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,225));
    ui_text_s(240 - ui_text_w(tt), 34, tt, over_reason == END_WIN ? C_MUSTARD : C_WASHI, 2);
    ui_frame(120, 86, 240, 108, C_WASHI, C_SUMI);
    snprintf(b, sizeof b, "%s", floor_name(run.floor)); ui_text(134, 94, b, C_SUMI);
    snprintf(b, sizeof b, "Rats: %d", run.kills); ui_text(134, 114, b, C_SUMI);
    snprintf(b, sizeof b, "Cigarettes carried: %d", run.cigs); ui_text(134, 134, b, C_SUMI);
    snprintf(b, sizeof b, "Kept: %d", over_kept); ui_text(134, 154, b, C_TOMATO);
    ui_text_c(240, 202, over_reason != END_WIN ? ((sv.upgrades & UP_PASS) ? "Transit pass. The rats only got a quarter." : "The rats have sticky fingers. Half is gone.") : run.boss_killed == 3 ? "Approved. The third floor is warm." : run.boss_killed == 4 ? "The lake is rising. Good ice by morning." : run.boss_killed == 5 ? "Adjourned. The whole block is warm." : run.boss_killed == 1 ? "Chispa is coming home." : run.boss_killed == 2 ? "The pipes are knocking. Heat is coming." : "Everything in her pockets came home.", C_WASHI);
    ui_text_c(240, 232, "○ continue", C_WASHI);
}
static void quit_run(void) { game_run_over(END_QUIT); }
static void pause_draw(void) {
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,190));
    ui_frame(110, 30, 260, 212, C_WASHI, C_SUMI); ui_rect(110, 30, 260, 22, C_SUMI); ui_text(118, 33, "PAUSED", C_WASHI);
    for (int i = 0; i < 2; i++) { if (i == sel) ui_rect(116, 58 + i * 22, 248, 20, C_TOMATO); ui_text(124, 60 + i * 22, i ? ((sv.upgrades & UP_PASS) ? "Go home (keep 3/4)" : "Go home (keep half)") : "Keep digging", i == sel ? C_WASHI : C_SUMI); }
    ui_text(124, 108, "In her pockets:", C_GREY); int n = 0;
    for (int p = 0; p < PERK_COUNT; p++) if (run.perks & (1 << p)) ui_text(132, 126 + 18 * n++, perk_name[p], C_SUMI);
    if (!n) ui_text(132, 126, "nothing yet", C_SUMI);
    ui_text(118, 220, "□ bite  L bark  △ sniff  L+R map", C_GREY);
}

/* ---------------- the ending: the block warms up, the roof at sunrise, the letter, the credits ---------------- */
static int end_phase, end_replay; static float end_t;
static const float END_LEN[4] = { 17.0f, 27.0f, 0, 34.0f };                  /* the letter (phase 2) waits for a button */
static void ending_done(void) { if (!end_replay) { sv.ending_seen = 1; save_write(); } enter_flat(); }
static void ending_phase(int p) {
    end_phase = p; end_t = 0; fx_reset(); lantern_scene(SC_HEAT + p); if (p == 2 && ug_replay < 0) lantern_letter();
    if (p == 0) { music(MUS_BOILER); music_heat(1); sfx(S_ROAR); }
    else if (p == 1) music(MUS_GARDEN);
    else if (p == 3) { music(MUS_BOILER); music_heat(1); }
}
static void ending_start(int phase, int replay) { dl = 0; npending = 0; state = G_ENDING; end_replay = replay; ending_phase(phase < 0 || phase > 3 ? 0 : phase); }
static void ending_begin(void) { ending_start(0, 0); }
void game_ending(void) { fade_to(ending_begin); }
static void ending_next(void) { if (ug_replay >= 0) plat_quit(); if (end_phase >= 3) ending_done(); else ending_phase(end_phase + 1); }
static void ending_update(float dt) {
    end_t += dt * (end_phase == 3 && (in.held & B_CIRCLE) ? 4 : 1);
    fx_update(dt);
    if (end_phase == 2) { if (end_t > 7.5f && (in.pressed & B_CIRCLE)) { sfx(S_BUY); fade_to(ending_next); } return; }
    if (end_phase == 1 && end_t - dt < 21.2f && end_t >= 21.2f) lantern_photo("73 Sunrise on the roof");
    if (end_phase == 0 && end_t - dt < 15.5f && end_t >= 15.5f) lantern_photo("74 The whole block, warm");
    if (end_phase == 1 && end_t > 9.0f && (int)(end_t * 60) % 150 == 0) fx_smoke(0.62f, 0.95f, -0.52f);
    if (end_phase == 0) { static int lit_n; int n = (int)((end_t - 6.6f) / 1.5f); if (end_t < 1) lit_n = 0; if (n > lit_n && n <= 5) { lit_n = n; sfx(S_LANTERN); } }
    if (end_t > END_LEN[end_phase] || (in.pressed & B_START)) fade_to(ending_next);
}
static void end_caption(const char *s, float t0, float t1) {
    if (end_t < t0 || end_t > t1) return;
    float a = clamp01((end_t - t0) * 2) * clamp01((t1 - end_t) * 2); int w = ui_text_w(s);
    ui_rect(240 - w / 2 - 10, 232, w + 20, 22, RGBA(8,7,11,(int)(a * 190))); ui_text(240 - w / 2, 235, s, RGBA(243,237,225,(int)(a * 255)));
}
/* phase 0: a cut through the ground and the building. The camera rides the heat up from the boiler to the roof. */
static void end_climb_draw(void) {
    static const unsigned earth[6] = { RGB(30,22,24), RGB(58,34,44), RGB(30,44,62), RGB(40,34,30), RGB(22,36,36), RGB(40,30,24) };
    static const unsigned warm[6] = { RGB(120,50,24), RGB(196,110,120), RGB(110,150,170), RGB(150,110,60), RGB(60,120,104), RGB(128,86,50) };
    static const char *names[6] = { "THE BOILER ROOM", "THE DEEP GARDEN", "THE FROZEN SPRING", "THE METRO", "THE OLD PIPES", "THE CELLAR" };
    const float LH2 = 96, FH = 58; float ground = 6 * LH2, top = ground + 5 * FH;
    float heat = end_t < 1.2f ? 0 : (end_t - 1.2f) / 12.6f * (top + 30);         /* how high the heat has climbed, in pixels above the boiler floor */
    float cam = heat - 60; if (cam < 0) cam = 0; if (cam > top - 150) cam = top - 150;   /* world height at the bottom of the screen */
    r_begin(RGB(10,10,20)); r_2d();
#define WY(h) (SCR_H - ((h) - cam))
    for (int i = 0; i < 90; i++) { unsigned h = hsh(i, 77); float sy = WY(ground + 40 + (h % 420)); if (sy > -4 && sy < SCR_H) ui_rect((h >> 9) % 480, sy, 2, 2, RGBA(243,237,225,60 + (h >> 20) % 120)); }   /* snow in the night air */
    for (int l = 0; l < 6; l++) {                                               /* the six layers under the block */
        float y0 = WY((l + 1) * LH2), k = clamp01((heat - l * LH2) / LH2); if (y0 > SCR_H || y0 + LH2 < 0) continue;
        unsigned a = earth[l], b = warm[l];
        unsigned c = RGB((int)((a & 255) + ((int)(b & 255) - (int)(a & 255)) * k), (int)((a >> 8 & 255) + ((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * k), (int)((a >> 16 & 255) + ((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * k));
        ui_rect(0, y0, SCR_W, LH2, RGB(16,12,14)); ui_rect(40, y0 + 10, 400, LH2 - 14, c);
        for (int j = 0; j < 9; j++) { unsigned h = hsh(l, j); ui_rect(50 + (h % 370), y0 + 16 + (h >> 10) % 60, 10 + (h >> 18) % 30, 4, RGBA(8,7,11,50)); }
        if (l == 0) { ui_rect(196, y0 + 28, 88, 64, RGB(50,46,52)); ui_rect(204, y0 + 36, 72, 10, RGB(30,28,32)); float f = 0.7f + 0.3f * sinf(g_time * 13);
                      ui_rect(214, y0 + 58, 52, 26, RGB(20,14,12)); ui_rect(218, y0 + 62 + 8 * (1 - f), 44, 20 - 8 * (1 - f), RGB(255,150,40)); ui_rect(226, y0 + 72, 28, 10, RGB(255,226,120)); }
        if (l == 1) for (int j = 0; j < 5; j++) { float x = 66 + j * 78; ui_rect(x, y0 + 40, 8, 52, RGB(226,150,150)); ui_rect(x + 48, y0 + 40, 8, 52, RGB(226,150,150)); ui_rect(x, y0 + 32, 56, 10, RGB(236,170,166)); }
        if (l == 2) for (int j = 0; j < 12; j++) { unsigned h = hsh(j, 5); ui_rect(52 + j * 32, y0 + 10, 5, 10 + h % 22, RGB(206,230,244)); }
        if (l == 3) { ui_rect(40, y0 + 78, 400, 3, RGB(90,84,80)); for (int j = 0; j < 20; j++) ui_rect(44 + j * 20, y0 + 81, 8, 3, RGB(60,50,44)); ui_rect(300, y0 + 44, 90, 34, RGB(196,170,60)); ui_rect(308, y0 + 50, 74, 12, RGB(30,40,50)); }
        if (l == 4) { ui_rect(40, y0 + 30, 400, 8, RGB(40,90,80)); ui_rect(40, y0 + 62, 400, 6, RGB(150,80,40)); ui_rect(120, y0 + 30, 8, 60, RGB(40,90,80)); ui_rect(340, y0 + 38, 6, 30, RGB(150,80,40)); }
        if (l == 5) for (int j = 0; j < 4; j++) { ui_rect(70 + j * 96, y0 + 58, 30, 30, RGB(104,70,40)); ui_rect(74 + j * 96, y0 + 62, 22, 3, RGB(60,40,24)); }
        ui_text_s(48, y0 + 12, names[l], RGBA(243,237,225,(int)(70 + 150 * k)), 1);
    }
    ui_rect(0, WY(ground) - 3, SCR_W, 3, RGB(226,232,240));                     /* snow on the courtyard */
    for (int f = 0; f < 5; f++) {                                               /* the block: five floors, six windows each */
        float y0 = WY(ground + (f + 1) * FH); if (y0 > SCR_H || y0 + FH < 0) continue;
        ui_rect(70, y0, 340, FH, RGB(74,72,84)); ui_rect(70, y0, 340, 3, RGB(54,52,62));
        for (int j = 0; j < 6; j++) { float x = 92 + j * 52, k = clamp01((heat - (ground + f * FH) - j * 5.0f) / 26.0f);
            ui_rect(x - 2, y0 + 14, 34, 32, RGB(40,38,46));
            ui_rect(x, y0 + 16, 30, 28, RGB((int)(24 + 230 * k), (int)(30 + 170 * k), (int)(48 + 30 * k)));
            ui_rect(x + 14, y0 + 16, 2, 28, RGB(40,38,46)); ui_rect(x, y0 + 28, 30, 2, RGB(40,38,46));
            if (k > 0.5f && ((f * 6 + j) % 4 == 1)) ui_rect(x + 18, y0 + 30, 8, 14, RGB(60,40,30)); }      /* somebody at a window */
    }
    { float y0 = WY(top); ui_rect(64, y0 - 6, 352, 6, RGB(54,52,62)); ui_rect(300, y0 - 30, 22, 24, RGB(64,60,70)); ui_rect(120, y0 - 44, 2, 38, RGB(90,90,100)); ui_rect(110, y0 - 40, 22, 2, RGB(90,90,100)); ui_rect(64, y0 - 9, 352, 3, RGB(226,232,240)); }
    { float yb = WY(70), yt = WY(heat < 70 ? 70 : heat > top + 20 ? top + 20 : heat);       /* the riser pipe, glowing as far as the heat has got */
      ui_rect(236, WY(top + 20), 8, WY(70) - WY(top + 20), RGB(60,58,66));
      if (heat > 70) { d_flush(); d_blend(2); ui_rect(228, yt, 24, yb - yt, RGBA(255,120,40,60)); d_flush(); d_blend(0); ui_rect(237, yt, 6, yb - yt, RGB(255,170,70)); ui_rect(232, yt - 4, 16, 8, RGB(255,226,150)); } }
    if (end_t > 14.2f) for (int i = 0; i < 3; i++) { float u = end_t - 14.2f - i * 0.5f; if (u > 0) ui_rect(306 + sinf(u * 2 + i) * 6, WY(top + 30) - u * 26, 10 + u * 4, 10 + u * 4, RGBA(226,226,232,(int)(140 * clamp01(1.6f - u * 0.6f)))); }   /* first smoke from the chimney */
#undef WY
    end_caption("The boiler catches.", 0.6f, 4.2f);
    end_caption("Heat climbs the pipes.", 5.0f, 8.6f);
    end_caption("Floor by floor, the block wakes up.", 9.4f, 13.6f);
    end_caption("For the first time in three weeks, nobody is cold.", 14.0f, 16.8f);
}
/* phase 1: everybody on the roof at sunrise */
static void end_roof_draw(void) {
    float t = end_t, k = clamp01(t / 20.0f); int front = t > 9.5f;              /* k: how far the sun is up */
    float eyeA[3] = { 1.6f - t * 0.12f, 2.5f, 6.4f - t * 0.1f }, atA[3] = { 0, 1.5f, -6 };
    float u = clamp01((t - 9.5f) / 17.5f), eyeB[3] = { -2.6f + u * 2.2f, 1.25f + u * 0.25f, -5.6f + u * 1.4f }, atB[3] = { 0.3f, 1.05f, 0 };
    unsigned sky = front ? RGB((int)(34 + 70 * k), (int)(36 + 50 * k), (int)(70 + 50 * k)) : RGB((int)(30 + 60 * k), (int)(30 + 44 * k), (int)(62 + 44 * k));
    r_begin(sky); r_fog(26, 80, sky); d_cam_set(front ? 40 : 48, front ? eyeB : eyeA, front ? atB : atA);
    lights_reset(0.30f + 0.16f * k, 0.28f + 0.12f * k, 0.36f + 0.04f * k);
    light_add(0, 2.5f, -7, 16, 1.0f * (0.3f + k), 0.62f * (0.3f + k), 0.34f * (0.3f + k));     /* the sun on their faces */
    d_tex(-1); d_blend(0);
    if (!front) {                                                               /* the glow on the horizon, the sun, the city */
        float sy = -1.0f + k * 13.0f;
        d_flush(); r_fog(300, 600, sky); d_tex(T_DOT); d_blend(2); d_billboard(0, 1, -60, 150, RGBA(255,120,70,(int)(70 + 80 * k))); d_billboard(0, sy, -58, 44, RGBA(255,170,90,120)); d_billboard(0, sy, -57, 15, RGBA(255,236,190,255)); d_flush(); r_fog(26, 80, sky); d_blend(0); d_tex(-1);
        for (int i = 0; i < 16; i++) { unsigned h = hsh(i, 91); float bx = -44 + i * 5.9f, bz = -22 - (float)(h % 16), bh = 5 + (h >> 8) % 9, bw = 3.2f + (h >> 14) % 3;
            d_pivot(bx, -11, bz, 0, 1); d_box(0, bh * 0.5f, 0, bw, bh, 2.4f, RGB(40,38,52));
            for (int w = 0; w < 5; w++) if ((h >> (w + 18)) & 1) d_box_glow(-bw * 0.3f + (w % 3) * bw * 0.3f, bh - 1.2f - (w / 3) * 1.6f - (w % 2) * 0.8f, 1.22f, 0.5f, 0.5f, 0.04f, RGB(250,200,110)); }
    }
    d_pivot(0, 0, 0, 0, 1);
    d_box(0, -0.1f, 5, 15, 0.2f, 11, RGB(124,120,134));                  /* the roof, the parapet, snow along it */
    d_box(-3.9f, 0.21f, 0, 6.6f, 0.42f, 0.4f, RGB(96,92,100)); d_box(4.4f, 0.21f, 0, 6.2f, 0.42f, 0.4f, RGB(96,92,100)); d_box(0.25f, 0.21f, 0, 1.7f, 0.42f, 0.4f, RGB(96,92,100));
    d_box(-3.9f, 0.44f, 0, 6.6f, 0.05f, 0.42f, RGB(232,236,244)); d_box(4.6f, 0.44f, 0, 5.8f, 0.05f, 0.42f, RGB(232,236,244));
    for (int i = 0; i < 9; i++) { unsigned h = hsh(i, 33); d_box(-6 + (h % 120) * 0.1f, 0.02f, 1.5f + (h >> 8) % 60 * 0.1f, 0.8f + (h >> 16) % 10 * 0.1f, 0.04f, 0.6f, RGB(226,230,240)); }
    d_box(4.8f, 1.1f, 5.6f, 2.2f, 2.2f, 2.4f, RGB(84,78,84)); d_box(4.8f, 2.25f, 5.6f, 2.4f, 0.1f, 2.6f, RGB(232,236,244)); d_box(3.68f, 0.9f, 5.6f, 0.06f, 1.7f, 0.9f, RGB(60,90,84));   /* the stair hut and its door */
    d_box(-4.6f, 0.8f, 4.2f, 0.7f, 1.6f, 0.7f, RGB(110,70,60)); d_box(-4.6f, 1.64f, 4.2f, 0.8f, 0.08f, 0.8f, RGB(60,50,50));                      /* the chimney, smoking again */
    d_box(-2.2f, 1.6f, 5.0f, 0.05f, 3.2f, 0.05f, RGB(120,120,130)); d_box(-2.2f, 2.9f, 5.0f, 1.2f, 0.04f, 0.04f, RGB(120,120,130)); d_box(-2.2f, 2.6f, 5.0f, 0.8f, 0.04f, 0.04f, RGB(120,120,130));
    d_box(2.55f, 0.3f, 1.0f, 0.5f, 0.04f, 0.5f, RGB(60,90,150)); d_box(2.55f, 0.15f, 1.0f, 0.04f, 0.3f, 0.5f, RGB(90,90,96));                         /* Greg's folding chair */
    float face = -1.5708f;                                                      /* everybody looks east, into the sun */
    m_greg(2.55f, 1.0f, face, 1, g_time);
    m_lupe(-2.2f, 0.9f, face + 0.15f, 0); m_chispa(-2.9f, 0.8f, face + sinf(g_time * 0.7f) * 0.3f, 0);
    d_pivot(-2.2f, 0, 0.9f, face + 0.15f, 1); d_box(0.3f, 1.12f, 0.3f, 0.1f, 0.14f, 0.1f, C_WASHI);                                                  /* Lupe's coffee */
    m_mercedes(-1.1f, 1.0f, face + 0.08f, 0);
    m_sammy(1.35f, 1.0f, face - 0.1f, 0);
    m_anna(0.0f, 0.0f, face, 2);
    m_toffee(0.62f, 0.44f, 0.02f, face, 0, 2);
    if (t > 8.5f) { float e[3] = { 0.62f, 0.44f + 0.56f, 0.02f - 0.9f }; d_tex(T_DOT); d_blend(2); d_billboard(e[0], e[1], e[2], 0.14f, RGBA(255,110,40,(int)(120 + 80 * sinf(g_time * 3)))); d_blend(0); d_tex(-1); }
    fx_draw_solid(); d_blend(1); fx_draw_blend(); d_blend(0);
    if (t > 3) { d_tex(T_DOT); d_blend(1); for (int i = 0; i < 3; i++) { float s = fmodf(g_time * 0.5f + i * 0.33f, 1); d_billboard(-4.6f + s * 0.8f, 1.8f + s * 2.2f, 4.2f, 0.5f + s * 0.9f, RGBA(220,220,228,(int)(110 * (1 - s)))); } d_blend(0); d_tex(-1); }
    d_flush(); r_2d();
    for (int i = 0; i < 46; i++) { unsigned h = hsh(i, 7); float sp = 16 + (h >> 4) % 22, y = fmodf((h % 272) + g_time * sp, 280) - 4, x = fmodf((h >> 9) % 480 + sinf(g_time * 0.6f + i) * 10 + 480, 480); ui_rect(x, y, 2, 2, RGBA(243,237,225,90 + (h >> 20) % 120)); }
    { float a = 1 - fabsf(t - 9.5f) / 0.35f; if (a > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(a * 255))); }
    { float a = 1 - fabsf(t - 20.3f) / 0.25f; if (a > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,250,240,(int)(a * 230))); }   /* her flash */
    end_caption("Morning. The roof.", 1.0f, 4.4f);
    end_caption("Nobody planned it. Everybody came up.", 5.0f, 9.0f);
    end_caption("Lupe brought coffee. Greg brought a chair.", 10.6f, 14.6f);
    end_caption("Mercedes is off the clock. Sammy says it's not even cold.", 15.0f, 19.2f);
    end_caption("Anna takes one picture.", 19.9f, 22.6f);
    end_caption("Anna is home. Toffee found her.", 23.0f, 26.6f);
}
/* phase 2: the letter */
static void end_letter_draw(void) {
    static const char *l1 = "I hope you had fun with this game", *l2 = "Merry Christmas", *l3 = "From Danny";
    float t = end_t, up = clamp01(t / 0.9f), cy = 300 - 264 * (1 - (1 - up) * (1 - up)); char b[64]; int n;
    r_begin(RGB(14,12,18)); r_2d();
    for (int i = 0; i < 40; i++) { unsigned h = hsh(i, 19); float y = fmodf((h % 272) + g_time * (10 + (h >> 4) % 14), 280) - 4; ui_rect((h >> 9) % 480, y, 2, 2, RGBA(243,237,225,40 + (h >> 20) % 60)); }
    ui_rect(74, cy + 4, 340, 200, RGBA(0,0,0,90)); ui_frame(70, cy, 340, 200, C_WASHI, C_SUMI); ui_rect(76, cy + 6, 328, 188, C_SUMI); ui_rect(77, cy + 7, 326, 186, C_WASHI);
    ui_rect(94, cy + 20, 26, 3, C_TOMATO); ui_text_s(126, cy + 13, "A LETTER", C_GREY, 1);
    n = (int)((t - 1.4f) * 16); if (n > 0) { int len = (int)strlen(l1); if (n > len) n = len; snprintf(b, sizeof b, "%.*s", n, l1); float x = ui_text(240 - ui_text_w(l1) / 2 - 12, cy + 56, b, C_SUMI);
        if (n == len && t > 3.8f) { float sx = x + 8, sy = cy + 58; unsigned c = C_TOMATO;                               /* the smiley, drawn by hand */
            ui_rect(sx + 3, sy, 10, 2, c); ui_rect(sx + 3, sy + 14, 10, 2, c); ui_rect(sx, sy + 3, 2, 10, c); ui_rect(sx + 14, sy + 3, 2, 10, c);
            ui_rect(sx + 1, sy + 1, 2, 2, c); ui_rect(sx + 13, sy + 1, 2, 2, c); ui_rect(sx + 1, sy + 13, 2, 2, c); ui_rect(sx + 13, sy + 13, 2, 2, c);
            ui_rect(sx + 5, sy + 5, 2, 2, c); ui_rect(sx + 9, sy + 5, 2, 2, c); ui_rect(sx + 4, sy + 9, 2, 1, c); ui_rect(sx + 10, sy + 9, 2, 1, c); ui_rect(sx + 5, sy + 10, 6, 2, c); } }
    n = (int)((t - 4.4f) * 14); if (n > 0) { snprintf(b, sizeof b, "%.*s", n, l2); ui_text_s(240 - ui_text_w(l2), cy + 92, b, C_TOMATO, 2); }
    n = (int)((t - 6.2f) * 12); if (n > 0) { snprintf(b, sizeof b, "%.*s", n, l3); ui_text(240 - ui_text_w(l3) / 2, cy + 146, b, C_SUMI); }
    if (t > 6.6f) { ui_rect(352, cy + 150, 34, 34, C_TOMATO); ui_rect(355, cy + 153, 28, 28, C_WASHI); ui_rect(357, cy + 155, 24, 24, C_TOMATO);     /* a seal: a small dachshund */
        ui_rect(361, cy + 165, 14, 5, C_WASHI); ui_rect(374, cy + 161, 5, 6, C_WASHI); ui_rect(362, cy + 170, 2, 3, C_WASHI); ui_rect(372, cy + 170, 2, 3, C_WASHI); ui_rect(359, cy + 163, 2, 4, C_WASHI); }
    if (t > 7.5f && ((int)(g_time * 2) & 1)) ui_text_c(240, 246, "○", C_MUSTARD);
}
/* phase 3: the credits */
static void end_credits_draw(void) {
    static const struct { int big; const char *s; } cr[] = {
        { 2, "TOFFEE" }, { 3, "UNDERGROUND" }, { 0, "" }, { 0, "" },
        { 1, "DIGGING" }, { 0, "Toffee" }, { 0, "" },
        { 1, "THE NEIGHBOURS" }, { 0, "Lupe Ortega, 3B" }, { 0, "Greg, 1A" }, { 0, "Mercedes" }, { 0, "Sammy" }, { 0, "Anna" }, { 0, "and Chispa" }, { 0, "" },
        { 1, "THE RAT COMMITTEE" }, { 0, "Momo" }, { 0, "The Rat Foreman" }, { 0, "The Chief Inspector" }, { 0, "The Ice Ataman" }, { 0, "The Chairman" }, { 0, "The Stoker (asleep, happy)" }, { 0, "" },
        { 1, "RATS HARMED" }, { 0, "Quite a lot of them" }, { 0, "" },
        { 1, "MADE FOR ANNA" }, { 0, "by Danny" }, { 0, "" }, { 0, "" },
        { 1, "STILL TO DO" }, { 0, "Anna has colour filters for the lamp." }, { 0, "The hole has a night shift now." }, { 0, "The shelf has room." }, { 0, "" }, { 0, "" },
        { 0, "Thank you for playing." } };
    int n = (int)(sizeof cr / sizeof cr[0]); float y = 280 - end_t * 26;
    r_begin(RGB(10,10,20)); r_2d();
    for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) { float bx = j ? 404 : 16, wx = bx + (j == 2 ? 30 : 0);       /* the block at either side, all its windows lit */
        if (j == 0 || j == 1) ui_rect(bx, 20 + f * 50, 60, 50, RGB(54,52,64));
        ui_rect(wx + (j == 0 ? 6 : j == 1 ? 6 : 6), 32 + f * 50, 18, 24, RGB(250,196,100)); if (j == 0) ui_rect(bx + 36, 32 + f * 50, 18, 24, (f + 1) % 3 ? RGB(250,196,100) : RGB(242,167,181)); }
    for (int i = 0; i < 40; i++) { unsigned h = hsh(i, 23); float sy = fmodf((h % 272) + g_time * (12 + (h >> 4) % 18), 280) - 4; ui_rect((h >> 9) % 480, sy, 2, 2, RGBA(243,237,225,50 + (h >> 20) % 90)); }
    for (int i = 0; i < n; i++) { float ly = y + i * 22; if (ly < -40 || ly > 280) continue;
        if (cr[i].big == 2) ui_text_s(240 - ui_text_w(cr[i].s), ly - 14, cr[i].s, C_WASHI, 2);
        else if (cr[i].big == 3) ui_text_s(240 - ui_text_w(cr[i].s), ly, cr[i].s, C_TOMATO, 2);
        else if (cr[i].big == 1) ui_text_s(240 - ui_text_w(cr[i].s) / 2, ly + 3, cr[i].s, C_MUSTARD, 1);
        else ui_text_c(240, ly, cr[i].s, C_WASHI); }
    ui_text_s(366, 256, "hold ○ faster", C_GREY, 1);
}
static void ending_draw(void) {
    if (end_phase == 0) end_climb_draw(); else if (end_phase == 1) end_roof_draw(); else if (end_phase == 2) end_letter_draw(); else end_credits_draw();
}

/* ---------------- title and intro ---------------- */
static const char *intro[4] = { "The heat went out three weeks ago.", "Anna went down to fix the boiler.", "She hasn't come back.", "Toffee is a dachshund. Dachshunds dig." };
static int intro_i;
static void title_draw(void) {
    ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,105));
    ui_text_s(240 - ui_text_w("TOFFEE"), 64, "TOFFEE", C_WASHI, 2); ui_text_s(240 - ui_text_w("UNDERGROUND"), 100, "UNDERGROUND", C_TOMATO, 2);
    ui_rect(140, 140, 200, 2, C_WASHI); ui_text_c(240, 150, sv.ending_seen ? "The whole block is warm." : "Light the boilers. Meet the neighbours.", C_WASHI);
    if ((int)(g_time * 2) & 1) ui_text_c(240, 206, "○ start", C_MUSTARD);
    if (UG_DEV) ui_text_s(8, 6, "dev build: SELECT = developer menu", C_GREY, 1);
}

static void replay_start(int id) {                                          /* play one scene for the launcher, then quit back to it */
    ug_replay = id; dl = 0; npending = 0;
    if (id == SC_INTRO) { state = G_INTRO; intro_i = 0; }
    else if (id == SC_WINDOW) { enter_flat(); dl = 0; npending = 0; tf.x = 6.2f; tf.z = 1.3f; window_scene_start(); }
    else if (id == SC_CHISPA) { enter_flat(); dl = 0; npending = 0; tf.x = chw.x - 1.0f; tf.z = chw.z - 0.4f; chispa_scene_start(); }
    else if (id >= SC_DRAIN && id <= SC_DIVE) game_dev_go(22 + id - SC_DRAIN);
    else if (id == SC_REUNION) { state = G_RUN; run_start(18); run_dev_reunion(); }
    else if (id >= SC_MOMO && id <= SC_CHAIRMAN) { state = G_RUN; run_dev_boss_intro(id - SC_MOMO); }
    else ending_start(id - SC_HEAT, 1);
}
void game_init(void) {
    state = G_TITLE; music(MUS_FLAT);
#ifndef __PSP__
    const char *s = getenv("UG_START"), *u = getenv("UG_UPG"), *c = getenv("UG_CIGS"), *l = getenv("UG_LUPE"), *g = getenv("UG_GREG"), *sf = getenv("UG_STATE"), *me = getenv("UG_MERC"), *sa = getenv("UG_SAMMY"), *an = getenv("UG_ANNA");
    if (sf) { int a = 0, b2 = 0, c2 = 0, d = 0, e = 0, f = 0, h = 0, i2 = 0, j2 = 0, k2 = 0, l2 = 0; sscanf(sf, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &a, &b2, &c2, &d, &e, &f, &h, &i2, &j2, &k2, &l2); sv.chair_dead = k2; sv.ending_seen = l2; sv.anna_thanks = l2; sv.chief_dead = f; sv.merc_thanks = h; sv.ataman_dead = i2; sv.sammy_thanks = j2; sv.momo_dead = a; sv.foreman_dead = b2; sv.lost_found = c2; sv.lost_returned = d; sv.greg_thanks = e; sv.ribbon_given = a; }   /* momo,foreman,found,returned,thanked */
    if (g) sv.greg = atoi(g); if (me) sv.merc = atoi(me); if (sa) sv.sammy = atoi(sa); if (an) sv.anna = atoi(an);
    if (getenv("UG_NIGHT")) sv.night_shift = 1;
    if (getenv("UG_GOD")) dev_god = 1;
    if (u) sv.upgrades = atoi(u); if (c) sv.cigs = atoi(c); if (l) sv.lupe = atoi(l);
    if (s && !strcmp(s, "flat")) enter_flat();
    else if (s && !strcmp(s, "chispa")) { enter_flat(); tf.x = chw.x - 1.0f; tf.z = chw.z - 0.4f; chispa_scene_start(); }
    else if (s && !strcmp(s, "shelf")) { enter_flat(); state = G_SHELF; card_open = 0; }
    else if (s && !strncmp(s, "run", 3)) { state = G_RUN; run_start(atoi(s + 3)); }
    else if (s && !strcmp(s, "momo")) { state = G_RUN; run_start(4); }
    else if (s && !strcmp(s, "momointro")) { state = G_RUN; run_dev_boss_intro(0); }
    else if (s && !strcmp(s, "foremanintro")) { state = G_RUN; run_dev_boss_intro(1); }
    else if (s && !strcmp(s, "chiefintro")) { state = G_RUN; run_dev_boss_intro(2); }
    else if (s && !strcmp(s, "atamanintro")) { state = G_RUN; run_dev_boss_intro(3); }
    else if (s && !strcmp(s, "chairintro")) { state = G_RUN; run_dev_boss_intro(4); }
    else if (s && !strcmp(s, "foreman")) { state = G_RUN; run_start(8); }
    else if (s && !strcmp(s, "slide")) { state = G_RUN; run_start(4); run_dev_slide(1); }
    else if (s && !strcmp(s, "ride")) { state = G_RUN; run_start(8); run_dev_slide(2); }
    else if (s && !strcmp(s, "chief")) { state = G_RUN; run_start(12); }
    else if (s && !strcmp(s, "ataman")) { state = G_RUN; run_start(16); }
    else if (s && !strcmp(s, "iceslide")) { state = G_RUN; run_start(12); run_dev_slide(3); }
    else if (s && !strcmp(s, "chair")) { state = G_RUN; run_start(20); }
    else if (s && !strcmp(s, "dive")) { state = G_RUN; run_start(16); run_dev_slide(4); }
    else if (s && !strncmp(s, "ending", 6)) ending_start(atoi(s + 6), 1);
#endif
    lantern_sync();
    int rq = lantern_play_request(); if (rq >= 0) replay_start(rq);        /* the launcher's Cutscenes page asked for one */
}
#ifndef __PSP__
static int view_pose;                                                       /* desktop only: UG_VIEW=momo shows one model on a turntable (L/R turn, □ pose) */
static void view_frame(const char *what) {
    static float ang = 0.6f; if (in.held & B_LEFT) ang -= 0.04f; if (in.held & B_RIGHT) ang += 0.04f; if (in.pressed & B_SQUARE) view_pose = (view_pose + 1) % 3;
    float eye[3] = { cosf(ang) * 6.5f, 2.6f, sinf(ang) * 6.5f }, at[3] = { 0, 1.6f, 0 };
    r_begin(RGB(40,36,40)); r_fog(30, 60, RGB(40,36,40)); d_cam_set(40, eye, at);
    lights_reset(0.55f, 0.53f, 0.55f); light_add(3, 4, 3, 12, 0.7f, 0.66f, 0.6f);
    d_tex(-1); d_pivot(0, 0, 0, 0, 1); d_box(0, -0.05f, 0, 7, 0.1f, 7, RGB(110,96,84));
    if (!strcmp(what, "momo")) m_momo(-0.3f, 0, 0, 0, g_time, view_pose, 0);
    m_toffee(1.6f, 0, 1.6f, -2.4f, 0, 0);                                   /* for scale */
    d_flush(); r_2d(); ui_text(8, 6, "model view: left/right turn, □ pose", C_WASHI); d_flush(); g_vstat = 0; r_end();
}
#endif
void game_frame(float dt) {
    if (ug_replay >= 0 && (in.pressed & B_START)) plat_quit();             /* replaying for the launcher: START goes straight back */
#ifndef __PSP__
    { const char *v = getenv("UG_VIEW"); if (v) { view_frame(v); return; } }
#endif
    if (shk > 0) { shk -= dt * 30; if (shk < 0) shk = 0; }
    if (fade_dir == 1) { fade += dt * 4; if (fade >= 1) { fade = 1; fade_fn(); fade_dir = -1; } }
    else if (fade_dir == -1) { fade -= dt * 4; if (fade <= 0) { fade = 0; fade_dir = 0; } }
    else if (dl) { dialog_update(dt); if (state == G_RUN || state == G_FLAT) fx_update(dt); }
    else if (UG_DEV && (in.pressed & B_SELECT) && (state == G_TITLE || state == G_FLAT || state == G_PAUSE) && !(state == G_FLAT && tf.sc > 0)) { dev_back = state; state = G_DEV; dev_open(); }
    else switch (state) {
        case G_DEV: if (!dev_update(dt)) { if (state == G_DEV) state = dev_back; } break;
        case G_TITLE: if (in.pressed & (B_CIRCLE | B_START)) { sfx(S_BUY); if (sv.intro_seen) fade_to(enter_flat); else { state = G_INTRO; intro_i = 0; } } break;
        case G_INTRO: if (in.pressed & (B_CIRCLE | B_CROSS)) { sfx(S_UI); if (++intro_i >= 4) { if (ug_replay >= 0) plat_quit(); intro_i = 3; sv.intro_seen = 1; save_write(); lantern_scene(SC_INTRO); fade_to(enter_flat); } } break;
        case G_FLAT: flat_update(dt); break;
        case G_SHOP: shop_update(); break;
        case G_SHELF: shelf_update(); break;
        case G_DIG: dig_update(); break;
        case G_RECORDS: if (in.pressed & (B_CROSS | B_CIRCLE | B_TRIANGLE)) { state = G_DIG; sfx(S_UI); } break;
        case G_ENDING: ending_update(dt); break;
        case G_RUN: if (in.pressed & B_START) { state = G_PAUSE; sel = 0; sfx(S_UI); } else run_update(dt); break;
        case G_PERK: perk_update(); break;
        case G_PAUSE:
            if (in.pressed & (B_UP | B_DOWN)) { sel ^= 1; sfx(S_UI); }
            if (in.pressed & (B_START | B_CROSS)) state = G_RUN;
            else if (in.pressed & B_CIRCLE) { if (sel) quit_run(); else state = G_RUN; }
            break;
        case G_OVER: if (in.pressed & B_CIRCLE) fade_to(enter_flat); break;
    }
    /* draw */
    if (state == G_RUN || state == G_PERK || state == G_PAUSE || state == G_OVER) run_draw();
    else if (state == G_DEV && dev_back == G_PAUSE) ;
    else if (state == G_INTRO) { r_begin(RGB(8,7,11)); r_2d(); ui_text_c(240, 120, intro[intro_i], C_WASHI); if ((int)(g_time * 3) & 1) ui_text_c(240, 170, "○", C_TOMATO); }
    else if (state == G_ENDING) ending_draw();
    else { flat_draw(); if (state == G_FLAT && !dl) flat_hud(); }
    int under = state == G_DEV ? dev_back : state;                            /* the developer menu draws over whatever it was opened from */
    if (state == G_DEV && (under == G_PAUSE)) run_draw();
    if (under == G_TITLE) title_draw();
    if (state == G_DEV) dev_draw();
    if (state == G_SHOP) shop_draw();
    if (state == G_SHELF) shelf_draw();
    if (state == G_DIG) dig_draw();
    if (state == G_RECORDS) records_draw();
    if (state == G_PERK) perk_draw();
    if (state == G_PAUSE) pause_draw();
    if (state == G_OVER) over_draw();
    if (dl) dialog_draw();
    if (fade > 0) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(fade * 255)));
    d_blend(1); ui_grain(); d_blend(0);
    if (dev_speed) {                                                        /* developer menu: how fast is it really running */
        static float avg = 1 / 60.0f; static int tris; char b[48]; avg += (dt - avg) * 0.1f;
        snprintf(b, sizeof b, "%d fps  %d tris", (int)(1.0f / avg + 0.5f), tris); ui_rect(4, 252, ui_text_w(b) + 8, 18, RGBA(8,7,11,200)); ui_text(8, 253, b, C_MUSTARD);
        d_flush(); tris = g_vstat / 3;
    }
    d_flush();
#ifndef __PSP__
    { static int fr; if (getenv("UG_STATS") && ++fr % 60 == 0) fprintf(stderr, "tris %d\n", g_vstat / 3); }
#endif
    g_vstat = 0; r_end();
}
