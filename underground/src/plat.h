/* plat: everything that differs between the PSP and the desktop test build
   (buttons, the frame loop, sound output, where the save file lives). */
#ifndef PLAT_H
#define PLAT_H
enum { B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_CROSS = 16, B_CIRCLE = 32, B_SQUARE = 64, B_TRIANGLE = 128,
       B_L = 256, B_R = 512, B_START = 1024, B_SELECT = 2048 };
typedef struct { unsigned held, pressed; float ax, ay; } Input;   /* ax, ay: analog stick, -1..1 */

void plat_init(void);
int  plat_poll(Input *in);          /* returns 0 when the program should quit */
float plat_dt(void);                /* seconds the last frame really took (1/60 normally) */
void plat_present(void);            /* show the finished frame, wait for the next 1/60 s */
void plat_audio_start(void (*mix)(short *stereo, int frames));   /* mix() is called from the sound thread, 44100 Hz */
const char *plat_save_path(void);
void plat_quit(void);               /* leave the game (on the PSP: back to the launcher or the XMB) */
#endif
