/* Platform layer: PSP (ARK-4) or Linux desktop test build. */
#ifndef PLAT_H
#define PLAT_H
#include <SDL.h>

typedef enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_O, B_X, B_TRI, B_SQ, B_L, B_R, B_START, B_SELECT, B_COUNT } Btn;

typedef struct { int year, mon, day, wday, hour, min; } Clock;

typedef enum { G_ISO, G_HOMEBREW, G_PS1, G_PSN } GameKind;

int  plat_init(void);
/* fills pressed[] with buttons pressed this frame (with d-pad auto-repeat). returns 0 to quit */
int  plat_poll(int *pressed, Uint32 now);
void plat_before_present(SDL_Renderer *r, Uint32 now);  /* lets the test script take screenshots */
int  plat_battery(int *charging);  /* percent */
void plat_clock(Clock *c);
const char *plat_root(void);       /* launcher data folder, with trailing slash */
const char *plat_ms(void);         /* memory stick root, e.g. "ms0:/" */
/* these only return on the desktop build (where they can't really happen) */
void plat_launch(const char *path, GameKind kind);
void plat_exit_xmb(void);
void plat_sleep(void);
int  plat_is_psp(void);
unsigned plat_ms_now(void);        /* ms on the system timer (PSP: since the timer started) */

#endif
