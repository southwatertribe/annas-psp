/* level.c: builds a floor and draws it.
   A floor is a 30 x 22 grid of tiles. It starts as solid soil; handmade rooms (the little ASCII maps below)
   are stamped into it at random spots, so every run is different but every room is fair.
   Toffee digs her own tunnels between them. */
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "ug.h"

Level lv;

/* Room maps:  . floor   k jam shelf   s potato sack   c crate   $ cigarette   b bone   o oil can
               r cellar rat   p pickpocket   j jam thrower   S ladder (start)   H hatch (exit)   B bench   L lost thing
   Old Pipes:  P pipe stack   V valve wheel   ~ puddle   x steam vent   w plumber rat   v valve rat   D Greg's desk
   Metro:      I pillar   T turnstile (opens with Mercedes' dog permit)   K kiosk   # wall   = tram rail (a whole row)
               i ticket inspector   u busker   M Mercedes' bench
   Frozen Spring: - slick ice   O fishing hole   ^ an icicle hangs here   N fisher's tent   f ice fisher   z sled rat   Y Sammy's bench
   Deep Garden:   A arch   t fruit tree   F fountain   l one of Anna's lanterns (lights when Toffee comes near)   % soot
               O a gap in the cascade (needs Sammy's jump)   q Committee clerk   h stoker rat   E Anna's tripod (TL_EASEL: she was a painter in the first draft) */
static const char *R_START[]  = { "...", ".S.", "...", 0 };
static const char *R_HATCH[]  = { "kk.kk", ".r...", "..H.r", ".....", 0 };
static const char *R_PANTRY[] = { "kkkkk", "$.r.$", "..c..", ".c.c.", 0 };
static const char *R_SACKS[]  = { "s..$s", ".p...", "...p.", "s$..s", 0 };
static const char *R_JAM[]    = { "k.j.k", ".....", "..c..", "$...$", ".r.r.", 0 };
static const char *R_CRATES[] = { "cc.cc", "c.b.c", "..r..", "cc.cc", 0 };
static const char *R_NEST[]   = { "..p..", ".p$p.", "..$..", 0 };
static const char *R_STORE[]  = { "s.o.s", ".j.j.", "..$..", 0 };
static const char *R_SMOKE[]  = { ".....", ".B...", ".....", 0 };
static const char *R_LOST[]   = { "k...k", "..L..", ".r.r.", 0 };
static const char *P_HATCH[]  = { "P...P", ".w...", "..H.~", ".~...", 0 };
static const char *P_BOILER[] = { "PP.PP", "$.w.$", "~.x.~", ".c.c.", 0 };
static const char *P_VALVES[] = { "V...V", ".x.x.", "..v..", "$.x.$", 0 };
static const char *P_FLOOD[]  = { "~~$~~", "~p~~.", ".~~p~", "~$~~~", 0 };
static const char *P_WORK[]   = { "cc.Pc", "..b..", ".w.w.", "c.P.c", 0 };
static const char *P_GALLERY[]= { "P.x.P", ".....", "x.$.x", ".....", "P.w.P", 0 };
static const char *P_STEAM[]  = { "x.o.x", ".v.p.", "..$..", "V.x.V", 0 };
static const char *P_DESK[]   = { ".....", ".D...", ".....", 0 };
static const char *P_LOST[]   = { "P.x.P", "~.L.~", ".w.v.", 0 };
static const char *M_HATCH[]  = { "I...I", ".i...", "..H..", ".....", 0 };
static const char *M_PLATF[]  = { "I.$.I", ".....", "=====", ".....", "I.i.I", 0 };
static const char *M_HALL[]   = { "#####", "#$o$#", "#TTT#", ".....", ".i.u.", 0 };
static const char *M_BUSK[]   = { "..u..", ".r.r.", "..$..", "c...c", 0 };
static const char *M_KIOSK[]  = { "K.$.K", ".....", ".i.p.", "I...I", 0 };
static const char *M_CROSS[]  = { ".I.I.", "=====", "..$..", "=====", ".u.i.", 0 };
static const char *M_BENCH[]  = { "c.b.c", ".p.p.", "..o..", "I.i.I", 0 };
static const char *M_SEAT[]   = { ".....", ".M...", ".....", 0 };
static const char *M_LOST[]   = { "I...I", "..L..", ".i.u.", 0 };
static const char *I_HATCH[]  = { "N...N", ".f...", "..H.-", ".--..", 0 };
static const char *I_POND[]   = { "-----", "-$O$-", "--f--", "-----", 0 };
static const char *I_CAMP[]   = { "N.$.N", ".f.f.", "..O..", "c...c", 0 };
static const char *I_RUN[]    = { "------", "z---$-", "------", "-$---z", 0 };
static const char *I_ICICLE[] = { "^.^.^", ".$.$.", "^.r.^", ".....", 0 };
static const char *I_CRACK[]  = { "#####", "#$o$#", "#OOO#", ".....", ".p.f.", 0 };
static const char *I_SLIDE[]  = { "c-^-c", "-----", "-z-r-", "--b--", 0 };
static const char *I_RINK[]   = { "-----", "-Y---", "-----", 0 };
static const char *I_LOST[]   = { "^...^", "-.L.-", ".f.z.", 0 };
static const char *G_HATCH[]  = { "OOOOO", "O...O", "O.H.O", "OOOOO", 0 };
static const char *G_ARCADE[] = { "A.$.A", ".....", "A.q.A", "..l..", "A.$.A", 0 };
static const char *G_ORCHARD[]= { "t.$.t", ".q.h.", "t.b.t", "..$.l", 0 };
static const char *G_FOUNT[]  = { ".$.$.", ".qFq.", ".....", "l...t", 0 };
static const char *G_CASCADE[]= { "#####", "#$o$#", "#OOO#", ".....", ".h.q.", 0 };
static const char *G_SOOT[]   = { "%%%%%", "%q%h%", "%%l%%", "%$%$%", 0 };
static const char *G_STUDIO[] = { "l.$.t", ".h.q.", "..o..", "A...A", 0 };
static const char *G_EASEL[]  = { ".....", ".E..l", ".....", 0 };
static const char *G_LOST[]   = { "A...A", "%.L.%", ".q.h.", 0 };
static const char **GENERIC[LAYER_COUNT][6] = { { R_PANTRY, R_SACKS, R_JAM, R_CRATES, R_NEST, R_STORE },
                                                { P_BOILER, P_VALVES, P_FLOOD, P_WORK, P_GALLERY, P_STEAM },
                                                { M_PLATF, M_HALL, M_BUSK, M_KIOSK, M_CROSS, M_BENCH },
                                                { I_POND, I_CAMP, I_RUN, I_ICICLE, I_CRACK, I_SLIDE },
                                                { G_ARCADE, G_ORCHARD, G_FOUNT, G_CASCADE, G_SOOT, G_STUDIO } };
static const char **HATCH_ROOM[LAYER_COUNT] = { R_HATCH, P_HATCH, M_HATCH, I_HATCH, G_HATCH }, **SMOKE_ROOM[LAYER_COUNT] = { R_SMOKE, P_DESK, M_SEAT, I_RINK, G_EASEL }, **LOST_ROOM[LAYER_COUNT] = { R_LOST, P_LOST, M_LOST, I_LOST, G_LOST };
static const char *layer_names[LAYER_COUNT] = { "Cellar", "Old Pipes", "Metro", "Frozen Spring", "Deep Garden" }, *bottom_names[LAYER_COUNT] = { "Cellar, the bottom", "Old Pipes, the main valve", "Metro, the ticket hall", "Frozen Spring, the lake", "The boiler room" };
const char *floor_name(int floor) {
    static char b[48]; int layer = LAYER_OF(floor); if (layer >= LAYER_COUNT) layer = LAYER_COUNT - 1;
    if (FLOOR_IN(floor) == 4) return bottom_names[layer];
    snprintf(b, sizeof b, "%s, floor %d", layer_names[layer], FLOOR_IN(floor)); return b;
}
static int layer_all_found(int layer) { for (int i = 0; i < LOST_COUNT; i++) if (things[i].layer == layer && !(sv.lost_found & (1 << i))) return 0; return 1; }

static struct { int x, z, w, h; } placed[12]; static int nplaced;

static Pickup *add_pickup(int type, int value, float x, float z) {
    if (lv.npk >= 96) return 0;
    Pickup *p = &lv.pk[lv.npk++]; p->type = type; p->value = value; p->x = x; p->z = z; p->alive = 1; p->bob = frand() * 6; return p;
}
Rat *level_spawn_rat(int type, float x, float z) {
    Rat *r = 0;
    for (int i = 0; i < lv.nrat; i++) if (!lv.rat[i].alive) { r = &lv.rat[i]; break; }
    if (!r) { if (lv.nrat >= 40) return 0; r = &lv.rat[lv.nrat++]; }
    memset(r, 0, sizeof *r); r->type = type; r->alive = 1; r->x = x; r->z = z; r->yaw = frand() * 6.28f;
    r->hp = type == RAT_STOKER ? 5 : type == RAT_PLUMBER ? 4 : (type == RAT_GRUNT || type == RAT_INSPECT || type == RAT_FISHER) ? 3 : 2; r->cool = 0.5f + frand();
    if (sv.night_shift) r->hp++;                                            /* the night shift: every rat takes one more bite */
    return r;
}
static void level_add_vent(float x, float z, float period) {
    if (lv.nvent >= 16) return;
    Vent *v = &lv.vent[lv.nvent++]; v->x = x; v->z = z; v->period = period; v->t = frand() * period; v->burst = 0; lv.deco[(int)z][(int)x] = 2;
}
static void level_add_track(float z, float x0, float x1, float period) {
    if (lv.ntrack >= 4) return;
    Track *t = &lv.track[lv.ntrack++]; t->z = z; t->x0 = x0; t->x1 = x1; t->period = period; t->t = frand() * period * 0.6f; t->on = 0;
    for (int x = (int)x0; x < (int)x1; x++) lv.deco[(int)z][x] = 3;
}
static int stamp(const char **room, int x0, int z0, int x1, int z1) {      /* try to place a room inside the given box */
    int h = 0, w = (int)strlen(room[0]); while (room[h]) h++;
    for (int tries = 0; tries < 60; tries++) {
        int x = x0 + irand(x1 - x0 - w + 1), z = z0 + irand(z1 - z0 - h + 1), ok = 1;
        if (x < 2 || z < 2 || x + w > LW - 2 || z + h > LH - 2) continue;
        for (int i = 0; i < nplaced; i++)
            if (x < placed[i].x + placed[i].w + 2 && x + w + 2 > placed[i].x && z < placed[i].z + placed[i].h + 2 && z + h + 2 > placed[i].z) ok = 0;
        if (!ok) continue;
        placed[nplaced].x = x; placed[nplaced].z = z; placed[nplaced].w = w; placed[nplaced].h = h; nplaced++;
        int chance = 55 + FLOOR_IN(lv.floor) * 15;                                    /* deeper floors: more of each room's rats show up */
        for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
            int tx = x + c, tz = z + r; float fx = tx + 0.5f, fz = tz + 0.5f; char ch = room[r][c];
            lv.t[tz][tx] = TL_OPEN;
            switch (ch) {
            case 'k': lv.t[tz][tx] = TL_SHELF; break;
            case 's': lv.t[tz][tx] = TL_SACK; break;
            case 'c': lv.t[tz][tx] = TL_CRATE; lv.crate_hp[tz][tx] = 2; break;
            case '$': add_pickup(PK_CIG, 1 + irand(2), fx, fz); break;
            case 'b': add_pickup(PK_BONE, 1, fx, fz); break;
            case 'o': add_pickup(PK_OIL, 1, fx, fz); break;
            case 'r': if (irand(100) < chance) level_spawn_rat(RAT_GRUNT, fx, fz); break;
            case 'p': if (irand(100) < chance) level_spawn_rat(RAT_PICK, fx, fz); break;
            case 'j': if (irand(100) < chance - 20) level_spawn_rat(RAT_JAM, fx, fz); break;
            case 'S': lv.start_x = fx; lv.start_z = fz; break;
            case 'H': lv.hatch_x = fx; lv.hatch_z = fz; lv.has_hatch = 1; break;
            case 'B': lv.t[tz][tx] = TL_BENCH; lv.bench_x = fx; lv.bench_z = fz; lv.has_bench = 1; break;
            case 'I': lv.t[tz][tx] = TL_PILLAR; break;
            case 'K': lv.t[tz][tx] = TL_KIOSK; break;
            case '#': lv.t[tz][tx] = TL_ROCK; break;
            case 'T': if (sv.upgrades & UP_PERMIT) lv.deco[tz][tx] = 4; else lv.t[tz][tx] = TL_TURN; break;   /* with the dog permit the turnstiles let her through */
            case '=': if (c == 0) level_add_track(fz, (float)x, (float)(x + w), 7.0f + frand() * 3.0f); break;
            case 'i': if (irand(100) < chance) level_spawn_rat(RAT_INSPECT, fx, fz); break;
            case 'u': if (irand(100) < chance - 10) level_spawn_rat(RAT_BUSK, fx, fz); break;
            case 'M': lv.t[tz][tx] = TL_SEAT; lv.bench_x = fx; lv.bench_z = fz; lv.has_bench = 1; break;
            case '-': lv.deco[tz][tx] = 5; break;
            case 'O': lv.t[tz][tx] = TL_HOLE; break;
            case 'N': lv.t[tz][tx] = TL_TENT; break;
            case '^': level_add_vent(fx, fz, 3.2f + frand() * 2.4f); break;                    /* in the Frozen Spring a "vent" is an icicle waiting to fall */
            case 'f': if (irand(100) < chance) level_spawn_rat(RAT_FISHER, fx, fz); break;
            case 'z': if (irand(100) < chance - 10) level_spawn_rat(RAT_SLED, fx, fz); break;
            case 'A': lv.t[tz][tx] = TL_ARCH; break;
            case 't': lv.t[tz][tx] = TL_TREE; break;
            case 'F': lv.t[tz][tx] = TL_FOUNT; break;
            case 'l': lv.t[tz][tx] = TL_LANTERN; break;                                          /* crate_hp 1 = lit */
            case '%': lv.deco[tz][tx] = 6; break;
            case 'q': lv.deco[tz][tx] = room == G_SOOT ? 6 : 0; if (irand(100) < chance) level_spawn_rat(RAT_CLERK, fx, fz); break;
            case 'h': lv.deco[tz][tx] = room == G_SOOT ? 6 : 0; if (irand(100) < chance) level_spawn_rat(RAT_STOKER, fx, fz); break;
            case 'E': lv.t[tz][tx] = TL_EASEL; lv.bench_x = fx; lv.bench_z = fz; lv.has_bench = 1; break;
            case 'Y': lv.t[tz][tx] = TL_RINK; lv.bench_x = fx; lv.bench_z = fz; lv.has_bench = 1; break;
            case 'P': lv.t[tz][tx] = TL_PIPE; break;
            case 'V': lv.t[tz][tx] = TL_VALVE; break;
            case '~': lv.deco[tz][tx] = 1; break;
            case 'x': level_add_vent(fx, fz, 3.4f + frand() * 1.4f); break;
            case 'w': if (irand(100) < chance) level_spawn_rat(RAT_PLUMBER, fx, fz); break;
            case 'v': if (irand(100) < chance) level_spawn_rat(RAT_VALVE, fx, fz); break;
            case 'D': lv.t[tz][tx] = TL_DESK; lv.bench_x = fx; lv.bench_z = fz; lv.has_bench = 1; break;
            case 'L': { int ids[LOST_COUNT], n = 0;                           /* one of this layer's things she hasn't found yet */
                for (int i = 0; i < LOST_COUNT; i++) if (things[i].layer == LAYER_OF(lv.floor) && !(sv.lost_found & (1 << i))) ids[n++] = i;
                if (n) add_pickup(PK_LOST, ids[irand(n)], fx, fz); else add_pickup(PK_CIG, 5, fx, fz); } break;
            }
        }
        return 1;
    }
    return 0;
}
static void gen_arena(void) {
    memset(lv.t, TL_ROCK, sizeof lv.t);
    for (int z = 4; z <= 17; z++) for (int x = 8; x <= 22; x++) lv.t[z][x] = TL_OPEN;
    lv.start_x = 15.5f; lv.start_z = 16.5f; lv.is_boss = 1;
}
static void gen_momo(void) {                                                /* the bottom of the Cellar */
    static const int pil[4][2] = { {11,8}, {19,8}, {11,14}, {19,14} };
    gen_arena();
    for (int i = 0; i < 4; i++) lv.t[pil[i][1]][pil[i][0]] = TL_ROCK;
    lv.t[4][8] = lv.t[4][22] = lv.t[17][8] = lv.t[17][22] = TL_SHELF;
    lv.t[4][15] = sv.momo_dead ? TL_OPEN : TL_CAGE; lv.cage_x = 15.5f; lv.cage_z = 4.5f;
    lv.t[16][9] = lv.t[16][21] = TL_CRATE; lv.crate_hp[16][9] = lv.crate_hp[16][21] = 2;
    lv.drain_x = 15.5f; lv.drain_z = 11.5f; lv.has_drain = sv.momo_dead;     /* the grate comes loose when Momo goes */
}
static void gen_foreman(void) {                                             /* the main valve room at the bottom of the Old Pipes */
    static const int pil[4][2] = { {11,8}, {19,8}, {11,14}, {19,14} };
    static const int vt[9][2] = { {13,6}, {17,6}, {9,10}, {21,10}, {15,10}, {12,12}, {18,12}, {10,16}, {20,16} };
    static const int pud[8][2] = { {9,5}, {10,5}, {21,6}, {14,9}, {16,13}, {17,13}, {12,16}, {19,15} };
    gen_arena();
    for (int i = 0; i < 4; i++) lv.t[pil[i][1]][pil[i][0]] = TL_PIPE;
    lv.t[4][15] = TL_MAIN; lv.cage_x = 15.5f; lv.cage_z = 4.5f;               /* cage_x/z: where the main valve is */
    lv.t[4][8] = lv.t[4][22] = TL_VALVE; lv.t[17][8] = lv.t[17][22] = TL_PIPE;
    lv.t[16][9] = lv.t[16][21] = TL_CRATE; lv.crate_hp[16][9] = lv.crate_hp[16][21] = 2;
    for (int i = 0; i < 8; i++) lv.deco[pud[i][1]][pud[i][0]] = 1;
    for (int i = 0; i < 9; i++) level_add_vent(vt[i][0] + 0.5f, vt[i][1] + 0.5f, 5.0f + i * 0.37f);
}
static void gen_chief(void) {                                               /* the ticket hall at the bottom of the Metro */
    static const int pil[4][2] = { {11,7}, {19,7}, {11,14}, {19,14} };
    gen_arena();
    for (int i = 0; i < 4; i++) lv.t[pil[i][1]][pil[i][0]] = TL_PILLAR;
    lv.t[4][8] = lv.t[4][22] = TL_KIOSK; lv.cage_x = 15.5f; lv.cage_z = 4.5f;     /* cage_x/z: the turnstiles to the Frozen Spring */
    for (int x = 13; x <= 17; x++) lv.t[4][x] = TL_TURN;
    lv.t[16][9] = lv.t[16][21] = TL_CRATE; lv.crate_hp[16][9] = lv.crate_hp[16][21] = 2;
    level_add_track(11.5f, 8, 23, 9.0f);
}
static void gen_ataman(void) {                                              /* the lake at the bottom of the Frozen Spring: all slick ice */
    static const int hole[4][2] = { {12,8}, {19,8}, {11,13}, {20,13} };
    static const int ic[10][2] = { {10,6}, {15,6}, {21,6}, {13,9}, {18,10}, {9,11}, {15,12}, {22,11}, {12,15}, {18,15} };
    gen_arena();
    for (int z = 4; z <= 15; z++) for (int x = 8; x <= 22; x++) lv.deco[z][x] = 5;
    for (int i = 0; i < 4; i++) lv.t[hole[i][1]][hole[i][0]] = TL_HOLE;
    lv.t[4][8] = lv.t[4][22] = TL_TENT; lv.cage_x = 15.5f; lv.cage_z = 5.5f;      /* cage_x/z: the Ataman's own hole, where he ends up */
    lv.t[16][9] = lv.t[16][21] = TL_CRATE; lv.crate_hp[16][9] = lv.crate_hp[16][21] = 2;
    for (int i = 0; i < 10; i++) level_add_vent(ic[i][0] + 0.5f, ic[i][1] + 0.5f, 7.0f + i * 0.61f);
}
static void gen_boiler(void) {                                              /* the boiler room, under everything: the cold boiler, four of Anna's lanterns, coal */
    static const int lan[4][2] = { {10,7}, {20,7}, {10,14}, {20,14} };
    gen_arena();
    for (int i = 0; i < 4; i++) lv.t[lan[i][1]][lan[i][0]] = TL_LANTERN;
    lv.t[4][14] = lv.t[4][15] = lv.t[4][16] = TL_BOILER; lv.cage_x = 15.5f; lv.cage_z = 4.5f;   /* cage_x/z: the firebox door */
    lv.t[4][8] = lv.t[4][22] = lv.t[17][8] = lv.t[17][22] = TL_SACK;
    lv.t[16][9] = lv.t[16][21] = TL_CRATE; lv.crate_hp[16][9] = lv.crate_hp[16][21] = 2;
}
void level_gen(int floor) {
    int layer = LAYER_OF(floor), fin = FLOOR_IN(floor);
    if (layer >= LAYER_COUNT) { layer = LAYER_COUNT - 1; floor = BOSS_FLOOR(layer); fin = 4; }
    memset(&lv, 0, sizeof lv); lv.floor = floor; nplaced = 0;
    if (fin == 4) { if (layer == LAYER_GARDEN) gen_boiler(); else if (layer == LAYER_ICE) gen_ataman(); else if (layer == LAYER_METRO) gen_chief(); else if (layer == LAYER_PIPES) gen_foreman(); else gen_momo(); return; }
    for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++)
        lv.t[z][x] = (x == 0 || z == 0 || x == LW - 1 || z == LH - 1) ? TL_ROCK : TL_SOIL;
    stamp(R_START, 2, 6, 8, 16);
    stamp(HATCH_ROOM[layer], LW - 10, 3, LW - 2, LH - 3);
    if (fin == 2) stamp(SMOKE_ROOM[layer], 9, 2, 21, LH - 2);
    if (fin != 2 && !layer_all_found(layer)) stamp(LOST_ROOM[layer], 8, 2, LW - 8, LH - 2);
    int first = irand(6);
    for (int i = 0; i < 4; i++) stamp(GENERIC[layer][(first + i) % 6], 6, 2, LW - 2, LH - 2);
    for (int i = 0; i < 7; i++) {                                           /* a few boulders to dig around */
        int x = 2 + irand(LW - 4), z = 2 + irand(LH - 4);
        for (int k = 0; k < 3; k++) { if (lv.t[z][x] == TL_SOIL) lv.t[z][x] = TL_ROCK; x += irand(3) - 1; z += irand(3) - 1; if (x < 1 || z < 1 || x >= LW - 1 || z >= LH - 1) break; }
    }
    for (int i = 0, n = 0; n < 14 + fin * 3 && i < 500; i++) {               /* things buried in the soil */
        int x = 1 + irand(LW - 2), z = 1 + irand(LH - 2);
        if (lv.t[z][x] != TL_SOIL) continue;
        add_pickup(n == 0 ? PK_OIL : (n == 1 && irand(2)) ? PK_BONE : PK_CIG, 1 + irand(2), x + 0.5f, z + 0.5f); n++;
    }
}
int level_solid(int tx, int tz) {
    if (tx < 0 || tz < 0 || tx >= LW || tz >= LH) return 1;
    return lv.t[tz][tx] != TL_OPEN;
}
void level_flow(float px, float pz) {                                       /* breadth-first search outwards from Toffee */
    static short q[LW * LH]; int head = 0, tail = 0;
    for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++) lv.dist[z][x] = 999;
    int sx = (int)px, sz = (int)pz; if (sx < 0 || sz < 0 || sx >= LW || sz >= LH) return;
    lv.dist[sz][sx] = 0; q[tail++] = (short)(sz * LW + sx);
    while (head < tail) {
        int c = q[head++], x = c % LW, z = c / LW, d = lv.dist[z][x] + 1;
        static const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) { int nx = x + dx[k], nz = z + dz[k];
            if (level_solid(nx, nz) || lv.dist[nz][nx] <= d) continue;
            lv.dist[nz][nx] = (short)d; q[tail++] = (short)(nz * LW + nx); }
    }
}

/* ---------------- drawing ---------------- */
static unsigned vary(unsigned c, int x, int z, int amt) {                   /* nudge a colour per tile so the ground isn't uniform */
    unsigned h = (unsigned)(x * 73856093) ^ (unsigned)(z * 19349663); int d = (int)(h % (unsigned)(amt * 2 + 1)) - amt;
    int r = (int)(c & 255) + d, g = (int)(c >> 8 & 255) + d, b = (int)(c >> 16 & 255) + d;
    if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    return RGB(r, g, b);
}
static int tall(int x, int z) { if (x < 0 || z < 0 || x >= LW || z >= LH) return 1; return lv.t[z][x] == TL_SOIL || lv.t[z][x] == TL_ROCK; }
static void block(int x, int z, float h, unsigned top, unsigned side) {
    float t[4][3] = { { x, h, z }, { x + 1, h, z }, { x + 1, h, z + 1 }, { x, h, z + 1 } };
    d_quad(t, top, 1.0f, 0, 0, 1, 1);
    if (!tall(x, z + 1)) { float s[4][3] = { { x, h, z + 1 }, { x + 1, h, z + 1 }, { x + 1, 0, z + 1 }, { x, 0, z + 1 } }; d_quad(s, side, 0.78f, 0, 0, 1, h); }
    if (!tall(x - 1, z)) { float s[4][3] = { { x, h, z }, { x, h, z + 1 }, { x, 0, z + 1 }, { x, 0, z } }; d_quad(s, side, 0.6f, 0, 0, 1, h); }
    if (!tall(x + 1, z)) { float s[4][3] = { { x + 1, h, z + 1 }, { x + 1, h, z }, { x + 1, 0, z }, { x + 1, 0, z + 1 } }; d_quad(s, side, 0.6f, 0, 0, 1, h); }
}
static unsigned th(int x, int z) { unsigned h = (unsigned)(x * 73856093) ^ (unsigned)(z * 19349663); return h ^ (h >> 11); }
void level_draw(float cx, float cz) {
    int x0 = (int)cx - 11, x1 = (int)cx + 11, z0 = (int)cz - 9, z1 = (int)cz + 6, pipes = LAYER_OF(lv.floor) == LAYER_PIPES, metro = LAYER_OF(lv.floor) == LAYER_METRO, ice = LAYER_OF(lv.floor) == LAYER_ICE, garden = LAYER_OF(lv.floor) == LAYER_GARDEN;
    if (x0 < 0) x0 = 0; if (z0 < 0) z0 = 0; if (x1 >= LW) x1 = LW - 1; if (z1 >= LH) z1 = LH - 1;
    d_blend(0);
    d_tex(pipes || metro || ice || garden ? T_TILE : T_FLOOR);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (!tall(x, z) && lv.t[z][x] != TL_HOLE) {
        float f[4][3] = { { x, 0, z }, { x + 1, 0, z }, { x + 1, 0, z + 1 }, { x, 0, z + 1 } };
        unsigned c = ice ? RGB(206,220,236) : metro ? RGB(216,206,184) : pipes ? RGB(150,166,158) : lv.is_boss ? RGB(168,160,150) : RGB(176,158,136);
        if (lv.deco[z][x] == 1) c = RGB(84,112,118);                          /* a puddle: darker, wetter tiles */
        if (lv.deco[z][x] == 3) c = RGB(86,80,78);                            /* the track bed */
        if (metro && lv.deco[z][x] != 3 && ((x + z) & 1)) c = RGB(150,88,76); /* checkerboard station floor */
        if (lv.deco[z][x] == 5) c = ((x + z) & 1) ? RGB(110,196,246) : RGB(134,210,250);   /* swept, slick ice */
        if (garden) c = lv.is_boss ? (((x + z) & 1) ? RGB(120,112,116) : RGB(134,126,128)) : ((x + z) & 1) ? RGB(236,180,160) : RGB(224,160,144);   /* pink stone paving; iron plate in the boiler room */
        if (lv.deco[z][x] == 6) c = RGB(64,60,66);                            /* soot: the colour papered over */
        d_quad(f, vary(c, x, z, lv.deco[z][x] == 5 ? 3 : 8), 1.0f, 0, 0, 1, 1);
    }
    d_tex(T_SOIL);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (lv.t[z][x] == TL_SOIL)
        block(x, z, 1.0f - lv.dig[z][x] * 0.45f, vary(garden ? RGB(84,150,76) : ice ? RGB(240,244,250) : metro ? RGB(112,104,100) : pipes ? RGB(92,100,90) : RGB(122,78,50), x, z, ice ? 6 : 12), garden ? RGB(56,108,60) : ice ? RGB(170,190,216) : metro ? RGB(86,80,78) : pipes ? RGB(70,78,72) : RGB(96,60,40));
    d_tex(pipes ? T_RUST : T_BRICK);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (lv.t[z][x] == TL_ROCK)
        block(x, z, 1.1f, vary(garden ? (lv.is_boss ? RGB(96,92,100) : RGB(232,158,140)) : ice ? RGB(140,190,226) : metro ? RGB(214,204,184) : pipes ? RGB(158,92,70) : RGB(126,122,130), x, z, 8), garden ? (lv.is_boss ? RGB(70,66,76) : RGB(200,120,108)) : ice ? RGB(92,140,196) : metro ? RGB(168,70,62) : pipes ? RGB(132,74,58) : RGB(104,100,110));
    d_tex(-1);
    if (pipes) {                                                            /* pipes run along the walls and over the brickwork */
        static const unsigned pc[3] = { RGB(60,110,100), RGB(150,84,50), RGB(120,124,128) };
        d_pivot(0, 0, 0, 0, 1);
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { unsigned h = th(x / 3, z);
            if (lv.t[z][x] == TL_ROCK) {
                if (h % 3 == 0) { int run = 1; while (run < 3 && (x + run) % 3 != 0 && x + run <= x1 && lv.t[z][x + run] == TL_ROCK) run++;     /* one long box per run of bricks, not one per tile */
                    if (x % 3 == 0 || x == x0 || lv.t[z][x - 1] != TL_ROCK) d_box(x + run * 0.5f, 1.22f, z + 0.3f + (h >> 4 & 3) * 0.12f, (float)run, 0.16f, 0.16f, pc[h >> 6 & 1]); }
            } else if (!tall(x, z) && z > 0 && lv.t[z - 1][x] == TL_ROCK && th(x / 4, z + 7) % 2 == 0) {
                d_box(x + 0.5f, 0.74f, z + 0.09f, 1.0f, 0.13f, 0.13f, pc[th(x / 4, z) % 3]);
                if (x % 4 == 1) d_box_glow(x + 0.5f, 0.92f, z + 0.1f, 0.12f, 0.12f, 0.03f, th(x, z) % 2 ? RGB(190,50,44) : RGB(214,206,190));
            }
            if (lv.deco[z][x] == 1 && !tall(x, z)) { float gx = x + 0.2f + (h & 3) * 0.12f; d_box(gx, 0.012f, z + 0.35f + (h >> 2 & 3) * 0.1f, 0.22f, 0.004f, 0.05f, RGB(190,224,226)); }
        }
    }
    if (metro) {                                                            /* rails, wall mosaics and station lamps */
        static const unsigned mc[4] = { RGB(42,140,130), RGB(242,182,50), RGB(228,71,47), RGB(60,90,150) };
        d_pivot(0, 0, 0, 0, 1);
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { unsigned h = th(x, z);
            if (lv.deco[z][x] == 3) { if (x == x0 || lv.deco[z][x - 1] != 3) { int run = 1; while (x + run <= x1 && lv.deco[z][x + run] == 3) run++;      /* one long pair of rails per stretch */
                    d_box(x + run * 0.5f, 0.05f, z + 0.25f, (float)run, 0.07f, 0.06f, RGB(170,170,180)); d_box(x + run * 0.5f, 0.05f, z + 0.75f, (float)run, 0.07f, 0.06f, RGB(170,170,180)); }
                d_box(x + 0.5f, 0.02f, z + 0.5f, 0.16f, 0.03f, 0.8f, RGB(70,52,40)); }
            else if (lv.deco[z][x] == 4) { d_box(x + 0.08f, 0.35f, z + 0.5f, 0.1f, 0.7f, 0.5f, RGB(150,150,160)); d_box_glow(x + 0.08f, 0.74f, z + 0.5f, 0.08f, 0.06f, 0.2f, RGB(110,220,130)); }   /* an open turnstile */
            else if (!tall(x, z) && z > 0 && lv.t[z - 1][x] == TL_ROCK) {
                if (h % 3 == 0) d_box(x + 0.5f, 0.62f, z + 0.03f, 0.7f, 0.34f, 0.05f, mc[h >> 4 & 3]);                      /* a mosaic panel */
                else if (h % 7 == 1) d_box_glow(x + 0.5f, 1.0f, z + 0.1f, 0.16f, 0.16f, 0.16f, RGB(255,214,150)); }          /* a lamp globe that still works */
        }
    }
    if (garden && !lv.is_boss) {                                            /* flowers in the hedges, arched niches and vines on the pink walls */
        static const unsigned fc[4] = { RGB(250,170,60), RGB(228,71,47), RGB(243,237,225), RGB(242,167,181) };
        d_pivot(0, 0, 0, 0, 1);
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { unsigned h = th(x, z);
            if (lv.t[z][x] == TL_SOIL && h % 3 == 0 && lv.dig[z][x] <= 0) d_box_glow(x + 0.25f + (h >> 3 & 3) * 0.15f, 1.02f, z + 0.3f + (h >> 5 & 3) * 0.12f, 0.12f, 0.05f, 0.12f, fc[h >> 8 & 3]);
            else if (!tall(x, z) && z > 0 && lv.t[z - 1][x] == TL_ROCK) {
                if (h % 3 == 0) { d_box(x + 0.5f, 0.5f, z + 0.03f, 0.5f, 0.8f, 0.05f, RGB(150,84,84)); d_box(x + 0.5f, 0.94f, z + 0.03f, 0.3f, 0.12f, 0.05f, RGB(150,84,84)); }   /* an arched niche */
                else if (h % 5 == 1) d_box(x + 0.3f + (h >> 4 & 3) * 0.1f, 0.7f, z + 0.03f, 0.1f, 0.8f, 0.04f, RGB(70,130,70)); } }                                           /* a vine */
    }
    if (ice) {                                                              /* icicles along the walls, glints on the swept ice, and the ones waiting to fall */
        d_pivot(0, 0, 0, 0, 1);
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { unsigned h = th(x, z);
            if (!tall(x, z) && z > 0 && lv.t[z - 1][x] == TL_ROCK && h % 2 == 0) { d_box(x + 0.2f + (h >> 3 & 3) * 0.15f, 0.9f, z + 0.05f, 0.08f, 0.4f, 0.08f, RGB(214,236,250)); if (h % 3 == 0) d_box(x + 0.75f, 0.98f, z + 0.05f, 0.06f, 0.24f, 0.06f, RGB(214,236,250)); }
            if (lv.deco[z][x] == 5 && h % 3 == 0 && !tall(x, z) && lv.t[z][x] == TL_OPEN) d_box(x + 0.3f + (h >> 4 & 3) * 0.1f, 0.012f, z + 0.3f + (h >> 6 & 3) * 0.1f, 0.3f, 0.004f, 0.03f, RGB(236,246,252)); }   /* a skate mark */
        for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i]; if (v->x < x0 || v->x > x1 + 1 || v->z < z0 || v->z > z1 + 1) continue;
            d_pivot(v->x, 0, v->z, 0.6f + i, 1);
            d_box(0, 0.012f, 0, 0.5f, 0.004f, 0.04f, RGB(96,130,170)); d_box(0.05f, 0.012f, 0.05f, 0.04f, 0.004f, 0.4f, RGB(96,130,170));     /* old cracks in the floor mark the spot */
            if (v->burst > 0) { float y = v->burst > 0.75f ? (v->burst - 0.75f) / 0.15f * 3.2f : 0;                                          /* it comes down point first and sticks */
                d_box(0, y + 0.5f, 0, 0.26f, 0.5f, 0.26f, RGB(214,236,250)); d_box(0, y + 0.18f, 0, 0.14f, 0.36f, 0.14f, RGB(190,224,246)); d_box(0, y + 0.85f, 0, 0.36f, 0.2f, 0.36f, RGB(226,240,250)); } }
    }
    if (!ice) for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i]; if (v->x < x0 || v->x > x1 + 1 || v->z < z0 || v->z > z1 + 1) continue;      /* steam vents: a grate that glows before it blows */
        d_pivot(v->x, 0, v->z, 0, 1);
        d_box(0, 0.02f, 0, 0.72f, 0.04f, 0.72f, RGB(52,50,54)); for (int k = 0; k < 2; k++) d_box(-0.16f + k * 0.32f, 0.045f, 0, 0.12f, 0.02f, 0.62f, RGB(16,14,16));
        if (v->burst > 0 || v->t > v->period - 0.7f) d_box_glow(0, 0.05f, 0, 0.5f, 0.012f, 0.5f, v->burst > 0 ? RGB(250,244,236) : RGB(230,120,50)); }
    if (lv.has_drain) { d_pivot(lv.drain_x, 0, lv.drain_z, 0, 1);            /* the open drain, its grate thrown aside */
        d_box(0, 0.03f, 0, 1.3f, 0.06f, 1.3f, RGB(96,64,48)); d_box_glow(0, 0.05f, 0, 1.02f, 0.05f, 1.02f, RGB(6,10,12)); d_box_glow(0, 0.065f, 0, 0.5f, 0.03f, 0.5f, RGB(20,52,56));
        d_pivot(lv.drain_x + 1.15f, 0, lv.drain_z + 0.3f, 0.5f, 1); d_box(0, 0.05f, 0, 1.0f, 0.06f, 1.0f, RGB(84,56,44)); for (int k = 0; k < 5; k++) d_box(-0.36f + k * 0.18f, 0.09f, 0, 0.06f, 0.03f, 0.84f, RGB(40,30,28)); }
    if (lv.is_boss && pipes) { d_pivot(19.5f, 0, 4.0f, 0, 1);                 /* the arch to the Metro: bricked up until she breaks through */
        d_box(0, 0.7f, -0.04f, 2.2f, 1.4f, 0.12f, RGB(96,92,100));
        if (sv.best_floor > BOSS_FLOOR(LAYER_PIPES)) d_box_glow(0, 0.62f, 0.0f, 1.5f, 1.24f, 0.14f, RGB(10,8,10));           /* broken open: a dark hole and rails */
        else { d_box(0, 0.62f, 0.0f, 1.8f, 1.24f, 0.14f, RGB(170,150,120)); for (int k = 0; k < 4; k++) d_box(0, 0.16f + k * 0.3f, 0.02f, 1.8f, 0.03f, 0.14f, RGB(110,96,80)); }
        d_box_glow(0, 1.5f, 0.02f, 0.5f, 0.3f, 0.06f, C_TOMATO); d_box_glow(0, 1.5f, 0.06f, 0.3f, 0.08f, 0.04f, C_WASHI); }
    if (lv.is_boss && metro) { d_pivot(15.5f, 0, 4.0f, 0, 1);                 /* beyond the turnstiles: the stairs down, frozen solid */
        d_box(0, 0.75f, -0.04f, 3.4f, 1.5f, 0.12f, RGB(196,186,170)); d_box_glow(0, 0.66f, 0.0f, 2.8f, 1.3f, 0.14f, RGB(170,214,236)); d_box_glow(0, 1.64f, 0.02f, 0.9f, 0.26f, 0.06f, RGB(60,90,150)); }
    d_tex(-1);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
        int t = lv.t[z][x]; float fx = x + 0.5f, fz = z + 0.5f;
        if (t == TL_CRATE) { d_pivot(fx, 0, fz, 0, 1); d_box(0, 0.4f, 0, 0.84f, 0.8f, 0.84f, RGB(150,104,62)); d_box(0, 0.4f, 0.43f, 0.84f, 0.12f, 0.02f, RGB(110,74,44)); d_box(0, 0.81f, 0, 0.9f, 0.04f, 0.14f, RGB(110,74,44)); }
        else if (t == TL_SHELF) { d_pivot(fx, 0, fz, 0, 1); d_box(0, 0.6f, -0.1f, 0.96f, 1.2f, 0.5f, RGB(96,66,44));
            static const unsigned jam[4] = { RGB(190,50,60), RGB(232,160,50), RGB(120,60,110), RGB(200,196,170) };
            for (int k = 0; k < 3; k++) { d_box(-0.3f + k * 0.3f, 1.3f, -0.1f, 0.2f, 0.24f, 0.2f, jam[(x + z + k) & 3]); d_box(-0.3f + k * 0.3f, 0.75f, 0.16f, 0.2f, 0.22f, 0.04f, jam[(x * 3 + k) & 3]); } }
        else if (t == TL_SACK) { d_pivot(fx, 0, fz, (x * 7 + z) * 0.5f, 1); d_box(0, 0.3f, 0, 0.7f, 0.6f, 0.56f, garden ? RGB(40,38,44) : RGB(170,150,110)); d_box(0, 0.66f, 0, 0.3f, 0.14f, 0.3f, garden ? RGB(28,26,30) : RGB(150,130,96)); }   /* in the boiler room: a heap of coal */
        else if (t == TL_BENCH) { d_pivot(fx, 0, fz, 0, 1); d_box(0.5f, 0.42f, 0, 1.9f, 0.08f, 0.5f, RGB(120,84,54)); d_box(-0.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(90,60,40)); d_box(1.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(90,60,40));
            d_box(1.25f, 0.5f, 0, 0.2f, 0.06f, 0.2f, RGB(150,150,156));                                                   /* ashtray */
            d_box(-1.0f, 0.3f, -0.2f, 0.5f, 0.6f, 0.3f, RGB(110,60,44)); d_box_glow(-1.0f, 0.4f, -0.04f, 0.3f, 0.14f, 0.02f, RGB(242,182,50)); }  /* radio */
        else if (t == TL_PIPE) { d_pivot(fx, 0, fz, 0, 1); static const unsigned pc[3] = { RGB(60,110,100), RGB(150,84,50), RGB(120,124,128) };
            d_box(-0.24f, 0.7f, -0.1f, 0.3f, 1.4f, 0.3f, pc[(x + z) % 3]); d_box(0.16f, 0.6f, 0.12f, 0.24f, 1.2f, 0.24f, pc[(x + z + 1) % 3]); d_box(0.2f, 0.45f, -0.26f, 0.18f, 0.9f, 0.18f, pc[2]);
            d_box(-0.24f, 0.5f, -0.1f, 0.38f, 0.08f, 0.38f, RGB(90,64,48)); d_box(0.16f, 0.9f, 0.12f, 0.32f, 0.08f, 0.32f, RGB(90,64,48));
            d_box(-0.24f, 1.0f, 0.08f, 0.2f, 0.2f, 0.05f, C_WASHI); d_box_glow(-0.24f, 1.02f, 0.11f, 0.03f, 0.1f, 0.02f, C_TOMATO); }
        else if (t == TL_VALVE || t == TL_MAIN) { float k = t == TL_MAIN ? 1.7f : 1.0f; d_pivot(fx, 0, fz, 0, k);
            d_box(0, 0.45f, -0.1f, 0.34f, 0.9f, 0.34f, RGB(120,124,128)); d_box(0, 0.8f, -0.1f, 0.44f, 0.1f, 0.44f, RGB(90,64,48)); d_box(0, 0.62f, 0.14f, 0.08f, 0.08f, 0.2f, RGB(60,56,60));
            d_pivot(fx, 0.62f * k, fz + 0.27f * k, 0, k);                    /* the red wheel, facing the room */
            d_box(0, 0, 0, 0.6f, 0.08f, 0.06f, RGB(196,52,44)); d_box(0, 0, 0, 0.08f, 0.6f, 0.06f, RGB(196,52,44));
            d_box(0, 0.28f, 0, 0.5f, 0.07f, 0.07f, RGB(170,44,40)); d_box(0, -0.28f, 0, 0.5f, 0.07f, 0.07f, RGB(170,44,40)); d_box(0.28f, 0, 0, 0.07f, 0.5f, 0.07f, RGB(170,44,40)); d_box(-0.28f, 0, 0, 0.07f, 0.5f, 0.07f, RGB(170,44,40)); }
        else if (t == TL_DESK) { d_pivot(fx, 0, fz, 0, 1);                     /* Greg's desk in the boiler room: lamp, gauges, radio, tea */
            d_box(0.5f, 0.62f, 0.5f, 1.9f, 0.08f, 0.7f, RGB(110,84,60)); d_box(-0.35f, 0.3f, 0.5f, 0.1f, 0.6f, 0.6f, RGB(84,62,46)); d_box(1.35f, 0.3f, 0.5f, 0.1f, 0.6f, 0.6f, RGB(84,62,46));
            d_box(1.2f, 0.8f, 0.5f, 0.3f, 0.26f, 0.2f, RGB(110,60,44)); d_box_glow(1.2f, 0.82f, 0.61f, 0.2f, 0.08f, 0.02f, RGB(242,182,50));    /* radio */
            d_box(-0.15f, 0.9f, 0.4f, 0.05f, 0.5f, 0.05f, RGB(60,56,60)); d_box_glow(-0.05f, 1.16f, 0.45f, 0.26f, 0.1f, 0.2f, RGB(120,200,150));  /* green banker's lamp */
            d_box(0.75f, 0.73f, 0.62f, 0.12f, 0.16f, 0.12f, RGB(60,120,80)); d_box(0.45f, 0.67f, 0.66f, 0.2f, 0.03f, 0.14f, RGB(150,150,156));     /* thermos, ashtray */
            d_box(0.5f, 0.9f, -0.42f, 2.2f, 1.8f, 0.14f, RGB(84,96,92));                                                                          /* gauge board behind him */
            for (int k = 0; k < 4; k++) { d_box(-0.25f + k * 0.5f, 1.3f, -0.34f, 0.3f, 0.3f, 0.04f, C_WASHI); d_box_glow(-0.25f + k * 0.5f + (k & 1 ? 0.05f : -0.04f), 1.34f, -0.31f, 0.03f, 0.14f, 0.02f, C_TOMATO); } }
        else if (t == TL_PILLAR) { d_pivot(fx, 0, fz, 0, 1); d_box(0, 0.65f, 0, 0.5f, 1.3f, 0.5f, RGB(220,212,200)); d_box(0, 1.34f, 0, 0.66f, 0.1f, 0.66f, RGB(196,186,170)); d_box(0, 0.5f, 0, 0.52f, 0.12f, 0.52f, C_TEAL); }
        else if (t == TL_TURN) { d_pivot(fx, 0, fz, 0, 1); d_box(-0.42f, 0.35f, 0, 0.12f, 0.7f, 0.5f, RGB(150,150,160)); d_box(0.05f, 0.5f, 0, 0.84f, 0.06f, 0.06f, RGB(196,52,44)); d_box_glow(-0.42f, 0.74f, 0, 0.1f, 0.06f, 0.2f, RGB(230,70,50)); }
        else if (t == TL_KIOSK) { d_pivot(fx, 0, fz, 0, 1); d_box(0, 0.55f, 0, 0.9f, 1.1f, 0.9f, RGB(60,110,104)); d_box(0, 1.14f, 0.04f, 1.04f, 0.08f, 1.0f, RGB(170,60,54)); d_box_glow(0, 0.72f, 0.46f, 0.6f, 0.36f, 0.02f, RGB(250,214,140)); }
        else if (t == TL_SEAT) { d_pivot(fx, 0, fz, 0, 1);                     /* Mercedes' bench on the platform, under the station clock */
            d_box(0.5f, 0.42f, 0, 1.9f, 0.08f, 0.5f, RGB(130,90,58)); d_box(0.5f, 0.74f, -0.22f, 1.9f, 0.5f, 0.06f, RGB(130,90,58));
            d_box(-0.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(60,56,60)); d_box(1.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(60,56,60));
            d_box(-0.9f, 0.9f, -0.2f, 0.08f, 1.8f, 0.08f, RGB(60,56,60)); d_box_glow(-0.9f, 1.7f, -0.2f, 0.46f, 0.46f, 0.1f, RGB(250,240,214)); d_box_glow(-0.86f, 1.76f, -0.14f, 0.03f, 0.2f, 0.02f, C_SUMI);   /* the clock: stopped */
            d_box(1.3f, 0.56f, 0, 0.3f, 0.2f, 0.2f, RGB(110,60,44)); d_box_glow(1.3f, 0.58f, 0.11f, 0.2f, 0.07f, 0.02f, RGB(242,182,50)); }                                                       /* her little radio */
        else if (t == TL_HOLE && garden) { d_pivot(fx, 0, fz, 0, 1);           /* a gap in the cascade: water running over the edge of the stone */
            d_box(0, 0.02f, 0, 1.0f, 0.04f, 1.0f, RGB(196,120,108)); d_box_glow(0, 0.03f, 0, 0.84f, 0.035f, 0.84f, RGB(20,70,84)); d_box_glow(0.1f * sinf(g_time * 2 + x), 0.05f, fmodf(g_time * 0.6f + x * 0.37f, 0.7f) - 0.35f, 0.5f, 0.01f, 0.08f, RGB(150,214,220)); }
        else if (t == TL_ARCH) { d_pivot(fx, 0, fz, 0, 1);                     /* an arch of pink tuff */
            d_box(-0.36f, 0.6f, 0, 0.22f, 1.2f, 0.4f, RGB(232,158,140)); d_box(0.36f, 0.6f, 0, 0.22f, 1.2f, 0.4f, RGB(232,158,140)); d_box(0, 1.28f, 0, 0.98f, 0.2f, 0.44f, RGB(214,138,124)); d_box(0, 1.12f, 0, 0.5f, 0.12f, 0.36f, RGB(196,116,104)); }
        else if (t == TL_TREE) { d_pivot(fx, 0, fz, (x * 5 + z) * 0.7f, 1); int pom = (x + z) & 1;   /* apricot or pomegranate */
            d_box(0, 0.4f, 0, 0.16f, 0.8f, 0.16f, RGB(110,74,50)); d_box(0, 1.0f, 0, 0.8f, 0.5f, 0.8f, pom ? RGB(60,124,70) : RGB(96,150,70)); d_box(0.1f, 1.34f, -0.05f, 0.5f, 0.3f, 0.5f, pom ? RGB(74,140,80) : RGB(116,168,80));
            for (int k = 0; k < 3; k++) d_box_glow(0.42f * cosf(k * 2.1f), 0.86f + k * 0.14f, 0.42f * sinf(k * 2.1f), 0.1f, 0.1f, 0.1f, pom ? RGB(214,40,60) : RGB(250,170,60)); }
        else if (t == TL_FOUNT) { d_pivot(fx, 0, fz, 0, 1);                    /* a drinking fountain: the water still runs */
            d_box(0, 0.2f, 0, 0.9f, 0.4f, 0.9f, RGB(214,138,124)); d_box_glow(0, 0.41f, 0, 0.7f, 0.02f, 0.7f, RGB(90,180,200)); d_box(0, 0.6f, 0, 0.14f, 0.5f, 0.14f, RGB(196,116,104));
            d_box_glow(0, 0.92f + 0.05f * sinf(g_time * 9), 0, 0.08f, 0.2f, 0.08f, RGB(200,236,240)); }
        else if (t == TL_LANTERN) { d_pivot(fx, 0, fz, 0, 1); int on = lv.crate_hp[z][x];   /* one of Anna's photo lamps on its stand */
            static const unsigned lc[4] = { RGB(255,214,140), RGB(250,170,190), RGB(130,226,206), RGB(255,200,70) };
            d_box(0, 0.5f, 0, 0.06f, 1.0f, 0.06f, RGB(60,56,60)); d_box(0, 0.04f, 0, 0.5f, 0.05f, 0.06f, RGB(60,56,60)); d_box(0, 0.04f, 0, 0.06f, 0.05f, 0.5f, RGB(60,56,60));
            d_box(0, 1.2f, -0.12f, 0.5f, 0.5f, 0.04f, RGB(40,40,46));                    /* the reflector behind the bulb */
            if (on) { d_box_glow(0, 1.2f, -0.08f, 0.42f, 0.42f, 0.04f, C_WASHI); d_box_glow(0, 1.2f, 0, 0.2f, 0.2f, 0.16f, lc[sv.lamp_col & 3]); }
            else d_box(0, 1.2f, 0, 0.2f, 0.2f, 0.16f, RGB(150,144,140)); }
        else if (t == TL_EASEL) { d_pivot(fx, 0, fz, 0, 1);                    /* Anna's corner: a stool, her camera on its tripod, a line of prints, her bag, a radio */
            d_box(0.9f, 0.3f, 0, 0.4f, 0.6f, 0.4f, RGB(120,84,54));
            d_box(1.6f, 0.55f, 0.36f, 0.05f, 1.1f, 0.05f, RGB(50,50,56)); d_box(1.45f, 0.5f, 0.2f, 0.05f, 1.0f, 0.05f, RGB(50,50,56)); d_box(1.45f, 0.5f, 0.52f, 0.05f, 1.0f, 0.05f, RGB(50,50,56));   /* tripod */
            d_box(1.55f, 1.2f, 0.36f, 0.3f, 0.22f, 0.2f, RGB(30,30,36)); d_box(1.76f, 1.2f, 0.36f, 0.14f, 0.14f, 0.14f, RGB(120,120,134)); d_box_glow(1.84f, 1.2f, 0.36f, 0.02f, 0.08f, 0.08f, RGB(150,190,230));
            d_box(0.6f, 0.8f, -0.42f, 0.05f, 1.6f, 0.05f, RGB(120,84,54)); d_box(2.4f, 0.8f, -0.42f, 0.05f, 1.6f, 0.05f, RGB(120,84,54)); d_box(1.5f, 1.56f, -0.42f, 1.8f, 0.02f, 0.02f, C_WASHI);   /* prints pegged on a line */
            for (int k = 0; k < 4; k++) d_box_glow(0.9f + k * 0.4f, 1.36f, -0.42f, 0.3f, 0.36f, 0.02f, k == 0 ? RGB(236,170,150) : k == 1 ? RGB(250,214,120) : k == 2 ? RGB(226,140,140) : RGB(150,200,190));
            d_box(1.2f, 0.12f, 0.75f, 0.4f, 0.24f, 0.26f, RGB(60,64,60));                                                                            /* camera bag */
            d_box(-0.2f, 0.14f, 0.5f, 0.3f, 0.2f, 0.2f, RGB(110,60,44)); d_box_glow(-0.2f, 0.16f, 0.61f, 0.2f, 0.07f, 0.02f, RGB(242,182,50)); }
        else if (t == TL_BOILER && x == 15) { d_pivot(fx, 0, fz, 0, 1); int lit = sv.chair_dead && !lv.boss_live;   /* the boiler: cold and furred with frost until the very end */
            d_box(0, 0.9f, -0.1f, 2.9f, 1.8f, 0.9f, RGB(84,88,96)); d_box(0, 1.84f, -0.1f, 2.6f, 0.12f, 0.8f, RGB(60,62,70));
            d_box(-1.0f, 2.3f, -0.2f, 0.3f, 1.0f, 0.3f, RGB(110,112,120)); d_box(1.0f, 2.3f, -0.2f, 0.3f, 1.0f, 0.3f, RGB(110,112,120));
            d_box(0, 0.55f, 0.37f, 1.0f, 0.8f, 0.06f, RGB(50,50,58)); d_box_glow(0, 0.55f, 0.41f, 0.76f, 0.56f, 0.02f, lit ? RGB(255,150,50) : RGB(30,50,84));
            for (int k = 0; k < 3; k++) { d_box(-0.9f + k * 0.9f, 1.4f, 0.37f, 0.34f, 0.34f, 0.04f, C_WASHI); d_box_glow(-0.9f + k * 0.9f + (lit ? 0.08f : -0.08f), 1.44f, 0.4f, 0.03f, 0.16f, 0.02f, C_TOMATO); }
            if (!lit) d_box(0, 1.92f, -0.1f, 2.7f, 0.05f, 0.84f, RGB(214,232,246)); }
        else if (t == TL_HOLE) { d_pivot(fx, 0, fz, 0, 1);                     /* a fishing hole: black water, a rim of chipped ice */
            d_box(0, 0.02f, 0, 1.0f, 0.04f, 1.0f, RGB(214,232,246)); d_box_glow(0, 0.03f, 0, 0.8f, 0.035f, 0.8f, RGB(14,34,60)); d_box_glow(0.1f, 0.05f, -0.12f, 0.3f, 0.01f, 0.06f, RGB(60,110,160)); }
        else if (t == TL_TENT) { d_pivot(fx, 0, fz, 0, 1);                     /* a fisher's tent */
            d_box(0, 0.3f, 0, 0.92f, 0.6f, 0.92f, RGB(214,120,50)); d_box(0, 0.72f, 0, 0.62f, 0.26f, 0.62f, RGB(196,104,44)); d_box(0, 0.92f, 0, 0.3f, 0.14f, 0.3f, RGB(170,90,40));
            d_box_glow(0, 0.28f, 0.47f, 0.3f, 0.5f, 0.02f, RGB(250,200,110)); d_box(0, 0.62f, 0, 0.96f, 0.06f, 0.96f, RGB(236,240,246)); }
        else if (t == TL_RINK) { d_pivot(fx, 0, fz, 0, 1);                     /* Sammy's bench by the ice she swept: speaker, cones, a lantern */
            d_box(0.5f, 0.42f, 0, 1.9f, 0.08f, 0.5f, RGB(120,150,170)); d_box(0.5f, 0.74f, -0.22f, 1.9f, 0.5f, 0.06f, RGB(120,150,170));
            d_box(-0.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(60,56,60)); d_box(1.3f, 0.2f, 0, 0.1f, 0.4f, 0.44f, RGB(60,56,60));
            d_box(1.3f, 0.6f, 0, 0.36f, 0.26f, 0.2f, RGB(40,40,52)); d_box_glow(1.22f, 0.6f, 0.11f, 0.12f, 0.12f, 0.02f, RGB(120,206,186)); d_box_glow(1.4f, 0.6f, 0.11f, 0.08f, 0.08f, 0.02f, C_TOMATO);   /* her speaker */
            d_box(-1.0f, 0.5f, -0.2f, 0.08f, 1.0f, 0.08f, RGB(60,56,60)); d_box_glow(-1.0f, 1.1f, -0.2f, 0.3f, 0.34f, 0.3f, RGB(255,220,150));                                                          /* lantern on a pole */
            d_box(-0.8f, 0.15f, 0.9f, 0.2f, 0.3f, 0.2f, C_TOMATO); d_box(2.0f, 0.15f, 0.9f, 0.2f, 0.3f, 0.2f, C_TOMATO); }
        else if (t == TL_CAGE) { d_pivot(fx, 0, fz, 0, 1); d_box(0, 0.04f, 0, 0.95f, 0.08f, 0.95f, RGB(70,70,76)); d_box(0, 0.92f, 0, 0.95f, 0.08f, 0.95f, RGB(70,70,76));
            for (int k = 0; k < 5; k++) { d_box(-0.44f + k * 0.22f, 0.48f, 0.44f, 0.05f, 0.84f, 0.05f, RGB(110,110,118)); d_box(-0.44f, 0.48f, -0.44f + k * 0.22f, 0.05f, 0.84f, 0.05f, RGB(110,110,118)); d_box(0.44f, 0.48f, -0.44f + k * 0.22f, 0.05f, 0.84f, 0.05f, RGB(110,110,118)); } }
    }
    if (lv.is_boss && garden && sv.chair_dead && !lv.boss_live) m_stoker(13.2f, 0, 5.9f, 0.2f, 0, 4, 0, 0);   /* the Stoker, warm again, asleep by its boiler */
    if (lv.is_boss && ice && sv.ataman_dead && !lv.boss_live) m_ataman(lv.cage_x, -0.5f, lv.cage_z, 1.5708f, 0, 3, 0);     /* frozen mid-scowl, waist deep in his own hole */
    if (lv.has_hatch) { d_pivot(lv.hatch_x, 0, lv.hatch_z, 0, 1); d_box(0, 0.03f, 0, 0.9f, 0.06f, 0.9f, RGB(80,60,44)); d_box(0, 0.05f, 0, 0.7f, 0.05f, 0.7f, RGB(22,18,18)); d_box_glow(0.28f, 0.09f, 0.28f, 0.1f, 0.04f, 0.1f, C_MUSTARD); }
    if (!lv.is_boss || 1) { d_pivot(lv.start_x, 0, lv.start_z - 0.45f, 0, 1);                                              /* the ladder she came down */
        d_box(-0.22f, 0.8f, 0, 0.06f, 1.6f, 0.06f, RGB(120,90,60)); d_box(0.22f, 0.8f, 0, 0.06f, 1.6f, 0.06f, RGB(120,90,60));
        for (int k = 0; k < 5; k++) d_box(0, 0.2f + k * 0.3f, 0, 0.44f, 0.05f, 0.05f, RGB(120,90,60)); }
}
