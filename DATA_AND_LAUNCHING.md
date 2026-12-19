# Games, photos, letters, settings, and launching

All of this is in `src/data.c` (reading and saving) and `src/plat_psp.c` (launching). Everything ends up in the
global `D` (see `data.h`), filled once at start by `data_load()`.

## The launcher's files on the memory stick

```
ms0:/
├── ISO/                         her PSP games as .iso or .cso (sub-folders one level deep are fine)
├── PSP/
│   ├── GAME/                    homebrew, PS1 classics, PSN games (each folder has an EBOOT.PBP)
│   │   └── LANTERN/EBOOT.PBP    the launcher as a normal app (optional once it's the boot launcher)
│   ├── LANTERN/                 ← the launcher's own folder
│   │   ├── font.ttf             required: without it the launcher can't start
│   │   ├── sfx/*.wav            sounds (missing ones are just silent)
│   │   ├── config.txt           settings you write
│   │   ├── save.txt             written by the launcher
│   │   ├── photos/              her photos (Toffee Underground adds "7x Name.png" when she reaches a moment)
│   │   ├── letters/             your letters (the game adds "90 From Danny.txt" after the ending)
│   │   ├── underground_scenes.txt   written by the game: `total 12`, then `id|Title` per cutscene seen
│   │   └── underground_play.txt     written by the launcher: one scene id; the game reads it, deletes it,
│   │                                plays that scene, then quits back to the launcher
│   └── SAVEDATA/ARK_01234/
│       ├── VBOOT.PBP            the launcher, started by ARK at power-on
│       ├── VBOOT_ARKMENU.PBP    ARK's original menu, kept as a backup
│       └── SETTINGS.TXT         contains `always, launcher, on`
```

On the desktop build, `ms0:/` is the `ms0/` folder next to the program (or `$LANTERN_MS`).

## config.txt (you write it)

One setting per line, `key value`. Lines starting with `#` are ignored.

```
name Anna
her_game ms0:/PSP/GAME/ANNA/EBOOT.PBP
her_game_unlock 2027-02-14
```

| Key | Effect |
| --- | --- |
| `name` | The name in the greeting, on the boot screen and in About. Defaults to Anna. |
| `her_game` | Path to Toffee Underground. Default `ms0:/PSP/GAME/UNDERGROUND/EBOOT.PBP`. Left off the normal shelf; home line 06 "Toffee Underground" launches it (always open since 2026-12-18). |
| `her_game_unlock` | No longer used. |

To add a setting: add a field to `Data` in `data.h`, then one `else if (!strcmp(line, "mykey"))` branch in
`load_config()`.

## save.txt (the launcher writes it)

Rewritten whenever something changes. Safe to delete: she'd lose favourites, "last played" and the dog's outfit.

```
scarf 1                                  Closet: index into SCARVES[] (mustard, tomato, teal, rose, washi)
hat 1                                    Closet: index into HATS[] (none, beret, bow, straw hat)
fav ms0:/ISO/Patapon.iso                 △ favourites, one line each
played 20802 ms0:/ISO/Patapon.iso        last played, as a day number (days since 1970)
resume 0 3                               only right after launching a game: tab and row to come back to
                                         (tab -2 = the Cutscenes page, row = the scene)
```

## How games are found

`scan_games()` looks in two places:

1. **`ISO/`** and its sub-folders, for `.iso` and `.cso` files. For each it opens the disc image, finds
   `PSP_GAME/PARAM.SFO` to read the real title, and notes where `PSP_GAME/ICON0.PNG` sits so the cover can be read later.
   CSO (compressed ISO) is unpacked on the fly, block by block (`img_read`). These go on the **PSP** tab.
2. **`PSP/GAME/*/EBOOT.PBP`**. A PBP file starts with a table of offsets to its parts; we read its `PARAM.SFO` for the
   title and `CATEGORY`, and remember where its `ICON0.PNG` is.

   | CATEGORY | Meaning | Tab | Launched as |
   | --- | --- | --- | --- |
   | `ME` | PS1 classic | Classics | `G_PS1` |
   | `EG` | PSN PSP game | PSP | `G_PSN` |
   | `MG` or anything else | homebrew | Homebrew | `G_HOMEBREW` |
   | `MS` | save data / updater | (skipped) | |

   The `UPDATE` folder, our own `LANTERN` folder and `her_game` are skipped too.

The list is sorted alphabetically, and a locked **"made for you"** slot is always added at the end (it only shows on the
All tab). `games_in_tab()` gives the shelf the games for one tab.

Not supported yet: ZSO/DAX compressed images, ISOs nested more than one folder deep, games on a PSP Go's internal
storage (`ef0:`).

## How a game is launched (`plat_launch` in `plat_psp.c`)

We use the same calls as ARK-4's own menu (its source: `extras/menus/arkMenu/src/iso.cpp` and `eboot.cpp` in the
[ARK-4 repository](https://github.com/PSP-Archive/ARK-4)). They live in ARK's SystemControl module, which is always
running on her PSP.

| Kind | What we tell ARK |
| --- | --- |
| ISO / CSO | "Mount this file as the UMD" (`sctrlSESetUmdFile`), use the ISO driver (`sctrlSESetBootConfFileIndex(3)`), then reboot into `disc0:/PSP_GAME/SYSDIR/EBOOT.BIN` with apitype `0x123` |
| PSN game | No ISO file; PSN driver (index 0), apitype `0x123` (or `0x124` with its `PBOOT.PBP` update) |
| PS1 classic | Reboot into the EBOOT with key `"pops"`, apitype `0x144` |
| Homebrew | Reboot into the EBOOT with key `"game"`, apitype `0x141` |

`sctrlKernelLoadExecVSHWithApitype` reboots the PSP's software into the game, so our program simply stops there.
Because ARK is in launcher mode, when she quits the game ARK starts `VBOOT.PBP` again instead of the XMB. The `resume`
line in `save.txt` then puts her back on the shelf instead of the boot animation.

**The classic menu** (`plat_exit_xmb`) clears any mounted ISO, clears the `launcher` field of ARK's runtime config
(`sctrlArkGetConfig`/`sctrlArkSetConfig`; without this ARK restarts `VBOOT.PBP` instead of the XMB) and calls
`sctrlKernelExitVSH`, which starts the normal XMB for this session. `SETTINGS.TXT` is untouched, so the next power-on
boots Lantern again.

**Sleep** calls `scePowerRequestSuspend`, the same as flicking the power switch down.

## Photos

`scan_photos()` lists `.jpg`, `.jpeg` and `.png` files in `PSP/LANTERN/photos/` (up to 48), sorted by name.
The caption is the file name without the leading number and extension: `03 Ferry, June.jpg` → "Ferry, June".
The images themselves load the first time they're on screen (`photo_load`).

## Letters

One `.txt` file per letter in `PSP/LANTERN/letters/`, sorted by file name (so name them `01 …`, `02 …`).

```
title: Open when you can't sleep
note: any night
opens: 2027-03-14
---
The letter itself. Lines wrap automatically.

A blank line starts a new paragraph.
```

All header lines are optional. Without `title:` the file name is used. With `opens:` the envelope stays sealed (grey
seal, shakes, "Sealed until 14 March.") until that date on the PSP's clock. The body is read when the letter is opened,
up to 32 KB.

## Dates and the clock

`day_stamp(y, m, d)` turns a date into a day number, which makes "is it on or after this date" and "played 3 days ago"
simple subtraction. `today_stamp()` uses the PSP's clock (`plat_clock`), which is the time set in the PSP's settings.
