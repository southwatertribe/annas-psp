/* Everything the launcher reads from and saves to the memory stick. */
#ifndef DATA_H
#define DATA_H
#include "plat.h"
#include <SDL.h>

enum { TAB_ALL, TAB_PSP, TAB_CLASSIC, TAB_HOMEBREW, TAB_COUNT };

typedef struct {
    char title[96];
    char path[256];
    GameKind kind;
    int tab;
    int cso;                 /* ISO is CSO-compressed */
    unsigned icon_off, icon_len; /* ICON0.PNG location (byte offset in PBP, or in the ISO image) */
    int fav;
    int played;              /* day stamp of last launch, 0 = never */
    int locked;              /* the "made for you" slot */
    SDL_Texture *icon; int icon_tried, icon_w, icon_h;
} Game;

typedef struct { char file[256]; char cap[96]; SDL_Texture *t; int w, h, tried; } Photo;

typedef struct {
    char file[256];
    char title[96], note[64];
    int opens;               /* day stamp it opens, 0 = always open */
    char *body;              /* loaded when opened */
} Letter;

typedef struct { char id[32], title[64]; } Cut;   /* a cutscene from Toffee Underground she has seen */

#define MAX_GAMES 256
#define MAX_CUTS 32
#define MAX_PHOTOS 48
#define MAX_LETTERS 32

typedef struct {
    char name[32];
    char her_game[256];      /* path to her game, once it exists */
    int  her_game_unlock;    /* day stamp, 0 = stays locked */
    Game games[MAX_GAMES]; int ngames;
    Photo photos[MAX_PHOTOS]; int nphotos;
    Letter letters[MAX_LETTERS]; int nletters;
    Cut cuts[MAX_CUTS]; int ncuts, cuts_total;   /* from underground_scenes.txt, written by the game */
    /* saved state */
    int scarf, hat;
    int resume, resume_tab, resume_idx;
} Data;

extern Data D;

int  day_stamp(int y, int m, int d);
int  today_stamp(void);
void data_load(void);
void data_save(void);
void data_mark_played(Game *g);
void game_icon(Game *g);       /* loads ICON0 into g->icon on first call */
void photo_load(Photo *p);
void letter_body(Letter *l);
int  games_in_tab(int tab, Game **out, int max); /* filtered list for a tab */
void data_play_cut(int i);     /* ask Toffee Underground to replay cutscene i (it reads underground_play.txt), come back to Cutscenes after */
int  her_game_present(void);   /* Toffee Underground's EBOOT is on the stick */

#endif
