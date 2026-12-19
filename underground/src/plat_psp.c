/* PSP side of plat.h */
#ifdef __PSP__
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspaudiolib.h>
#include <psppower.h>
#include "plat.h"
#include "r3d.h"

PSP_MODULE_INFO("ToffeeUnderground", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);

static int running = 1;
static int exit_cb(int a, int b, void *c) { running = 0; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) {
    int cb = sceKernelCreateCallback("exit", exit_cb, 0);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}
void plat_init(void) {
    int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    r_init();
}
int plat_poll(Input *in) {
    static unsigned prev;
    SceCtrlData p; sceCtrlPeekBufferPositive(&p, 1);
    unsigned h = 0;
    if (p.Buttons & PSP_CTRL_UP) h |= B_UP;       if (p.Buttons & PSP_CTRL_DOWN) h |= B_DOWN;
    if (p.Buttons & PSP_CTRL_LEFT) h |= B_LEFT;   if (p.Buttons & PSP_CTRL_RIGHT) h |= B_RIGHT;
    if (p.Buttons & PSP_CTRL_CROSS) h |= B_CROSS; if (p.Buttons & PSP_CTRL_CIRCLE) h |= B_CIRCLE;
    if (p.Buttons & PSP_CTRL_SQUARE) h |= B_SQUARE; if (p.Buttons & PSP_CTRL_TRIANGLE) h |= B_TRIANGLE;
    if (p.Buttons & PSP_CTRL_LTRIGGER) h |= B_L;  if (p.Buttons & PSP_CTRL_RTRIGGER) h |= B_R;
    if (p.Buttons & PSP_CTRL_START) h |= B_START; if (p.Buttons & PSP_CTRL_SELECT) h |= B_SELECT;
    in->held = h; in->pressed = h & ~prev; prev = h;
    float ax = (p.Lx - 128) / 127.0f, ay = (p.Ly - 128) / 127.0f;
    if (ax > -0.3f && ax < 0.3f) ax = 0;          /* dead zone: worn PSP nubs drift */
    if (ay > -0.3f && ay < 0.3f) ay = 0;
    in->ax = ax; in->ay = ay;
    return running;
}
float plat_dt(void) {                              /* if a heavy scene drops to 30 fps the game keeps its real-time speed */
    static unsigned last; unsigned now = sceKernelGetSystemTimeLow(); float dt = last ? (now - last) / 1000000.0f : 1.0f / 60.0f;
    last = now; if (dt < 1.0f / 60.0f) dt = 1.0f / 60.0f; if (dt > 1.0f / 20.0f) dt = 1.0f / 20.0f;
    return dt;
}
void plat_present(void) {}                         /* r_end() already waited for vblank and swapped */
static void (*g_mix)(short *, int);
static void audio_cb(void *buf, unsigned int len, void *ud) { g_mix((short *)buf, (int)len); }
void plat_audio_start(void (*mix)(short *, int)) {
    g_mix = mix; pspAudioInit(); pspAudioSetChannelCallback(0, audio_cb, 0);
}
const char *plat_save_path(void) { return "save.txt"; }   /* next to EBOOT.PBP */
void plat_quit(void) { sceKernelExitGame(); }
#endif
