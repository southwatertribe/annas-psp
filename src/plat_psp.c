/* PSP build: buttons via sceCtrl, clock via sceRtc, battery via scePower,
   and game launching through ARK-4's SystemControl (same calls ARK's own menu uses). */
#ifdef __PSP__
#include "plat.h"
#include <pspkernel.h>
#include <pspctrl.h>
#include <psppower.h>
#include <psprtc.h>
#include <psploadexec_kernel.h>
#include <string.h>

PSP_HEAP_SIZE_KB(-1024);

/* ARK-4 SystemControl (stubs in sctrl_stubs.S) */
int  sctrlKernelLoadExecVSHWithApitype(int apitype, const char *file, struct SceKernelLoadExecVSHParam *param);
int  sctrlKernelExitVSH(struct SceKernelLoadExecVSHParam *param);
void sctrlSESetUmdFile(char *file);
void sctrlSESetBootConfFileIndex(int index);
void sctrlSESetDiscType(int type);
/* ARK-4 ArkCtrl: ARK's runtime config, read when the XMB would start (layout from ARK-4 systemctrl_ark.h) */
typedef struct { u32 magic; char arkpath[108]; char exploit_id[12]; char launcher[20]; unsigned char exec_mode, recovery; } ARKConfig;
void *sctrlArkGetConfig(void *conf);
void sctrlArkSetConfig(void *conf);

#define PSN_DRIVER 0
#define ISO_DRIVER 3
#define MODE_UMD 0
#define HOMEBREW_RUNLEVEL 0x141
#define ISO_RUNLEVEL 0x123
#define ISO_PBOOT_RUNLEVEL 0x124
#define POPS_RUNLEVEL 0x144
#define PSP_UMD_TYPE_GAME 0x10

static const unsigned map[B_COUNT] = {
    PSP_CTRL_UP, PSP_CTRL_DOWN, PSP_CTRL_LEFT, PSP_CTRL_RIGHT, PSP_CTRL_CIRCLE, PSP_CTRL_CROSS,
    PSP_CTRL_TRIANGLE, PSP_CTRL_SQUARE, PSP_CTRL_LTRIGGER, PSP_CTRL_RTRIGGER, PSP_CTRL_START, PSP_CTRL_SELECT };
static unsigned prev; static Uint32 held_since[B_COUNT], last_rep[B_COUNT];

int plat_init(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    return 0;
}
int plat_is_psp(void) { return 1; }
unsigned plat_ms_now(void) { return (unsigned)(sceKernelGetSystemTimeWide() / 1000); }

int plat_poll(int *pressed, Uint32 now) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) return 0;
    SceCtrlData pad; sceCtrlPeekBufferPositive(&pad, 1);
    unsigned cur = pad.Buttons;
    /* treat the analog stick as a d-pad too */
    if (pad.Ly < 40) cur |= PSP_CTRL_UP; else if (pad.Ly > 215) cur |= PSP_CTRL_DOWN;
    if (pad.Lx < 40) cur |= PSP_CTRL_LEFT; else if (pad.Lx > 215) cur |= PSP_CTRL_RIGHT;
    for (int i = 0; i < B_COUNT; i++) {
        int down = (cur & map[i]) != 0, was = (prev & map[i]) != 0;
        pressed[i] = 0;
        if (down && !was) { pressed[i] = 1; held_since[i] = now; last_rep[i] = now; }
        else if (down && i <= B_RIGHT && now - held_since[i] > 380 && now - last_rep[i] > 110) { pressed[i] = 1; last_rep[i] = now; }
    }
    prev = cur;
    return 1;
}
void plat_before_present(SDL_Renderer *r, Uint32 now) { (void)r; (void)now; }

int plat_battery(int *charging) {
    if (charging) *charging = scePowerIsBatteryCharging() == 1;
    int p = scePowerGetBatteryLifePercent();
    return p < 0 ? 100 : p;
}

void plat_clock(Clock *c) {
    ScePspDateTime t; sceRtcGetCurrentClockLocalTime(&t);
    c->year = t.year; c->mon = t.month; c->day = t.day; c->hour = t.hour; c->min = t.minute;
    c->wday = sceRtcGetDayOfWeek(t.year, t.month, t.day);
}

const char *plat_ms(void) { return "ms0:/"; }
const char *plat_root(void) { return "ms0:/PSP/LANTERN/"; }

void plat_launch(const char *path, GameKind kind) {
    static char p[256], argp[256];
    struct SceKernelLoadExecVSHParam param;
    strncpy(p, path, sizeof p - 1);
    memset(&param, 0, sizeof param);
    param.size = sizeof param;
    switch (kind) {
    case G_ISO:
        strcpy(argp, "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN");
        param.key = "umdemu"; param.argp = argp; param.args = strlen(argp) + 1;
        sctrlSESetDiscType(PSP_UMD_TYPE_GAME);
        sctrlSESetBootConfFileIndex(ISO_DRIVER);
        sctrlSESetUmdFile(p);
        sctrlKernelLoadExecVSHWithApitype(ISO_RUNLEVEL, p, &param);
        break;
    case G_PSN: {
        strcpy(argp, "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN");
        int runlevel = ISO_RUNLEVEL;
        char pb[256]; strcpy(pb, p); char *sl = strrchr(pb, '/');
        if (sl) { strcpy(sl + 1, "PBOOT.PBP"); SceIoStat st;
            if (sceIoGetstat(pb, &st) >= 0) { strcpy(argp, pb); runlevel = ISO_PBOOT_RUNLEVEL; } }
        param.key = "umdemu"; param.argp = argp; param.args = strlen(argp) + 1;
        sctrlSESetBootConfFileIndex(PSN_DRIVER);
        sctrlSESetUmdFile("");
        sctrlKernelLoadExecVSHWithApitype(runlevel, p, &param);
        break; }
    case G_PS1:
        param.key = "pops"; param.argp = p; param.args = strlen(p) + 1;
        sctrlKernelLoadExecVSHWithApitype(POPS_RUNLEVEL, p, &param);
        break;
    case G_HOMEBREW:
    default:
        param.key = "game"; param.argp = p; param.args = strlen(p) + 1;
        sctrlKernelLoadExecVSHWithApitype(HOMEBREW_RUNLEVEL, p, &param);
        break;
    }
}

void plat_exit_xmb(void) {
    /* In launcher mode ARK restarts VBOOT.PBP instead of the XMB, so clear the launcher for this session.
       SETTINGS.TXT is untouched: the next power-on boots Lantern again. Oversized buffer in case ARK's struct grew. */
    static union { ARKConfig c; char pad[1024]; } ark;
    sctrlArkGetConfig(&ark);
    ark.c.launcher[0] = 0;
    sctrlArkSetConfig(&ark);
    sctrlSESetUmdFile("");
    sctrlSESetBootConfFileIndex(MODE_UMD);
    sctrlKernelExitVSH(NULL);
}

void plat_sleep(void) { scePowerRequestSuspend(); }
#endif
