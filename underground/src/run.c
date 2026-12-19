/* run.c: one dig. Toffee, the lamp, rats, jars, steam vents, pickups, the hatch, the guardian at the bottom of each layer
   (Momo under the Cellar, the Rat Foreman under the Old Pipes, the Chief Inspector under the Metro, the Ice Ataman under the Frozen Spring), the ghost trolley,
   icicles and slick ice, and the rides between layers (the drain slide, the handcar, the ice chute). */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ug.h"

Run run;
const char *perk_name[PERK_COUNT] = { "Grandma's thimble", "Lucky kopek", "Tin of lamp oil", "Marrow bone", "Sharp tooth", "Squeaky toy", "Wool socks", "Anna's rubber duck" };
const char *perk_desc[PERK_COUNT] = { "Dig almost twice as fast.", "Cigarettes are often worth double.", "Refill the lamp, and then some.",
    "One more bone of health, this run.", "Every bite hurts more.", "Barks stun for twice as long.", "Walk faster.", "Squeaks now and then. Rats freeze." };

/* ---- Toffee ---- */
static struct {
    float x, z, yaw, walk, inv, kx, kz;
    float bite_cd, bite_show, combo_t, charge, dash_t, dash_cd, dash_dx, dash_dz, bark_cd, sniff_t, sniff_cd, dig_snd;
    float vx, vz, jx, jz;                 /* her speed (it only matters on ice), and where the last pounce or roll began */
    int combo, dash_kind, spun, kicked;   /* dash_kind: 1 pounce, 2 roll; spun / kicked: Sammy's spin and wall kick, once per dash */
} pl;
static float cam_x, cam_z, lamp_r, dead_t; static int bench_used, ended, floor_intro;
static float slide_t; static int slide_done, slide_kind;      /* the ride between layers (0 = none): kind 1 the slide down the drain, 2 the handcar into the Metro, 3 down the frozen stairs */
static float msg_t; static char msg[48];

/* ---- Momo ---- */
enum { M_IDLE, M_SWIPE_WIND, M_REST, M_LEAP_WIND, M_AIR, M_DYING, M_GONE };
static struct { int state, hp, flash, calls; float x, y, z, yaw, t, cool, tx, tz, sx, sz, stun; } mo;
static struct { int free, here; float x, z, yaw, walk; } chispa;

/* ---- the Rat Foreman ---- */
enum { F_IDLE, F_WIND, F_REST, F_GOVALVE, F_VALVE, F_DYING, F_GONE };
static struct { int state, hp, flash, calls, slams; float x, z, yaw, t, cool, stun, tick; } fo;
#define MOMO_HP 30
#define FOREMAN_HP 40
/* ---- the Chief Inspector ---- */
enum { C_IDLE, C_STAMP_WIND, C_PUNCH_WIND, C_REST, C_DYING, C_GONE };
static struct { int state, hp, flash, calls; float x, z, yaw, t, cool, stun, wave_r, wave_x, wave_z; } ci;
#define CHIEF_HP 50
/* ---- the Ice Ataman ---- */
enum { A_IDLE, A_AIM, A_CHARGE, A_DIZZY, A_DRILL, A_REST, A_DYING, A_GONE };
static struct { int state, hp, flash, calls, n; float x, z, yaw, t, cool, stun; } ata;
#define ATAMAN_HP 60
/* ---- the Chairman of the Rat Committee, on the Stoker ---- */
enum { K_IDLE, K_SPIT, K_SWEEP, K_DAZED, K_GAVEL, K_REST, K_DYING, K_GONE };
static struct { int state, hp, flash, n; float x, z, yaw, t, cool, stun, tink; } cm;
#define CHAIR_HP 45
static const int lan_pos[4][2] = { {10,7}, {20,7}, {10,14}, {20,14} };     /* the four lanterns in the boiler room (see gen_boiler) */
static float lantern_lock, duck_t;                                         /* no relighting for a moment after the gavel; the duck's next squeak */
static int boss_gone(void) { int l = LAYER_OF(run.floor); return l == LAYER_GARDEN ? cm.state == K_GONE : l == LAYER_ICE ? ata.state == A_GONE : l == LAYER_METRO ? ci.state == C_GONE : l == LAYER_PIPES ? fo.state == F_GONE : mo.state == M_GONE; }

static const Line L_MOMO_IN[] = { {0, "The bottom of the cellar. It smells of jam and cat."}, {2, "Mrrrow. A sausage. Walked right in."},
    {2, "The small one stays in the cage. Rat Committee orders."}, {0, "Behind the bars, something very small whimpers."} };
static const Line L_MOMO_OUT[] = { {0, "Momo is no more. The cage door swings open."}, {0, "Chispa runs in three circles and licks Toffee's nose."},
    {0, "In the middle of the floor a rusty grate has shaken loose. Cold, wet air comes up through it."},
    {0, "The ladder goes home, with everything in her pockets. The drain goes down."} };
static const Line L_G1[] = { {0, "A boiler room. Gauges, a desk, a green lamp. A very large man is asleep in the chair."}, {0, "Toffee barks once. Politely."},
    {3, "Mm? I'm awake. I was resting my eyes. On the gauges."}, {3, "…A dog. With a lamp. Fine. I've seen stranger things on nights."},
    {3, "Greg. 1A. I keep the boilers. Thirty-nine years."}, {0, "He lights a cigarette off the end of the last one."},
    {3, "The heat's gone and my tools are all over these pipes. Come by the flat, little one. A digger should have proper kit."} };
static const Line L_G2[] = { {3, "I'll tell you something, since you can't tell anyone."}, {3, "The rats left pirozhki on my desk. Cabbage. Still warm. Then sunflower seeds. Then a whole herring."},
    {3, "I sat down to eat. I closed my eyes for one minute."}, {0, "He looks at the gauges for a while."}, {3, "It was a long minute."} };
static const Line L_G3[] = { {3, "I'm quitting, you know. The doctor says. My wife says."}, {0, "He takes out a cigarette and looks at it sternly."},
    {3, "Tomorrow."}, {0, "He lights it. He offers Toffee the packet. Toffee takes one for later."} };
static const Line L_G4[] = { {3, "The Foreman is down at the main valve. Big rat. Hard hat. My cigarettes behind both his ears."}, {3, "He has my wrench. Forty years I've had that wrench."},
    {3, "When he goes for the wheel, the whole floor blows steam. Watch the grates. They glow before they go."}, {3, "Open that valve for me, little one. I'd go myself, but. Well. Look at me."} };
static const Line L_M1[] = { {0, "A platform. A stopped clock. An inspector rat is writing Toffee a very long ticket."}, {0, "\"Travelling without a dog permit. Forty cigarettes.\""},
    {5, "My client has nothing to say. And your ticket book expired in 1986."}, {0, "The inspector looks at his ticket book. He leaves."},
    {5, "Mercedes Luna. 5C. Immigration law. I take the old metro home. It's quicker than the stairs."}, {5, "You, I'll represent for free. Come by the flat. You need paperwork."} };
static const Line L_M2[] = { {5, "I lost something down here. A client's green card. The night before her hearing."}, {5, "Twelve years, and I have never lost a single page."},
    {0, "She lights a cigarette. Her hand is not quite steady."}, {5, "If you smell a small green card, you bring it to me. Not to the rats. To me."} };
static const Line L_M3[] = { {5, "My client came four years ago. One suitcase. A city of pink stone behind her."}, {5, "She always showed me the coolest photos. Lots of a dog that actually looked just like you."},
    {0, "Mercedes looks at Toffee over her glasses for a long moment."}, {5, "…Long dog. Short legs. Hm."} };
static const Line L_M4[] = { {5, "The Chief Inspector has the ticket hall. Peaked cap, monocle, a stamp that says DENIED."}, {5, "He stamps the floor and the whole hall says no. Pounce through it, or roll. Never argue from where he expects you."},
    {5, "Bring him down and I'll show him what an approval looks like."} };
static const Line L_MREST[] = { {0, "Toffee rests on the bench. Mercedes reads a file. The radio plays something slow."} };
static const Line L_CHIEF_IN[] = { {0, "The ticket hall. Turnstiles, a dead departures board, and a very large rat in a peaked cap."}, {6, "Papers."},
    {6, "No papers? Relax. We're just going to have a chat. In a van."}, {6, "DENIED."} };
static const Line L_CHIEF_OUT[] = { {0, "The Chief Inspector is no more. His monocle rolls away across the tiles."}, {0, "Heels on the stairs. Mercedes steps over what is left of him and picks up the stamp."},
    {5, "Let me show you how it's done."}, {0, "She turns it over, inks it, and brings it down on the departures board. APPROVED."}, {0, "Far above, the radiators on the third floor begin to tick."} };
static const Line L_Y1[] = { {0, "A frozen pond under the earth. Someone has swept a neat oval in the snow."}, {0, "A girl in a huge hoodie glides past backwards, earbuds in. She stops in a spray of ice."},
    {7, "Whoa. Dog."}, {7, "Nice form. Zero balance. We can work with that."}, {7, "I'm Sammy. 4D. This is my rink. Well. It is now."},
    {0, "Toffee lights up. Sammy waves the smoke away, but she sits down next to her anyway."}, {7, "Come find me upstairs. I'll teach you to move like you mean it."} };
static const Line L_Y2[] = { {7, "You know who you remind me of? My friend. Small. Stubborn. Goes straight at things."}, {7, "She moved across the whole world with one suitcase. Didn't know a soul."},
    {7, "She's the bravest person I know. Doesn't even know it."}, {0, "Sammy reties a skate lace and doesn't say anything for a while."} };
static const Line L_Y3[] = { {7, "We made bracelets, her and me. Same thread, two halves. Dumb, right?"}, {7, "Mine came off somewhere down here. I keep looking at my wrist."},
    {0, "Toffee sniffs Sammy's wrist carefully and files the smell away."}, {7, "…Okay, that's kind of cute."} };
static const Line L_Y4[] = { {7, "The rats are draining the lake. The big one's doing it. Fur hat, blades, an auger the size of a lamp post."}, {7, "The Ice Ataman. He drills, the ice cracks, the water goes down a hole to who knows where."},
    {7, "Yeah, no. Not my rink."}, {7, "He charges in straight lines. He can't turn. So you turn. Put a hole or a wall behind you and step off."} };
static const Line L_YREST[] = { {0, "Toffee rests on the bench. Sammy does slow circles on the ice. Her speaker plays something with bass."} };
static const Line L_ATA_IN[] = { {0, "The middle of the lake. The ice groans. Something very large is drilling."}, {8, "Oho. A sausage on my ice."},
    {8, "This lake is Committee property. Every drop."}, {8, "Skate, little sausage. Skate."} };
static const Line L_ATA_OUT[] = { {0, "The Ice Ataman is no more. He stands frozen mid-scowl in his own hole, fur hat and all."}, {0, "The drilling stops. Under the ice the water goes still. Then, slowly, it begins to rise."},
    {0, "A swish of blades. Sammy does one slow lap around him."}, {7, "Told you. Can't turn."}, {0, "Far above, the radiators on the fourth floor begin to tick."} };
static const Line L_A1[] = { {0, "Someone is setting up a lamp on a stand. Brown hair, bangs, a camera on a strap."}, {9, "There you are."},
    {9, "I wondered how long it would take you. I guessed three weeks. You did it in three weeks."},
    {0, "Toffee forgets every single thing Lupe taught her and wags her whole body."},
    {9, "I came down to fix the boiler. The Committee has it. So I waited. And while I waited, I took pictures."} };
static const Line L_A1_END[] = { {9, "I shoot with these lamps. Every one I set up keeps a little light. Walk past and it wakes up."}, {9, "And if it all goes dark down here, the last one you woke will bring you back. Once. So be a little careful."} };
static const Line L_ACARD[] = { {0, "Toffee noses the green card out of her scarf and puts it in Anna's hand."}, {9, "…My card."},
    {9, "Mercedes said she'd lost it. She was so upset she couldn't look at me."}, {9, "And you carried it all the way down here. In a scarf."},
    {0, "Anna puts it in her inside pocket and does up the zip. Then she checks the zip."} };
static const Line L_A2[] = { {9, "This is the street I walked to school on. That arch was a bakery. I must have a hundred pictures of that arch."},
    {9, "You don't forget the stone. Pink in the morning. Orange at six. And for about ten minutes after that, purple."},
    {0, "She lifts the camera, waits for something only she can see, and takes one frame."}, {9, "I don't need to go back, Toffee. I just need it to be somewhere. So I hung it all up down here."} };
static const Line L_A3[] = { {9, "The clerks paper over my prints at night. Grey forms. \"Images are not authorised below ground level.\""},
    {9, "So I print them again in the morning. I'm more stubborn than a form."}, {0, "She pats her jacket for a cigarette and comes up empty."},
    {9, "My Chapmans. The chocolate ones. They took the whole pack. And my duck."}, {9, "Don't ask about the duck."}, {0, "Toffee files both smells away."} };
static const Line L_A4[] = { {9, "The Chairman of the Rat Committee sits in the boiler room, on the Stoker."},
    {9, "It was the boiler's own fire once. A salamander. He keeps it cold so that it stays his."},
    {9, "Cold, it can't stand light. There are four of my lamps down there. Wake all four and it won't know which way is up."},
    {9, "That's when you bite. Not before. Before, you'll just hurt your teeth."}, {0, "She turns the radio up. Four on the floor."}, {9, "Go on. I'm right behind you."} };
static const Line L_AREST[] = { {0, "Toffee rests her chin on Anna's shoe. Anna cleans a lens. The radio plays something with a steady beat."} };
static const Line L_CHAIR_IN[] = { {0, "The boiler room. Frost on the iron. In the dark, something long and blue uncoils."}, {10, "Order. Order!"},
    {10, "Item one: a dog. Item two: a lamp. Item three: this gets messy."}, {10, "All in favour? Me. Motion carried. Stoker: kill her."} };
static const Line L_CHAIR_OUT[] = { {0, "The Stoker shakes itself like a wet dog. The Chairman goes up, turns over once, and comes down in the firebox."},
    {0, "The door swings shut on him. \"Point of ord—\""}, {0, "Boots on the iron stairs. Anna, camera bouncing on its strap, out of breath."}, {9, "You did it. Of course you did."},
    {0, "She unclips the lamp from Toffee's collar and holds the little flame to the pilot light."},
    {0, "The Stoker watches it. Blue turns to orange from the tail up. It climbs into the firebox and curls round twice."}, {0, "The boiler catches."} };
static const Line L_GREST[] = { {0, "Toffee rests under the desk. Greg snores. The radio plays something slow."} };
static const Line L_FORE_IN[] = { {0, "The main valve room. It is very hot, and it smells of wet fur and tobacco."}, {4, "Oi. No dogs on site. Where's your hard hat?"},
    {4, "This valve stays SHUT. Committee orders. Cold is good for discipline."}, {0, "He takes one of Greg's cigarettes from behind his ear and lights it on a steam pipe."} };
static const Line L_FORE_OUT[] = { {0, "The Foreman is no more. His hard hat spins on the tiles."}, {0, "Toffee takes the big red wheel in her teeth and turns it. Far above, the pipes begin to knock."},
    {0, "Greg's wrench is lying in a puddle. She takes that too."}, {0, "Behind the bricked-up arch, something long rumbles past."} };
static const Line L_S1[] = { {1, "…Who brought you down here?"}, {1, "Dogs don't open hatches, mija."}, {0, "Toffee sits down next to her. The radio crackles."},
    {1, "Lupe. 3B. I breed Xolos. Real dogs. No offence."}, {1, "You're carrying a lamp. Why is a dog carrying a lamp?"},
    {0, "She lights a cigarette and looks at Toffee for a long time."}, {1, "Come by the flat. If you're going to fight rats, somebody should teach you how."} };
static const Line L_S2[] = { {1, "Okay. Humour me. Sit."}, {0, "Toffee is already sitting."}, {1, "Shake."}, {0, "Toffee puts a lost earring in her hand."},
    {1, "…That's not shake."}, {1, "That's my earring. I lost that in March."} };
static const Line L_S3[] = { {1, "Okay. Okay. You're a very lucky dog. That's all this is."}, {0, "She lights two cigarettes. She hands one to Toffee."},
    {1, "…"}, {1, "I just gave a cigarette to a dog."}, {0, "Toffee holds it very professionally."} };
static const Line L_S4[] = { {1, "My youngest is gone. Chispa. Smallest Xolo you ever saw."}, {1, "The rats took her down to Momo. The cat. A Maine Coon the size of a Xolo. Thinks he runs this cellar."},
    {1, "I can't fit past the third floor. You can."}, {1, "Bring her back, sausage. Please."} };
static const Line L_REST[] = { {0, "Toffee rests on the bench. The radio plays something slow."} };

static float blk_t; static int blk_in;                                     /* the hatch on Anna's floor won't open until Toffee has found her */
static int anna_lock(void) { return LAYER_OF(run.floor) == LAYER_GARDEN && !lv.is_boss && lv.has_bench && sv.anna == 0; }
static void say(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_t = 2.2f; }
static float dig_time(void) { return ((run.perks & (1 << PERK_THIMBLE)) ? 0.15f : 0.27f) * ((sv.upgrades & UP_SHOVEL2) ? 0.55f : (sv.upgrades & UP_SHOVEL1) ? 0.75f : 1.0f); }   /* Greg sharpens the shovel */

static int jumping;                                                         /* set while Toffee is in the air over fishing holes */
static int solid_at(int tx, int tz) { if (jumping && tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.t[tz][tx] == TL_HOLE) return 0; return level_solid(tx, tz); }
static int hits(float x, float z, float r) {
    return solid_at((int)floorf(x - r), (int)floorf(z - r)) || solid_at((int)floorf(x + r), (int)floorf(z - r)) ||
           solid_at((int)floorf(x - r), (int)floorf(z + r)) || solid_at((int)floorf(x + r), (int)floorf(z + r));
}
static int slide(float *x, float *z, float dx, float dz, float r) {        /* move, stopping at walls; returns 1 = blocked on x, 2 = on z */
    int b = 0;
    if (hits(*x + dx, *z, r)) b |= 1; else *x += dx;
    if (hits(*x, *z + dz, r)) b |= 2; else *z += dz;
    return b;
}
void run_music(void) {                                                      /* the right track for where she is */
    int layer = LAYER_OF(run.floor), track = layer == LAYER_GARDEN ? MUS_GARDEN : layer == LAYER_ICE ? MUS_ICE : layer == LAYER_METRO ? MUS_METRO : layer == LAYER_PIPES ? MUS_PIPES : MUS_CELLAR;
    if (slide_t > 0) track = MUS_NONE;
    else if (lv.is_boss && !boss_gone()) track = layer == LAYER_GARDEN ? MUS_BOILER : layer == LAYER_ICE ? MUS_ATAMAN : layer == LAYER_METRO ? MUS_CHIEF : layer == LAYER_PIPES ? MUS_FOREMAN : MUS_MOMO;
    else if (lv.is_boss && run.boss_killed) track = MUS_FLAT;
    music(track);
}
static void start_floor(int floor) {
    level_gen(floor); fx_reset(); floor = lv.floor;
    int layer = LAYER_OF(floor);
    memset(&pl, 0, sizeof pl); pl.x = lv.start_x; pl.z = lv.start_z; pl.yaw = 0; cam_x = pl.x; cam_z = pl.z;
    run.floor = floor; bench_used = 0; ended = 0; dead_t = 0; floor_intro = 0; slide_t = 0; slide_done = 0; run.boss_killed = 0;
    if (floor > sv.best_floor) sv.best_floor = floor;
    memset(&mo, 0, sizeof mo); mo.state = M_GONE; memset(&fo, 0, sizeof fo); fo.state = F_GONE; memset(&chispa, 0, sizeof chispa);
    run.has_cp = 0; lantern_lock = 0; duck_t = 5;
    if (lv.is_boss && layer == LAYER_CELLAR) {
        if (!sv.momo_dead || run.night) { mo.state = M_IDLE; mo.hp = MOMO_HP; mo.x = 15.5f; mo.z = 7.5f; mo.yaw = 1.57f; mo.cool = 2.0f; if (!sv.momo_dead) { chispa.here = 1; chispa.x = lv.cage_x; chispa.z = lv.cage_z; } else floor_intro = 1; }
        else { floor_intro = 1; level_spawn_rat(RAT_GRUNT, 10.5f, 6.5f); level_spawn_rat(RAT_PICK, 20.5f, 6.5f); level_spawn_rat(RAT_JAM, 15.5f, 5.5f); }   /* Momo's old room */
    }
    if (lv.is_boss && layer == LAYER_PIPES) {
        if (!sv.foreman_dead || run.night) { fo.state = F_IDLE; fo.hp = FOREMAN_HP; fo.x = 15.5f; fo.z = 7.5f; fo.yaw = 1.57f; fo.cool = 2.0f; if (sv.foreman_dead) floor_intro = 1; }
        else { floor_intro = 1; level_spawn_rat(RAT_PLUMBER, 10.5f, 6.5f); level_spawn_rat(RAT_PLUMBER, 20.5f, 6.5f); level_spawn_rat(RAT_VALVE, 15.5f, 6.5f); }
    }
    memset(&ci, 0, sizeof ci); ci.state = C_GONE;
    if (lv.is_boss && layer == LAYER_METRO) {
        if (!sv.chief_dead || run.night) { ci.state = C_IDLE; ci.hp = CHIEF_HP; ci.x = 15.5f; ci.z = 7.5f; ci.yaw = 1.57f; ci.cool = 2.0f; if (sv.chief_dead) floor_intro = 1; }
        else { floor_intro = 1; level_spawn_rat(RAT_INSPECT, 10.5f, 6.5f); level_spawn_rat(RAT_INSPECT, 20.5f, 6.5f); level_spawn_rat(RAT_BUSK, 15.5f, 6.5f); }
    }
    memset(&ata, 0, sizeof ata); ata.state = A_GONE;
    if (lv.is_boss && layer == LAYER_ICE) {
        if (!sv.ataman_dead || run.night) { ata.state = A_IDLE; ata.hp = ATAMAN_HP; ata.x = 15.5f; ata.z = 7.5f; ata.yaw = 1.57f; ata.cool = 2.0f; if (sv.ataman_dead) floor_intro = 1; }
        else { floor_intro = 1; level_spawn_rat(RAT_FISHER, 10.5f, 6.5f); level_spawn_rat(RAT_SLED, 20.5f, 6.5f); level_spawn_rat(RAT_FISHER, 15.5f, 9.5f); }
    }
    memset(&cm, 0, sizeof cm); cm.state = K_GONE;
    if (lv.is_boss && layer == LAYER_GARDEN) {
        if (!sv.chair_dead || run.night) { cm.state = K_IDLE; cm.hp = CHAIR_HP; cm.x = 15.5f; cm.z = 7.5f; cm.yaw = 1.57f; cm.cool = 2.5f; music_heat(0); if (sv.chair_dead) floor_intro = 1; }
        else { floor_intro = 1; for (int i = 0; i < 4; i++) lv.crate_hp[lan_pos[i][1]][lan_pos[i][0]] = 1; }                     /* quiet now: lanterns lit, the Stoker asleep */
    }
    lv.boss_live = lv.is_boss && !boss_gone();
    if (layer == LAYER_GARDEN && FLOOR_IN(floor) == 1) { sfx(S_SPLASH); fx_dust(pl.x, 0.3f, pl.z, 12, RGB(250,190,170)); }      /* she lands in a drift of petals */
    if (layer == LAYER_ICE && FLOOR_IN(floor) == 1) { sfx(S_CRACK); fx_dust(pl.x, 0.1f, pl.z, 12, RGB(236,242,248)); }       /* she lands in a snowdrift */
    if (layer == LAYER_PIPES && FLOOR_IN(floor) == 1) { sfx(S_SPLASH); fx_dust(pl.x, 0.1f, pl.z, 10, RGB(150,190,196)); }   /* she lands in the wet */
    run_music();
#ifndef __PSP__
    { const char *w = getenv("UG_WARP");                                    /* desktop testing: start next to something */
      if (w && !strcmp(w, "bench") && lv.has_bench) { pl.x = lv.bench_x + 0.5f; pl.z = lv.bench_z + 1.5f; }
      if (w && !strcmp(w, "hatch") && lv.has_hatch) { pl.x = lv.hatch_x - 1.0f; pl.z = lv.hatch_z; }
      if (w && !strcmp(w, "drain") && lv.has_drain) { pl.x = lv.drain_x; pl.z = lv.drain_z + 1.6f; }
      if (w && !strcmp(w, "vent") && lv.nvent) { pl.x = lv.vent[0].x - 1.5f; pl.z = lv.vent[0].z; if (level_solid((int)pl.x, (int)pl.z)) { pl.x += 1.5f; pl.z += 1.2f; } }
      if (w && !strncmp(w, "rat", 3)) { int want = w[3] >= '0' && w[3] <= '9' ? w[3] - '0' : RAT_GRUNT;
          for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].type == want || i == lv.nrat - 1) { pl.x = lv.rat[i].x - 1.5f; pl.z = lv.rat[i].z; if (level_solid((int)pl.x, (int)pl.z)) pl.x += 1.0f; break; } }
      if (w && !strcmp(w, "momo") && mo.state != M_GONE) { mo.hp = 0; mo.state = M_DYING; mo.t = 0; mo.z = pl.z - 3.0f; }   /* skip to the end of the fight */
      if (w && !strcmp(w, "foreman") && fo.state != F_GONE) { fo.hp = 0; fo.state = F_DYING; fo.t = 0; fo.z = pl.z - 3.0f; }
      if (w && !strcmp(w, "valve") && fo.state != F_GONE) { fo.slams = 3; fo.cool = 0; floor_intro = 1; }
      if (w && !strcmp(w, "chief") && ci.state != C_GONE) { ci.hp = 0; ci.state = C_DYING; ci.t = 0; ci.z = pl.z - 3.0f; }
      if (w && !strcmp(w, "track") && lv.ntrack) { pl.x = lv.track[0].x0 + 1.5f; pl.z = lv.track[0].z + 1.0f; lv.track[0].t = lv.track[0].period - 2.0f; }
      if (w && !strcmp(w, "lost")) for (int i = 0; i < lv.npk; i++) if (lv.pk[i].type == PK_LOST && lv.pk[i].alive) { pl.x = lv.pk[i].x - 1.2f; pl.z = lv.pk[i].z; if (level_solid((int)pl.x, (int)pl.z)) pl.x += 2.4f; break; }
      if (w && !strcmp(w, "arch")) { pl.x = 19.5f; pl.z = 5.2f; }
      if (w && !strcmp(w, "turn")) { pl.x = 15.5f; pl.z = 5.6f; }
      if (w && !strcmp(w, "ataman") && ata.state != A_GONE) { ata.hp = 0; ata.state = A_DYING; ata.t = 0; ata.z = pl.z - 3.0f; }
      if (w && !strcmp(w, "chair") && cm.state != K_GONE) { cm.hp = 0; cm.state = K_DYING; cm.t = 0; cm.z = pl.z - 3.0f; }
      if (w && !strcmp(w, "daze") && cm.state != K_GONE) { for (int i = 0; i < 4; i++) lv.crate_hp[lan_pos[i][1]][lan_pos[i][0]] = 1; }
      if (w && !strcmp(w, "lantern")) for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++) if (lv.t[z][x] == TL_LANTERN && !level_solid(x - 1, z) && !level_solid(x - 2, z)) { pl.x = x - 1.5f; pl.z = z + 0.5f; z = LH; break; }
      if (w && !strcmp(w, "hole")) for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++) if (lv.t[z][x] == TL_HOLE && !level_solid(x, z + 1)) { pl.x = x + 0.5f; pl.z = z + 1.5f; z = LH; break; }
      cam_x = pl.x; cam_z = pl.z; }
#endif
    say(floor_name(floor));
}
static int cur_mv; static float kick_x, kick_z, hurt_t;
static int found_card = -1; static float found_t;                             /* a lost thing just picked up: its card stays up until ○ */
void run_start(int floor) {
    memset(&run, 0, sizeof run); run.night = sv.night_shift && sv.ending_seen;
    run.maxhp = 3 + (sv.ribbon_given ? 1 : 0); run.hp = run.maxhp;
    run.oil_max = 240 + ((sv.upgrades & UP_LAMP1) ? 60 : 0) + ((sv.upgrades & UP_LAMP2) ? 60 : 0); run.oil = run.oil_max;   /* Greg's bigger lamp */
    sv.runs++; found_card = -1; kick_x = kick_z = hurt_t = 0; start_floor(floor);
}
void run_next_floor(int perk) {
    if (perk >= 0) {
        run.perks |= 1 << perk;
        if (perk == PERK_OIL) { run.oil += 90; if (run.oil > run.oil_max) run.oil = run.oil_max; }
        if (perk == PERK_MARROW) { run.maxhp++; run.hp = run.maxhp; }
    }
    start_floor(run.floor + 1);
}
static void end_run(int reason) { if (ended) return; ended = 1; game_run_over(reason); }

/* ---------------- how a hit feels: hit stop, shake, camera kick, spray, flash; each move its own ---------------- */
enum { MV_NONE, MV_BITE, MV_COMBO, MV_CHARGE, MV_POUNCE, MV_SPIN };
typedef struct { float stun, shk, kick, flash; int drops; float speed; unsigned fc; int snd; } Feel;   /* no freezes: a crunch, a stun on the one hit, a shove */
static const Feel feel[6] = {
    { 0.10f, 1.5f, 0.00f, 0.5f, 3, 2.5f, RGB(255,250,240), S_CRUNCH },    /* anything else (trams, the duck, a death that takes the room with it) */
    { 0.15f, 2.0f, 0.10f, 0.6f, 4, 3.0f, RGB(255,250,240), S_CRUNCH },    /* bite: quick and light */
    { 0.45f, 4.0f, 0.22f, 1.1f, 9, 4.5f, RGB(255,250,240), S_THUD },      /* combo finisher: a proper crunch */
    { 0.80f, 6.5f, 0.36f, 1.7f, 14, 6.0f, RGB(255,214,120), S_THUD },     /* charged bite: the heaviest thing she has */
    { 0.35f, 3.5f, 0.24f, 0.9f, 7, 5.5f, RGB(255,250,240), S_THUD },      /* pounce: thrown forward with her */
    { 0.30f, 3.0f, 0.00f, 0.8f, 6, 4.0f, RGB(170,240,230), S_CRUNCH } };  /* spin: flung out sideways */
#define BLOOD RGB(150,22,34)
static void impact(float x, float y, float z, float dx, float dz, int killed, int boss) {   /* (dx, dz): which way the hit went */
    const Feel *f = &feel[cur_mv]; float l = sqrtf(dx * dx + dz * dz); if (l > 0.001f) { dx /= l; dz /= l; }
    sfx(f->snd); if (killed) sfx(S_POP);
    shake(f->shk + (killed ? 2.0f : 0) + (boss ? 1.0f : 0));
    kick_x += dx * f->kick; kick_z += dz * f->kick;
    fx_flash(x - dx * 0.2f, y + 0.2f, z - dz * 0.2f, f->flash * (boss ? 1.4f : 1.0f), f->fc);
    float sx = dx, sz = dz;
    if (cur_mv == MV_SPIN) { sx = -dz; sz = dx; }                           /* a spin flings it round, not away */
    fx_spray(x, y, z, sx, sz, f->drops + (killed ? 6 : 0), f->speed, BLOOD);
    if (cur_mv == MV_CHARGE) { fx_spray(x, y, z, 0, 0, 6, 3.0f, BLOOD); fx_splat(x, z, 0.5f, BLOOD); }
    if (cur_mv == MV_POUNCE) fx_dust(x, 0.1f, z, 3, RGB(170,150,130));
    if (killed) { fx_splat(x, z, 0.42f + frand() * 0.15f, BLOOD); fx_splat(x + dx * 0.5f, z + dz * 0.5f, 0.22f, BLOOD); fx_splat(x + dx * 0.9f + (frand() - 0.5f) * 0.4f, z + dz * 0.9f, 0.14f, BLOOD); }
}
static void hurt(int dmg, float fx_, float fz_) {
    if (pl.inv > 0 || pl.dash_t > 0 || ended || dead_t > 0 || dev_god) return;
    run.hp -= dmg; pl.inv = 1.1f; sfx(S_HURT); sfx(S_THUD); shake(7); hurt_t = 0.45f;   /* her turn to feel it: a freeze, a red edge, a spot of her own */
    { float ax = pl.x - fx_, az = pl.z - fz_; fx_flash(pl.x, 0.6f, pl.z, 1.0f, RGB(255,120,100)); fx_spray(pl.x, 0.4f, pl.z, ax, az, 4, 3.0f, BLOOD); kick_x -= ax * 0.15f; kick_z -= az * 0.15f; }
    float dx = pl.x - fx_, dz = pl.z - fz_, l = sqrtf(dx * dx + dz * dz) + 0.001f; pl.kx = dx / l * 8.5f; pl.kz = dz / l * 8.5f;
    fx_dust(pl.x, 0.4f, pl.z, 4, C_TOMATO);
    if (run.hp <= 0 && run.has_cp && !run.revived) {                        /* Anna's lantern: the last one she woke brings her back, once a dig */
        run.revived = 1; run.hp = 2; pl.x = run.cp_x; pl.z = run.cp_z; pl.kx = pl.kz = 0; pl.inv = 2.5f; cam_x = pl.x; cam_z = pl.z;
        sfx(S_LANTERN); fx_ring(pl.x, pl.z, 2.6f, C_MUSTARD); fx_dust(pl.x, 0.4f, pl.z, 10, RGB(255,220,150)); say("Anna's lamp brings her back."); return; }
    if (run.hp <= 0) { run.hp = 0; dead_t = 0.01f; music(MUS_NONE); }
}
static void drop_cigs(float x, float z, int n) {
    for (int i = 0; i < n && lv.npk < 96; i++) { Pickup *p = &lv.pk[lv.npk++]; p->type = PK_CIG; p->value = 1; p->alive = 1; p->x = x + frand() * 0.6f - 0.3f; p->z = z + frand() * 0.6f - 0.3f; p->bob = frand() * 6;
        if (level_solid((int)p->x, (int)p->z)) { p->x = x; p->z = z; } }
}
static void rat_hit(Rat *r, int dmg, float dx, float dz) {
    static const unsigned jc[RAT_TYPES] = { RGB(92,104,62), RGB(52,64,104), RGB(124,62,48), RGB(46,78,150), RGB(110,112,104), RGB(36,44,84), RGB(150,60,90), RGB(206,120,48), RGB(60,130,150), RGB(96,98,108), RGB(50,44,46) };
    int fresh = r->flash == 0 && dmg < 99;                                 /* a pounce touches a rat every frame: only the first touch is felt */
    r->hp -= dmg; r->flash = 6; r->aggro = 1; r->kx = dx * 7; r->kz = dz * 7; if (!fresh && dmg < 99) sfx(S_HIT);
    if (fresh) { impact(r->x, 0.35f, r->z, dx, dz, r->hp <= 0, 0); if (feel[cur_mv].stun > r->stun) r->stun = feel[cur_mv].stun; }   /* knocked silly for a moment */
    if (r->hp > 0) { fx_chunks(r->x, 0.3f, r->z, 2, RGB(150,30,40)); return; }
    r->alive = 0; sfx(S_SQUEAK); shake(2);
    fx_chunks(r->x, 0.3f, r->z, 7, RGB(128,122,124)); fx_chunks(r->x, 0.3f, r->z, 5, jc[r->type]); fx_chunks(r->x, 0.3f, r->z, 5, RGB(170,30,44));
    fx_dust(r->x, 0.2f, r->z, 5, RGB(190,180,170)); fx_hat(r->x, r->z);
    drop_cigs(r->x, r->z, r->carry + (irand(3) == 0) + (r->type == RAT_PLUMBER) + (r->type == RAT_BUSK) * 3);   /* a busker's hat is full of takings */
    run.kills++; sv.kills++;
}
static void momo_hit(int dmg) {
    if (mo.state == M_DYING || mo.state == M_GONE || mo.state == M_AIR) return;
    { float dx = mo.x - pl.x, dz = mo.z - pl.z; if (mo.flash == 0) impact(mo.x, 0.8f, mo.z, dx, dz, mo.hp - dmg <= 0, 1); if (mo.hp - dmg <= 0) shake(12); }
    mo.hp -= dmg; mo.flash = 6; fx_chunks(mo.x, 0.8f, mo.z, 3, RGB(232,146,58));
    if (mo.hp <= 0) { mo.hp = 0; mo.state = M_DYING; mo.t = 0; sfx(S_MEOW); music(MUS_NONE);
        for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].alive) rat_hit(&lv.rat[i], 99, 0, 0); }
}
static void foreman_hit(int dmg) {
    if (fo.state == F_DYING || fo.state == F_GONE) return;
    { float dx = fo.x - pl.x, dz = fo.z - pl.z; if (fo.flash == 0) impact(fo.x, 0.8f, fo.z, dx, dz, fo.hp - dmg <= 0, 1); if (fo.hp - dmg <= 0) shake(12); }
    fo.hp -= dmg; fo.flash = 6; fx_chunks(fo.x, 0.8f, fo.z, 3, RGB(128,122,124));
    if (fo.hp <= 0) { fo.hp = 0; fo.state = F_DYING; fo.t = 0; sfx(S_SQUEAK); sfx(S_CLANK); music(MUS_NONE);
        for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].alive) rat_hit(&lv.rat[i], 99, 0, 0); }
}
static void chief_hit(int dmg) {
    if (ci.state == C_DYING || ci.state == C_GONE) return;
    { float dx = ci.x - pl.x, dz = ci.z - pl.z; if (ci.flash == 0) impact(ci.x, 0.8f, ci.z, dx, dz, ci.hp - dmg <= 0, 1); if (ci.hp - dmg <= 0) shake(12); }
    ci.hp -= dmg; ci.flash = 6; fx_chunks(ci.x, 0.8f, ci.z, 3, RGB(36,44,84));
    if (ci.hp <= 0) { ci.hp = 0; ci.state = C_DYING; ci.t = 0; ci.wave_r = 0; sfx(S_SQUEAK); sfx(S_WHISTLE); music(MUS_NONE);
        for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].alive) rat_hit(&lv.rat[i], 99, 0, 0); }
}
static void ataman_hit(int dmg) {
    if (ata.state == A_DYING || ata.state == A_GONE) return;
    { float dx = ata.x - pl.x, dz = ata.z - pl.z; if (ata.flash == 0) impact(ata.x, 0.8f, ata.z, dx, dz, ata.hp - dmg <= 0, 1); if (ata.hp - dmg <= 0) shake(12); }
    ata.hp -= dmg; ata.flash = 6; fx_chunks(ata.x, 0.8f, ata.z, 3, RGB(124,92,66));
    if (ata.hp <= 0) { ata.hp = 0; ata.state = A_DYING; ata.t = 0; sfx(S_SQUEAK); sfx(S_CRACK); music(MUS_NONE);
        for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].alive) rat_hit(&lv.rat[i], 99, 0, 0); }
}
static void chair_hit(int dmg) {
    if (cm.state == K_DYING || cm.state == K_GONE) return;
    if (cm.state != K_DAZED) { sfx(S_CLANK); if (cm.tink <= 0) { cm.tink = 0.8f; fx_popup_at(cm.x, 1.6f, cm.z, "tink", C_WASHI); } return; }   /* cold scales: nothing gets through until it is dazzled */
    { float dx = cm.x - pl.x, dz = cm.z - pl.z; if (cm.flash == 0) impact(cm.x, 0.6f, cm.z, dx, dz, cm.hp - dmg <= 0, 1); if (cm.hp - dmg <= 0) shake(12); }
    cm.hp -= dmg; cm.flash = 6; fx_chunks(cm.x, 0.6f, cm.z, 3, RGB(90,170,230)); music_heat(1.0f - cm.hp / (float)CHAIR_HP);
    if (cm.hp <= 0) { cm.hp = 0; cm.state = K_DYING; cm.t = 0; sfx(S_SQUEAK); sfx(S_ROAR); music(MUS_NONE);
        for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].alive) rat_hit(&lv.rat[i], 99, 0, 0); }
}
static void strike(int mv, float reach, float radius, int dmg, float knock) {     /* a bite (or pounce) landing in front of Toffee */
    float fx_ = cosf(pl.yaw), fz_ = sinf(pl.yaw), hx = pl.x + fx_ * reach, hz = pl.z + fz_ * reach; cur_mv = mv;
    for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; if (!r->alive) continue;
        float dx = r->x - hx, dz = r->z - hz; if (dx * dx + dz * dz < radius * radius) { float kx = fx_, kz = fz_; if (mv == MV_SPIN) { float rx = r->x - pl.x, rz = r->z - pl.z, rl = sqrtf(rx * rx + rz * rz) + 0.001f; kx = rx / rl; kz = rz / rl; } rat_hit(r, dmg, kx * knock, kz * knock); } }
    if (mo.state != M_GONE) { float dx = mo.x - hx, dz = mo.z - hz; if (dx * dx + dz * dz < (radius + 1.0f) * (radius + 1.0f)) momo_hit(dmg); }
    if (fo.state != F_GONE) { float dx = fo.x - hx, dz = fo.z - hz; if (dx * dx + dz * dz < (radius + 0.9f) * (radius + 0.9f)) foreman_hit(dmg); }
    if (ci.state != C_GONE) { float dx = ci.x - hx, dz = ci.z - hz; if (dx * dx + dz * dz < (radius + 0.9f) * (radius + 0.9f)) chief_hit(dmg); }
    if (ata.state != A_GONE) { float dx = ata.x - hx, dz = ata.z - hz; if (dx * dx + dz * dz < (radius + 1.0f) * (radius + 1.0f)) ataman_hit(dmg); }
    if (cm.state != K_GONE) { float dx = cm.x - hx, dz = cm.z - hz; if (dx * dx + dz * dz < (radius + 1.3f) * (radius + 1.3f)) chair_hit(dmg); }
    cur_mv = MV_NONE;
    int tx = (int)floorf(hx), tz = (int)floorf(hz);
    if (tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.t[tz][tx] == TL_CRATE) {
        sfx(S_HIT); fx_chunks(tx + 0.5f, 0.4f, tz + 0.5f, 3, RGB(150,104,62));
        if (--lv.crate_hp[tz][tx] <= 0) { lv.t[tz][tx] = TL_OPEN; fx_chunks(tx + 0.5f, 0.4f, tz + 0.5f, 10, RGB(150,104,62)); fx_dust(tx + 0.5f, 0.2f, tz + 0.5f, 5, RGB(190,170,140));
            if (irand(10) < 7) drop_cigs(tx + 0.5f, tz + 0.5f, 1 + irand(2)); else if (irand(3) == 0 && lv.npk < 96) { Pickup *p = &lv.pk[lv.npk++]; p->type = PK_OIL; p->value = 1; p->alive = 1; p->x = tx + 0.5f; p->z = tz + 0.5f; p->bob = 0; } }
    }
}
static void try_dig(int tx, int tz, float dt) {
    if (tx < 1 || tz < 1 || tx >= LW - 1 || tz >= LH - 1 || lv.t[tz][tx] != TL_SOIL) return;
    lv.dig[tz][tx] += dt / dig_time();
    pl.dig_snd -= dt; if (pl.dig_snd <= 0) { pl.dig_snd = 0.13f; sfx(S_DIG); fx_dust(tx + 0.5f, 0.5f, tz + 0.5f, 1, RGB(150,110,80)); }
    if (lv.dig[tz][tx] >= 1) { lv.t[tz][tx] = TL_OPEN; fx_dust(tx + 0.5f, 0.3f, tz + 0.5f, 6, RGB(150,110,80)); fx_chunks(tx + 0.5f, 0.3f, tz + 0.5f, 4, RGB(120,84,60)); }
}
static void update_player(float dt) {
    float mx = in.ax, mz = in.ay;
    if (in.held & B_LEFT) mx -= 1; if (in.held & B_RIGHT) mx += 1; if (in.held & B_UP) mz -= 1; if (in.held & B_DOWN) mz += 1;
    float ml = sqrtf(mx * mx + mz * mz); if (ml > 1) { mx /= ml; mz /= ml; ml = 1; }
    float speed = (run.perks & (1 << PERK_SOCKS)) ? 3.9f : 3.3f;
    if (pl.charge > 0.25f) speed *= 0.45f;
    { int tx = (int)pl.x, tz = (int)pl.z; static float splash;                /* puddles slow her down, unless she has Greg's steam boots */
      if (tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.deco[tz][tx] == 1) { if (!(sv.upgrades & UP_BOOTS)) speed *= 0.7f;
          if (ml > 0.1f && (splash -= dt) <= 0) { splash = 0.16f; fx_dust(pl.x, 0.02f, pl.z, 1, RGB(150,190,196)); } } }
    { int tx = (int)pl.x, tz = (int)pl.z; if (tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.deco[tz][tx] == 6) speed *= 0.8f; }   /* soot drags at her paws */
    int onice = 0; { int tx = (int)pl.x, tz = (int)pl.z; onice = tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.deco[tz][tx] == 5; }
    if (pl.dash_t > 0) {                                                    /* pounce or roll: fixed direction, can't be hurt */
        pl.dash_t -= dt; float sp = pl.dash_kind == 1 ? 12.0f : 9.0f;
        jumping = pl.dash_kind == 1 && (sv.upgrades & UP_JUMP);              /* Sammy's jump: a pounce carries her over fishing holes */
        int b = slide(&pl.x, &pl.z, pl.dash_dx * sp * dt, pl.dash_dz * sp * dt, 0.3f); jumping = 0;
        if (b && pl.dash_kind == 2 && (sv.upgrades & UP_KICK) && !pl.kicked) {   /* wall kick: a roll into a wall bounces straight back off it */
            if (b & 1) pl.dash_dx = -pl.dash_dx; if (b & 2) pl.dash_dz = -pl.dash_dz;
            pl.kicked = 1; pl.dash_t = 0.3f; pl.yaw = atan2f(pl.dash_dz, pl.dash_dx); sfx(S_SWISH); fx_ring(pl.x, pl.z, 1.0f, C_WASHI); }
        if ((in.pressed & B_SQUARE) && (sv.upgrades & UP_SPIN) && !pl.spun) {    /* spin: square in the middle of a roll or pounce bites everything around her */
            pl.spun = 1; sfx(S_SWISH); sfx(S_BITE); strike(MV_SPIN, 0, 1.7f, 2 + ((run.perks & (1 << PERK_TOOTH)) ? 1 : 0), 2.0f); fx_ring(pl.x, pl.z, 1.9f, C_TEAL); shake(2); }
        if (pl.dash_kind == 1) strike(MV_POUNCE, 0.4f, 0.75f, 2, 2.0f);
        pl.walk += dt * 30; if (pl.dash_t <= 0 && pl.dash_kind == 1) fx_dust(pl.x, 0.1f, pl.z, 3, RGB(170,150,130));
        if (pl.dash_t <= 0) {
            if (pl.dash_kind == 1 && (sv.upgrades & UP_JUMP) && hits(pl.x, pl.z, 0.3f)) {                                   /* came down on the edge of a hole: scramble forward, or go in */
                int ok = 0; for (int k = 1; k <= 8 && !ok; k++) { float nx = pl.x + pl.dash_dx * k * 0.12f, nz = pl.z + pl.dash_dz * k * 0.12f; if (!hits(nx, nz, 0.3f)) { pl.x = nx; pl.z = nz; ok = 1; } }
                int wet = 0; for (int c = 0; c < 4; c++) { int tx = (int)floorf(pl.x + (c & 1 ? 0.3f : -0.3f)), tz = (int)floorf(pl.z + (c & 2 ? 0.3f : -0.3f)); if (tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.t[tz][tx] == TL_HOLE) wet = 1; }
                if (!ok && !wet) { pl.x = pl.jx; pl.z = pl.jz; }                /* stuck in something that is not water: just step back */
                else if (!ok) { fx_dust(pl.x, 0.1f, pl.z, 10, RGB(150,190,220)); sfx(S_SPLASH); fx_popup(pl.x, pl.z, "Splash!", C_SUMI); float hx = pl.x, hz = pl.z; pl.x = pl.jx; pl.z = pl.jz; hurt(1, hx, hz); pl.kx = pl.kz = 0; } }
            pl.vx = onice ? pl.dash_dx * 4.5f : 0; pl.vz = onice ? pl.dash_dz * 4.5f : 0; }
    } else {
        float tvx = ml > 0.1f ? mx * speed : 0, tvz = ml > 0.1f ? mz * speed : 0;
        if (onice) { float k = 2.3f * dt; if (k > 1) k = 1; pl.vx += (tvx - pl.vx) * k; pl.vz += (tvz - pl.vz) * k; }      /* on swept ice she keeps going */
        else { pl.vx = tvx; pl.vz = tvz; }
        if (ml > 0.1f) { pl.yaw = atan2f(mz, mx); pl.walk += dt * 14 * ml; }
        if (fabsf(pl.vx) + fabsf(pl.vz) > 0.01f) {
            int b = slide(&pl.x, &pl.z, pl.vx * dt, pl.vz * dt, 0.3f);
            if (ml > 0.1f) {
                if ((b & 1) && fabsf(mx) > 0.3f) try_dig((int)floorf(pl.x + (mx > 0 ? 0.45f : -0.45f)), (int)floorf(pl.z), dt);
                if ((b & 2) && fabsf(mz) > 0.3f) try_dig((int)floorf(pl.x), (int)floorf(pl.z + (mz > 0 ? 0.45f : -0.45f)), dt); }
            if (b & 1) pl.vx = 0; if (b & 2) pl.vz = 0;
        }
        slide(&pl.x, &pl.z, pl.kx * dt, pl.kz * dt, 0.3f); pl.kx *= 0.85f; pl.kz *= 0.85f;
    }
    if (pl.inv > 0) pl.inv -= dt; if (pl.bite_cd > 0) pl.bite_cd -= dt; if (pl.bite_show > 0) pl.bite_show -= dt;
    if (pl.dash_cd > 0) pl.dash_cd -= dt; if (pl.bark_cd > 0) pl.bark_cd -= dt; if (pl.sniff_cd > 0) pl.sniff_cd -= dt; if (pl.sniff_t > 0) pl.sniff_t -= dt;
    if (pl.combo_t > 0) pl.combo_t -= dt; else pl.combo = 0;
    int tooth = (run.perks & (1 << PERK_TOOTH)) ? 1 : 0;
    /* bite: tap. With Lupe's combo the third quick bite is a big one. With the charged bite, hold and release. */
    if ((in.pressed & B_SQUARE) && pl.bite_cd <= 0 && pl.dash_t <= 0) {
        int big = (sv.upgrades & UP_COMBO) && pl.combo == 2;
        pl.bite_cd = big ? 0.42f : 0.26f; pl.bite_show = 0.12f; sfx(S_BITE);
        strike(big ? MV_COMBO : MV_BITE, 0.75f, big ? 1.05f : 0.8f, 1 + tooth + big, big ? 2.4f : 1.0f);
        if (big) { fx_ring(pl.x + cosf(pl.yaw) * 0.7f, pl.z + sinf(pl.yaw) * 0.7f, 1.1f, C_WASHI); shake(2); }
        pl.combo = big ? 0 : pl.combo + 1; pl.combo_t = 0.6f;
    }
    if (sv.upgrades & UP_CHARGE) {
        if (in.held & B_SQUARE) pl.charge += dt;
        else { if (pl.charge > 0.7f) { sfx(S_BITE); sfx(S_BOOM); pl.bite_show = 0.2f; strike(MV_CHARGE, 0.9f, 1.5f, 3 + tooth, 3.2f); fx_ring(pl.x, pl.z, 1.9f, C_MUSTARD); shake(4); } pl.charge = 0; }
    }
    float fx_ = cosf(pl.yaw), fz_ = sinf(pl.yaw);
    if ((in.pressed & B_CROSS) && (sv.upgrades & UP_POUNCE) && pl.dash_cd <= 0) { pl.dash_t = 0.2f; pl.dash_cd = 0.9f; pl.dash_kind = 1; pl.dash_dx = fx_; pl.dash_dz = fz_; pl.jx = pl.x; pl.jz = pl.z; pl.spun = pl.kicked = 0; sfx(S_BARK); }
    if ((in.pressed & B_L) && !(in.held & B_R) && pl.bark_cd <= 0) {
        float stun = (run.perks & (1 << PERK_TOY)) ? 3.2f : 1.6f;
        pl.bark_cd = 4.0f; sfx(S_BARK); fx_ring(pl.x, pl.z, 3.3f, C_WASHI);
        for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; float dx = r->x - pl.x, dz = r->z - pl.z; if (r->alive && dx * dx + dz * dz < 3.3f * 3.3f) { r->stun = stun; r->aggro = 1; } }
        if (mo.state == M_IDLE) mo.stun = 0.7f;
        if (fo.state == F_IDLE) fo.stun = 0.7f;
        if (ci.state == C_IDLE) ci.stun = 0.7f;
        if (ata.state == A_IDLE) ata.stun = 0.7f;
        if (cm.state == K_IDLE) cm.stun = 0.5f;
    }
    if ((in.pressed & B_TRIANGLE) && pl.sniff_cd <= 0 && !(in.held & B_L)) { pl.sniff_cd = 5.0f; pl.sniff_t = 2.6f; sfx(S_SNIFF); }
}
static void a1_end(void) { dialog(L_A1_END, N_LINES(L_A1_END), 0); }
static void a1_card(void) { dialog(L_ACARD, N_LINES(L_ACARD), a1_end); }
/* ---------------- the reunion: the first time Toffee finds Anna ---------------- */
static const char *prompt;
static float cs_t, cs_ty, cs_ayaw, cs_sx, cs_sz; static int cs_pose, cs_card, cs_heart_n;
static struct { float x, y, z, t; } cs_heart[12];
#define CS_PHOTO 7.4f                                                       /* when the shutter goes; the polaroid stays up until ○ */
static float ease(float u) { if (u < 0) u = 0; if (u > 1) u = 1; return u * u * (3 - 2 * u); }
static void reunion_start(int card) {
    lantern_scene(SC_REUNION);
    cs_t = 0.001f; cs_card = card; cs_heart_n = 0; cs_pose = 1; cs_ayaw = 0; cs_ty = 0; music(MUS_NONE); prompt = 0; msg_t = 0;
}
static void reunion_place(void) {                                           /* under the black: put Toffee a few steps off, with a clear run at her */
    float ax = lv.bench_x + 0.9f, az = lv.bench_z; static const float off[6][2] = { { -3.0f, 0.6f }, { 3.0f, 0.6f }, { 0, 3.0f }, { -2.2f, 2.2f }, { 2.2f, 2.2f }, { -2.0f, 0.5f } };
    for (int k = 0; k < 6; k++) { int ok = 1; for (int j = 1; j <= 8; j++) { float x = ax + off[k][0] * j / 8, z = az + off[k][1] * j / 8; if (level_solid((int)floorf(x), (int)floorf(z))) ok = 0; }
        if (ok || k == 5) { cs_sx = ax + off[k][0]; cs_sz = az + off[k][1]; break; } }
    pl.x = cs_sx; pl.z = cs_sz; pl.yaw = atan2f(az - cs_sz, ax - cs_sx); pl.dash_t = 0; pl.kx = pl.kz = 0; cam_x = (pl.x + ax) * 0.5f; cam_z = (pl.z + az) * 0.5f;
}
static void reunion_end(void) {                                             /* straight into her first talk; the cutscene already showed who she is */
    if (ug_replay >= 0) { plat_quit(); return; }
    float ax = lv.bench_x + 0.9f, az = lv.bench_z, dx = cs_sx - ax, dz = cs_sz - az, l = sqrtf(dx * dx + dz * dz) + 0.001f;
    cs_t = 0; cs_ty = 0; pl.x = ax + dx / l * 0.9f; pl.z = az + dz / l * 0.9f; pl.yaw = atan2f(-dz, -dx); music(MUS_RADIO);
    dialog(L_A1 + 1, N_LINES(L_A1) - 1, cs_card ? a1_card : a1_end); if (cs_card) sv.card_given = 1; sv.anna = 1; save_write();
}
static void reunion_update(float dt) {
    float t0 = cs_t, t = cs_t += dt, ax = lv.bench_x + 0.9f, az = lv.bench_z;
#define AT(x) (t0 < (x) && t >= (x))
    if (AT(0.35f)) reunion_place();
    if (t < CS_PHOTO && t > 0.8f && (in.pressed & B_CIRCLE)) { cs_t = CS_PHOTO + 0.01f; sfx(S_STAMP); return; }   /* in a hurry: straight to the photo */
    if (AT(1.0f)) sfx(S_SNIFF);
    if (AT(1.7f)) { fx_popup_at(pl.x, 1.4f, pl.z, "!", C_TOMATO); sfx(S_BARK); }
    if (t > 1.9f && t < 2.6f) { cs_pose = 0; cs_ayaw = atan2f(pl.z - az, pl.x - ax) * ease((t - 1.9f) / 0.6f); }   /* she turns round */
    if (AT(2.3f)) fx_popup_at(ax, 2.3f, az, "…Toffee?", C_SUMI);
    if (t > 2.9f && t < 4.2f) {                                             /* the run: the fastest a dachshund has ever gone */
        float u = (t - 2.9f) / 1.3f, ex = ax + (cs_sx - ax) * 0.3f, ez = az + (cs_sz - az) * 0.3f;
        pl.x = cs_sx + (ex - cs_sx) * u; pl.z = cs_sz + (ez - cs_sz) * u; pl.walk += dt * 40;
        if ((int)(t0 * 10) != (int)(t * 10)) fx_dust(pl.x, 0.1f, pl.z, 2, RGB(250,200,190)); }
    if (AT(2.9f)) { sfx(S_BARK); sfx(S_SWISH); }
    if (t > 3.3f && t < 4.4f) cs_pose = 3;                                  /* she drops to her knees, arms open */
    if (t > 3.9f && t < 4.4f) { float u = (t - 3.9f) / 0.5f, hx = ax + cosf(cs_ayaw) * 0.42f, hz = az + sinf(cs_ayaw) * 0.42f;   /* the leap */
        cs_ty = sinf(u * 3.14159f) * 0.4f + u * 0.62f; pl.x += (hx - pl.x) * (u * 0.6f); pl.z += (hz - pl.z) * (u * 0.6f); }
    if (AT(4.4f)) { sfx(S_FOUND); sfx(S_BARK); shake(2); }
    if (t >= 4.4f && t < CS_PHOTO + 0.3f) {                                 /* in her arms: wriggling, licking, the tail going like a propeller */
        float a0 = atan2f(cs_sz - az, cs_sx - ax); cs_ayaw = a0 + (1.5708f - a0) * ease((t - 4.4f) / 0.5f);   /* she turns to us with him in her arms */
        cs_pose = 4; pl.x = ax + cosf(cs_ayaw) * 0.42f; pl.z = az + sinf(cs_ayaw) * 0.42f; cs_ty = 0.62f + fabsf(sinf(t * 9)) * 0.05f;
        pl.yaw = cs_ayaw - 1.5708f + sinf(t * 7) * 0.2f; pl.walk += dt * 25;
        if ((int)(t0 * 3) != (int)(t * 3) && cs_heart_n < 12) { int k = cs_heart_n++; cs_heart[k].x = pl.x + frand() * 0.8f - 0.4f; cs_heart[k].z = pl.z; cs_heart[k].y = 1.3f; cs_heart[k].t = 0; }
        if (AT(5.2f) || AT(6.1f)) sfx(S_BARK); }
    for (int k = 0; k < cs_heart_n; k++) { cs_heart[k].t += dt; cs_heart[k].y += dt * 0.6f; }
    if (AT(CS_PHOTO)) { sfx(S_STAMP); sfx(S_LANTERN); }                    /* click */
    if (AT(CS_PHOTO + 1.3f)) lantern_photo("70 Found you");
    if (t > CS_PHOTO + 0.8f && (in.pressed & B_CIRCLE)) { sfx(S_UI); reunion_end(); }
#undef AT
}
static void reunion_draw_2d(void) {
    float t = cs_t, bar = 30 * ease(t / 0.8f);
    for (int k = 0; k < cs_heart_n && t < CS_PHOTO; k++) { float sx, sy, a = 1 - cs_heart[k].t / 2.2f; if (a <= 0 || !world_to_screen(cs_heart[k].x, cs_heart[k].y, cs_heart[k].z, &sx, &sy)) continue;
        sx += sinf(cs_heart[k].t * 4 + k) * 6; ui_text_s(sx - 8, sy, "♥", (k & 1) ? RGBA(228,71,47,(int)(a * 255)) : RGBA(236,150,170,(int)(a * 255)), 2); }
    if (t < CS_PHOTO) { ui_rect(0, 0, SCR_W, bar, RGB(8,7,11)); ui_rect(0, SCR_H - bar, SCR_W, bar, RGB(8,7,11)); }
    if (t < 0.7f) { float a = t < 0.35f ? t / 0.35f : 1 - (t - 0.35f) / 0.35f; ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(a * 255))); }   /* the cut */
    if (t >= CS_PHOTO) {                                                    /* the shutter, then a polaroid of it */
        float u = t - CS_PHOTO, s = ease(u / 0.45f), side = 74 * s, top = 14 * s, bot = 50 * s;   /* the frame closes in from the edges */
        ui_rect(side, top, SCR_W - 2 * side, SCR_H - top - bot, RGBA(255,190,120,(int)(30 * s)));   /* a little warm, like film */
        ui_rect(0, 0, SCR_W, top, C_WASHI); ui_rect(0, SCR_H - bot, SCR_W, bot, C_WASHI); ui_rect(0, top, side, SCR_H - top - bot, C_WASHI); ui_rect(SCR_W - side, top, side, SCR_H - top - bot, C_WASHI);
        if (u < 0.35f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,255,255,(int)((1 - u / 0.35f) * 255)));
        if (u > 0.6f) ui_text_c(240, SCR_H - 38, "Found you.", C_SUMI);
        if (u > 0.9f && ((int)(g_time * 2) & 1)) ui_text(SCR_W - side - 22, SCR_H - 38, "○", C_TOMATO); }
}
/* ---------------- Momo's entrance ----------------
   Played instead of the first two narrator lines when Toffee reaches the bottom of the Cellar and Momo is still alive (not on the night shift).
   A tilted camera creeps in on Chispa crying in her cage; a shadow; Momo drops in front of it and the whole room jolts; he hisses, and mid-hiss
   time all but stops, the room goes dark around him and his name is clawed across the screen. Then time snaps back and he says his two lines.
   bi_t runs in real seconds; bi_st is the scene's own clock, which slows to 4% during the title card (particles and Momo's wobble use it).
   ○ skips to the end of the card. */
static unsigned sh(int a, int b);
static float bi_t, bi_st, bi_dark, bi_hst;                                  /* bi_hst: the scene clock when the hiss began */
#define BI_DROP 3.85f                                                       /* he comes into view */
#define BI_LAND 4.15f
#define BI_HISS 4.55f
#define BI_SLOW 4.85f                                                       /* time winds down, the room darkens */
#define BI_CARD 4.95f                                                       /* the title card starts */
#define BI_GO   8.3f                                                        /* time snaps back */
#define BI_END  9.0f
#define BI_MX 15.5f                                                         /* where he lands: his usual place at the start of the fight */
#define BI_MZ 7.5f
static int bi_who;                                                           /* 0 Momo, 1 Foreman, 2 Chief, 3 Ataman, 4 Chairman */
static float bx, by, bz, byaw, bi_pulse; static int bpose, bvis;            /* the other bosses' place and pose, worked out from the clock each frame */
static const int BI_SC[5] = { SC_MOMO, SC_FOREMAN, SC_CHIEF, SC_ATAMAN, SC_CHAIRMAN };
static const char *const BI_PHOTO[5] = { "75 Momo", "76 Foreman", "77 Chief Inspector", "78 Ice Ataman", "79 Chairman" };
static const char *const BI_TITLE[5] = { "MOMO", "FOREMAN", "CHIEF INSPECTOR", "ICE ATAMAN", "CHAIRMAN" };
static const char *const BI_SUB[5] = { "HE'S A DICK", "UNION RAT", "", "BIG HAT. BIGGER DRILL.", "KILL THIS BITCH" };   /* Danny's words */
static const int lamp_xz[4][2] = { {10,7}, {20,7}, {10,14}, {20,14} };
static void bi_lamps(int on) { for (int i = 0; i < 4; i++) lv.crate_hp[lamp_xz[i][1]][lamp_xz[i][0]] = on; }
static float bi_dl(void) { float d = 0.9f / (float)strlen(BI_TITLE[bi_who]); return d > 0.1f ? 0.1f : d; }
static void bi_start(int who) { bi_who = who; bi_t = 0.001f; bi_st = 0; bi_dark = 0; bi_pulse = 0; bvis = 0; mo.y = 40; music(MUS_NONE); prompt = 0; msg_t = 0; fx_reset(); lantern_scene(BI_SC[who]);
    if (who == 4) bi_lamps(0); }
static void bi_end(void) {
    bi_t = 0; bi_dark = 0; d_light_k = 1; mo.x = BI_MX; mo.z = BI_MZ; mo.y = 0; mo.yaw = 1.57f;
    if (bi_who == 4) bi_lamps(0);
    if (ug_replay >= 0) { plat_quit(); return; }
    if (bi_who == 0) dialog(L_MOMO_IN + 1, 2, 0);                           /* his two lines; the narrator's are what the scene just showed */
    else if (bi_who == 1) dialog(L_FORE_IN + 1, N_LINES(L_FORE_IN) - 1, 0);
    else if (bi_who == 2) dialog(L_CHIEF_IN + 1, N_LINES(L_CHIEF_IN) - 1, 0);
    else if (bi_who == 3) dialog(L_ATA_IN + 1, N_LINES(L_ATA_IN) - 1, 0);
    else dialog(L_CHAIR_IN + 1, N_LINES(L_CHAIR_IN) - 1, 0);
}
#define AT(x) (t0 < (x) && t >= (x))
static float bi_u(float t, float a, float b) { float u = (t - a) / (b - a); return u < 0 ? 0 : u > 1 ? 1 : u; }
static void bi_boss(float t0, float t) {                                    /* the four later bosses: where he is, and what happens when */
    float dx = BI_MX, dz = BI_MZ;
    bx = dx; bz = dz; by = 0; byaw = 1.57f; bpose = 0;
    if (bi_who == 1) {                                                      /* Foreman: pipes rattling, steam, a wrench coming down */
        if (AT(0.4f) || AT(1.2f) || AT(2.0f) || AT(2.7f) || AT(3.3f)) { sfx(S_CLANK); shake(3); }
        if (t < BI_LAND && (int)(t * 7) != (int)(t0 * 7)) fx_smoke(BI_MX + ((int)(t * 7) % 3 - 1) * 0.8f, 0.4f, 6.6f);
        bvis = t >= BI_DROP - 0.3f; bz = t < BI_LAND ? 5.4f + 2.1f * ease(bi_u(t, BI_DROP - 0.3f, BI_LAND)) : dz; bpose = t < BI_LAND ? 1 : 0;
        if (AT(BI_LAND)) { sfx(S_SLAM); sfx(S_CLANK); shake(18); fx_ring(dx, dz, 6.0f, RGB(210,190,150)); fx_dust(dx, 0.1f, dz, 20, RGB(150,140,128)); fx_chunks(dx, 0, dz - 0.8f, 8, RGB(96,90,84)); }
        if (AT(BI_HISS)) { sfx(S_STEAM); sfx(S_ROAR); shake(5); bi_hst = bi_st; }
    } else if (bi_who == 2) {                                               /* Chief: a dead board that says DENIED, then the stamp */
        if (AT(0.7f) || AT(1.6f) || AT(2.5f) || AT(3.2f)) { sfx(S_CLANK); shake(2); }
        if (AT(1.0f) || AT(2.0f) || AT(2.9f)) sfx(S_STAMP);
        bvis = t >= BI_DROP - 0.3f; bz = t < BI_LAND ? 5.4f + 2.1f * ease(bi_u(t, BI_DROP - 0.3f, BI_LAND)) : dz; bpose = t < BI_LAND ? 1 : (t >= BI_HISS ? 2 : 0);
        if (AT(BI_LAND)) { sfx(S_STAMP); sfx(S_SLAM); shake(18); fx_ring(dx, dz, 6.0f, RGB(200,190,176)); fx_dust(dx, 0.1f, dz, 16, RGB(150,140,128)); }
        if (AT(BI_HISS)) { sfx(S_ROAR); shake(4); bi_hst = bi_st; fx_ring(dx, dz, 9.0f, RGB(228,71,47)); }
    } else if (bi_who == 3) {                                               /* Ataman: the ice cracks, a drill comes up through it */
        if (AT(0.9f) || AT(1.8f) || AT(2.6f) || AT(3.2f)) { sfx(S_CRACK); shake(3 + (int)(t)); }
        bvis = t >= BI_DROP; { float u = bi_u(t, BI_DROP, BI_LAND); by = -3.2f * (1 - u * u); } bpose = t < BI_LAND ? 2 : 0;
        if (t >= BI_LAND) { float v = t - BI_LAND; by = 0.25f * expf(-v * 7) * fabsf(cosf(v * 11)); }
        if (AT(BI_DROP)) { sfx(S_BOOM); sfx(S_CRACK); shake(16); fx_chunks(dx, 0.3f, dz, 18, RGB(176,214,236)); fx_chunks(dx + 0.6f, 0.3f, dz - 0.4f, 10, RGB(240,250,255)); fx_ring(dx, dz, 7.0f, RGB(176,214,236)); }
        if (AT(BI_LAND)) { sfx(S_SLAM); shake(10); fx_dust(dx, 0.1f, dz, 14, RGB(200,225,240)); }
        if (AT(BI_HISS)) { sfx(S_ROAR); shake(4); bi_hst = bi_st; }
    } else {                                                                /* Chairman: a gavel in the dark, then the Stoker uncoils */
        if (AT(1.0f) || AT(2.1f) || AT(3.0f)) { sfx(S_THUD); sfx(S_STAMP); bi_pulse = 0.3f; }
        if (bi_pulse > 0) bi_pulse -= (t - t0);
        bvis = 1; bz = t < 3.3f ? 5.6f : 5.6f + 1.9f * ease(bi_u(t, 3.3f, BI_LAND)); byaw = t < 3.0f ? 0.1f : 0.1f + 1.47f * ease(bi_u(t, 3.0f, 3.9f)); bpose = t < 3.3f ? 4 : t < BI_LAND ? 1 : 0;
        if (t >= BI_LAND) byaw = 1.57f;
        if (AT(3.4f)) sfx(S_ROAR);
        if (AT(BI_LAND)) { sfx(S_STAMP); sfx(S_SLAM); shake(18); fx_ring(dx, dz, 6.0f, RGB(120,160,220)); fx_dust(dx, 0.1f, dz, 16, RGB(110,120,140)); }
        if (AT(BI_HISS)) { bi_lamps(1); sfx(S_LANTERN); sfx(S_HISS); shake(5); bi_hst = bi_st; }
        if (AT(BI_GO)) bi_lamps(0);
    }
}
static void bi_update(float dt) {
    float t0 = bi_t, t = bi_t += dt;
    if (t > 0.8f && t < BI_GO && (in.pressed & B_CIRCLE)) { t0 = BI_GO - 0.001f; t = bi_t = BI_GO; }   /* in a hurry */
    float k = 1;
    if (t >= BI_GO) { float u = (t - BI_GO) / 0.2f; if (u > 1) u = 1; k = 0.04f + 0.96f * u; }
    else if (t >= BI_SLOW) { float u = (t - BI_SLOW) / 0.15f; if (u > 1) u = 1; k = 1 - 0.96f * u; }
    bi_st += dt * k; fx_update(dt * k);
    bi_dark = t < BI_SLOW ? 0 : t < BI_GO ? ease((t - BI_SLOW) / 0.25f) : 1 - ease((t - BI_GO) / 0.2f);
    if (bi_who) { bi_boss(t0, t);
        if (AT(BI_SLOW)) sfx(S_SLOWMO);
        int n = (int)strlen(BI_TITLE[bi_who]); for (int i = 0; i < n; i++) if (AT(BI_CARD + 0.4f + i * bi_dl())) { sfx(i & 1 ? S_THUD : S_STAMP); shake(2); }
        if (AT(BI_CARD + 2.0f)) lantern_photo(BI_PHOTO[bi_who]);
        if (AT(BI_GO)) { sfx(S_SWISH); shake(6); }
        if (t >= BI_END) bi_end();
        return; }
    if (AT(0.5f) || AT(1.7f) || AT(2.9f)) sfx(S_WHINE);
    if (AT(3.3f)) sfx(S_MEOW);                                              /* from somewhere above */
    if (t < BI_DROP) mo.y = 40;
    else if (t < BI_LAND) { float u = (t - BI_DROP) / (BI_LAND - BI_DROP); mo.x = BI_MX; mo.z = BI_MZ - 1.4f * (1 - u); mo.y = 9.0f * (1 - u * u); mo.yaw = 1.57f; }
    else { float v = t - BI_LAND; mo.x = BI_MX; mo.z = BI_MZ; mo.y = -0.34f * expf(-v * 6) * cosf(v * 13); mo.yaw = 1.57f - 0.37f * ease((v - 0.1f) / 0.3f); }   /* sinks into the landing, then turns on us */
    if (AT(BI_LAND)) { sfx(S_SLAM); sfx(S_BOOM); shake(18); fx_ring(BI_MX, BI_MZ, 6.0f, RGB(200,190,176));
        fx_dust(BI_MX, 0.1f, BI_MZ, 22, RGB(150,140,128)); fx_dust(BI_MX + 0.9f, 0.1f, BI_MZ + 0.7f, 10, RGB(170,160,150)); fx_dust(BI_MX - 0.9f, 0.1f, BI_MZ + 0.5f, 10, RGB(170,160,150));
        fx_chunks(BI_MX, 0, BI_MZ - 0.8f, 10, RGB(96,90,84)); }
    if (AT(BI_LAND + 0.2f)) { shake(8); sfx(S_THUD); }                      /* the floor answering */
    if (AT(BI_HISS) || AT(BI_HISS + 0.14f)) { if (t0 < BI_HISS) { sfx(S_HISS); shake(4); bi_hst = bi_st; } }
    if (AT(BI_SLOW)) sfx(S_SLOWMO);
    for (int i = 0; i < 3; i++) if (AT(BI_CARD + 0.08f + i * 0.09f)) sfx(S_SCRATCH);          /* three claws across the card */
    for (int i = 0; i < 4; i++) if (AT(BI_CARD + 0.45f + i * 0.14f)) { sfx(S_SCRATCH); sfx(S_THUD); shake(3); }   /* M, O, M, O */
    if (AT(BI_CARD + 1.15f)) sfx(S_STAMP);
    if (AT(BI_CARD + 2.0f)) lantern_photo(BI_PHOTO[0]);
    if (AT(BI_GO)) { sfx(S_SWISH); sfx(S_MEOW); shake(6); }
    if (t >= BI_END) bi_end();
}
#undef AT
typedef struct { float a0[3], a1[3], ca[3], b[3], cb[3], roll0, roll1, rollb, fov0, fov1, fovb, orbit; } BiCam;
static const BiCam BIC[5] = {
    { { 16.6f, 0.95f, 8.3f }, { 15.9f, 0.60f, 6.05f }, { 15.5f, 0.46f, 4.5f }, { 18.3f, 0.9f, 13.0f }, { 15.9f, 1.6f, 8.4f }, 0.20f, 0.30f, -0.20f, 44, 38, 46, -0.30f },   /* Momo: creeping in on the cage, then low */
    { { 9.0f, 0.7f, 12.5f }, { 12.2f, 0.85f, 10.6f }, { 15.5f, 1.0f, 5.8f }, { 17.4f, 0.95f, 13.2f }, { 15.5f, 1.5f, 7.6f }, -0.06f, 0.04f, 0.14f, 46, 40, 46, 0.25f },   /* Foreman: low, along the rattling pipes */
    { { 15.5f, 1.3f, 15.8f }, { 15.5f, 1.3f, 12.4f }, { 15.5f, 1.5f, 5.0f }, { 15.5f, 1.15f, 12.8f }, { 15.5f, 1.7f, 7.5f }, 0, 0, 0, 44, 38, 44, 0 },   /* Chief: level, square on */
    { { 15.5f, 6.5f, 12.5f }, { 15.5f, 12.5f, 16.5f }, { 15.5f, 0.0f, 8.5f }, { 17.2f, 1.0f, 13.5f }, { 15.5f, 1.9f, 7.5f }, 0, 0, 0.10f, 42, 46, 46, -0.25f },   /* Ataman: high and wide over the lake */
    { { 15.5f, 0.8f, 14.8f }, { 15.5f, 0.95f, 13.6f }, { 15.5f, 1.1f, 6.4f }, { 16.4f, 0.9f, 13.6f }, { 15.5f, 1.3f, 7.5f }, 0, 0.03f, -0.06f, 40, 36, 42, 0.18f } };   /* Chairman: low and still */
static void bi_camera(float eye[3], float at[3], float *fov, float *roll) {
    const BiCam *C = &BIC[bi_who]; const float *A0 = C->a0, *A1 = C->a1, *CA = C->ca, *B = C->b, *CB = C->cb;
    float t = bi_t;
    if (t < 3.5f) { float u = t / 3.5f; u = u * (1.5f - 0.5f * u);
        for (int i = 0; i < 3; i++) { eye[i] = A0[i] + (A1[i] - A0[i]) * u; at[i] = CA[i]; } *fov = C->fov0 + (C->fov1 - C->fov0) * u; *roll = C->roll0 + (C->roll1 - C->roll0) * u; }
    else if (t < BI_DROP) { float u = ease((t - 3.5f) / (BI_DROP - 3.5f));                     /* whips round as the shadow falls */
        for (int i = 0; i < 3; i++) { eye[i] = A1[i] + (B[i] - A1[i]) * u; at[i] = CA[i] + (CB[i] - CA[i]) * u; } *fov = C->fov1 + (C->fovb - C->fov1) * u; *roll = C->roll1 + (C->rollb - C->roll1) * u; }
    else { float s = t < BI_SLOW ? 0 : (t - BI_SLOW) / (BI_GO - BI_SLOW); if (s > 1) s = 1;   /* while time stands still the camera keeps drifting round him */
        float push = ease((t - BI_HISS) / 0.3f) * 0.12f + s * 0.14f, ang = C->orbit * s, c = cosf(ang), sn = sinf(ang);
        float ox = B[0] - CB[0], oy = B[1] - CB[1], oz = B[2] - CB[2];
        eye[0] = CB[0] + (ox * c - oz * sn) * (1 - push); eye[1] = CB[1] + oy * (1 - push); eye[2] = CB[2] + (ox * sn + oz * c) * (1 - push);
        at[0] = CB[0]; at[1] = CB[1] + push * 1.2f - s * 0.35f; at[2] = CB[2]; *fov = C->fovb - 5 * s; *roll = C->rollb * (1 + 0.4f * s);
        float v = t - BI_LAND; if (v > 0) eye[1] -= 0.28f * expf(-v * 5) * cosf(v * 16); }   /* the floor jolts under the camera */
    eye[0] += shake_x() * 0.03f; eye[1] += shake_y() * 0.03f;
    if (t > BI_GO + 0.25f) { float u = ease((t - BI_GO - 0.25f) / (BI_END - BI_GO - 0.25f)), g[3] = { cam_x, 10.2f, cam_z + 4.7f }, ga[3] = { cam_x, 0, cam_z - 0.3f };   /* and back up to where the fight is played from */
        for (int i = 0; i < 3; i++) { eye[i] += (g[i] - eye[i]) * u; at[i] += (ga[i] - at[i]) * u; } *fov += (43 - *fov) * u; *roll *= 1 - u; }
}
static void bi_draw_chispa(void) {
    float t = bi_t, v = t - BI_LAND;
    if (t < 3.4f) m_chispa_sit(lv.cage_x + sinf(t * 38) * 0.008f, fabsf(sinf(t * 5.2f)) * 0.015f, lv.cage_z + 0.08f, 1.4f, sinf(t * 1.3f) * 0.15f, 0.03f, 4, 0, 0);   /* sobbing */
    else if (v < 0) m_chispa_sit(lv.cage_x, 0, lv.cage_z + 0.08f, 1.4f, 0.3f * ease((t - 3.4f) / 0.2f), 0, 0, 0, 0);                                         /* what was that? */
    else m_chispa_sit(lv.cage_x + sinf(bi_st * 60) * 0.012f, v < 0.25f ? sinf(v / 0.25f * 3.14159f) * 0.06f : 0, lv.cage_z - 0.12f, 1.57f, 0, -0.02f, 4 | 2, 0, 0);   /* jumps, then makes herself small */
}
static void bi_draw_blend(void) {                                           /* her tears, and the shadow that comes before him */
    float t = bi_t;
    if (t < 3.4f) for (int i = 0; i < 2; i++) { float ph = fmodf(t * 1.1f + i * 0.5f, 1.0f);
        d_billboard(lv.cage_x + 0.03f + (i ? 0.07f : -0.05f), 0.5f - ph * ph * 0.45f, lv.cage_z + 0.33f, 0.055f, RGBA(150,205,245,(int)(240 * (1 - ph)))); }
    if (t > 3.45f && t < BI_LAND) { float u = (t - 3.45f) / (BI_LAND - 3.45f), sz = 0.4f + 1.1f * u, d = sz * 1.41f; unsigned c = RGBA(0,0,0,(int)(40 + 80 * u));   /* two squares, one turned: near enough round */
        float q[4][3] = { { BI_MX - sz, 0.03f, BI_MZ - sz }, { BI_MX + sz, 0.03f, BI_MZ - sz }, { BI_MX + sz, 0.03f, BI_MZ + sz }, { BI_MX - sz, 0.03f, BI_MZ + sz } };
        float q2[4][3] = { { BI_MX - d, 0.035f, BI_MZ }, { BI_MX, 0.035f, BI_MZ - d }, { BI_MX + d, 0.035f, BI_MZ }, { BI_MX, 0.035f, BI_MZ + d } };
        d_quad_raw(q, c); d_quad_raw(q2, c); }
    if (t >= BI_HISS && t < BI_GO + 0.5f) { float tau = bi_st - bi_hst, c = cosf(mo.yaw), sn = sinf(mo.yaw);   /* spit, hanging in the air while time stands still */
        for (int i = 0; i < 12; i++) { float sp = 1.2f + (sh(i, 11) % 100) / 55.0f, side = ((int)(sh(i, 12) % 100) - 50) / 60.0f, up = 0.4f + (sh(i, 13) % 100) / 70.0f, d0 = (sh(i, 14) % 100) / 700.0f, tt = tau - d0; if (tt < 0) continue;
            float x = mo.x + c * (2.45f + sp * tt) - sn * side * tt * 1.6f, z = mo.z + sn * (2.45f + sp * tt) + c * side * tt * 1.6f, y = 1.4f + up * tt - 4.5f * tt * tt; if (y < 0.03f) continue;
            d_billboard(x, y, z, 0.035f + (i & 3) * 0.008f, RGBA(226,238,248,170)); } }
}
static void bi_draw_glow(void) {                                            /* a red glare behind him while the room is dark */
    if (bi_dark <= 0) return;
    float c = cosf(mo.yaw), sn = sinf(mo.yaw);
    d_billboard(mo.x - c * 1.3f, 2.0f, mo.z - sn * 1.3f, 8.5f, RGBA(228,71,47,(int)(95 * bi_dark))); d_billboard(mo.x - c * 1.3f, 2.2f, mo.z - sn * 1.3f, 4.5f, RGBA(242,182,50,(int)(40 * bi_dark)));
}
/* the title card: everything is laid out along a band that climbs to the right, in the band's own (u along, v down) pixels */
static float bi_ox, bi_oy;
static void bi_pt(float u, float v, float *x, float *y) { const float c = 0.99281f, s = -0.11971f; *x = 240 + bi_ox + u * c - v * s; *y = 204 + bi_oy + u * s + v * c; }
static void bi_band(float u0, float v0, float u1, float v1, unsigned col) { float p[4][2]; bi_pt(u0, v0, &p[0][0], &p[0][1]); bi_pt(u1, v0, &p[1][0], &p[1][1]); bi_pt(u1, v1, &p[2][0], &p[2][1]); bi_pt(u0, v1, &p[3][0], &p[3][1]); ui_quad(p, col); }
static void bi_claw(float u0, float v0, float u1, float v1, float prog, float wid, unsigned col, int seed) {   /* one stroke of a letter: three claw marks side by side, each running a little past the ends */
    float du = u1 - u0, dv = v1 - v0, l = sqrtf(du * du + dv * dv), nx = -dv / l, ny = du / l;
    if (prog <= 0) return; if (prog > 1) prog = 1;
    for (int j = -1; j <= 1; j++) { float over = 0.05f + ((seed * 7 + j * 3 + 9) % 5) * 0.035f, off = j * 2.7f, x0, y0, x1, y1;
        float au = u0 - du * over + nx * off, av = v0 - dv * over + ny * off, e = (1 + 2 * over) * prog;
        bi_pt(au, av, &x0, &y0); bi_pt(au + du * e, av + dv * e, &x1, &y1); ui_slash(x0, y0, x1, y1, wid, col); }
}
static void bi_draw_2d(void);
static void bi_draw_2d_momo(void) {
    static const float GM[4][4] = { { 0.00f, 1.00f, 0.08f, 0.00f }, { 0.08f, 0.00f, 0.50f, 0.68f }, { 0.50f, 0.68f, 0.92f, 0.00f }, { 0.92f, 0.00f, 1.00f, 1.00f } };
    static const float GO[4][4] = { { 0.16f, 0.03f, 0.02f, 0.97f }, { 0.02f, 0.97f, 0.86f, 1.00f }, { 0.98f, 0.00f, 0.86f, 1.00f }, { 0.16f, 0.03f, 0.98f, 0.00f } };
    static const char sub[] = "THINKS HE RUNS THIS CELLAR";
    float t = bi_t, bar = 24 * ease(t / 0.6f) * (1 - ease((t - BI_GO - 0.25f) / 0.4f));
    ui_rect(0, 0, SCR_W, bar, RGB(8,7,11)); ui_rect(0, SCR_H - bar, SCR_W, bar, RGB(8,7,11));
    if (t < 0.5f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)((1 - t / 0.5f) * 255)));
    float c = t - BI_CARD, out = (t - BI_GO) / 0.22f;
    if (c > 0 && out < 1) {
        bi_ox = shake_x() * 0.5f + (out > 0 ? 700 * out * out : 0); bi_oy = shake_y() * 0.5f;
        float sl = c / 0.12f; if (sl > 1) sl = 1; sl = 1 - (1 - sl) * (1 - sl); float L = -320 + 640 * sl;   /* the band slams in from the left */
        bi_band(-320, -50, L, 42, RGBA(10,8,12,236)); bi_band(-320, -54, L, -50, C_TOMATO); bi_band(-320, 42, L, 44, C_MUSTARD);
        for (int i = 0; i < 3; i++) { float c0 = 0.08f + i * 0.09f, p = (c - c0) / 0.09f, x0, y0, x1, y1; if (p <= 0) continue; if (p > 1) p = 1;   /* three long gashes */
            float hot = 1 - (c - c0) / 0.35f; if (hot < 0) hot = 0;
            bi_pt(-250, -34 + i * 19, &x0, &y0); bi_pt(-250 + 500 * p, -34 + i * 19 + 12 * p, &x1, &y1);
            ui_slash(x0, y0, x1, y1, 5 + 3 * hot, RGBA(150 + (int)(100 * hot), 34 + (int)(60 * hot), 30 + (int)(40 * hot), 210)); }
        for (int k = 0; k < 4; k++) { float c0 = 0.45f + k * 0.14f; if (c < c0) continue;                   /* M O M O, clawed in a letter at a time */
            const float (*g)[4] = (k & 1) ? GO : GM; float u0 = -118 + k * 61, hot = 1 - (c - c0) / 0.18f; if (hot < 0) hot = 0;
            for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 4; j++) { float p = (c - c0 - j * 0.03f) / 0.05f;
                float a0 = u0 + g[j][0] * 46 + (1 - g[j][1]) * 9, b0 = -40 + g[j][1] * 56, a1 = u0 + g[j][2] * 46 + (1 - g[j][3]) * 9, b1 = -40 + g[j][3] * 56;
                if (!pass) bi_claw(a0 + 3, b0 + 3, a1 + 3, b1 + 3, p, 4.4f, C_TOMATO, k * 4 + j);
                else bi_claw(a0, b0, a1, b1, p, 4.0f + 2.5f * hot, hot > 0 ? RGB(255,255,255) : C_WASHI, k * 4 + j); } }
        if (c > 1.15f) { int n = (int)((c - 1.15f) * 55); float u = -112;                                    /* the line under it, typed along the slope */
            for (int i = 0; sub[i] && i < n; i++) { char ch[2] = { sub[i], 0 }; float x, y; bi_pt(u, 21, &x, &y); ui_text((int)x, (int)y, ch, C_MUSTARD); u += ui_text_w(ch); } }
    }
    if (t >= BI_GO && t < BI_GO + 0.15f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,255,255,(int)((1 - (t - BI_GO) / 0.15f) * 220)));   /* and time snaps back */
}
static void bi_draw_boss(void) {                                            /* the later bosses, placed by bi_boss() */
    if (!bvis) return; d_light_k = 1 + 0.35f * bi_dark; float j = (bi_t >= BI_HISS && bi_t < BI_GO + 0.3f) ? sinf(bi_st * 70) * 0.02f : 0;
    if (bi_who == 1) m_foreman(bx + j, by, bz - j, byaw, bi_st, bpose, 0);
    else if (bi_who == 2) m_chief(bx + j, by, bz - j, byaw, bi_st, bpose, 0);
    else if (bi_who == 3) m_ataman(bx + j, by, bz - j, byaw, bi_st, bpose, 0);
    else m_stoker(bx + j, by, bz - j, byaw, bi_st, bpose, 0, 1);
    d_light_k = 1 - 0.82f * bi_dark;
}
static void bi_draw_boss_blend(void) {
    float t = bi_t, tau = bi_st - bi_hst;
    if (bi_who == 1) {                                                      /* steam: a cloud he walks out of, then jets from the valve */
        if (t < BI_LAND + 0.6f) { float f = t < BI_DROP ? 1 : 1 - (t - BI_DROP) / 0.9f; if (f > 0) for (int i = 0; i < 7; i++) d_billboard(BI_MX + ((i * 5) % 7 - 3) * 0.45f, 0.5f + (i % 3) * 0.4f + sinf(t * 2 + i) * 0.1f, 6.2f + (i % 2) * 0.4f, 1.3f, RGBA(220,224,222,(int)(120 * f))); }
        if (t >= BI_HISS && t < BI_GO + 0.5f) for (int c = 0; c < 5; c++) for (int k = 0; k < 8; k++) { float ph = fmodf(tau * 1.6f + k * 0.125f + c * 0.31f, 1.0f);
            d_billboard(BI_MX + (c - 2) * 0.55f, 0.3f + ph * 2.4f, 4.5f + ph * 0.8f, 0.3f + ph * 0.5f, RGBA(236,240,238,(int)(170 * (1 - ph)))); } }
    else if (bi_who == 3) {                                                 /* cracks that grow, then a black hole */
        float g = bi_u(t, 0.8f, BI_DROP); unsigned ck = RGBA(10,16,24,230);
        for (int i = 0; i < 7; i++) { float a = i * 0.9f + 0.3f, l = (0.7f + (i % 3) * 0.7f) * g * 2.4f, x1 = BI_MX + cosf(a) * l, z1 = BI_MZ + sinf(a) * l, nx = -sinf(a) * 0.03f, nz = cosf(a) * 0.03f;
            float q[4][3] = { { BI_MX - nx, 0.03f, BI_MZ - nz }, { x1 - nx, 0.03f, z1 - nz }, { x1 + nx, 0.03f, z1 + nz }, { BI_MX + nx, 0.03f, BI_MZ + nz } }; d_quad_raw(q, ck); }
        if (t >= BI_DROP) { float r = 1.5f * ease(bi_u(t, BI_DROP, BI_DROP + 0.2f)), r2 = r * 1.41f; unsigned c = RGBA(4,6,10,250);
            float q[4][3] = { { BI_MX - r, 0.04f, BI_MZ - r }, { BI_MX + r, 0.04f, BI_MZ - r }, { BI_MX + r, 0.04f, BI_MZ + r }, { BI_MX - r, 0.04f, BI_MZ + r } };
            float q2[4][3] = { { BI_MX - r2, 0.045f, BI_MZ }, { BI_MX, 0.045f, BI_MZ - r2 }, { BI_MX + r2, 0.045f, BI_MZ }, { BI_MX, 0.045f, BI_MZ + r2 } }; d_quad_raw(q, c); d_quad_raw(q2, c); }
        if (t >= BI_LAND) for (int i = 0; i < 9; i++) { float x = BI_MX + ((i * 7) % 9 - 4) * 0.5f, z = BI_MZ + ((i * 5) % 7 - 3) * 0.4f - 1.0f, f = fmodf(tau * 0.8f + i * 0.13f, 1.0f); d_billboard(x, 3.0f - f * f * 2.8f, z, 0.07f, RGBA(220,240,252,(int)(200 * (1 - f * 0.5f)))); } }   /* ice raining down, hanging */
}
static void bi_card(float c, float out) {                                   /* the later bosses' title card: a slanted band, the name slammed on a letter at a time */
    const char *ti = BI_TITLE[bi_who], *su = BI_SUB[bi_who]; int n = (int)strlen(ti), stamp = bi_who == 2;
    static const unsigned A1[5] = { 0, 0xFF3C8CE8u, 0xFF2F47E4u, 0xFFE8D060u, 0xFF3AB6F2u }, A2[5] = { 0, 0xFFE4472Fu, 0xFF2F47E4u, 0xFFFFFFFFu, 0xFF2F47E4u };
    (void)A1; (void)A2;
    unsigned top = bi_who == 1 ? RGB(232,140,60) : bi_who == 2 ? RGB(200,40,40) : bi_who == 3 ? RGB(110,200,240) : RGB(242,182,50), bot = bi_who == 4 ? RGB(190,40,50) : C_MUSTARD;
    unsigned ink = stamp ? RGB(196,36,40) : bi_who == 3 ? RGB(230,246,255) : C_WASHI, shade = bi_who == 3 ? RGB(40,100,150) : RGB(60,12,10);
    bi_ox = shake_x() * 0.5f + (out > 0 ? 700 * out * out : 0); bi_oy = shake_y() * 0.5f;
    float sl = c / 0.12f; if (sl > 1) sl = 1; sl = 1 - (1 - sl) * (1 - sl); float L = -320 + 640 * sl;
    bi_band(-320, -50, L, 42, stamp ? RGBA(236,228,208,244) : RGBA(10,8,12,236)); bi_band(-320, -54, L, -50, top); bi_band(-320, 42, L, 44, bot);
    float sc = 380.0f / (7.3f * n); if (sc > 3.2f) sc = 3.2f; float tw = 0; for (int i = 0; i < n; i++) { char ch[2] = { ti[i], 0 }; tw += ui_text_w(ch) * sc; }
    float u = -tw / 2, dl = bi_dl();
    for (int i = 0; i < n; i++) { char ch[2] = { ti[i], 0 }; float c0 = 0.4f + i * dl, p = (c - c0) / 0.1f, w = ui_text_w(ch) * sc;
        if (ch[0] != ' ' && p > 0) { if (p > 1) p = 1; float s2 = sc * (1 + 0.9f * (1 - p)), x, y; bi_pt(u + w / 2 - ui_text_w(ch) * s2 / 2, -41 - 8 * (1 - p), &x, &y);
            ui_text_s(x + 3, y + 3, ch, shade, s2); ui_text_s(x, y, ch, p < 1 ? RGB(255,255,255) : ink, s2); }
        u += w; }
    if (stamp) { for (int i = 0; i < 2; i++) { float x0, y0; bi_pt(-tw / 2 - 12, -46 + i * 84, &x0, &y0); } }
    if (su[0] && c > 0.4f + n * dl + 0.3f) { int m = (int)((c - 0.4f - n * dl - 0.3f) * 55); float uu = -(float)ui_text_w(su) / 2;
        for (int i = 0; su[i] && i < m; i++) { char ch[2] = { su[i], 0 }; float x, y; bi_pt(uu, 21, &x, &y); ui_text((int)x, (int)y, ch, stamp ? RGB(196,36,40) : bi_who == 3 ? RGB(110,200,240) : C_MUSTARD); uu += ui_text_w(ch); } }
}
static void bi_draw_2d(void) {
    if (!bi_who) { bi_draw_2d_momo(); return; }
    float t = bi_t, bar = 24 * ease(t / 0.6f) * (1 - ease((t - BI_GO - 0.25f) / 0.4f));
    ui_rect(0, 0, SCR_W, bar, RGB(8,7,11)); ui_rect(0, SCR_H - bar, SCR_W, bar, RGB(8,7,11));
    if (t < 0.5f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)((1 - t / 0.5f) * 255)));
    if (bi_who == 2) {
        static const float fw[3][2] = { { 1.0f, 1.35f }, { 2.0f, 2.35f }, { 2.9f, 3.5f } };                  /* the departures board, flashing */
        for (int i = 0; i < 3; i++) if (t >= fw[i][0] && t < fw[i][1]) { ui_rect(120, 34, 240, 62, RGBA(18,6,6,210)); ui_text_s(240 - ui_text_w("DENIED") * 2.2f / 2, 40, "DENIED", RGB(228,40,40), 2.2f); }
        float v = t - BI_LAND; if (v > 0 && v < 0.9f) { float sc = 7.0f + 3.0f * (1 - ease(v / 0.1f)), a = v < 0.45f ? 1 : 1 - (v - 0.45f) / 0.45f, w = ui_text_w("DENIED") * sc;   /* the stamp, slammed on the whole screen */
            { unsigned bc = RGBA(196,36,40,(int)(255 * a)); float fx = 240 - w / 2 - 14, fy = 74, fw = w + 28, fh = 124; ui_rect(fx, fy, fw, 6, bc); ui_rect(fx, fy + fh - 6, fw, 6, bc); ui_rect(fx, fy, 6, fh, bc); ui_rect(fx + fw - 6, fy, 6, fh, bc); } ui_text_s(240 - w / 2, 136 - 56, "DENIED", RGBA(196,36,40,(int)(255 * a)), sc); } }
    float c = t - BI_CARD, out = (t - BI_GO) / 0.22f;
    if (c > 0 && out < 1) bi_card(c, out);
    if (t >= BI_GO && t < BI_GO + 0.15f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,255,255,(int)((1 - (t - BI_GO) / 0.15f) * 220)));
}
void run_dev_boss_intro(int who) {                                          /* developer menu and the launcher's replay: a boss's entrance, whatever the save says */
    static const int fl[5] = { 4, 8, 12, 16, 20 };
    run_start(fl[who]); bi_who = who; lv.has_drain = 0; lv.boss_live = 1; lv.nrat = 0; floor_intro = 1;
    mo.state = M_GONE; fo.state = F_GONE; ci.state = C_GONE; ata.state = A_GONE; cm.state = K_GONE;
    if (who == 0) { mo.state = M_IDLE; mo.hp = MOMO_HP; mo.x = BI_MX; mo.z = BI_MZ; mo.yaw = 1.57f; mo.cool = 2.0f; chispa.here = 1; chispa.free = 0; chispa.x = lv.cage_x; chispa.z = lv.cage_z; lv.t[(int)lv.cage_z][(int)lv.cage_x] = TL_CAGE; }
    else if (who == 1) { fo.state = F_IDLE; fo.hp = FOREMAN_HP; fo.x = BI_MX; fo.z = BI_MZ; fo.yaw = 1.57f; fo.cool = 2.0f; }
    else if (who == 2) { ci.state = C_IDLE; ci.hp = CHIEF_HP; ci.x = BI_MX; ci.z = BI_MZ; ci.yaw = 1.57f; ci.cool = 2.0f; }
    else if (who == 3) { ata.state = A_IDLE; ata.hp = ATAMAN_HP; ata.x = BI_MX; ata.z = BI_MZ; ata.yaw = 1.57f; ata.cool = 2.0f; }
    else { cm.state = K_IDLE; cm.hp = CHAIR_HP; cm.x = BI_MX; cm.z = BI_MZ; cm.yaw = 1.57f; cm.cool = 2.5f; bi_lamps(0); }
    bi_start(who);
}
static int near(float x, float z, float r) { float dx = pl.x - x, dz = pl.z - z; return dx * dx + dz * dz < r * r; }
static void update_things(float dt) {
    prompt = 0;
    for (int i = 0; i < lv.npk; i++) { Pickup *p = &lv.pk[i]; if (!p->alive || level_solid((int)p->x, (int)p->z) || !near(p->x, p->z, 0.62f)) continue;
        char b[40]; p->alive = 0; sfx(S_PICK);
        if (p->type == PK_CIG) { int v = p->value; if (sv.night_on && (sv.upgrades & UP_NIGHT)) v *= 2; if ((run.perks & (1 << PERK_KOPEK)) && irand(2)) v *= 2; if (run.night) v = (v * 3 + 1) / 2; run.cigs += v; snprintf(b, sizeof b, "+%d", v); fx_popup(p->x, p->z, b, C_SUMI); }
        else if (p->type == PK_BONE) { if (run.hp < run.maxhp) run.hp++; fx_popup(p->x, p->z, "a bone!", C_SUMI); }
        else if (p->type == PK_OIL) { run.oil += 45; if (run.oil > run.oil_max) run.oil = run.oil_max; fx_popup(p->x, p->z, "lamp oil", C_SUMI); }
        else { sv.lost_found |= 1 << p->value; snprintf(b, sizeof b, "%s!", things[p->value].pickup); fx_popup(p->x, p->z, b, C_TOMATO); sfx(S_FOUND); save_write(); found_card = p->value; found_t = 0; pl.charge = 0; }
    }
    if (lantern_lock > 0) lantern_lock -= dt;
    else for (int z = (int)pl.z - 2; z <= (int)pl.z + 2; z++) for (int x = (int)pl.x - 2; x <= (int)pl.x + 2; x++) {       /* Anna's lanterns wake up as she passes */
        if (x < 0 || z < 0 || x >= LW || z >= LH || lv.t[z][x] != TL_LANTERN || lv.crate_hp[z][x] || !near(x + 0.5f, z + 0.5f, 1.45f)) continue;
        lv.crate_hp[z][x] = 1; sfx(S_LANTERN); fx_ring(x + 0.5f, z + 0.5f, 3.2f, C_MUSTARD); fx_dust(x + 0.5f, 1.2f, z + 0.5f, 6, RGB(255,220,150));
        for (int a = z - 3; a <= z + 3; a++) for (int b = x - 3; b <= x + 3; b++) if (a >= 0 && b >= 0 && a < LH && b < LW && lv.deco[a][b] == 6 && (a - z) * (a - z) + (b - x) * (b - x) <= 10) { lv.deco[a][b] = 0; if (!level_solid(b, a)) fx_dust(b + 0.5f, 0.1f, a + 0.5f, 1, RGB(236,180,160)); }   /* and the colour comes back */
        if (!lv.is_boss) { if (!run.has_cp && !run.revived) say("Anna's lamp. It will bring her back, once."); run.has_cp = 1; run.cp_x = pl.x; run.cp_z = pl.z; } }
    if (lv.has_hatch && anna_lock() && near(lv.hatch_x, lv.hatch_z, 1.1f)) {   /* blocked: someone down here smells like home */
        if (!blk_in || ((in.pressed & B_CIRCLE) && blk_t < 1.0f)) { blk_in = 1; blk_t = 3.6f; sfx(S_THUD); sfx(S_HUH); shake(9); msg_t = 0; } }
    else if (lv.has_hatch && near(lv.hatch_x, lv.hatch_z, 0.7f)) { prompt = "○ go deeper"; if (in.pressed & B_CIRCLE) { sfx(S_HATCH); prompt = 0; msg_t = 0; game_pick_perk(); return; } }
    if (lv.has_bench && !bench_used && near(lv.bench_x + 0.5f, lv.bench_z + 0.6f, 1.7f)) {
        prompt = "○ smoke break";
        if (in.pressed & B_CIRCLE) { bench_used = 1; run.hp = run.maxhp; music(MUS_RADIO); sfx(S_UI);
            if (LAYER_OF(run.floor) == LAYER_GARDEN) {                      /* Anna, at her tripod */
                int card = !sv.card_given && (sv.lost_found & (1 << LOST_GREENCARD));
                if (card && sv.anna > 0) { sv.card_given = 1; dialog(L_ACARD, N_LINES(L_ACARD), 0); }                       /* found late: she gets it the next time they meet */
                else { switch (sv.anna) { case 0: reunion_start(card); return; case 1: dialog(L_A2, N_LINES(L_A2), 0); break;
                    case 2: dialog(L_A3, N_LINES(L_A3), 0); break; case 3: dialog(L_A4, N_LINES(L_A4), 0); break; default: dialog(L_AREST, 1, 0); }
                    if (sv.anna < 4) sv.anna++; }
            } else if (LAYER_OF(run.floor) == LAYER_ICE) {                  /* Sammy, at the rink she swept herself */
                switch (sv.sammy) { case 0: dialog(L_Y1, N_LINES(L_Y1), 0); break; case 1: dialog(L_Y2, N_LINES(L_Y2), 0); break;
                    case 2: dialog(L_Y3, N_LINES(L_Y3), 0); break; case 3: dialog(L_Y4, N_LINES(L_Y4), 0); break; default: dialog(L_YREST, 1, 0); }
                if (sv.sammy < 4) sv.sammy++;
            } else if (LAYER_OF(run.floor) == LAYER_METRO) {                /* Mercedes, waiting for a train that stopped running in 1986 */
                switch (sv.merc) { case 0: dialog(L_M1, N_LINES(L_M1), 0); break; case 1: dialog(L_M2, N_LINES(L_M2), 0); break;
                    case 2: dialog(L_M3, N_LINES(L_M3), 0); break; case 3: dialog(L_M4, N_LINES(L_M4), 0); break; default: dialog(L_MREST, 1, 0); }
                if (sv.merc < 4) sv.merc++;
            } else if (LAYER_OF(run.floor) == LAYER_PIPES) {                /* Greg, asleep at his desk */
                switch (sv.greg) { case 0: dialog(L_G1, N_LINES(L_G1), 0); break; case 1: dialog(L_G2, N_LINES(L_G2), 0); break;
                    case 2: dialog(L_G3, N_LINES(L_G3), 0); break; case 3: dialog(L_G4, N_LINES(L_G4), 0); break; default: dialog(L_GREST, 1, 0); }
                if (sv.greg < 4) sv.greg++;
            } else {
                switch (sv.lupe) { case 0: dialog(L_S1, N_LINES(L_S1), 0); break; case 1: dialog(L_S2, N_LINES(L_S2), 0); break;
                    case 2: dialog(L_S3, N_LINES(L_S3), 0); break; case 3: dialog(L_S4, N_LINES(L_S4), 0); break; default: dialog(L_REST, 1, 0); }
                if (sv.lupe < 4) sv.lupe++;
            }
            save_write(); return; }
    }
    if (lv.is_boss && boss_gone() && near(lv.start_x, lv.start_z, 0.9f)) { prompt = "○ climb home (keep everything)"; if (in.pressed & B_CIRCLE) { sfx(S_HATCH); end_run(END_WIN); } }
    else if (lv.has_drain && boss_gone() && near(lv.drain_x, lv.drain_z, 1.0f)) { prompt = "○ dive down the drain";
        if (in.pressed & B_CIRCLE) { prompt = 0; msg_t = 0; slide_t = 0.001f; slide_done = 0; slide_kind = 1; lantern_scene(SC_DRAIN + 1 - 1); sfx(S_HATCH); music(MUS_NONE); return; } }
    else if (lv.is_boss && LAYER_OF(run.floor) == LAYER_PIPES && boss_gone() && near(19.5f, 4.9f, 1.3f)) {           /* the arch to the Metro */
        if (sv.best_floor > BOSS_FLOOR(LAYER_PIPES) || (sv.upgrades & UP_SHOVEL2)) { prompt = sv.best_floor > BOSS_FLOOR(LAYER_PIPES) ? "○ take the handcar to the Metro" : "○ break through the brick";
            if (in.pressed & B_CIRCLE) { prompt = 0; msg_t = 0; slide_t = 0.001f; slide_done = 0; slide_kind = 2; lantern_scene(SC_DRAIN + 2 - 1); sfx(S_BOOM); music(MUS_NONE); return; } }
        else prompt = "Brick. Buy Greg's own shovel from him at home."; }
    else if (lv.is_boss && LAYER_OF(run.floor) == LAYER_METRO && boss_gone() && near(15.5f, 5.2f, 1.6f)) {           /* the turnstiles to the Frozen Spring */
        if (sv.best_floor > BOSS_FLOOR(LAYER_METRO) || (sv.upgrades & UP_PERMIT)) { prompt = sv.best_floor > BOSS_FLOOR(LAYER_METRO) ? "○ slide down to the Frozen Spring" : "○ show the dog permit";
            if (in.pressed & B_CIRCLE) { prompt = 0; msg_t = 0; slide_t = 0.001f; slide_done = 0; slide_kind = 3; lantern_scene(SC_DRAIN + 3 - 1); sfx(S_STAMP); music(MUS_NONE); return; } }
        else prompt = "No dog permit. Mercedes files them at home."; }
    else if (lv.is_boss && LAYER_OF(run.floor) == LAYER_ICE && boss_gone() && near(lv.cage_x, lv.cage_z + 1.0f, 1.5f)) {           /* the Ataman's hole: the way to the Deep Garden */
        if (sv.best_floor > BOSS_FLOOR(LAYER_ICE) || (sv.upgrades & UP_JUMP)) { prompt = sv.best_floor > BOSS_FLOOR(LAYER_ICE) ? "○ dive down to the Deep Garden" : "○ jump in. Something green down there.";
            if (in.pressed & B_CIRCLE) { prompt = 0; msg_t = 0; slide_t = 0.001f; slide_done = 0; slide_kind = 4; lantern_scene(SC_DRAIN + 4 - 1); sfx(S_SPLASH); music(MUS_NONE); return; } }
        else prompt = "Too deep to step down. Learn Sammy's jump at home."; }
    else if ((in.pressed & B_CIRCLE) && (sv.upgrades & UP_DODGE) && pl.dash_cd <= 0 && pl.dash_t <= 0 && !prompt) {
        int far_ = (sv.upgrades & UP_ICEDASH) != 0;                         /* Sammy's ice dash: further, and ready again sooner */
        pl.dash_t = far_ ? 0.38f : 0.25f; pl.dash_cd = far_ ? 0.6f : 0.8f; pl.dash_kind = 2; pl.dash_dx = cosf(pl.yaw); pl.dash_dz = sinf(pl.yaw); pl.jx = pl.x; pl.jz = pl.z; pl.spun = pl.kicked = 0; if (far_) sfx(S_SWISH); fx_dust(pl.x, 0.1f, pl.z, 3, RGB(170,150,130)); }
    for (int z = (int)pl.z - 5; z <= (int)pl.z + 5; z++) for (int x = (int)pl.x - 6; x <= (int)pl.x + 6; x++) if (x >= 0 && z >= 0 && x < LW && z < LH) lv.seen[z][x] = 1;
}
static float frenzy = 1;                                                    /* a busker playing nearby makes the other rats faster */
static void rat_step(Rat *r, int flee, float speed, float dt) {            /* walk one step along the flow field */
    speed *= frenzy;
    int tx = (int)r->x, tz = (int)r->z, best = lv.dist[tz][tx], bx = tx, bz = tz;
    static const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
    for (int k = 0; k < 4; k++) { int nx = tx + dx[k], nz = tz + dz[k]; if (level_solid(nx, nz)) continue; int d = lv.dist[nz][nx];
        if (flee ? (d > best && d < 999) : d < best) { best = d; bx = nx; bz = nz; } }
    float gx = bx + 0.5f, gz = bz + 0.5f;
    if (!flee && best == 0) { gx = pl.x; gz = pl.z; }
    float vx = gx - r->x, vz = gz - r->z, l = sqrtf(vx * vx + vz * vz); if (l < 0.05f) return;
    vx /= l; vz /= l; r->yaw = atan2f(vz, vx); r->walk += dt * 16;
    slide(&r->x, &r->z, vx * speed * dt, vz * speed * dt, 0.27f);
}
static void update_rats(float dt) {
    static float flow_t; flow_t -= dt; if (flow_t <= 0) { flow_t = 0.2f; level_flow(pl.x, pl.z); }
    for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; if (!r->alive) continue;
        if (r->flash > 0) r->flash--;
        slide(&r->x, &r->z, r->kx * dt, r->kz * dt, 0.27f); r->kx *= 0.82f; r->kz *= 0.82f;
        frenzy = 1;
        if (r->stun > 0) { r->stun -= dt; r->wind = 0; continue; }
        if (r->cool > 0) r->cool -= dt;
        float dx = pl.x - r->x, dz = pl.z - r->z, d = sqrtf(dx * dx + dz * dz); int path = lv.dist[(int)r->z][(int)r->x];
        if (!r->aggro) { if (path < 9 && d < 6.5f) { r->aggro = 1; if (irand(3) == 0) sfx(S_SQUEAK); }
            else { r->wander -= dt; if (r->wander <= 0) { r->wander = 1 + frand() * 2; r->yaw = frand() * 6.28f; }
                   if (r->wander > 1.2f) { slide(&r->x, &r->z, cosf(r->yaw) * 0.6f * dt, sinf(r->yaw) * 0.6f * dt, 0.27f); r->walk += dt * 6; } continue; } }
        if (path >= 999) continue;                                          /* no way to reach her (yet) */
        frenzy = 1; if (r->type != RAT_BUSK) for (int k = 0; k < lv.nrat; k++) { Rat *b = &lv.rat[k]; float bx = b->x - r->x, bz = b->z - r->z;
            if (b->alive && b->type == RAT_BUSK && b->aggro && bx * bx + bz * bz < 30) { frenzy = 1.4f; break; } }
        if (r->type == RAT_GRUNT) {
            if (d > 0.8f) rat_step(r, 0, 2.0f, dt);
            else if (r->cool <= 0) { r->cool = 1.1f; r->yaw = atan2f(dz, dx); hurt(1, r->x, r->z); }
        } else if (r->type == RAT_PICK) {
            if (r->carry) rat_step(r, 1, 2.6f, dt);
            else if (d > 0.62f) rat_step(r, 0, 3.0f, dt);
            else if (r->cool <= 0) { r->cool = 1.2f;
                if (run.cigs > 0 && pl.inv <= 0 && pl.dash_t <= 0) { int n = run.cigs < 3 ? run.cigs : 3; run.cigs -= n; r->carry = n; char b[24]; snprintf(b, sizeof b, "-%d stolen!", n); fx_popup(pl.x, pl.z, b, C_TOMATO); sfx(S_SQUEAK); }
                else hurt(1, r->x, r->z); }
        } else if (r->type == RAT_PLUMBER || r->type == RAT_STOKER) {                               /* slow and tough: winds up, then one wide swing of the wrench */
            if (r->wind > 0) { r->wind += dt / 0.7f;
                if (r->wind >= 1) { float hx = r->x + cosf(r->yaw) * 0.9f, hz = r->z + sinf(r->yaw) * 0.9f; r->wind = 0; r->cool = 1.3f;
                    sfx(S_CLANK); shake(3); fx_ring(hx, hz, 1.7f, C_TOMATO); if (r->type == RAT_STOKER) fx_chunks(hx, 0.2f, hz, 6, RGB(255,140,50)); if (near(hx, hz, 1.45f)) hurt(1, r->x, r->z); } }
            else if (d > 1.3f) rat_step(r, 0, 1.7f, dt);
            else if (r->cool <= 0) { r->wind = 0.01f; r->yaw = atan2f(dz, dx); }
        } else if (r->type == RAT_INSPECT) {                               /* blows his whistle, then fines her: cigarettes, or a bite if she has none */
            if (r->wind > 0) { r->wind += dt / 0.7f;
                if (r->wind >= 1) { r->wind = 0; r->cool = 1.6f;
                    if (!near(r->x, r->z, 1.9f)) fx_popup(r->x, r->z, "Hmph.", C_SUMI);
                    else if (run.cigs > 0 && pl.inv <= 0 && pl.dash_t <= 0) { int n = (sv.upgrades & UP_WAIVER) ? 2 : 4; if (n > run.cigs) n = run.cigs; run.cigs -= n; r->carry += n;
                        char b[24]; snprintf(b, sizeof b, "-%d fine!", n); fx_popup(pl.x, pl.z, b, C_TOMATO); sfx(S_STAMP); }
                    else hurt(1, r->x, r->z); } }
            else if (d > 1.4f) rat_step(r, 0, 2.3f, dt);
            else if (r->cool <= 0) { r->wind = 0.01f; r->yaw = atan2f(dz, dx); sfx(S_WHISTLE); fx_popup(r->x, r->z, "Tickets!", C_SUMI); }
        } else if (r->type == RAT_FISHER) {                                /* levels his auger, spins it up, then lunges in a dead straight line */
            if (r->wind > 0) { r->wind += dt / 0.6f; if (r->wind >= 1) { r->wind = 0; r->cool = 1.5f; r->kx = cosf(r->yaw) * 24; r->kz = sinf(r->yaw) * 24; sfx(S_SWISH); } }
            else if (r->cool > 1.15f) { if (d < 0.8f) hurt(1, r->x, r->z); }
            else if (d > 2.6f) rat_step(r, 0, 2.0f, dt);
            else if (r->cool <= 0) { r->wind = 0.01f; r->yaw = atan2f(dz, dx); }
            else r->yaw = atan2f(dz, dx);
        } else if (r->type == RAT_SLED) {                                  /* pushes off and slides in a straight line until something stops him */
            if (r->wind >= 2) { r->wind += dt; int b = slide(&r->x, &r->z, cosf(r->yaw) * 7.5f * dt, sinf(r->yaw) * 7.5f * dt, 0.27f); r->walk += dt * 3;
                if (d < 0.75f) hurt(1, r->x, r->z);
                if (b || r->wind > 3.3f) { r->wind = 0; r->cool = 1.6f; if (b) { r->stun = 0.9f; sfx(S_HIT); fx_dust(r->x, 0.2f, r->z, 4, RGB(236,242,248)); } } }
            else if (r->wind > 0) { r->wind += dt / 0.45f; if (r->wind >= 1) { r->wind = 2; sfx(S_SWISH); } }
            else if (d > 6.5f || r->cool > 0) { if (d > 3.0f) rat_step(r, 0, 1.5f, dt); else r->yaw = atan2f(dz, dx); }
            else { r->wind = 0.01f; r->yaw = atan2f(dz, dx); }
        } else if (r->type == RAT_BUSK) {                                  /* keeps his distance and plays: every rat in earshot speeds up */
            if (d < 3.2f) rat_step(r, 1, 2.4f, dt); else if (d > 6.0f) rat_step(r, 0, 1.6f, dt); else { r->yaw = atan2f(dz, dx); r->walk += dt * 5; }
            if (r->cool <= 0) { r->cool = 2.6f; fx_popup(r->x, r->z, "tra-la-la", C_SUMI); }
        } else if (r->type == RAT_VALVE) {                                 /* keeps away and spins a wheel: the two nearest vents blow */
            if (r->wind > 0) r->wind -= dt;
            if (d < 3.0f) rat_step(r, 1, 2.3f, dt); else if (d > 6.5f) rat_step(r, 0, 1.8f, dt); else r->yaw = atan2f(dz, dx);
            if (d < 8.0f && r->cool <= 0 && lv.nvent) { r->cool = 3.2f; r->wind = 0.6f; sfx(S_CLANK); fx_popup(r->x, r->z, "squeak-squeak", C_SUMI);
                for (int n = 0; n < 2; n++) { Vent *best = 0; float bd = 1e9f;
                    for (int k = 0; k < lv.nvent; k++) { Vent *v = &lv.vent[k]; float vx = v->x - pl.x, vz = v->z - pl.z, vd = vx * vx + vz * vz;
                        if (v->burst <= 0 && v->t < v->period - 0.75f && vd < bd) { bd = vd; best = v; } }
                    if (best) best->t = best->period - 0.75f; } }
        } else {
            if (d < 3.0f) rat_step(r, 1, 2.2f, dt); else if (d > 6.0f) rat_step(r, 0, 1.8f, dt); else r->yaw = atan2f(dz, dx);
            if (d < 7.5f && r->cool <= 0) { r->cool = 2.3f;
                for (int k = 0; k < 12; k++) if (!lv.jar[k].alive) { Jar *j = &lv.jar[k]; j->alive = 1; j->kind = r->type == RAT_CLERK; j->x = r->x; j->z = r->z; j->tx = pl.x; j->tz = pl.z; j->t = 0; j->dur = 0.95f; break; } }
        }
    }
    for (int i = 0; i < lv.nrat; i++) for (int k = i + 1; k < lv.nrat; k++) {   /* keep rats from standing inside each other */
        Rat *a = &lv.rat[i], *b = &lv.rat[k]; if (!a->alive || !b->alive) continue;
        float dx = b->x - a->x, dz = b->z - a->z, d2 = dx * dx + dz * dz;
        if (d2 < 0.3f && d2 > 0.0001f) { float d = sqrtf(d2), p = (0.55f - d) * 0.5f; dx /= d; dz /= d; slide(&a->x, &a->z, -dx * p, -dz * p, 0.27f); slide(&b->x, &b->z, dx * p, dz * p, 0.27f); }
    }
    for (int k = 0; k < 12; k++) { Jar *j = &lv.jar[k]; if (!j->alive) continue;
        j->t += dt; if (j->t < j->dur) continue;
        j->alive = 0; sfx(S_HIT);
        if (j->kind == 1) { int tx = (int)j->tx, tz = (int)j->tz; fx_chunks(j->tx, 0.1f, j->tz, 5, C_WASHI); fx_ring(j->tx, j->tz, 0.9f, RGB(96,98,108));      /* a stamped form: the paving under it goes grey */
            for (int a = tz - 1; a <= tz + 1; a++) for (int b = tx - 1; b <= tx + 1; b++) if (a > 0 && b > 0 && a < LH - 1 && b < LW - 1 && (a == tz || b == tx) && lv.t[a][b] == TL_OPEN && lv.deco[a][b] == 0) lv.deco[a][b] = 6; }
        else if (j->kind == 2) { fx_chunks(j->tx, 0.1f, j->tz, 8, RGB(120,200,250)); fx_ring(j->tx, j->tz, 1.1f, RGB(90,170,230)); }                           /* a lump of cold fire */
        else { fx_chunks(j->tx, 0.1f, j->tz, 7, RGB(170,40,60)); fx_ring(j->tx, j->tz, 0.9f, RGB(170,40,60)); }
        if (near(j->tx, j->tz, j->kind == 2 ? 0.9f : 0.75f)) hurt(1, j->tx, j->tz); }
}
static int way_layer;
static const Line L_WAY[LAYER_COUNT][2] = {                                 /* said right after a guardian falls, when the way on is still shut */
    { {0, ""} }, { {0, "Teeth won't do it with that brick. Greg's own shovel would go through it."}, {0, "Greg sells it in his workshop at home. Climb home from where you came in and see him."} },
    { {0, "Past the Chief, the turnstiles to the next layer stay locked. They want a dog permit."}, {0, "Mercedes files those at home. Climb home from where you came in and see her."} },
    { {0, "Under the Ataman's hole the water goes down and down. Too far to step. It needs a real jump."}, {0, "Sammy teaches the jump at home. Climb home from where you came in and see her."} }, { {0, ""} } };
static void way_hint(void) { dialog(L_WAY[way_layer], 2, 0); }
static void boss_down(int layer, int *flag, const Line *out, int n) {      /* a guardian is gone: the first time it is story, on the night shift it is a time to beat */
    int again = *flag, t = (int)run.time; char b[48];
    *flag = 1; run.boss_killed = layer + 1; lv.boss_live = 0;
    if (run.night) sv.ns_clear |= 1 << layer;
    if (!sv.best_time[layer] || t < sv.best_time[layer]) { sv.best_time[layer] = t; if (again) { snprintf(b, sizeof b, "New best: %d:%02d", t / 60, t % 60); say(b); } }
    else if (again) { snprintf(b, sizeof b, "Down in %d:%02d", t / 60, t % 60); say(b); }
    save_write(); music(MUS_FLAT);
    way_layer = layer;
    if (!again) dialog(out, n, layer == LAYER_GARDEN ? game_ending : way_blocked(layer) ? way_hint : 0);
}
static void update_chair(float dt) {
    if (cm.state == K_GONE) return;
    if (cm.flash > 0) cm.flash--; if (cm.tink > 0) cm.tink -= dt;
    float dx = pl.x - cm.x, dz = pl.z - cm.z, d = sqrtf(dx * dx + dz * dz) + 0.001f; int lit = 0;
    for (int i = 0; i < 4; i++) lit += lv.crate_hp[lan_pos[i][1]][lan_pos[i][0]] != 0;
    cm.t += dt;
    switch (cm.state) {
    case K_IDLE:
        if (lit == 4) { cm.state = K_DAZED; cm.t = 0; sfx(S_ROAR); sfx(S_LANTERN); shake(5); say("All four! The Stoker can't see. Bite!"); fx_ring(cm.x, cm.z, 3.0f, C_MUSTARD); break; }
        if (cm.stun > 0) { cm.stun -= dt; break; }
        cm.yaw = atan2f(dz, dx); cm.cool -= dt;
        if (d > 3.2f) slide(&cm.x, &cm.z, dx / d * 2.3f * dt, dz / d * 2.3f * dt, 0.9f);
        if (cm.cool <= 0) { cm.t = 0; cm.n++; cm.state = (cm.n % 3 == 0 && d < 4.6f) ? K_SWEEP : K_SPIT; sfx(S_ROAR); }
        break;
    case K_SPIT:                                                            /* breathes in, then three lumps of cold fire: one where she is, two where she might run */
        if (cm.t < 0.4f) cm.yaw = atan2f(dz, dx);
        if (cm.t > 0.6f) { int shot = 0;
            for (int k = 0; k < 12 && shot < 3; k++) if (!lv.jar[k].alive) { Jar *j = &lv.jar[k]; float a = frand() * 6.283f, r = shot ? 1.5f + frand() * 1.2f : 0;
                j->alive = 1; j->kind = 2; j->x = cm.x + cosf(cm.yaw) * 1.6f; j->z = cm.z + sinf(cm.yaw) * 1.6f; j->tx = pl.x + cosf(a) * r; j->tz = pl.z + sinf(a) * r; j->t = 0; j->dur = 0.8f + shot * 0.18f; shot++; }
            sfx(S_PUFF); cm.state = K_REST; cm.t = 0; cm.cool = 0.9f; }
        break;
    case K_SWEEP:                                                           /* the tail comes up, then all the way round */
        if (cm.t > 0.7f) { sfx(S_SWISH); sfx(S_BOOM); shake(6); fx_ring(cm.x, cm.z, 3.5f, RGB(90,170,230)); fx_dust(cm.x, 0.1f, cm.z, 8, RGB(160,214,250));
            if (near(cm.x, cm.z, 3.3f)) hurt(1, cm.x, cm.z); cm.state = K_REST; cm.t = 0; cm.cool = 0.8f; }
        break;
    case K_DAZED:                                                           /* four lanterns: it thrashes about blind, and its scales are soft */
        if (cm.t > 6.0f) { cm.state = K_GAVEL; cm.t = 0; sfx(S_STAMP); say("\"Order! ORDER!\""); }
        break;
    case K_GAVEL:                                                           /* the Chairman brings the gavel down: every lantern goes out, and the clerks come in */
        if (cm.t > 0.8f) { int live = 0; sfx(S_STAMP); sfx(S_BOOM); shake(7); lantern_lock = 2.5f;
            for (int i = 0; i < 4; i++) { int lx = lan_pos[i][0], lz = lan_pos[i][1]; lv.crate_hp[lz][lx] = 0; fx_dust(lx + 0.5f, 1.2f, lz + 0.5f, 6, RGB(60,60,70));
                for (int a = lz - 1; a <= lz + 1; a++) for (int b = lx - 1; b <= lx + 1; b++) if (lv.t[a][b] == TL_OPEN) lv.deco[a][b] = 6; }
            for (int i = 0; i < lv.nrat; i++) live += lv.rat[i].alive;
            if (live < 3) { level_spawn_rat(RAT_CLERK, 9.5f, 5.5f)->aggro = 1; if (cm.hp <= CHAIR_HP / 2) level_spawn_rat(RAT_STOKER, 21.5f, 5.5f)->aggro = 1; }
            cm.state = K_IDLE; cm.cool = 1.2f; }
        break;
    case K_REST: if (cm.t > cm.cool) { cm.state = K_IDLE; cm.cool = 0.6f + frand() * 0.5f; } break;
    case K_DYING:                                                           /* the Stoker bucks; the Chairman leaves his saddle */
        cm.flash = ((int)(cm.t * 20) & 1) ? 4 : 0; shake(2); cm.yaw += dt * 9;
        if (cm.t > 1.9f) { cm.state = K_GONE; sfx(S_BOOM); sfx(S_CLANK); shake(12);
            fx_chunks(lv.cage_x, 0.8f, lv.cage_z + 0.6f, 24, RGB(96,98,108)); fx_chunks(lv.cage_x, 0.8f, lv.cage_z + 0.6f, 12, RGB(196,44,48)); fx_chunks(lv.cage_x, 0.8f, lv.cage_z + 0.6f, 12, C_MUSTARD);
            fx_dust(lv.cage_x, 0.5f, lv.cage_z + 0.6f, 14, RGB(255,190,90)); fx_ring(lv.cage_x, lv.cage_z + 0.6f, 4.5f, C_MUSTARD); fx_hat(lv.cage_x, lv.cage_z + 1.0f); fx_popup_at(lv.cage_x, 2.4f, lv.cage_z, "ADJOURNED", C_MUSTARD);
            drop_cigs(cm.x, cm.z, 30); for (int i = 0; i < 4; i++) lv.crate_hp[lan_pos[i][1]][lan_pos[i][0]] = 1;
            for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++) if (lv.deco[z][x] == 6) lv.deco[z][x] = 0;
            boss_down(LAYER_GARDEN, &sv.chair_dead, L_CHAIR_OUT, N_LINES(L_CHAIR_OUT)); }
        break;
    }
    if (cm.state != K_GONE && d < 1.5f) { float p = 1.5f - d; slide(&pl.x, &pl.z, -dx / d * p, -dz / d * p, 0.3f); }
    if (cm.x < 9.4f) cm.x = 9.4f; if (cm.x > 21.6f) cm.x = 21.6f; if (cm.z < 6.2f) cm.z = 6.2f; if (cm.z > 16.4f) cm.z = 16.4f;
}
static void update_momo(float dt) {
    if (mo.state == M_GONE) { if (chispa.free) {                           /* Chispa trots after Toffee */
            float dx = pl.x - chispa.x, dz = pl.z - chispa.z, d = sqrtf(dx * dx + dz * dz);
            if (d > 1.2f) { chispa.x += dx / d * 3.4f * dt; chispa.z += dz / d * 3.4f * dt; chispa.yaw = atan2f(dz, dx); chispa.walk += dt * 18; } }
        return; }
    if (mo.flash > 0) mo.flash--;
    float dx = pl.x - mo.x, dz = pl.z - mo.z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
    mo.t += dt;
    switch (mo.state) {
    case M_IDLE:
        if (mo.stun > 0) { mo.stun -= dt; break; }
        mo.yaw = atan2f(dz, dx); mo.cool -= dt;
        if (d > 1.9f) { mo.x += dx / d * 1.5f * dt; mo.z += dz / d * 1.5f * dt; }
        if ((mo.hp <= 20 && mo.calls == 0) || (mo.hp <= 10 && mo.calls == 1)) { mo.calls++; sfx(S_MEOW); shake(3); say("Momo calls the rats!");
            level_spawn_rat(RAT_PICK, 9.5f, 5.5f)->aggro = 1; level_spawn_rat(RAT_GRUNT, 21.5f, 5.5f)->aggro = 1; level_spawn_rat(mo.calls == 2 ? RAT_JAM : RAT_PICK, 15.5f, 15.5f)->aggro = 1; }
        else if (mo.cool <= 0) { mo.t = 0; if (d < 2.8f) mo.state = M_SWIPE_WIND; else { mo.state = M_LEAP_WIND; mo.tx = pl.x; mo.tz = pl.z; } }
        break;
    case M_SWIPE_WIND:
        if (mo.t > 0.55f) { float fx_ = cosf(mo.yaw), fz_ = sinf(mo.yaw); sfx(S_BITE); fx_ring(mo.x + fx_ * 1.4f, mo.z + fz_ * 1.4f, 1.6f, C_TOMATO); shake(3);
            if (d < 2.9f && (dx * fx_ + dz * fz_) / d > 0.15f) hurt(1, mo.x, mo.z);
            mo.state = M_REST; mo.t = 0; mo.cool = 0.9f; }
        break;
    case M_LEAP_WIND:
        mo.tx += (pl.x - mo.tx) * 0.04f; mo.tz += (pl.z - mo.tz) * 0.04f;
        if (mo.t > 0.6f) { mo.state = M_AIR; mo.t = 0; mo.sx = mo.x; mo.sz = mo.z; sfx(S_MEOW); }
        break;
    case M_AIR: { float u = mo.t / 0.6f; if (u > 1) u = 1;
        mo.x = mo.sx + (mo.tx - mo.sx) * u; mo.z = mo.sz + (mo.tz - mo.sz) * u; mo.y = sinf(u * 3.14159f) * 3.2f;
        if (u >= 1) { mo.y = 0; sfx(S_BOOM); shake(8); fx_ring(mo.x, mo.z, 2.6f, C_WASHI); fx_dust(mo.x, 0.2f, mo.z, 10, RGB(180,170,160));
            if (near(mo.x, mo.z, 2.2f)) hurt(1, mo.x, mo.z);
            mo.state = M_REST; mo.t = 0; mo.cool = 1.5f; } } break;
    case M_REST: if (mo.t > (mo.cool > 1.2f ? 1.3f : 0.6f)) { mo.state = M_IDLE; mo.cool = 0.8f + frand() * 0.8f; } break;
    case M_DYING:
        mo.flash = ((int)(mo.t * 20) & 1) ? 4 : 0; shake(2);
        if (mo.t > 1.7f) { mo.state = M_GONE; sfx(S_BOOM); shake(12);
            fx_chunks(mo.x, 1.0f, mo.z, 46, RGB(232,146,58)); fx_chunks(mo.x, 1.0f, mo.z, 14, RGB(240,232,220)); fx_chunks(mo.x, 1.0f, mo.z, 22, RGB(170,30,44));
            fx_dust(mo.x, 0.5f, mo.z, 14, RGB(232,146,58)); fx_ring(mo.x, mo.z, 4.5f, C_MUSTARD);
            drop_cigs(mo.x, mo.z, 12); lv.t[(int)lv.cage_z][(int)lv.cage_x] = TL_OPEN; chispa.free = 1;
            lv.has_drain = 1; sfx(S_CLANK); fx_dust(lv.drain_x, 0.1f, lv.drain_z, 10, RGB(150,120,100));
            boss_down(LAYER_CELLAR, &sv.momo_dead, L_MOMO_OUT, N_LINES(L_MOMO_OUT)); }
        break;
    }
    if (mo.state != M_AIR && mo.state != M_GONE && d < 1.35f) { float p = 1.35f - d; slide(&pl.x, &pl.z, -dx / d * p, -dz / d * p, 0.3f); }
    if (mo.x < 9.2f) mo.x = 9.2f; if (mo.x > 21.8f) mo.x = 21.8f; if (mo.z < 6.0f) mo.z = 6.0f; if (mo.z > 16.6f) mo.z = 16.6f;
}
static void update_tracks(float dt) {                                       /* the ghost trolley keeps to its timetable */
    for (int i = 0; i < lv.ntrack; i++) { Track *t = &lv.track[i]; int close = fabsf(pl.z - t->z) < 8 && pl.x > t->x0 - 9 && pl.x < t->x1 + 9;
        if (!t->on) { float before = t->t; t->t += dt;
            if (before < t->period - 1.4f && t->t >= t->period - 1.4f && close) sfx(S_BELL);
            if (t->t >= t->period) { t->on = 1; t->pos = t->x0 - 2.0f; }
            continue; }
        t->pos += 15.0f * dt;
        if (fabsf(pl.z - t->z) < 0.62f && fabsf(pl.x - t->pos) < 1.9f && pl.x > t->x0 - 0.3f && pl.x < t->x1 + 0.3f) hurt(1, pl.x - 0.5f, t->z + (pl.z > t->z ? -0.3f : 0.3f));
        for (int k = 0; k < lv.nrat; k++) { Rat *r = &lv.rat[k];                /* it runs rats over too */
            if (r->alive && r->flash == 0 && fabsf(r->z - t->z) < 0.6f && fabsf(r->x - t->pos) < 1.8f) rat_hit(r, 2, 1.0f, r->z > t->z ? 0.6f : -0.6f); }
        if (t->pos > t->x1 + 2.0f) { t->on = 0; t->t = 0; }
    }
}
static void update_chief(float dt) {
    if (ci.state == C_GONE) return;
    if (ci.flash > 0) ci.flash--;
    float dx = pl.x - ci.x, dz = pl.z - ci.z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
    ci.t += dt;
    if (ci.wave_r > 0) {                                                    /* the DENIED shockwave: a ring that spreads across the hall. Pounce or roll through it. */
        float wx = pl.x - ci.wave_x, wz = pl.z - ci.wave_z, wd = sqrtf(wx * wx + wz * wz);
        ci.wave_r += 6.0f * dt; if (fabsf(wd - ci.wave_r) < 0.38f) hurt(1, ci.wave_x, ci.wave_z);
        if (ci.wave_r > 8.5f) ci.wave_r = 0; }
    switch (ci.state) {
    case C_IDLE:
        if (ci.stun > 0) { ci.stun -= dt; break; }
        ci.yaw = atan2f(dz, dx); ci.cool -= dt;
        if (d > 2.2f) { float sp = d > 5.0f ? 3.0f : 2.1f; ci.x += dx / d * sp * dt; ci.z += dz / d * sp * dt; }
        if (d > 6.0f && ci.cool < 0.2f) ci.cool = 0.2f;                  /* he marches up before he starts stamping */
        if ((ci.hp <= 34 && ci.calls == 0) || (ci.hp <= 17 && ci.calls == 1)) { ci.calls++; sfx(S_WHISTLE); shake(3); say("The Chief Inspector calls for backup!");
            level_spawn_rat(RAT_INSPECT, 9.5f, 5.5f)->aggro = 1; level_spawn_rat(RAT_INSPECT, 21.5f, 5.5f)->aggro = 1; if (ci.calls == 2) level_spawn_rat(RAT_BUSK, 15.5f, 15.5f)->aggro = 1; }
        else if (ci.cool <= 0) { ci.t = 0; ci.state = (d < 2.6f && irand(2)) ? C_PUNCH_WIND : (ci.wave_r > 0 ? C_PUNCH_WIND : C_STAMP_WIND); if (ci.state == C_PUNCH_WIND && d > 3.2f) { ci.state = C_IDLE; ci.cool = 0.3f; } }
        break;
    case C_STAMP_WIND:
        if (ci.t > 0.7f) { sfx(S_STAMP); sfx(S_BOOM); shake(7); fx_popup_at(ci.x, 2.4f, ci.z, "DENIED", C_TOMATO); fx_dust(ci.x, 0.1f, ci.z, 8, RGB(200,190,170));
            ci.wave_r = 0.7f; ci.wave_x = ci.x + cosf(ci.yaw) * 0.6f; ci.wave_z = ci.z + sinf(ci.yaw) * 0.6f; ci.state = C_REST; ci.t = 0; ci.cool = 1.0f; }
        break;
    case C_PUNCH_WIND:                                                      /* a jab with the ticket punch */
        if (ci.t > 0.42f) { float fx_ = cosf(ci.yaw), fz_ = sinf(ci.yaw); sfx(S_CLANK); fx_ring(ci.x + fx_ * 1.5f, ci.z + fz_ * 1.5f, 1.3f, C_TOMATO);
            if (d < 2.8f && (dx * fx_ + dz * fz_) / d > 0.3f) hurt(1, ci.x, ci.z);
            ci.state = C_REST; ci.t = 0; ci.cool = 0.55f; }
        break;
    case C_REST: if (ci.t > ci.cool) { ci.state = C_IDLE; ci.cool = 0.5f + frand() * 0.7f; } break;
    case C_DYING:
        ci.flash = ((int)(ci.t * 20) & 1) ? 4 : 0; shake(2);
        if (ci.t > 1.7f) { ci.state = C_GONE; sfx(S_BOOM); sfx(S_STAMP); shake(12);
            fx_chunks(ci.x, 1.0f, ci.z, 40, RGB(128,122,124)); fx_chunks(ci.x, 1.0f, ci.z, 18, RGB(36,44,84)); fx_chunks(ci.x, 1.0f, ci.z, 22, RGB(170,30,44));
            fx_dust(ci.x, 0.5f, ci.z, 14, RGB(243,237,225)); fx_ring(ci.x, ci.z, 4.5f, C_MUSTARD); fx_hat(ci.x, ci.z); fx_popup_at(ci.x, 2.2f, ci.z, "APPROVED", C_TEAL);
            drop_cigs(ci.x, ci.z, 20); boss_down(LAYER_METRO, &sv.chief_dead, L_CHIEF_OUT, N_LINES(L_CHIEF_OUT)); }
        break;
    }
    if (ci.state != C_GONE && d < 1.25f) { float p = 1.25f - d; slide(&pl.x, &pl.z, -dx / d * p, -dz / d * p, 0.3f); }
    if (ci.x < 9.2f) ci.x = 9.2f; if (ci.x > 21.8f) ci.x = 21.8f; if (ci.z < 5.8f) ci.z = 5.8f; if (ci.z > 16.6f) ci.z = 16.6f;
}
static void update_ataman(float dt) {
    if (ata.state == A_GONE) return;
    if (ata.flash > 0) ata.flash--;
    float dx = pl.x - ata.x, dz = pl.z - ata.z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
    ata.t += dt;
    switch (ata.state) {
    case A_IDLE:
        if (ata.stun > 0) { ata.stun -= dt; break; }
        ata.yaw = atan2f(dz, dx); ata.cool -= dt;
        if (d > 4.5f) slide(&ata.x, &ata.z, dx / d * 2.6f * dt, dz / d * 2.6f * dt, 0.8f); else if (d < 2.6f) slide(&ata.x, &ata.z, -dx / d * 1.6f * dt, -dz / d * 1.6f * dt, 0.8f);
        if ((ata.hp <= 40 && ata.calls == 0) || (ata.hp <= 20 && ata.calls == 1)) { ata.calls++; sfx(S_WHISTLE); shake(3); say("The Ataman whistles for his sleds!");
            level_spawn_rat(RAT_SLED, 9.5f, 5.5f)->aggro = 1; level_spawn_rat(RAT_SLED, 21.5f, 5.5f)->aggro = 1; if (ata.calls == 2) level_spawn_rat(RAT_FISHER, 15.5f, 15.5f)->aggro = 1; }
        else if (ata.cool <= 0) { ata.t = 0; ata.n++; if (ata.n % 3 == 0) { ata.state = A_DRILL; sfx(S_CLANK); } else ata.state = A_AIM; }
        break;
    case A_AIM:                                                             /* he lines her up, then commits: he cannot turn */
        if (ata.t < 0.5f) ata.yaw = atan2f(dz, dx);
        if (ata.t > 0.75f) { ata.state = A_CHARGE; ata.t = 0; sfx(S_SWISH); }
        break;
    case A_CHARGE: {
        int b = slide(&ata.x, &ata.z, cosf(ata.yaw) * 11.0f * dt, sinf(ata.yaw) * 11.0f * dt, 0.8f);
        if (((int)(ata.t * 30) & 1) == 0) fx_dust(ata.x - cosf(ata.yaw) * 0.8f, 0.1f, ata.z - sinf(ata.yaw) * 0.8f, 1, RGB(236,242,248));
        if (d < 1.5f) hurt(1, ata.x, ata.z);
        if (b) { ata.state = A_DIZZY; ata.t = 0; shake(8); sfx(S_BOOM); sfx(S_CRACK); fx_dust(ata.x, 0.4f, ata.z, 10, RGB(214,236,250)); fx_popup_at(ata.x, 2.6f, ata.z, "CRUNCH", C_WASHI); }
        else if (ata.t > 1.6f) { ata.state = A_REST; ata.t = 0; ata.cool = 0.5f; }
        break; }
    case A_DIZZY: if (ata.t > 1.7f) { ata.state = A_IDLE; ata.cool = 0.6f; } break;       /* stuck in a wall or one of his own holes: her chance */
    case A_DRILL:                                                           /* drills the lake: the icicles nearest to her let go */
        if (ata.t > 0.8f) { shake(6); sfx(S_CRACK);
            for (int n = 0; n < 4; n++) { Vent *best = 0; float bd = 1e9f;
                for (int k = 0; k < lv.nvent; k++) { Vent *v = &lv.vent[k]; float vx = v->x - pl.x, vz = v->z - pl.z, vd = vx * vx + vz * vz;
                    if (v->burst <= 0 && v->t <= v->period - 0.75f && vd < bd) { bd = vd; best = v; } }
                if (best) best->t = best->period - 0.74f + n * 0.0f; }
            ata.state = A_REST; ata.t = 0; ata.cool = 1.1f; }
        break;
    case A_REST: if (ata.t > ata.cool) { ata.state = A_IDLE; ata.cool = 0.5f + frand() * 0.6f; } break;
    case A_DYING:                                                           /* he skids backwards into his own hole and freezes there */
        ata.x += (lv.cage_x - ata.x) * 2.5f * dt; ata.z += (lv.cage_z - ata.z) * 2.5f * dt; ata.yaw = 1.5708f;
        ata.flash = ((int)(ata.t * 20) & 1) ? 4 : 0; shake(2);
        if (ata.t > 1.7f) { ata.state = A_GONE; sfx(S_BOOM); sfx(S_CRACK); shake(12);
            fx_chunks(lv.cage_x, 1.0f, lv.cage_z, 30, RGB(214,236,250)); fx_chunks(lv.cage_x, 1.0f, lv.cage_z, 14, RGB(150,200,236)); fx_dust(lv.cage_x, 0.5f, lv.cage_z, 14, RGB(243,237,225));
            fx_ring(lv.cage_x, lv.cage_z, 4.5f, C_TEAL); fx_popup_at(lv.cage_x, 2.4f, lv.cage_z, "FROZEN", C_TEAL);
            drop_cigs(lv.cage_x, lv.cage_z + 1.2f, 24); boss_down(LAYER_ICE, &sv.ataman_dead, L_ATA_OUT, N_LINES(L_ATA_OUT)); }
        break;
    }
    if (ata.state != A_GONE && ata.state != A_CHARGE && d < 1.3f) { float p = 1.3f - d; slide(&pl.x, &pl.z, -dx / d * p, -dz / d * p, 0.3f); }
}
static void update_vents(float dt) {
    int valves = 0, angry = 0, had = 0; static int tick;
    if (LAYER_OF(run.floor) == LAYER_ICE) {                                 /* here they are icicles: a crack, a shadow, then it comes down */
        if (lv.is_boss && boss_gone()) return;
        for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i];
            if (v->burst > 0) { float b0 = v->burst; v->burst -= dt;
                if (b0 > 0.75f && v->burst <= 0.75f) { fx_chunks(v->x, 0.3f, v->z, 5, RGB(214,236,250)); if (near(v->x, v->z, 9.0f)) sfx(S_HIT); if (near(v->x, v->z, 0.75f)) hurt(1, v->x, v->z); }
                continue; }
            float before = v->t; if (!lv.is_boss || v->t > v->period - 0.75f) v->t += dt;      /* on the lake they only fall when the Ataman drills */
            if (before <= v->period - 0.75f && v->t > v->period - 0.75f && near(v->x, v->z, 8.0f)) { sfx(S_CRACK); fx_dust(v->x, 1.4f, v->z, 2, RGB(236,242,248)); }
            if (v->t >= v->period) { v->t = 0; v->burst = 0.9f; }
        }
        return;
    }
    if (lv.is_boss && LAYER_OF(run.floor) == LAYER_PIPES && boss_gone() && run.boss_killed) return;   /* the valve is open: the room is calm */
    for (int i = 0; i < lv.nrat; i++) if (lv.rat[i].type == RAT_VALVE) { had = 1; if (lv.rat[i].alive) { valves++; angry |= lv.rat[i].aggro; } }
    float speed = valves ? (angry ? 1.6f : 1.0f) : had ? 0.4f : 1.0f;      /* with the valve rats dead the vents calm right down */
    if (fo.state != F_GONE) speed = 0.35f;                                 /* in his room they mostly wait for the main valve */
    tick++;
    for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i];
        if (v->burst > 0) { v->burst -= dt;
            if ((tick + i) % 3 == 0) fx_dust(v->x, 0.1f, v->z, 1, RGB(236,238,242));
            if (near(v->x, v->z, 0.78f) && !(sv.upgrades & UP_BOOTS)) hurt(1, v->x - cosf(pl.yaw) * 0.2f, v->z - sinf(pl.yaw) * 0.2f);
            continue; }
        float before = v->t; v->t += dt * (v->t > v->period - 0.75f ? 1.0f : speed);
        if (before <= v->period - 0.75f && v->t > v->period - 0.75f && near(v->x, v->z, 7.0f)) fx_dust(v->x, 0.05f, v->z, 2, RGB(200,204,210));
        if (v->t >= v->period) { v->t = 0; v->burst = 0.9f; if (near(v->x, v->z, 9.0f)) sfx(S_STEAM); }
    }
}
static void update_foreman(float dt) {
    if (fo.state == F_GONE) return;
    if (fo.flash > 0) fo.flash--;
    float dx = pl.x - fo.x, dz = pl.z - fo.z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
    fo.t += dt;
    switch (fo.state) {
    case F_IDLE:
        if (fo.stun > 0) { fo.stun -= dt; break; }
        fo.yaw = atan2f(dz, dx); fo.cool -= dt;
        if (d > 2.0f) { fo.x += dx / d * 1.8f * dt; fo.z += dz / d * 1.8f * dt; }
        if ((fo.hp <= 27 && fo.calls == 0) || (fo.hp <= 14 && fo.calls == 1)) { fo.calls++; sfx(S_SQUEAK); shake(3); say("The Foreman whistles for his crew!");
            level_spawn_rat(RAT_PLUMBER, 9.5f, 5.5f)->aggro = 1; level_spawn_rat(fo.calls == 2 ? RAT_PLUMBER : RAT_PICK, 21.5f, 5.5f)->aggro = 1; if (fo.calls == 2) level_spawn_rat(RAT_VALVE, 15.5f, 15.5f)->aggro = 1; }
        else if (fo.cool <= 0) { if (fo.slams >= 3) { fo.state = F_GOVALVE; fo.slams = 0; fo.t = 0; } else if (d < 3.0f) { fo.state = F_WIND; fo.t = 0; } }
        break;
    case F_WIND:                                                            /* the giant pipe wrench comes up... and down */
        if (fo.t > 0.65f) { float hx = fo.x + cosf(fo.yaw) * 1.6f, hz = fo.z + sinf(fo.yaw) * 1.6f; sfx(S_CLANK); sfx(S_BOOM); shake(6);
            fx_ring(hx, hz, 2.2f, C_TOMATO); fx_dust(hx, 0.1f, hz, 6, RGB(190,196,200)); if (near(hx, hz, 1.9f)) hurt(1, fo.x, fo.z);
            fo.slams++; fo.state = F_REST; fo.t = 0; }
        break;
    case F_REST: if (fo.t > 0.75f) { fo.state = F_IDLE; fo.cool = 0.5f + frand() * 0.6f; } break;
    case F_GOVALVE: { float vx = lv.cage_x - fo.x, vz = lv.cage_z + 1.3f - fo.z, vd = sqrtf(vx * vx + vz * vz);
        if (vd > 0.15f && fo.t < 5) { fo.x += vx / vd * 3.4f * dt; fo.z += vz / vd * 3.4f * dt; fo.yaw = atan2f(vz, vx); }
        else { fo.state = F_VALVE; fo.t = 0; fo.tick = 0; fo.yaw = -1.5708f; sfx(S_CLANK); say("He's on the main valve! Watch the grates!"); } } break;
    case F_VALVE:                                                           /* spins the wheel: grates blow one after another, nearest to her first. His back is turned. */
        fo.tick -= dt;
        if (fo.tick <= 0 && fo.t < 3.4f) { fo.tick = 0.42f; Vent *best = 0; float bd = 1e9f; sfx(S_CLANK);
            for (int k = 0; k < lv.nvent; k++) { Vent *v = &lv.vent[k]; float vx = v->x - pl.x, vz = v->z - pl.z, vd = vx * vx + vz * vz;
                if (v->burst <= 0 && v->t < v->period - 0.75f && vd < bd) { bd = vd; best = v; } }
            if (best) best->t = best->period - 0.75f; }
        if (fo.t > 4.4f) { fo.state = F_IDLE; fo.cool = 0.8f; }
        break;
    case F_DYING:
        fo.flash = ((int)(fo.t * 20) & 1) ? 4 : 0; shake(2);
        if (fo.t > 1.7f) { fo.state = F_GONE; sfx(S_BOOM); sfx(S_STEAM); shake(12);
            fx_chunks(fo.x, 1.0f, fo.z, 40, RGB(128,122,124)); fx_chunks(fo.x, 1.0f, fo.z, 16, RGB(236,120,40)); fx_chunks(fo.x, 1.0f, fo.z, 22, RGB(170,30,44));
            fx_dust(fo.x, 0.5f, fo.z, 14, RGB(236,238,242)); fx_ring(fo.x, fo.z, 4.5f, C_MUSTARD); fx_hat(fo.x, fo.z);
            drop_cigs(fo.x, fo.z, 16); for (int k = 0; k < lv.nvent; k++) { lv.vent[k].burst = 0; lv.vent[k].t = 0; }
            boss_down(LAYER_PIPES, &sv.foreman_dead, L_FORE_OUT, N_LINES(L_FORE_OUT)); }
        break;
    }
    if (fo.state != F_GONE && d < 1.25f) { float p = 1.25f - d; slide(&pl.x, &pl.z, -dx / d * p, -dz / d * p, 0.3f); }
    if (fo.x < 9.2f) fo.x = 9.2f; if (fo.x > 21.8f) fo.x = 21.8f; if (fo.z < 5.6f) fo.z = 5.6f; if (fo.z > 16.6f) fo.z = 16.6f;
}
void run_dev_reunion(void) { if (lv.has_bench) { pl.x = lv.bench_x + 0.5f; pl.z = lv.bench_z + 1.5f; } reunion_start(0); }   /* the launcher's replay */
void run_dev_slide(int kind) { slide_t = 0.001f; slide_done = 0; slide_kind = kind; music(MUS_NONE); sfx(S_HATCH); }   /* developer menu: watch a ride */
void run_update(float dt) {
    if (slide_t > 0) {                                                      /* sliding down the drain: nothing to do but howl */
        float t0 = slide_t; slide_t += dt;
        if (slide_kind == 2) {                                              /* the handcar: pump, clatter, bark, bell */
            if ((int)(t0 * 2.5f) != (int)(slide_t * 2.5f) && slide_t < 4.0f) sfx(S_CLANK);
            if ((t0 < 0.9f && slide_t >= 0.9f) || (t0 < 2.6f && slide_t >= 2.6f)) sfx(S_BARK);
            if (t0 < 4.2f && slide_t >= 4.2f) sfx(S_BELL);
        } else if (slide_kind == 4) {                                       /* the dive: bubbles, then quiet, then somewhere warm */
            if ((int)(t0 * 3) != (int)(slide_t * 3) && slide_t < 2.2f) sfx(S_PUFF);
            if (t0 < 2.6f && slide_t >= 2.6f) sfx(S_LANTERN);
            if (t0 < 4.25f && slide_t >= 4.25f) sfx(S_SPLASH);
        } else {
            if (t0 < 0.5f && slide_t >= 0.5f) sfx(S_HOWL);
            if (t0 < 2.2f && slide_t >= 2.2f) sfx(S_BARK);
            if (t0 < 4.25f && slide_t >= 4.25f) { sfx(slide_kind == 3 ? S_CRACK : S_SPLASH); sfx(S_BOOM); }
        }
        if (slide_t > 5.0f && !slide_done) { slide_done = 1; game_pick_perk(); }
        return; }
    if (bi_t > 0) { bi_update(dt); return; }
    if (cs_t > 0) { fx_update(dt); reunion_update(dt); cam_x += ((pl.x + lv.bench_x + 0.9f) * 0.5f - cam_x) * 0.08f; cam_z += ((pl.z + lv.bench_z) * 0.5f - cam_z) * 0.08f; return; }
    if (found_card >= 0) { found_t += dt; if (found_t > 0.5f && (in.pressed & B_CIRCLE)) { found_card = -1; sfx(S_UI); } return; }   /* the game waits while she looks at it */
    { float k = dt * 12; if (k > 1) k = 1; kick_x -= kick_x * k; kick_z -= kick_z * k; } if (hurt_t > 0) hurt_t -= dt;
    if (lv.is_boss && !floor_intro) { floor_intro = 1; bi_start(LAYER_OF(run.floor) == LAYER_GARDEN ? 4 : LAYER_OF(run.floor) == LAYER_ICE ? 3 : LAYER_OF(run.floor) == LAYER_METRO ? 2 : LAYER_OF(run.floor) == LAYER_PIPES ? 1 : 0); return; }
    if (msg_t > 0) msg_t -= dt;
    if (blk_t > 0) blk_t -= dt; if (blk_in && !(lv.has_hatch && near(lv.hatch_x, lv.hatch_z, 1.6f))) blk_in = 0;
    fx_update(dt);
    if (dead_t > 0) { dead_t += dt; if (dead_t > 1.6f) end_run(END_DEAD); return; }
    update_player(dt); update_things(dt); if (ended || dialog_busy()) return;
    run.time += dt;
    update_rats(dt); update_vents(dt); update_tracks(dt); update_momo(dt); update_foreman(dt); update_chief(dt); update_ataman(dt); update_chair(dt);
    if ((run.perks & (1 << PERK_DUCK)) && (duck_t -= dt) <= 0) { int any = 0; duck_t = 7.0f;      /* the duck squeaks: every rat in earshot stops dead */
        for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; float dx = r->x - pl.x, dz = r->z - pl.z; if (r->alive && r->aggro && dx * dx + dz * dz < 16) { r->stun = 1.3f; any = 1; } }
        if (any) { sfx(S_SQUEAK); fx_popup(pl.x, pl.z, "squeak!", C_MUSTARD); fx_ring(pl.x, pl.z, 4.0f, C_MUSTARD); } else duck_t = 1.0f; }
    if (LAYER_OF(run.floor) == LAYER_GARDEN && !lv.is_boss) { static float pet; if ((pet -= dt) <= 0) { pet = 0.3f;      /* apricot petals coming down */
        float x = cam_x + frand() * 14 - 7, z = cam_z + frand() * 9 - 6; if (!level_solid((int)x, (int)z)) fx_dust(x, 1.4f, z, 1, frand() < 0.5f ? RGB(250,200,190) : RGB(243,237,225)); } }
    if (LAYER_OF(run.floor) == LAYER_PIPES) { static float drip; if ((drip -= dt) <= 0) { drip = 0.35f;      /* drips from the pipes */
        float x = cam_x + frand() * 14 - 7, z = cam_z + frand() * 9 - 6; if (!level_solid((int)x, (int)z)) fx_dust(x, 0.02f, z, 1, RGB(130,170,180)); } }
    if (LAYER_OF(run.floor) == LAYER_ICE) { static float snow; if ((snow -= dt) <= 0) { snow = 0.22f;         /* snow sifting down from the roof of the cave */
        float x = cam_x + frand() * 14 - 7, z = cam_z + frand() * 9 - 6; if (!level_solid((int)x, (int)z)) fx_dust(x, 1.2f, z, 1, RGB(236,242,248)); } }
    { int tx = (int)pl.x, tz = (int)pl.z, soot = tx >= 0 && tz >= 0 && tx < LW && tz < LH && lv.deco[tz][tx] == 6;      /* standing in soot eats the lamp */
    if (!(lv.is_boss && boss_gone()) && !dev_oil) run.oil -= dt * ((sv.night_on && (sv.upgrades & UP_NIGHT)) ? 1.5f : 1.0f) * (soot ? 3.0f : 1.0f); }   /* the night permit: the lamp burns faster, cigarettes count double */
    if (run.oil <= 0) { run.oil = 0; end_run(END_LAMP); }
    cam_x += (pl.x - cam_x) * 0.12f; cam_z += (pl.z - cam_z) * 0.12f;
}

/* ---------------- drawing ---------------- */
static void bone_icon(float x, float y, unsigned c) { ui_rect(x + 2, y + 4, 10, 4, c); ui_rect(x, y + 2, 4, 3, c); ui_rect(x, y + 7, 4, 3, c); ui_rect(x + 10, y + 2, 4, 3, c); ui_rect(x + 10, y + 7, 4, 3, c); }
static void hud(void) {
    char b[48];
    ui_frame(6, 6, 20 + run.maxhp * 17, 22, C_SUMI, C_WASHI);
    for (int i = 0; i < run.maxhp; i++) bone_icon(14 + i * 17, 11, i < run.hp ? C_WASHI : RGB(70,66,72));
    snprintf(b, sizeof b, "%d", run.cigs); int w = ui_text_w(b);
    ui_frame(SCR_W - 44 - w, 6, 38 + w, 22, C_SUMI, C_WASHI);
    ui_rect(SCR_W - 38 - w, 14, 14, 5, C_WASHI); ui_rect(SCR_W - 38 - w, 14, 4, 5, RGB(214,150,70)); ui_text(SCR_W - 14 - w, 9, b, C_MUSTARD);
    snprintf(b, sizeof b, "-%dm", lv.is_boss ? LAYER_OF(run.floor) * 10 + 10 : LAYER_OF(run.floor) * 10 + FLOOR_IN(run.floor) * 3 - 1 + (LAYER_OF(run.floor) > 0)); ui_text(SCR_W - 10 - ui_text_w(b), 31, b, C_WASHI);
    float u = run.oil / run.oil_max;                                        /* lamp */
    ui_frame(6, SCR_H - 24, 124, 18, C_SUMI, C_WASHI); ui_rect(50, SCR_H - 19, 76 * u, 8, u < 0.2f ? C_TOMATO : C_MUSTARD);
    ui_text(11, SCR_H - 23, "lamp", C_WASHI);
    ui_text(138, SCR_H - 23, "L", pl.bark_cd > 0 ? C_GREY : C_WASHI); ui_text(152, SCR_H - 23, "△", pl.sniff_cd > 0 ? C_GREY : C_WASHI);
    if (mo.state != M_GONE) { ui_frame(140, 8, 200, 12, C_SUMI, C_WASHI); ui_rect(142, 10, 196 * mo.hp / (float)MOMO_HP, 8, C_TOMATO); ui_text_c(240, 22, "MOMO", C_WASHI); }
    if (fo.state != F_GONE) { ui_frame(140, 8, 200, 12, C_SUMI, C_WASHI); ui_rect(142, 10, 196 * fo.hp / (float)FOREMAN_HP, 8, C_TOMATO); ui_text_c(240, 22, "THE FOREMAN", C_WASHI); }
    if (ci.state != C_GONE) { ui_frame(140, 8, 200, 12, C_SUMI, C_WASHI); ui_rect(142, 10, 196 * ci.hp / (float)CHIEF_HP, 8, C_TOMATO); ui_text_c(240, 22, "THE CHIEF INSPECTOR", C_WASHI); }
    if (ata.state != A_GONE) { ui_frame(140, 8, 200, 12, C_SUMI, C_WASHI); ui_rect(142, 10, 196 * ata.hp / (float)ATAMAN_HP, 8, C_TOMATO); ui_text_c(240, 22, "THE ICE ATAMAN", C_WASHI); }
    if (cm.state != K_GONE) { int lit = 0; for (int i = 0; i < 4; i++) lit += lv.crate_hp[lan_pos[i][1]][lan_pos[i][0]] != 0;
        ui_frame(140, 8, 200, 12, C_SUMI, C_WASHI); ui_rect(142, 10, 196 * cm.hp / (float)CHAIR_HP, 8, cm.state == K_DAZED ? C_MUSTARD : C_TOMATO); ui_text_c(240, 22, "THE CHAIRMAN", C_WASHI);
        for (int i = 0; i < 4; i++) ui_frame(346 + i * 12, 9, 10, 10, i < lit ? C_MUSTARD : C_SUMI, C_WASHI); }                    /* lanterns awake */
    if (run.night) { char tb[32]; snprintf(tb, sizeof tb, "night shift %d:%02d", (int)run.time / 60, (int)run.time % 60); ui_text_s(8, 31, tb, C_MUSTARD, 1); }
    if (prompt) { int pw = ui_text_w(prompt); ui_rect(240 - pw / 2 - 8, SCR_H - 50, pw + 16, 22, C_TOMATO); ui_text_c(240, SCR_H - 47, prompt, C_WASHI); }
    if (msg_t > 0) { int mw = ui_text_w(msg); ui_rect(240 - mw / 2 - 8, 44, mw + 16, 22, C_SUMI); ui_text_c(240, 47, msg, C_WASHI); }
    if (blk_t > 0) { float u = 3.6f - blk_t, pop = u < 0.12f ? u / 0.12f : 1, sx, sy;      /* the popup, and a ? over her head */
        int bw = (int)(380 * (0.85f + 0.15f * pop)), bx = 240 - bw / 2, by = 40;
        ui_frame(bx, by, bw, 56, C_SUMI, C_MUSTARD); ui_frame(bx + 3, by + 3, bw - 6, 50, C_SUMI, C_MUSTARD);
        ui_text_c(240, by + 9, "Someone who smells familiar is in a smoke room", C_WASHI);
        ui_text_c(240, by + 29, "on this floor. Find her before you go deeper.", C_MUSTARD);
        if (world_to_screen(pl.x, 1.45f, pl.z, &sx, &sy)) { float b = sinf(u * 9) * 3 - (u < 0.15f ? (0.15f - u) * 60 : 0); sy += b;
            ui_rect(sx - 9, sy - 11, 18, 22, C_SUMI); ui_rect(sx - 7, sy - 9, 14, 18, C_MUSTARD); ui_text_c(sx, sy - 9, "?", C_SUMI); } }
    if (pl.sniff_t > 0 && lv.has_hatch) {                                   /* sniffing points the way to the hatch (or to Anna, until she's found) */
        float gx = anna_lock() ? lv.bench_x + 0.9f : lv.hatch_x, gz = anna_lock() ? lv.bench_z : lv.hatch_z;
        float a = atan2f(gz - pl.z, gx - pl.x), cx = 240 + cosf(a) * 60, cy = 136 + sinf(a) * 44;
        ui_rect(cx - 4, cy - 4, 8, 8, C_MUSTARD); ui_rect(cx + cosf(a) * 8 - 2, cy + sinf(a) * 8 - 2, 4, 4, C_MUSTARD);
    }
    if ((in.held & B_L) && (in.held & B_R)) {                               /* map */
        float s = 6, ox = 240 - LW * s / 2, oy = 136 - LH * s / 2;
        ui_frame(ox - 4, oy - 4, LW * s + 8, LH * s + 8, C_SUMI, C_WASHI);
        for (int z = 0; z < LH; z++) for (int x = 0; x < LW; x++) { if (!lv.seen[z][x]) continue; int t = lv.t[z][x];
            ui_rect(ox + x * s, oy + z * s, s, s, t == TL_SOIL ? RGB(110,78,56) : t == TL_ROCK ? RGB(84,82,90) : RGB(214,204,186)); }
        if (lv.has_hatch && lv.seen[(int)lv.hatch_z][(int)lv.hatch_x]) ui_rect(ox + (int)lv.hatch_x * s, oy + (int)lv.hatch_z * s, s, s, C_MUSTARD);
        ui_rect(ox + pl.x * s - 2, oy + pl.z * s - 2, 5, 5, C_TOMATO);
    }
}
/* The slide down the drain: the camera chases Toffee down a long rusty pipe; she rides up the walls like a water slide.
   slide_t in seconds: 0-4 sliding (faster and faster), 4-4.4 the light at the end, 4.25 splash, then the pocket-item choice. */
static unsigned sh(int a, int b) { unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
/* The handcar into the Metro: Toffee pumps a little rail cart down a square brick tunnel, lamps going by overhead,
   until the station lights come up. Same timing as the drain slide. */
static void ride_draw(void) {
    float t = slide_t > 4.4f ? 4.4f : slide_t, dist = t * 5.0f + t * t * 1.6f, seg = 2.0f, W = 1.7f, H = 2.5f;
    float pump = sinf(t * 7.85f), bob = fabsf(sinf(dist * 1.57f)) * 0.03f;
    float eye[3] = { 0.9f + shake_x() * 0.01f, 1.75f + bob, 4.0f }, at[3] = { -0.1f, 0.7f, -5 };
    r_begin(RGB(7,6,8)); r_fog(6, 24, RGB(7,6,8)); d_cam_set(60, eye, at);
    lights_reset(0.10f, 0.09f, 0.10f);
    light_add(0, 1.3f, 0.4f, 6.0f, 1.25f, 1.0f, 0.68f);
    float off = fmodf(dist, seg); int base = (int)(dist / seg);
    for (int k = -3; k < 13; k++) { int id = base + k; if (id % 4 == 0) { float z = 5.0f + off - k * seg - seg * 0.5f; if (z < 3 && z > -14) light_add(0, H - 0.4f, z, 5.0f, 0.95f, 0.7f, 0.36f); } }
    if (t > 3.2f) light_add(0, 1.2f, -10, 14, 0.9f * (t - 3.2f), 0.8f * (t - 3.2f), 0.55f * (t - 3.2f));
    d_blend(0);
    for (int k = -3; k < 13; k++) { int id = base + k; float z0 = 5.0f + off - k * seg, z1 = z0 - seg; unsigned h = sh(id, 7);
        float fl_[4][3] = { { -W, 0, z0 }, { W, 0, z0 }, { W, 0, z1 }, { -W, 0, z1 } }, ce[4][3] = { { -W, H, z1 }, { W, H, z1 }, { W, H, z0 }, { -W, H, z0 } };
        float wl[4][3] = { { -W, 0, z1 }, { -W, H, z1 }, { -W, H, z0 }, { -W, 0, z0 } }, wr[4][3] = { { W, 0, z0 }, { W, H, z0 }, { W, H, z1 }, { W, 0, z1 } };
        d_tex(T_FLOOR); d_quad(fl_, RGB(70,64,62), 1.0f, 0, 0, 1, 1);
        d_tex(T_BRICK); d_quad(ce, RGB(96,60,52), 0.55f, 0, 0, 2, 1);
        d_quad(wl, h % 3 ? RGB(150,82,62) : RGB(132,74,60), 0.8f, 0, 0, 1, 1); d_quad(wr, h % 5 ? RGB(150,82,62) : RGB(120,84,70), 0.8f, 0, 0, 1, 1);
        d_tex(-1); d_pivot(0, 0, (z0 + z1) * 0.5f, 0, 1);
        d_box(0, 0.03f, 0.5f, 1.5f, 0.06f, 0.22f, RGB(84,60,44)); d_box(0, 0.03f, -0.5f, 1.5f, 0.06f, 0.22f, RGB(84,60,44));       /* sleepers */
        d_box(-0.5f, 0.09f, 0, 0.07f, 0.07f, seg, RGB(150,150,160)); d_box(0.5f, 0.09f, 0, 0.07f, 0.07f, seg, RGB(150,150,160));     /* rails */
        if (id % 4 == 0) { d_box(0, H - 0.12f, 0, 0.1f, 0.24f, 0.1f, RGB(50,48,52)); d_box_glow(0, H - 0.32f, 0, 0.26f, 0.2f, 0.26f, RGB(255,214,140)); }
        if (id % 4 == 2) d_box(-W + 0.06f, 1.5f, 0, 0.1f, 0.12f, seg, RGB(60,58,64));                                               /* a cable run */
    }
    d_tex(-1); d_pivot(0, bob, 0, 0, 1);                                    /* the cart */
    d_box(0, 0.36f, 0, 1.2f, 0.1f, 1.7f, RGB(120,84,54)); d_box(0, 0.28f, 0, 1.0f, 0.08f, 1.5f, RGB(60,56,62));
    for (int i = 0; i < 4; i++) d_box((i & 1) ? 0.5f : -0.5f, 0.2f, (i & 2) ? 0.55f : -0.55f, 0.1f, 0.3f, 0.3f, RGB(48,46,52));
    d_box(0, 0.75f, -0.1f, 0.12f, 0.7f, 0.12f, RGB(170,50,44));             /* pump post and the see-saw handle */
    d_box(0, 1.1f + pump * 0.16f, 0.35f, 0.5f, 0.07f, 0.07f, RGB(60,56,62)); d_box(0, 1.1f - pump * 0.16f, -0.55f, 0.5f, 0.07f, 0.07f, RGB(60,56,62));
    d_box(0, 1.1f, -0.1f, 0.07f, 0.07f + fabsf(pump) * 0.05f, 0.95f, RGB(60,56,62));
    d_box_glow(0, 0.6f, -0.86f, 0.2f, 0.2f, 0.06f, RGB(255,230,170));        /* headlamp */
    m_toffee(0, 0.41f + bob + (pump > 0 ? pump * 0.12f : 0), 0.5f, -1.5708f, t * 20, 0);
    d_pivot(0, 0.41f + bob + (pump > 0 ? pump * 0.12f : 0), 0.5f, -1.5708f, 0.78f); d_box_glow(0.62f, 0.86f, 0.24f, 0.10f, 0.12f, 0.10f, RGB(255,214,120));
    d_tex(T_DOT); d_blend(2);
    d_billboard(0, 0.7f, -1.3f, 1.6f, RGBA(255,220,150,80));
    for (int k = -3; k < 13; k++) { int id = base + k; if (id % 4 == 0) d_billboard(0, H - 0.35f, 5.0f + off - k * seg - seg * 0.5f, 1.3f, RGBA(255,200,120,70)); }
    for (int i = 0; i < 4; i++) d_billboard(((i & 1) ? 0.5f : -0.5f) + sinf(t * 40 + i) * 0.05f, 0.12f, 0.9f + (i >> 1) * 0.3f, 0.12f + 0.08f * sinf(t * 50 + i * 2), RGBA(255,200,110,160));   /* sparks off the wheels */
    if (t > 3.2f) { float g = (t - 3.2f) / 1.2f; d_billboard(0, 1.2f, -16 + g * 9, g * 15, RGBA(255,226,170,(int)(g * 220))); }
    d_blend(0); d_tex(-1); d_flush();
    r_2d();
    if (slide_t < 0.2f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)((1 - slide_t / 0.2f) * 255)));
    if (slide_t > 0.5f && slide_t < 2.4f) ui_text_c(240, 28, "Clack-clack. Clack-clack.", C_WASHI);
    if (slide_t > 4.1f) { float g = (slide_t - 4.1f) / 0.3f; if (g > 1) g = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,236,196,(int)(g * 255))); }
    if (slide_t > 4.5f) { float g = (slide_t - 4.5f) / 0.4f; if (g > 1) g = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(g * 255))); if (g >= 1) ui_text_c(240, 126, "Next stop: the Metro.", C_WASHI); }
}
/* The dive under the ice: Toffee sinks through black water, the bubbles thin out, the snow that came down with her turns to
   petals, and the light under her goes from blue to apricot. Same timing as the other rides. */
static void dive_draw(void) {
    float t = slide_t > 4.4f ? 4.4f : slide_t, g = t / 4.4f, sink = t * 1.2f;
    unsigned bg = RGB((int)(6 + 70 * g * g), (int)(14 + 40 * g * g), (int)(34 + 10 * g));
    float eye[3] = { 0.4f + shake_x() * 0.01f, 0.6f, 4.6f }, at[3] = { 0, 0.1f - g * 0.3f, 0 };
    r_begin(bg); r_fog(4, 16, bg); d_cam_set(52, eye, at);
    lights_reset(0.16f + 0.3f * g, 0.22f + 0.16f * g, 0.36f);
    light_add(0, 1.0f, 0.8f, 5.0f, 1.2f, 1.0f, 0.7f);
    light_add(0, -3.0f, 0, 7.0f, 1.3f * g, 0.8f * g, 0.5f * g);              /* the garden, coming up from below */
    d_blend(0); d_tex(-1);
    m_toffee(sinf(t * 1.3f) * 0.3f, 0.2f + sinf(t * 2.1f) * 0.1f, 0, -1.2f + t * 0.5f, t * (4 + 6 * (1 - g)), 0);   /* paddling, slower and slower */
    d_pivot(sinf(t * 1.3f) * 0.3f, 0.2f + sinf(t * 2.1f) * 0.1f, 0, -1.2f + t * 0.5f, 0.78f); d_box_glow(0.62f, 0.86f, 0.24f, 0.10f, 0.12f, 0.10f, RGB(255,214,120));
    d_tex(T_DOT); d_blend(2);
    d_billboard(sinf(t * 1.3f) * 0.3f, 0.7f, 0.3f, 1.4f, RGBA(255,200,110,80));
    d_billboard(0, -3.4f, -1.0f, 3 + g * 9, RGBA(255,170,120,(int)(g * g * 200)));
    for (int i = 0; i < 26; i++) { float u = fmodf(sink * (0.5f + (sh(i, 1) % 100) / 140.0f) + (sh(i, 2) % 100) / 100.0f, 1.0f);       /* bubbles go up; later, petals come up to meet her */
        float x = ((sh(i, 3) % 200) - 100) / 28.0f, z = ((sh(i, 4) % 200) - 120) / 40.0f, y = -3.0f + u * 6.5f;
        int petal = (sh(i, 5) % 100) / 100.0f < (g - 0.35f) * 2;
        if (petal) d_billboard(x + sinf(t * 2 + i) * 0.3f, y, z, 0.14f, (i & 1) ? RGBA(250,190,180,220) : RGBA(250,214,150,220));
        else d_billboard(x + sinf(t * 5 + i) * 0.06f, y, z, 0.05f + (sh(i, 6) % 6) / 100.0f, RGBA(170,210,236,(int)(150 * (1 - g)))); }
    d_blend(0); d_tex(-1); d_flush();
    r_2d();
    if (slide_t < 0.2f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)((1 - slide_t / 0.2f) * 255)));
    if (slide_t > 0.5f && slide_t < 1.8f) ui_text_c(240, 28, "Blub.", C_WASHI);
    if (slide_t > 2.6f && slide_t < 3.9f) ui_text_c(240, 28, "…petals?", C_WASHI);
    if (slide_t > 4.1f) { float f = (slide_t - 4.1f) / 0.3f; if (f > 1) f = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(255,214,180,(int)(f * 255))); }
    if (slide_t > 4.5f) { float f = (slide_t - 4.5f) / 0.4f; if (f > 1) f = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(f * 255))); if (f >= 1) ui_text_c(240, 126, "Warm.", C_WASHI); }
}
static void slide_draw(void) {
    if (slide_kind == 2) { ride_draw(); return; }
    if (slide_kind == 4) { dive_draw(); return; }
    float t = slide_t > 4.4f ? 4.4f : slide_t, dist = t * 8.0f + t * t * 2.2f, R = 1.5f, seg = 1.6f;
    float a = sinf(t * 2.3f) * 1.05f + sinf(t * 5.1f) * 0.22f;              /* where on the pipe wall she is riding */
    float tx = sinf(a) * (R - 0.42f), ty = -cosf(a) * (R - 0.42f);
    float eye[3] = { tx * 0.5f + shake_x() * 0.01f, ty * 0.35f + 0.3f + sinf(t * 31) * 0.015f, 3.3f }, at[3] = { tx * 0.7f, ty * 0.6f, -6 };
    int icy = slide_kind == 3; unsigned dark = icy ? RGB(8,14,24) : RGB(3,6,7);
    r_begin(dark); r_fog(5, 21, dark); d_cam_set(64, eye, at);
    if (icy) lights_reset(0.2f, 0.26f, 0.36f); else lights_reset(0.09f, 0.14f, 0.14f);
    light_add(tx, ty + 0.5f, 0.6f, 7.0f, 1.25f, 1.0f, 0.68f);
    if (t > 3.3f) light_add(0, 0, -9, 12, 0.5f * (t - 3.3f), 0.9f * (t - 3.3f), 0.85f * (t - 3.3f));
    d_blend(0); d_tex(icy ? T_TILE : T_RUST);
    float off = fmodf(dist, seg); int base = (int)(dist / seg);
    for (int k = -2; k < 15; k++) { int id = base + k; float z0 = 5.0f + off - k * seg, z1 = z0 - seg, r = id % 4 == 0 ? R - 0.07f : R;   /* every fourth ring is a joint */
        for (int j = 0; j < 10; j++) { float a0 = j * 0.62832f, a1 = a0 + 0.62832f, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
            float q[4][3] = { { c0 * r, s0 * r, z0 }, { c1 * r, s1 * r, z0 }, { c1 * r, s1 * r, z1 }, { c0 * r, s0 * r, z1 } }; unsigned h = sh(id, j);
            unsigned col = id % 4 == 0 ? RGB(84,60,50) : h % 5 == 0 ? RGB(96,128,116) : h % 3 == 0 ? RGB(176,104,70) : RGB(150,92,70);
            if (j == 6 || j == 7 || j == 8) col = h % 2 ? RGB(92,128,132) : RGB(76,112,120);                   /* the wet bottom of the pipe */
            if (icy) col = (j == 6 || j == 7 || j == 8) ? (h % 2 ? RGB(190,224,246) : RGB(170,210,240)) : id % 4 == 0 ? RGB(110,150,200) : h % 3 == 0 ? RGB(150,190,226) : RGB(128,172,216);   /* a chute of blue ice */
            d_quad(q, col, 0.62f + 0.3f * fabsf(c0), 0, 0, 1, 1); } }
    d_tex(-1);
    m_toffee(tx, ty - 0.12f, 0, -1.5708f + sinf(t * 2.3f + 1.2f) * 0.35f, t * 34, 0);
    d_pivot(tx, ty - 0.12f, 0, -1.5708f, 0.78f); d_box_glow(0.62f, 0.86f, 0.24f, 0.10f, 0.12f, 0.10f, RGB(255,214,120));
    d_tex(T_DOT); d_blend(2);
    d_billboard(tx, ty + 0.45f, -0.5f, 1.3f, RGBA(255,190,90,90));
    for (int i = 0; i < 14; i++) { float u = fmodf(t * (1.3f + (sh(i, 1) % 100) / 80.0f) + (sh(i, 2) % 100) / 100.0f, 1.0f), da = (sh(i, 3) % 628) / 100.0f, dr = 0.3f + (sh(i, 4) % 100) / 110.0f;   /* drips flying past */
        d_billboard(cosf(da) * dr, sinf(da) * dr, -16 + u * 19, 0.07f, RGBA(170,210,220,150)); }
    for (int i = 0; i < 5; i++) d_billboard(tx + sinf(t * 23 + i) * 0.2f, ty - 0.2f + fabsf(sinf(t * 17 + i * 2)) * 0.25f, 0.5f + i * 0.22f, 0.22f, RGBA(190,225,230,110));   /* her wake */
    if (t > 3.2f) { float g = (t - 3.2f) / 1.2f; d_billboard(0, 0, -15 + g * 9, g * 16, RGBA(150,225,210,(int)(g * 220))); }
    d_blend(0); d_tex(-1); d_flush();
    r_2d();
    if (slide_t < 0.2f) ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)((1 - slide_t / 0.2f) * 255)));
    if (slide_t > 0.6f && slide_t < 2.0f) ui_text_c(240, 28, icy ? "Wheeeeeeee!" : "Awoooooooo!", C_WASHI);
    if (slide_t > 4.1f) { float g = (slide_t - 4.1f) / 0.3f; if (g > 1) g = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(200,236,228,(int)(g * 255))); }
    if (slide_t > 4.5f) { float g = (slide_t - 4.5f) / 0.4f; if (g > 1) g = 1; ui_rect(0, 0, SCR_W, SCR_H, RGBA(8,7,11,(int)(g * 255))); if (g >= 1) ui_text_c(240, 126, icy ? "FLUMP." : "SPLASH.", C_WASHI); }
}
void run_draw(void) {
    if (slide_t > 0) { slide_draw(); return; }
    int pipes = LAYER_OF(run.floor) == LAYER_PIPES, metro = LAYER_OF(run.floor) == LAYER_METRO, ice = LAYER_OF(run.floor) == LAYER_ICE, garden = LAYER_OF(run.floor) == LAYER_GARDEN;
    float fl = 1.0f + sinf(g_time * 13) * 0.02f + sinf(g_time * 7.3f) * 0.02f;
    float target = 6.8f * (run.oil > 50 ? 1.0f : 0.42f + 0.58f * run.oil / 50.0f); if (dead_t > 0) target *= 1 - dead_t / 1.6f; if (target < 0) target = 0;
    lamp_r += (target - lamp_r) * 0.1f;
    float cz = cs_t > 0 ? ease(cs_t / 1.2f) : 0;                         /* the reunion pulls the camera in low and close */
    float eye[3] = { cam_x + kick_x + shake_x() * 0.025f, 10.2f - cz * 7.0f, cam_z + kick_z + 4.7f - cz * 1.4f + shake_y() * 0.025f }, at[3] = { cam_x + kick_x, cz * 0.9f, cam_z + kick_z - 0.3f };
    unsigned sky = garden ? (lv.is_boss ? RGB(6,8,14) : RGB(40,22,30)) : ice ? RGB(8,12,20) : pipes ? RGB(4,8,9) : metro ? RGB(10,8,7) : RGB(6,5,8);
    float fov = 43;
    if (bi_t > 0) { bi_camera(eye, at, &fov, &r_roll); if (bi_dark > 0.5f) sky = RGB(2,2,3); }   /* Momo's entrance has its own tilted camera */
    r_begin(sky);
    r_fog(bi_t > 0 ? 14 : 9, bi_t > 0 ? 30 : 22, sky);
    d_cam_set(fov, eye, at); r_roll = 0;
    if (garden && lv.is_boss) lights_reset(0.13f, 0.16f, 0.24f); else if (garden) lights_reset(0.40f, 0.31f, 0.30f); else if (ice) lights_reset(0.25f, 0.30f, 0.40f); else if (pipes) lights_reset(0.06f, 0.11f, 0.11f); else if (metro) lights_reset(0.19f, 0.17f, 0.15f); else lights_reset(0.07f, 0.07f, 0.11f);       /* the Pipes are colder and greener */
    { static const float tint[4][3] = { {1, 1, 1}, {1.05f, 0.78f, 0.95f}, {0.7f, 1.08f, 1.2f}, {1.1f, 1.02f, 0.6f} }; const float *tc = tint[sv.lamp_col & 3];      /* Anna's lantern colours */
      light_add(pl.x + cosf(pl.yaw) * 0.3f, 1.3f, pl.z + sinf(pl.yaw) * 0.3f, lamp_r * fl, (ice ? 1.0f : pipes ? 1.15f : metro ? 1.2f : 1.25f) * tc[0], (metro ? 1.08f : 1.0f) * tc[1], (ice ? 0.98f : pipes ? 0.76f : metro ? 0.86f : 0.68f) * tc[2]); }
    if (garden) { int n = 0;                                                /* the lanterns she has woken light the garden around them */
        for (int z = (int)cam_z - 7; z <= (int)cam_z + 5 && n < 4; z++) for (int x = (int)cam_x - 9; x <= (int)cam_x + 9 && n < 4; x++)
            if (x >= 0 && z >= 0 && x < LW && z < LH && lv.t[z][x] == TL_LANTERN && lv.crate_hp[z][x]) { light_add(x + 0.5f, 1.3f, z + 0.5f, 4.6f, 1.0f, 0.8f, 0.5f); n++; }
        if (lv.is_boss && cm.state != K_GONE) light_add(cm.x, 1.0f, cm.z, 4.0f, 0.2f, 0.5f, 0.9f);
        if (lv.is_boss && cm.state == K_GONE && sv.chair_dead) light_add(lv.cage_x, 0.8f, lv.cage_z + 1.0f, 7.0f, 1.2f, 0.7f, 0.3f); }
    if (lv.has_bench && garden) light_add(lv.bench_x + 1.0f, 1.4f, lv.bench_z + 0.4f, 4.6f, 0.9f, 0.75f, 0.5f);
    else if (lv.has_bench && pipes) light_add(lv.bench_x, 1.3f, lv.bench_z + 0.7f, 4.4f, 0.45f, 0.95f, 0.6f);
    else if (lv.has_bench && metro) light_add(lv.bench_x, 1.4f, lv.bench_z + 0.5f, 4.6f, 0.95f, 0.8f, 0.5f);
    else if (lv.has_bench) light_add(lv.bench_x - 0.5f, 1.2f, lv.bench_z + 0.3f, 4.2f, 0.9f, 0.6f, 0.3f);
    if (lv.is_boss && garden) light_add(15.5f, 3.0f, 10.5f, 13.0f, 0.26f, 0.3f, 0.4f);
    else if (lv.is_boss && ice) light_add(15.5f, 3.0f, 10.5f, 13.0f, 0.36f, 0.48f, 0.62f);
    else if (lv.is_boss && metro) { light_add(15.5f, 3.0f, 10.5f, 13.0f, 0.6f, 0.5f, 0.36f); light_add(15.5f, 1.5f, 4.5f, 4.0f, 0.3f, 0.6f, 0.7f); }
    else if (lv.is_boss && pipes) { light_add(15.5f, 3.0f, 10.5f, 13.0f, 0.36f, 0.5f, 0.48f); light_add(lv.cage_x, 1.0f, lv.cage_z + 0.8f, 3.4f, 0.7f, 0.2f, 0.12f); }
    else if (lv.is_boss) { light_add(15.5f, 3.0f, 10.5f, 13.0f, 0.5f, 0.42f, 0.36f); light_add(lv.cage_x, 1.0f, lv.cage_z + 0.6f, 3.0f, 0.5f, 0.5f, 0.2f); }
    if (lv.has_hatch) light_add(lv.hatch_x, 0.6f, lv.hatch_z, 2.0f, 0.5f, 0.38f, 0.1f);
    if (bi_t > 0) { if (bi_who == 0 && bi_t < BI_DROP) light_add(lv.cage_x + 0.3f, 1.2f, lv.cage_z + 1.0f, 4.0f, 0.95f, 0.95f, 1.1f);            /* a cold light on the cage */
        else { static const float lc[5][3] = { {0.8f,0.72f,0.62f}, {0.85f,0.72f,0.55f}, {0.7f,0.62f,0.5f}, {0.5f,0.66f,0.86f}, {0.28f,0.34f,0.55f} }; light_add(BI_MX + 1.2f, 3.2f, BI_MZ + 2.8f, 10.0f, lc[bi_who][0], lc[bi_who][1], lc[bi_who][2]); }                                             /* a warm one where he lands */
        d_light_k = 1 - 0.82f * bi_dark; }                                                                                       /* the room goes dark; he doesn't (below) */
    for (int i = 0; i < lv.ntrack; i++) { Track *t = &lv.track[i]; if (t->on && fabsf(t->pos - cam_x) < 9 && fabsf(t->z - cam_z) < 8) light_add(t->pos, 1.0f, t->z, 4.5f, 0.3f, 0.9f, 0.85f); }
    if (bi_t > 0) level_draw(15.5f, 10.0f); else level_draw(cam_x, cam_z);   /* the entrance looks at the far end of the room */
    for (int i = 0; i < lv.npk; i++) { Pickup *p = &lv.pk[i]; if (!p->alive || level_solid((int)p->x, (int)p->z)) continue;
        float y = 0.22f + sinf(g_time * 3 + p->bob) * 0.05f; d_pivot(p->x, y, p->z, g_time * 1.5f + p->bob, 1);
        if (p->type == PK_CIG) { d_box(0, 0, 0, 0.34f, 0.07f, 0.07f, C_WASHI); d_box(-0.13f, 0, 0, 0.09f, 0.075f, 0.075f, RGB(214,150,70)); if (p->value > 1) d_box(0.02f, 0.09f, 0.04f, 0.34f, 0.07f, 0.07f, C_WASHI); }
        else if (p->type == PK_BONE) { d_box(0, 0, 0, 0.36f, 0.08f, 0.08f, C_WASHI); d_box(0.19f, 0, 0, 0.08f, 0.1f, 0.2f, C_WASHI); d_box(-0.19f, 0, 0, 0.08f, 0.1f, 0.2f, C_WASHI); }
        else if (p->type == PK_OIL) { d_box(0, 0.05f, 0, 0.24f, 0.3f, 0.18f, RGB(60,110,104)); d_box(0.06f, 0.24f, 0, 0.07f, 0.08f, 0.07f, RGB(150,150,156)); }
    }
    for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; if (r->alive) m_rat(r->x, r->z, r->yaw, r->walk, r->type, r->flash > 0, r->stun > 0, r->carry > 0, r->wind); }
    for (int k = 0; k < 12; k++) { Jar *j = &lv.jar[k]; if (!j->alive) continue; float u = j->t / j->dur;
        d_pivot(j->x + (j->tx - j->x) * u, 0.5f + sinf(u * 3.14159f) * 2.2f, j->z + (j->tz - j->z) * u, u * 9, 1);
        if (j->kind == 1) { d_box(0, 0, 0, 0.3f, 0.02f, 0.4f, C_WASHI); d_box_glow(0.05f, 0.012f, 0.08f, 0.14f, 0.01f, 0.1f, C_TOMATO); }                      /* a form, stamped */
        else if (j->kind == 2) { d_box_glow(0, 0, 0, 0.3f, 0.3f, 0.3f, RGB(90,170,230)); d_box_glow(0, 0, 0, 0.16f, 0.4f, 0.16f, RGB(200,236,250)); }           /* cold fire */
        else { d_box(0, 0, 0, 0.2f, 0.26f, 0.2f, RGB(190,50,70)); d_box(0, 0.15f, 0, 0.22f, 0.05f, 0.22f, RGB(200,190,150)); } }
    if (lv.has_bench && garden) m_anna(lv.bench_x + 0.9f, lv.bench_z, cs_t > 0 ? cs_ayaw : 0, cs_t > 0 ? cs_pose : 1);
    else if (lv.has_bench && ice) m_sammy(lv.bench_x + 0.9f, lv.bench_z, 1.5708f, 1);
    else if (lv.has_bench && metro) m_mercedes(lv.bench_x + 0.9f, lv.bench_z, 1.5708f, 1);
    else if (lv.has_bench && pipes) m_greg(lv.bench_x + 0.45f, lv.bench_z + 0.05f, 1.5708f, 1, g_time);
    else if (lv.has_bench) m_lupe(lv.bench_x + 0.9f, lv.bench_z, 1.5708f, 1);
    if (bi_t <= 0 && fo.state != F_GONE) m_foreman(fo.x, 0, fo.z, fo.yaw, fo.state == F_DYING ? fo.t : g_time, fo.state == F_DYING ? 3 : fo.state == F_WIND ? 1 : fo.state == F_VALVE ? 2 : 0, fo.flash > 0);
    if (bi_t <= 0 && ata.state != A_GONE) { m_ataman(ata.x, ata.state == A_DYING ? -0.5f * (ata.t > 1.7f ? 1 : ata.t / 1.7f) : 0, ata.z, ata.yaw, g_time, ata.state == A_DYING ? 3 : (ata.state == A_AIM || ata.state == A_CHARGE) ? 1 : ata.state == A_DRILL ? 2 : 0, ata.flash > 0);
        if (ata.state == A_DIZZY) for (int i = 0; i < 3; i++) { float a = g_time * 6 + i * 2.094f; d_pivot(ata.x, 0, ata.z, 0, 1); d_box_glow(cosf(a) * 0.7f, 3.0f, sinf(a) * 0.7f, 0.16f, 0.16f, 0.16f, C_MUSTARD); } }
    if (bi_t <= 0 && cm.state != K_GONE) m_stoker(cm.x, cm.state == K_DYING ? fabsf(sinf(cm.t * 9)) * 0.4f : 0, cm.z, cm.yaw, g_time, cm.state == K_SPIT ? 1 : cm.state == K_SWEEP ? 2 : (cm.state == K_DAZED || cm.state == K_DYING) ? 3 : 0, cm.flash > 0, !(cm.state == K_DYING && cm.t > 1.2f));
    if (bi_t <= 0 && ci.state != C_GONE) m_chief(ci.x, 0, ci.z, ci.yaw, ci.state == C_DYING ? ci.t : g_time, ci.state == C_DYING ? 3 : ci.state == C_STAMP_WIND ? 1 : ci.state == C_PUNCH_WIND ? 2 : 0, ci.flash > 0);
    if (bi_t > 0 && bi_who) bi_draw_boss();
    else if (bi_t > 0) { bi_draw_chispa();
        if (bi_t >= BI_DROP) { int hs = bi_t >= BI_HISS && bi_t < BI_GO + 0.3f; float j = hs ? sinf(bi_st * 70) * 0.02f : 0; d_light_k = 1 + 0.35f * bi_dark;
            m_momo(mo.x + j, mo.y, mo.z - j, mo.yaw, bi_st, bi_t < BI_LAND ? 1 : hs ? 4 : 0, 0); d_light_k = 1 - 0.82f * bi_dark; } }
    else if (lv.is_boss) { if (mo.state != M_GONE) m_momo(mo.x, mo.y, mo.z, mo.yaw, mo.state == M_DYING ? mo.t : g_time, mo.state == M_DYING ? 3 : (mo.state == M_SWIPE_WIND || mo.state == M_LEAP_WIND) ? 1 : 0, mo.flash > 0);
        if (chispa.here) m_chispa(chispa.x, chispa.z, chispa.free ? chispa.yaw : 1.57f, chispa.free ? chispa.walk : g_time * 9); }
    if (dead_t <= 0 || ((int)(dead_t * 12) & 1)) if (!(pl.inv > 0 && ((int)(pl.inv * 16) & 1)))
        m_toffee(pl.x, cs_ty, pl.z, pl.dash_kind == 2 && pl.dash_t > 0 ? pl.yaw + pl.dash_t * 25 : pl.yaw, blk_t > 0 ? blk_t * 38 : pl.walk, blk_t > 0 ? 3 : pl.bite_show > 0 ? 1 : 0);
    d_pivot(pl.x, cs_ty, pl.z, pl.yaw, 0.78f); d_box_glow(0.62f, 0.86f, 0.24f, 0.10f, 0.12f, 0.10f, RGB(255,214,120)); d_box(0.62f, 0.98f, 0.24f, 0.05f, 0.1f, 0.05f, RGB(60,56,60));   /* the lamp on her collar */
    fx_draw_solid();
    d_tex(-1); d_blend(1);
    if (bi_t > 0) { if (bi_who) bi_draw_boss_blend(); else bi_draw_blend(); }
    for (int k = 0; k < 12; k++) { Jar *j = &lv.jar[k]; if (!j->alive) continue;       /* where a jar is about to land */
        float s = 0.3f + 0.4f * j->t / j->dur, q[4][3] = { { j->tx - s, 0.03f, j->tz - s }, { j->tx + s, 0.03f, j->tz - s }, { j->tx + s, 0.03f, j->tz + s }, { j->tx - s, 0.03f, j->tz + s } }; d_quad_raw(q, RGBA(220,60,50,120)); }
    if (mo.state == M_LEAP_WIND || mo.state == M_AIR) { float s = 2.0f, q[4][3] = { { mo.tx - s, 0.03f, mo.tz - s }, { mo.tx + s, 0.03f, mo.tz - s }, { mo.tx + s, 0.03f, mo.tz + s }, { mo.tx - s, 0.03f, mo.tz + s } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    if (mo.state == M_SWIPE_WIND) { float cx = mo.x + cosf(mo.yaw) * 1.5f, cz = mo.z + sinf(mo.yaw) * 1.5f, s = 1.5f, q[4][3] = { { cx - s, 0.03f, cz - s }, { cx + s, 0.03f, cz - s }, { cx + s, 0.03f, cz + s }, { cx - s, 0.03f, cz + s } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; if (!r->alive || (r->type != RAT_PLUMBER && r->type != RAT_STOKER) || r->wind <= 0) continue;    /* where a wrench (or a shovel of coals) is about to land */
        float cx = r->x + cosf(r->yaw) * 0.9f, cz = r->z + sinf(r->yaw) * 0.9f, s = 0.5f + r->wind * 0.8f, q[4][3] = { { cx - s, 0.03f, cz - s }, { cx + s, 0.03f, cz - s }, { cx + s, 0.03f, cz + s }, { cx - s, 0.03f, cz + s } }; d_quad_raw(q, RGBA(220,60,50,100)); }
    if (fo.state == F_WIND) { float cx = fo.x + cosf(fo.yaw) * 1.6f, cz = fo.z + sinf(fo.yaw) * 1.6f, s = 1.8f, q[4][3] = { { cx - s, 0.03f, cz - s }, { cx + s, 0.03f, cz - s }, { cx + s, 0.03f, cz + s }, { cx - s, 0.03f, cz + s } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    for (int i = 0; i < lv.ntrack; i++) { Track *t = &lv.track[i]; if (fabsf(t->z - cam_z) > 8) continue;      /* the ghost trolley, and the rails humming before it comes */
        if (t->on) m_tram(t->pos, t->z, 1.0f);
        else if (t->t > t->period - 1.4f) { float g = (t->t - (t->period - 1.4f)) / 1.4f, x0 = t->x0 > cam_x - 9 ? t->x0 : cam_x - 9, x1 = t->x1 < cam_x + 9 ? t->x1 : cam_x + 9;
            if (x1 > x0 && ((int)(g_time * 8) & 1)) { float q[4][3] = { { x0, 0.04f, t->z - 0.5f }, { x1, 0.04f, t->z - 0.5f }, { x1, 0.04f, t->z + 0.5f }, { x0, 0.04f, t->z + 0.5f } }; d_quad_raw(q, RGBA(120,230,215,(int)(50 + g * 70))); } } }
    if (ice) for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i]; if (v->burst > 0.75f || (v->burst <= 0 && v->t > v->period - 0.75f)) {     /* the shadow of an icicle coming down */
        float g = v->burst > 0 ? 1 : (v->t - (v->period - 0.75f)) / 0.75f, sz = 0.3f + 0.45f * g, q[4][3] = { { v->x - sz, 0.03f, v->z - sz }, { v->x + sz, 0.03f, v->z - sz }, { v->x + sz, 0.03f, v->z + sz }, { v->x - sz, 0.03f, v->z + sz } }; d_quad_raw(q, RGBA(220,60,50,(int)(60 + 80 * g))); } }
    for (int i = 0; i < lv.nrat; i++) { Rat *r = &lv.rat[i]; if (!r->alive || r->wind <= 0 || r->wind >= 2 || (r->type != RAT_FISHER && r->type != RAT_SLED)) continue;   /* the line a lunge or a sled will take */
        float len = r->type == RAT_SLED ? 5.0f : 2.4f, c = cosf(r->yaw), sn = sinf(r->yaw), w = 0.3f, q[4][3] = { { r->x - sn * w, 0.03f, r->z + c * w }, { r->x + c * len - sn * w, 0.03f, r->z + sn * len + c * w }, { r->x + c * len + sn * w, 0.03f, r->z + sn * len - c * w }, { r->x + sn * w, 0.03f, r->z - c * w } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    if (ata.state == A_AIM || ata.state == A_CHARGE) { float len = 9.0f, c = cosf(ata.yaw), sn = sinf(ata.yaw), w = 0.8f, q[4][3] = { { ata.x - sn * w, 0.03f, ata.z + c * w }, { ata.x + c * len - sn * w, 0.03f, ata.z + sn * len + c * w }, { ata.x + c * len + sn * w, 0.03f, ata.z + sn * len - c * w }, { ata.x + sn * w, 0.03f, ata.z - c * w } };
        d_quad_raw(q, RGBA(220,60,50,ata.state == A_AIM && ata.t < 0.5f ? 50 : 100)); }
    if (ci.wave_r > 0) for (int j = 0; j < 20; j++) { float a0 = j * 0.314159f, a1 = a0 + 0.314159f, r0 = ci.wave_r - 0.3f, r1 = ci.wave_r + 0.3f;   /* DENIED, spreading */
        float q[4][3] = { { ci.wave_x + cosf(a0) * r0, 0.05f, ci.wave_z + sinf(a0) * r0 }, { ci.wave_x + cosf(a1) * r0, 0.05f, ci.wave_z + sinf(a1) * r0 },
                          { ci.wave_x + cosf(a1) * r1, 0.05f, ci.wave_z + sinf(a1) * r1 }, { ci.wave_x + cosf(a0) * r1, 0.05f, ci.wave_z + sinf(a0) * r1 } }; d_quad_raw(q, RGBA(228,71,47,170)); }
    if (cm.state == K_SWEEP) for (int j = 0; j < 20; j++) { float a0 = j * 0.314159f, a1 = a0 + 0.314159f, r1 = 3.3f * (0.4f + 0.6f * cm.t / 0.7f);   /* how far the tail will reach */
        float q[4][3] = { { cm.x, 0.04f, cm.z }, { cm.x + cosf(a0) * r1, 0.04f, cm.z + sinf(a0) * r1 }, { cm.x + cosf(a1) * r1, 0.04f, cm.z + sinf(a1) * r1 }, { cm.x, 0.04f, cm.z } }; d_quad_raw(q, RGBA(220,60,50,80)); }
    if (ci.state == C_STAMP_WIND) { float s = 1.0f + ci.t * 1.4f, q[4][3] = { { ci.x - s, 0.03f, ci.z - s }, { ci.x + s, 0.03f, ci.z - s }, { ci.x + s, 0.03f, ci.z + s }, { ci.x - s, 0.03f, ci.z + s } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    if (ci.state == C_PUNCH_WIND) { float cx = ci.x + cosf(ci.yaw) * 1.5f, cz = ci.z + sinf(ci.yaw) * 1.5f, s = 1.2f, q[4][3] = { { cx - s, 0.03f, cz - s }, { cx + s, 0.03f, cz - s }, { cx + s, 0.03f, cz + s }, { cx - s, 0.03f, cz + s } }; d_quad_raw(q, RGBA(220,60,50,90)); }
    fx_draw_blend();
    d_tex(T_DOT); d_blend(2);
    if (bi_t > 0 && !bi_who) bi_draw_glow();
    for (int i = 0; i < lv.nvent; i++) { Vent *v = &lv.vent[i]; if (v->burst <= 0) continue;                  /* columns of steam */
        for (int k = 0; k < 3; k++) d_billboard(v->x + sinf(g_time * 9 + k + i) * 0.08f, 0.35f + k * 0.5f, v->z, 0.9f + k * 0.25f, RGBA(225,232,236,70)); }
    d_billboard(pl.x + cosf(pl.yaw) * 0.48f - sinf(pl.yaw) * 0.19f, 0.7f, pl.z + sinf(pl.yaw) * 0.48f + cosf(pl.yaw) * 0.19f, 1.1f, RGBA(255,190,90,90));
    if (pl.sniff_t > 0) for (int i = 0; i < lv.npk; i++) { Pickup *p = &lv.pk[i]; float dx = p->x - pl.x, dz = p->z - pl.z;
        if (p->alive && dx * dx + dz * dz < 64) d_billboard(p->x, 1.25f, p->z, 0.5f + 0.2f * sinf(g_time * 10 + p->bob), p->type == PK_LOST ? RGBA(255,120,90,255) : RGBA(255,220,120,220)); }
    for (int i = 0; i < lv.npk; i++) { Pickup *p = &lv.pk[i]; if (p->alive && p->type == PK_LOST && !level_solid((int)p->x, (int)p->z)) d_billboard(p->x, 0.4f, p->z, 1.4f, RGBA(255,200,110,120)); }
    d_blend(1); for (int i = 0; i < lv.npk; i++) { Pickup *p = &lv.pk[i]; if (p->alive && p->type == PK_LOST && !level_solid((int)p->x, (int)p->z)) d_thing_sprite(p->value, p->x, 0.62f + sinf(g_time * 3 + p->bob) * 0.07f, p->z, 1.0f, 0xffffffffu); }   /* the thing itself, bobbing */
    d_blend(0); d_flush(); d_light_k = 1;
    r_2d();
    if (pl.charge > 0.25f) { float sx, sy; if (world_to_screen(pl.x, 1.3f, pl.z, &sx, &sy)) { ui_rect(sx - 13, sy, 26, 5, C_SUMI); ui_rect(sx - 12, sy + 1, 24 * (pl.charge > 0.7f ? 1 : pl.charge / 0.7f), 3, pl.charge > 0.7f ? C_MUSTARD : C_WASHI); } }
    fx_draw_2d();
    d_blend(1);
    { float a = hurt_t > 0 ? hurt_t / 0.45f : 0; if (run.hp == 1 && dead_t <= 0) { float b = 0.25f + 0.15f * sinf(g_time * 5); if (b > a) a = b; }   /* red at the edges: just hit, or one bone left */
      if (a > 0) for (int k = 0; k < 3; k++) { int al = (int)(a * (k == 0 ? 95 : k == 1 ? 45 : 18)); unsigned c = RGBA(190,24,36,al); float o = k * 6, t = 6;
          ui_rect(0, o, SCR_W, t, c); ui_rect(0, SCR_H - o - t, SCR_W, t, c); ui_rect(o, o + t, t, SCR_H - 2 * (o + t), c); ui_rect(SCR_W - o - t, o + t, t, SCR_H - 2 * (o + t), c); } }
    if (cs_t > 0) reunion_draw_2d();
    if (bi_t > 0) bi_draw_2d();
    d_blend(0); if (cs_t <= 0 && bi_t <= 0) hud();
    if (found_card >= 0) thing_card(found_card, 1, found_t);
}
