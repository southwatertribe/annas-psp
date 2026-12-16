#ifndef UI_H
#define UI_H
#include <SDL.h>

enum { SFX_MOVE0, SFX_MOVE7 = 7, SFX_OPEN, SFX_BACK, SFX_NO, SFX_YIP, SFX_YIP2, SFX_STAMP, SFX_BOOT, SFX_COUNT };
void sfx(int id); /* main.c */

void ui_init(Uint32 now);
void ui_update(const int *pressed, Uint32 now);
void ui_draw(Uint32 now);

#endif
