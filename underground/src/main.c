/* Toffee Underground: entry point and the frame loop. */
#include <stdlib.h>
#include "ug.h"

Input in; float g_time;
static unsigned rng = 0x2F6E2B1u;
float frand(void) { rng = rng * 1664525u + 1013904223u; return (rng >> 8) / 16777216.0f; }
int irand(int n) { return n > 0 ? (int)(frand() * n) % n : 0; }

int main(int argc, char **argv) {
    plat_init();
    const char *seed = getenv("UG_SEED"); if (seed) rng = (unsigned)atoi(seed);
    d_init();
    save_load();
    snd_init();
    game_init();
    while (plat_poll(&in)) {
        float dt = plat_dt();               /* 1/60 s unless the PSP is struggling */
        g_time += dt;
        game_frame(dt);
        plat_present();
    }
#ifndef __PSP__
    save_write();
#endif
    return 0;
}
