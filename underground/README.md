# Toffee Underground

Anna's game. So far it has three layers: the **Cellar** (Lupe, three floors, Momo), the **Old Pipes**
(Greg, three floors, the Rat Foreman), reached by a slide down the drain, and the **Metro** (Mercedes,
three floors, the Chief Inspector), reached by handcar through the brick arch. The full design lives in the
"Toffee Underground design doc".

Progress is tracked in `docs/`: `DESIGN.md` (what the game is), `ROADMAP.md` (milestones and what's built),
`CHANGES.md` (change requests) and `LOG.md` (what happened when). `CLAUDE.md` tells agents to keep them up to date.

It is a separate program from the launcher (the launcher uses SDL2, the game draws real 3D
with the PSP's own graphics chip), so it has its own Makefiles and nothing here touches the
launcher's code.

## Play it on the Mac

    brew install sdl2            # once
    cd underground
    make -f Makefile.desktop && ./underground

| PSP      | Keyboard            |
|----------|---------------------|
| D-pad    | Arrow keys          |
| ○        | K or Return         |
| ×        | J or Backspace      |
| □        | U                   |
| △        | I                   |
| L / R    | Q / W               |
| Start    | Space               |
| Select   | Tab                 |
| (quit)   | Esc                 |

## Controls in the game

- Walk into soil to dig. Rock and brick do not dig.
- □ bite. × pounce, ○ dodge roll, hold □ for a charged bite (Lupe sells these).
- ○ also talks, opens and confirms. × goes back in menus.
- △ sniff (shows cigarettes, lost things and the hatch). L bark (shoves rats back).
- L+R map. Start pause.
- The lamp burns oil. When it runs out the run ends. Dying or giving up keeps half the cigarettes.

## Build for the PSP

Needs the pspdev toolchain (the same one the launcher uses).

    export PSPDEV=/path/to/pspdev PATH=$PSPDEV/bin:$PATH
    cd underground
    make -f Makefile.psp         # makes EBOOT.PBP (a dev build, with the developer menu)

Copy `EBOOT.PBP` to the stick as `ms0:/PSP/GAME/UNDERGROUND/EBOOT.PBP`. It shows up under
Game > Memory Stick and on the launcher's Homebrew shelf. The save file (`save.txt`) is written
next to the EBOOT. Delete it to start over.

A ready-built `EBOOT.PBP` is included in this folder.

## Where things are

| File | What it does |
|------|--------------|
| `src/main.c` | Start-up and the frame loop |
| `src/game.c` | Title, intro, the flat, Lupe's shop, the shelf, dialogue box, end-of-run screen, pause |
| `src/run.c` | A run: Toffee's moves, rats, pickups, hatch, smoke break, Momo, HUD, map |
| `src/level.c` | Room templates (drawn as text at the top of the file), floor generator, level drawing |
| `src/draw.c` | Textures made in code, lighting, the low-poly models, particles, text and UI |
| `src/audio.c` | All sounds and music, synthesized in code |
| `src/save.c` | The save file |
| `src/dev.c` | The developer menu (left out of `DEV=0` builds) |
| `src/things.c` | Every lost thing: name, owner, where found, description (shown on its shelf card) |
| `src/r3d.h` | The small 3D drawing API. `r3d_gu.c` is the PSP version, `r3d_soft.c` the Mac/Linux version |
| `src/plat.h` | Buttons, timing, sound output. `plat_psp.c` and `plat_desktop.c` |
| `src/assets.h` | Generated: font atlas and the hand-drawn portraits. Do not edit by hand |
| `tools/make_assets.py` | Regenerates `src/assets.h` (portraits are drawn in this script). Needs `pip3 install pillow` and `../assets/DotGothic16.ttf` |
| `tools/shoot.sh` | Scripted screenshots of the desktop build |
| `tools/emu.sh` | Linux only: runs the EBOOT in PPSSPP under a virtual display |

To add a lost thing: add its `LOST_` id in `src/ug.h`, a row in `src/things.c`, and a drawing function in
`tools/make_assets.py` (same order, added to `ART`), then run `python3 tools/make_assets.py`. Previews of the
drawings land in `tools/preview_thing_*.png`.

To change dialogue, search for the `Line` tables in `src/game.c` (flat) and `src/run.c` (underground).
To add a room, copy a template in `src/level.c` and add it to the list below the templates.

## Developer menu (dev builds)

Both Makefiles build a **dev build** by default. Press **SELECT** on the title screen, in the flat or in
the pause menu to open the developer menu. It works the same on the PSP and the Mac:

- **Progress**: jump the save to Brand new, Met Lupe, Ready for Momo, Cellar cleared, Met Greg, Ready for Foreman, Pipes cleared or Everything found.
- **Cigarettes** (left/right, hold R to scroll fast), each of Lupe's **moves**, and **Greg's tools** (left/right hands out more or fewer).
- **Can't get hurt** and **Lamp never runs out** (switches for this session, not saved).
- **Show speed**: frames per second and triangles drawn, bottom left. **Music** on/off. If a floor is slow on the PSP, turn the music off: if the speed comes back, the music code is the cost; if not, look at the triangle count.
- **Go to**: the flat, any Cellar or Pipes floor, Momo, the Foreman, the window smoke, or the drain slide.
- **Save / Load progress to slot 1 to 3**: snapshots of the save (`save_dev1.txt` and so on, next to `save.txt`).

**Anna's copy** has none of this. Build it with:

    make -f Makefile.psp clean && make -f Makefile.psp DEV=0

## Shortcuts for testing (desktop build only)

Set these before `./underground`, for example `UG_START=momo UG_GOD=1 ./underground`.

| Variable | Effect |
|----------|--------|
| `UG_START=flat`, `shelf`, `chispa` (the smoke on the step), `run1` to `run20`, `momo`, `foreman`, `chief`, `ataman`, `chair`, `slide`, `ride`, `iceslide`, `dive`, `ending0` to `ending3` | Skip straight there (floors 1-4 Cellar, 5-8 Old Pipes, 9-12 Metro, 13-16 Frozen Spring, 17-20 Deep Garden; 4, 8, 12, 16 and 20 are the guardians; `ending0`-`3` are the four ending scenes; `ride` is the handcar, `iceslide` the ice chute) |
| `UG_GOD=1` | Toffee takes no damage (same as the menu switch) |
| `UG_UPG=15` | Own moves and tools (1 combo, 2 pounce, 4 dodge, 8 charged bite, 16 and 32 lamp, 64 and 128 shovel, 256 boots, 512 fine waiver, 1024 transit pass, 2048 dog permit, 4096 night permit, 8192 ice dash, 16384 spin, 32768 jump, 65536 wall kick, 131072 rose lantern, 262144 teal lantern, 524288 gold lantern; add them up) |
| `UG_CIGS=200` | Start with cigarettes |
| `UG_LUPE=2`, `UG_GREG=2`, `UG_MERC=2`, `UG_SAMMY=2`, `UG_ANNA=2` | How many of Lupe's / Greg's / Mercedes' / Sammy's / Anna's smoke-break talks have happened |
| `UG_NIGHT=1` | Night shift on (needs the ending seen: 11th `UG_STATE` value) |
| `UG_STATE=1,0,511,15,0,0,0,0,0,0,0` | Momo dead, Foreman dead, lost things found (bits), returned (bits), Greg thanked, Chief Inspector dead, Mercedes thanked, Ice Ataman dead, Sammy thanked, Chairman dead, ending seen |
| `UG_SEED=7` | Same floor layout every time |
| `UG_VIEW=momo` | Show one model on a turntable (left/right to turn, □ for its poses), with Toffee for scale |
| `UG_WARP=bench`, `hatch`, `lost` (the floor's lost thing), `drain`, `vent`, `rats`, `rat3` (plumber), `rat4` (valve rat), `rat5` (inspector), `rat6` (busker), `rat7` (ice fisher), `rat8` (sled rat), `track`, `arch`, `turn` (the Chief's turnstiles), `hole` (the Ataman's hole), `rat9` (clerk), `rat10` (stoker), `lantern`, `chair` (the Chairman already losing), `daze` (all four lanterns lit), `momo`, `foreman`, `chief`, `ataman`, `valve` | Start a floor next to that thing (`momo`, `foreman`, `chief` and `ataman` skip to the end of the fight, `valve` sends the Foreman to the main valve) |
| `UG_START=foremanintro` / `chiefintro` / `atamanintro` / `chairintro` | The other four guardians' entrance cutscenes (see change #39) |
| `UG_START=momointro` | Momo's entrance cutscene, whatever the save says (`UG_START=momo` plays it too while he is alive) |
| `UG_LANTERN=/tmp/lan/` | Desktop: folder that stands in for ms0:/PSP/LANTERN/ (scenes list, photos, letter, play request) |
| `UG_SCRIPT="w60,s:title"` | Run without a window and save screenshots (see `tools/shoot.sh`) |

## Not in this slice yet

The rat merchant, using the pocket item with R (pocket items are passive for now), the daily dig,
stamps going back to the launcher, layer 5, and more lost things (the Cellar has
Lupe's four plus Chispa).

## Layers in the code

Floors are numbered straight through: 1-3 Cellar, 4 Momo, 5-7 Old Pipes, 8 the Rat Foreman, 9-11 Metro, 12 the Chief Inspector, 13-15 Frozen Spring, 16 the Ice Ataman, 17-19 Deep Garden, 20 the boiler room and the Chairman (`LAYER_OF`, `FLOOR_IN`
and `BOSS_FLOOR` in `src/ug.h`). To add a layer: room maps and a guardian arena in `src/level.c`, its rats and
guardian in `src/run.c`, its neighbour (talks, shop, return lines) in `src/run.c` and `src/game.c`, its music in
`src/audio.c`, its lost things in `src/things.c`, and a preset and go-to entries in `src/dev.c`.
