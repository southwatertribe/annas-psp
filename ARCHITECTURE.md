# How Lantern Market works

This is the map of the code. Read this first, then the topic docs:

| Doc | Read it when you want to… |
| --- | --- |
| [DEVELOPING.md](DEVELOPING.md) | set up your Mac, build, test without the PSP, and copy a new version to the stick |
| [SCREENS.md](SCREENS.md) | change what a screen shows or how buttons behave, or add a new screen |
| [GRAPHICS_AND_SOUND.md](GRAPHICS_AND_SOUND.md) | draw shapes or text, animate, change colours, the font, or the sounds |
| [DATA_AND_LAUNCHING.md](DATA_AND_LAUNCHING.md) | understand how games, photos, letters and settings are found, saved and launched |
| [INSTALL.md](INSTALL.md) | put the launcher on the memory stick and make it the boot screen |

## The big picture

The launcher is one C program built on **SDL2**, a small library that gives us a window, drawing, text, pictures and
sound. SDL2 exists both for the PSP and for desktop computers, so **the same code runs on your Mac and on the PSP**.
Only one file per platform knows which one it's on.

```
            ┌───────────────────────── main.c ─────────────────────────┐
            │ start SDL → load font, sounds, data → loop forever:      │
            │   plat_poll() → ui_update() → ui_draw() → present frame  │
            └──────────────────────────────────────────────────────────┘
                 │               │                  │
        ┌────────┘        ┌──────┘                  └──────────┐
        ▼                 ▼                                    ▼
   plat_*.c          ui.c (screens)                         gfx.c (drawing)
   buttons, clock,   what each screen draws and             rectangles, circles, curves,
   battery, launch   what each button does                  text, pictures, fades
        │                 │
        │                 ▼
        │            data.c
        │            games, photos, letters, config.txt, save.txt
        ▼
   plat_psp.c   → real PSP (sceCtrl, sceRtc, scePower, ARK-4 SystemControl)
   plat_linux.c → desktop test build (keyboard, fake clock/battery, scripted screenshots)
```

## Files

| File | What's inside |
| --- | --- |
| `src/main.c` | `main()`: starts SDL, opens a 480×272 window, loads sounds (`sfx()`, its own small mixer), runs the loop at 60 frames a second. |
| `src/ui.c` | All screens. One `draw_*` and one `update_*` function per screen, plus the dachshund, the lantern panel and the back room. The biggest file and the one you'll edit most. |
| `src/ui.h` | The sound list (`SFX_*`) and the three entry points `ui_init`, `ui_update`, `ui_draw`. |
| `src/gfx.c/.h` | Drawing helpers and the colour palette (`INK`, `WASHI`, `TOM`…). Everything is drawn from triangles and cached text images. |
| `src/data.c/.h` | Reads the memory stick: scans games (ISO, CSO, EBOOT), photos and letters; reads `config.txt`; reads and writes `save.txt`. Holds everything in one global, `D`. |
| `src/plat.h` | The small interface every platform must provide: buttons, clock, battery, where files live, launch a game, go to the XMB, sleep. |
| `src/plat_psp.c` | The PSP version of `plat.h`. Also where games are actually started through ARK-4. |
| `src/plat_linux.c` | The desktop version (works on macOS and Linux). Keyboard controls, plus a script mode that presses buttons and saves screenshots by itself. |
| `src/sctrl_stubs.S` | Tells the PSP linker about the five ARK-4 functions we call. You won't need to touch it. |
| `Makefile` | PSP build → `EBOOT.PBP`. |
| `Makefile.linux` | Desktop build → `./lantern` (fine on a Mac despite the name). |
| `data/` | Things copied onto the stick: `font.bin` (the font, pre-rendered), `sfx/*.wav`, `config.txt`, plus `ICON0.PNG` (the icon shown in the XMB). |
| `assets/DotGothic16.ttf` | The full font. `data/font.ttf` is a small cut of it, baked into `data/font.bin` (see GRAPHICS_AND_SOUND.md). |
| `tools/` | Helper scripts: sounds, font, test memory stick, packaging, photo shrinking, screenshots. |
| `docs/prototype.html` | The clickable browser prototype the design was approved from. Open it in a browser. |
| `dist/` | Output of `tools/package.sh`: exactly what goes on the stick. `tools/deploy.sh` builds it and copies it over. |

## One frame, step by step

Every 1/60 s `main.c` does:

1. **`plat_poll(pressed, now)`** fills `pressed[]` with buttons pressed *this frame* (`B_UP`, `B_O`, `B_START`…).
   Holding a d-pad direction repeats it after 380 ms, every 110 ms. On the PSP the analog stick also counts as the d-pad.
2. **`ui_update(pressed, now)`** reads the battery and clock, then hands the buttons to the current screen's
   `update_*` function, which changes state (which line is selected, which screen is open) and plays sounds.
3. **`ui_draw(now)`** clears to washi paper and calls the current screen's `draw_*` function, which draws everything
   from scratch. Nothing is kept between frames except the state in `S` (in `ui.c`) and the data in `D` (in `data.c`).
4. **`SDL_RenderPresent`** shows the frame. On the PSP this waits for the screen's refresh, which keeps us at 60 fps.

Because each frame is redrawn from state, **animations are just functions of time**: "how long since this screen
opened" (`NOW - S.enter`) or "since the selection moved" (`NOW - S.sel_t`). There are no animation objects to manage.

## State

Two globals hold everything:

- **`S`** (top of `ui.c`): what the interface is doing. Current screen `S.sc`, the selected line on each screen
  (`S.home`, `S.game`, `S.photo`…), the back room, timers for animations, the latest battery and clock readings.
- **`D`** (`data.h`): what's on the memory stick. Games, photos, letters, her name, the dog's saved outfit.

## What happens at power-on

1. ARK-4 sees `always, launcher, on` and starts `PSP/SAVEDATA/ARK_01234/VBOOT.PBP` (our program) instead of the XMB.
2. `main()` loads the font and sounds from `ms0:/PSP/LANTERN/`, then `data_load()` scans the stick.
3. `ui_init()` shows the boot animation (lantern, 灯 stamp, "for Anna", chime), then the home page after 3.3 s or
   any button.
4. If `save.txt` contains a `resume` line, she's coming back from a game: skip the boot and open the shelf on the
   game she just played.

## What happens when she plays a game

1. ○ on a game starts the launch animation (colour circle, 遊 stamp) in `update_games`.
2. After 1.9 s, `data_mark_played()` writes "played today" and a `resume` line to `save.txt`.
3. `plat_launch()` asks ARK-4 to reboot into the game. Our program ends there.
4. When she quits the game with HOME, ARK-4 (in launcher mode) starts our program again, which sees `resume`.

Details in [DATA_AND_LAUNCHING.md](DATA_AND_LAUNCHING.md).
