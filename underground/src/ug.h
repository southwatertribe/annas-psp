/* ug.h: declarations shared by the game's files. See ../README.md for the map of the code. */
#ifndef UG_H
#define UG_H
#include "r3d.h"
#include "plat.h"

/* ---------- main.c ---------- */
extern Input in;                 /* this frame's buttons */
extern float g_time;             /* seconds since start */
float frand(void);               /* 0..1 */
int   irand(int n);              /* 0..n-1 */

/* ---------- draw.c: textures, lighting, boxes, models, particles, text ---------- */
extern int T_SOIL, T_FLOOR, T_BRICK, T_WOOD, T_PAPER, T_DOT, T_GRAIN, T_FONT, T_LUPE, T_MOMO, T_GREG, T_FOREMAN, T_TILE, T_RUST, T_MERC, T_CHIEF, T_SAMMY, T_ATAMAN, T_ANNA, T_CHAIR;
void d_init(void);
void d_flush(void);
void d_tex(int t);
void d_blend(int m);
void lights_reset(float ar, float ag, float ab);                  /* ambient light colour, 0..1 */
void light_add(float x, float y, float z, float radius, float r, float g, float b);
unsigned lit(float x, float y, float z, unsigned base, float face);
void d_quad(const float p[4][3], unsigned base, float face, float u0, float v0, float u1, float v1);   /* lit */
void d_quad_raw(const float p[4][3], unsigned color);             /* unlit (glowing things) */
void d_pivot(float x, float y, float z, float yaw, float scale);  /* where the next boxes are placed */
void d_box(float cx, float cy, float cz, float sx, float sy, float sz, unsigned color);
void d_box_glow(float cx, float cy, float cz, float sx, float sy, float sz, unsigned color);
void d_billboard(float x, float y, float z, float size, unsigned color);
void d_cam_set(float fov, const float eye[3], const float at[3]);   /* sets the 3D camera */
extern float d_light_k;                                          /* multiplies the light on everything drawn after it is set (1 = normal) */

void m_toffee_sill(float x, float y, float z, float lean, float ear, int flags, float ember);  /* flags: 1 papirosa, 2 paw up with a match, 4 match lit, 8 bark, 16 howl */  /* sat up on the windowsill, head out */
void fx_smoke_ring(float x, float y, float z, float vx, float vy, float vz);
void m_toffee(float x, float y, float z, float yaw, float walk, int pose);   /* pose: 0 normal 1 bite 2 sit+smoke 3 roll */
void m_rat(float x, float z, float yaw, float walk, int type, int flash, int stunned, int carrying, float wind);   /* wind: 0..1 wrench wind-up */
void m_greg(float x, float z, float yaw, int sitting, float t);
void m_foreman(float x, float y, float z, float yaw, float t, int pose, int flash);   /* pose: 0 walk 1 wind-up 2 at the valve 3 dead-swell */
void m_mercedes(float x, float z, float yaw, int sitting);
void m_chief(float x, float y, float z, float yaw, float t, int pose, int flash);     /* pose: 0 walk 1 stamp raised 2 punch 3 dead-swell */
void m_sammy(float x, float z, float yaw, int sitting);
void m_ataman(float x, float y, float z, float yaw, float t, int pose, int flash);    /* pose: 0 skating 1 charging 2 drilling 3 frozen solid */
extern float m_anna_y;
void m_anna(float x, float z, float yaw, int pose);                                  /* pose: 0 standing, 1 at her camera on its tripod, 2 sitting on the edge of the roof, 3 kneeling arms open, 4 kneeling holding Toffee */
void m_stoker(float x, float y, float z, float yaw, float t, int pose, int flash, int rider);   /* the coal salamander. pose: 0 crawl 1 breathing in 2 tail raised 3 dazzled 4 asleep; rider: the Chairman is on its back */
void m_tram(float x, float z, float alpha);                                         /* the ghost trolley (draw in blend mode 1) */
void m_momo(float x, float y, float z, float yaw, float t, int pose, int flash); /* pose: 0 walk 1 windup 2 air 3 dead-swell 4 hissing */
void m_lupe(float x, float z, float yaw, int sitting);
void m_chispa(float x, float z, float yaw, float walk);
void m_chispa_sit(float x, float y, float z, float yaw, float turn, float lean, int flags, float ember, float wag);   /* flags: 1 papirosa, 2 jaw open, 4 crying */
void m_toffee_sit(float x, float y, float z, float yaw, float lean, float ear, int flags, float ember);              /* m_toffee_sill with a yaw */

void fx_reset(void);
void fx_dust(float x, float y, float z, int n, unsigned color);
void fx_chunks(float x, float y, float z, int n, unsigned color);
void fx_smoke(float x, float y, float z);
void fx_ring(float x, float z, float max_r, unsigned color);
void fx_popup(float x, float z, const char *text, unsigned color);
void fx_popup_at(float x, float y, float z, const char *text, unsigned color);   /* at a height */
void fx_hat(float x, float z);
void d_thing_sprite(int id, float x, float y, float z, float size, unsigned color);   /* a lost thing's drawing as a camera-facing sprite */
void fx_splat(float x, float z, float r, unsigned color);      /* a stain on the floor that fades after ~15 s */
void fx_spray(float x, float y, float z, float dx, float dz, int n, float speed, unsigned color);   /* droplets along (dx,dz); 0,0 = all round */
void fx_flash(float x, float y, float z, float size, unsigned color);   /* a quick bright pop where a hit lands */
void fx_update(float dt);
void fx_draw_solid(void);
void fx_draw_blend(void);
void fx_draw_2d(void);          /* popups; needs the 3D camera of this frame */

void  ui_rect(float x, float y, float w, float h, unsigned color);
void  ui_quad(const float p[4][2], unsigned color);                  /* any four corners */
void  ui_slash(float x0, float y0, float x1, float y1, float w, unsigned color);   /* a tapered stroke, like a claw mark */
void  ui_frame(float x, float y, float w, float h, unsigned fill, unsigned border);
float ui_text(float x, float y, const char *s, unsigned color);          /* returns the x after the text */
float ui_text_s(float x, float y, const char *s, unsigned color, float scale);
int   ui_text_w(const char *s);
void  ui_text_c(float cx, float y, const char *s, unsigned color);       /* centred */
void  ui_text_wrap(float x, float y, float w, const char *s, int max_chars, unsigned color);
void  ui_image(int tex, float x, float y, float w, float h, unsigned color);
void  ui_grain(void);
int   world_to_screen(float x, float y, float z, float *sx, float *sy);

/* palette (Lantern Market) */
#define C_SUMI   RGB(28,27,34)
#define C_WASHI  RGB(243,237,225)
#define C_TOMATO RGB(228,71,47)
#define C_MUSTARD RGB(242,182,50)
#define C_TEAL   RGB(42,140,130)
#define C_ROSE   RGB(242,167,181)
#define C_GREY   RGB(120,112,108)

/* ---------- audio.c ---------- */
enum { S_DIG, S_BITE, S_HIT, S_SQUEAK, S_PICK, S_HURT, S_BARK, S_UI, S_HATCH, S_MEOW, S_BOOM, S_SNIFF, S_BUY, S_MATCH, S_PUFF, S_HOWL, S_STEAM, S_CLANK, S_SPLASH, S_BELL, S_WHISTLE, S_STAMP, S_CRACK, S_SWISH, S_LANTERN, S_ROAR, S_FOUND, S_CRUNCH, S_THUD, S_POP, S_HUH, S_WHINE, S_HISS, S_SLAM, S_SCRATCH, S_SLOWMO, S_COUNT };
enum { MUS_NONE, MUS_FLAT, MUS_CELLAR, MUS_MOMO, MUS_RADIO, MUS_PIPES, MUS_FOREMAN, MUS_METRO, MUS_CHIEF, MUS_ICE, MUS_ATAMAN, MUS_GARDEN, MUS_BOILER };
void music_heat(float h);        /* 0..1: how far the boiler-room track has built up */
void snd_init(void);
void sfx(int id);
void music(int track);

/* ---------- save.c ---------- */
enum { UP_COMBO = 1, UP_POUNCE = 2, UP_DODGE = 4, UP_CHARGE = 8,                     /* Lupe's moves */
       UP_LAMP1 = 16, UP_LAMP2 = 32, UP_SHOVEL1 = 64, UP_SHOVEL2 = 128, UP_BOOTS = 256,    /* Greg's tools */
       UP_WAIVER = 512, UP_PASS = 1024, UP_PERMIT = 2048, UP_NIGHT = 4096,                /* Mercedes' permits */
       UP_ICEDASH = 8192, UP_SPIN = 16384, UP_JUMP = 32768, UP_KICK = 65536,              /* Sammy's moves */
       UP_ROSE = 1 << 17, UP_TEAL = 1 << 18, UP_GOLD = 1 << 19 };                          /* Anna's lantern colours */
enum { LOST_WHISTLE, LOST_PHOTO, LOST_RIBBON, LOST_STUDBOOK,                         /* the Cellar: Lupe's */
       LOST_LIGHTER, LOST_THERMOS, LOST_LOGBOOK, LOST_GLASSES, LOST_TICKET,          /* the Old Pipes: Greg's */
       LOST_GREENCARD, LOST_NOTARY, LOST_PEN, LOST_HEEL, LOST_POSTCARD,              /* the Metro: Mercedes' */
       LOST_BRACELET, LOST_EARBUD, LOST_GUARDS, LOST_MEDAL, LOST_SCRUNCHIE,          /* the Frozen Spring: Sammy's */
       LOST_CHAPMAN, LOST_DUCK, LOST_ELOREA, LOST_MIYAGI,                                                      /* the Deep Garden: Anna's (her green card is Mercedes' LOST_GREENCARD) */
       LOST_COUNT };
typedef struct { const char *name, *pickup, *owner, *found, *desc; int layer; } Thing;   /* shelf name, "you found ...", whose, where, layer */
extern const Thing things[LOST_COUNT];                                         /* src/things.c; drawings in tools/make_assets.py */
void ui_thing_art(int id, float x, float y, float size);                       /* the hand-drawn picture of a lost thing */
typedef struct {
    int cigs, upgrades, lupe;          /* lupe: how many smoke-break scenes she has had (0 = not met) */
    int lost_found, lost_returned;     /* bit per LOST_* */
    int momo_dead, ribbon_given, intro_seen, smoke_egg;
    int runs, best_floor, kills, best_kills;
    int greg, foreman_dead, greg_thanks;   /* greg: smoke-break scenes with Greg (0 = not met) */
    int sammy, ataman_dead, sammy_thanks;  /* sammy: scenes with Sammy at her rink */
    int anna, chair_dead, anna_thanks, ending_seen, card_given;   /* anna: scenes with Anna at her tripod; anna_thanks: she is home */
    int lamp_col, night_shift, ns_clear;              /* lamp colour in use (0 plain, 1 rose, 2 teal, 3 gold); night shift on; bit per guardian beaten on the night shift */
    int best_time[5];                                  /* fastest dig that ended with each guardian down, in seconds (0 = never) */
    int merc, chief_dead, merc_thanks, night_on;
    int scenes;                                        /* bit per SC_*: cutscenes seen (listed in the launcher) */   /* merc: scenes with Mercedes; night_on: her night permit is in force */
} Save;
extern Save sv;
void save_load(void);
void save_write(void);

/* ---------- level.c ---------- */
#define LW 30
#define LH 22
enum { TL_OPEN, TL_SOIL, TL_ROCK, TL_CRATE, TL_SHELF, TL_SACK, TL_BENCH, TL_CAGE, TL_PIPE, TL_VALVE, TL_DESK, TL_MAIN, TL_PILLAR, TL_TURN, TL_KIOSK, TL_SEAT, TL_HOLE, TL_TENT, TL_RINK, TL_ARCH, TL_TREE, TL_FOUNT, TL_EASEL, TL_LANTERN, TL_BOILER };   /* TL_HOLE: a fishing hole, only crossed by Sammy's jump */
/* floors: 1-3 Cellar, 4 Momo; 5-7 Old Pipes, 8 the Rat Foreman; 9-11 Metro, 12 the Chief Inspector;
   13-15 Frozen Spring, 16 the Ice Ataman; 17-19 Deep Garden, 20 the boiler room and the Chairman */
enum { LAYER_CELLAR, LAYER_PIPES, LAYER_METRO, LAYER_ICE, LAYER_GARDEN, LAYER_COUNT };
#define LAYER_OF(f) (((f) - 1) / 4)
#define FLOOR_IN(f) (((f) - 1) % 4 + 1)          /* 1..3, 4 = the guardian's floor */
#define BOSS_FLOOR(layer) ((layer) * 4 + 4)
const char *floor_name(int floor);              /* "Cellar, floor 2", "Old Pipes, the main valve" */
enum { PK_CIG, PK_BONE, PK_OIL, PK_LOST };
enum { RAT_GRUNT, RAT_PICK, RAT_JAM, RAT_PLUMBER, RAT_VALVE, RAT_INSPECT, RAT_BUSK, RAT_FISHER, RAT_SLED, RAT_CLERK, RAT_STOKER, RAT_TYPES };
typedef struct { int type, value, alive; float x, z, bob; } Pickup;
typedef struct { int type, alive, hp, flash, aggro, carry; float x, z, yaw, walk, stun, cool, kx, kz, wander, wind; } Rat;
typedef struct { float x, z, t, period, burst; } Vent;   /* a steam vent: bursts for a moment every period seconds */
typedef struct { int alive, kind; float x, z, tx, tz, t, dur; } Jar;   /* kind: 0 a jar of jam, 1 a stamped form (leaves soot), 2 a hot coal */
typedef struct { float z, x0, x1, t, period, pos; int on; } Track;   /* a tram line: the ghost trolley runs along it every period seconds */
typedef struct {
    unsigned char t[LH][LW], crate_hp[LH][LW], seen[LH][LW];
    float dig[LH][LW];
    Pickup pk[96]; int npk;
    Rat rat[40]; int nrat;
    Jar jar[12];
    int floor, is_boss, boss_live;                         /* boss_live: the guardian is in the room (run.c sets it) */
    float start_x, start_z, hatch_x, hatch_z; int has_hatch;
    float bench_x, bench_z; int has_bench;
    float cage_x, cage_z;
    float drain_x, drain_z; int has_drain;                /* the way down to the next layer, under a dead guardian */
    unsigned char deco[LH][LW];                           /* floor decoration: 1 puddle, 2 grate (in the Frozen Spring: where an icicle falls), 3 rail, 4 open turnstile, 5 slick ice, 6 soot */
    Vent vent[16]; int nvent;
    Track track[4]; int ntrack;                           /* deco 3 marks the rail tiles */
    short dist[LH][LW];          /* steps to the player through open tiles (for rats) */
} Level;
extern Level lv;
void level_gen(int floor);
int  level_solid(int tx, int tz);
void level_flow(float px, float pz);
void level_draw(float cx, float cz);
Rat *level_spawn_rat(int type, float x, float z);

/* ---------- run.c: one dig, from the ladder to the lamp going out ---------- */
enum { PERK_THIMBLE, PERK_KOPEK, PERK_OIL, PERK_MARROW, PERK_TOOTH, PERK_TOY, PERK_SOCKS, PERK_DUCK, PERK_COUNT };
enum { END_DEAD, END_LAMP, END_QUIT, END_WIN };
typedef struct { int floor, cigs, kills, perks, hp, maxhp, boss_killed; float oil, oil_max;
                 float time, cp_x, cp_z; int has_cp, revived, night; } Run;   /* time: seconds this dig; cp: the last lantern she lit; night: on the night shift */
extern Run run;
extern const char *perk_name[PERK_COUNT], *perk_desc[PERK_COUNT];
void run_start(int floor);          /* begin a new run on the given floor (see LAYER_OF) */
void run_next_floor(int perk);      /* called after the pocket-item choice */
void run_update(float dt);
void run_draw(void);
void run_music(void);                /* play the right track for the floor she is on */
void run_dev_boss_intro(int who);       /* play Momo's entrance (developer menu, the launcher's replay) */
void run_dev_reunion(void);          /* the launcher replays the reunion */
void run_dev_slide(int kind);        /* developer menu: play the drain slide (1), the handcar ride (2), the slide down the frozen stairs (3) or the dive under the ice (4) */

/* ---------- game.c: screens around the run (title, flat, shop, dialogue, summaries) ---------- */
typedef struct { int who; const char *text; } Line;      /* who: 0 narrator, 1 Lupe, 2 Momo, 3 Greg, 4 the Foreman, 5 Mercedes, 6 the Chief Inspector, 7 Sammy, 8 the Ice Ataman, 9 Anna, 10 the Chairman */
void game_init(void);
void game_frame(float dt);
void dialog(const Line *lines, int n, void (*done)(void));
int  dialog_busy(void);
void game_pick_perk(void);          /* run.c asks for the pocket-item screen */
void game_run_over(int reason);     /* run.c reports the run has ended */
void game_ending(void);
int  guardian_dead(int layer);
void thing_card(int i, int popup, float t);   /* game.c: a lost thing's card (shelf, or popup = just found; t = seconds open) */      /* game.c: has this layer's guardian ever been beaten */
int  way_blocked(int layer);        /* game.c: guardian gone but she lacks the thing that opens the way down (and who sells it says so) */             /* run.c: the Chairman is gone and the boiler is lit. Roll the ending. */
void shake(float amount);
float shake_x(void); float shake_y(void);
#ifndef UG_DEV
#define UG_DEV 0                      /* the Makefiles set this: DEV=1 (default) adds the developer menu, DEV=0 is Anna's copy */
#endif
extern int dev_speed, dev_mute, g_vstat;   /* speed readout on screen; music off; vertices drawn this frame */
void music_refresh(void);
extern int dev_god, dev_oil;          /* developer menu switches (desktop: UG_GOD=1 also sets dev_god) */
void dev_open(void);
int dev_update(float dt);
void dev_draw(void);
void game_dev_go(int where);          /* 0 flat, 1-20 that floor (4 Momo, 8 Foreman, 12 Chief Inspector, 16 Ice Ataman, 20 Chairman), 21 window smoke, 22 the drain slide, 23 the handcar ride, 24 the ice slide, 25 the dive, 26 the ending */
#define N_LINES(a) ((int)(sizeof(a) / sizeof((a)[0])))
/* lantern.c: sharing with the Lantern launcher (cutscenes it can replay, photos, the letter) */
enum { SC_INTRO, SC_WINDOW, SC_CHISPA, SC_DRAIN, SC_HANDCAR, SC_ICECHUTE, SC_DIVE, SC_REUNION, SC_HEAT, SC_ROOF, SC_LETTER, SC_CREDITS, SC_MOMO, SC_FOREMAN, SC_CHIEF, SC_ATAMAN, SC_CHAIRMAN, SCENE_COUNT };
typedef struct { const char *id, *title; } Scene;
extern const Scene scenes[SCENE_COUNT];
extern int ug_replay;                     /* the scene the launcher asked to replay, or -1 */
void lantern_sync(void);                  /* at start: write the list of seen scenes, back-fill from older saves */
void lantern_scene(int id);               /* she has seen this one */
int  lantern_play_request(void);          /* the scene the launcher asked for (and forget the request), or -1 */
void lantern_photo(const char *name);     /* save this frame to the launcher's photos, once ever */
void lantern_snap(const unsigned *px, int stride);
int  lantern_snap_wanted(void);
void lantern_letter(void);                /* put the ending's letter in the launcher's letters, once */
#endif
