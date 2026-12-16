# Developing on your Mac

The quickest way to work is: **change code → run the desktop build on your Mac → check it → build for the PSP → copy
to the stick.** The desktop build is the same program with the PSP-only parts swapped out, so 95% of changes can be
checked without touching the PSP.

## One-time setup

### 1. Desktop build (for fast testing)

Install [Homebrew](https://brew.sh) if you don't have it, then:

```sh
brew install sdl2 sdl2_ttf sdl2_image sdl2_mixer
pip3 install pillow pycdlib fonttools numpy      # only needed for the tools/ scripts
```

### 2. PSP toolchain (to build the real EBOOT)

The [pspdev](https://github.com/pspdev/pspdev) project publishes a ready-made toolchain for Apple-silicon Macs:

```sh
cd ~
curl -L -o pspdev.tar.gz https://github.com/pspdev/pspdev/releases/latest/download/pspdev-macos-latest-arm64.tar.gz
tar xzf pspdev.tar.gz          # creates ~/pspdev
rm pspdev.tar.gz
echo 'export PSPDEV=~/pspdev; export PATH=$PSPDEV/bin:$PATH' >> ~/.zshrc
source ~/.zshrc
psp-gcc --version              # should print a version: you're set
```

It includes SDL2, SDL2_ttf/image/mixer, zlib and everything else the launcher links against. (The launcher was first
built with the Linux version of the same release, December 2026.)

### 3. Emulator (optional, to test the PSP build)

Install [PPSSPP](https://www.ppsspp.org/download/). In PPSSPP, **Settings → System → Memory Stick folder** shows
where its fake memory stick lives. Copy `dist/stick/PSP` into it, plus a few of her ISOs into an `ISO` folder there,
then run **Lantern Market** from PPSSPP's Games tab. Everything works in the emulator except actually starting a game
from the shelf (that hand-off is ARK-4's, which only exists on the real PSP).

## Everyday loop

### Run the desktop build

```sh
cd ~/code/lantern-launcher
python3 tools/make_test_stick.py ms0      # once: a fake stick with sample games, photos and letters
make -f Makefile.linux                    # builds ./lantern (the name is old: it works on macOS too)
./lantern
```

A 960×544 window opens (the PSP screen at 2×). Keys:

| Key | PSP button |
| --- | --- |
| arrow keys | d-pad |
| K or Return | ○ (open) |
| J or Backspace | × (back) |
| I | △ |
| U | □ |
| Q / E | L / R |
| Space | START |
| Shift | SELECT |
| Esc | quit |

Environment variables let you test things you can't easily set by hand:

```sh
LANTERN_TIME="2027-03-14 08:00" ./lantern     # pretend it's her birthday morning (unlocks dated letters)
LANTERN_BATT=10 ./lantern                      # low battery: the dog naps
LANTERN_BATT=60 LANTERN_CHG=1 ./lantern        # charging: the tail wags
LANTERN_SCALE=1 ./lantern                      # true PSP size, to judge how small text really looks
LANTERN_MS="/Volumes/NO NAME/" ./lantern       # use the real memory stick (careful: it writes save.txt there)
```

`printf` output shows in the Terminal, which is the easiest way to debug.

### Scripted runs and screenshots

`LANTERN_SCRIPT` presses buttons for you and saves screenshots, handy for checking every screen after a change:

```sh
mkdir -p shots
LANTERN_SHOTS=shots LANTERN_SCRIPT="w3500,s:home,down,down,o,w600,s:photos,quit" ./lantern
```

Tokens, comma-separated: `w600` wait 600 ms · `s:name` save `shots/name.png` · a button name
(`up down left right o x tri sq l r start select`) · `bat:20` / `chg:1` change the battery · `quit`.

(`tools/shoot.sh` and `tools/emu.sh` are the Linux versions of this that run without a screen. On the Mac, use the
command above.)

### Build for the PSP

```sh
make                 # → EBOOT.PBP
tools/package.sh     # → dist/stick/... and dist/VBOOT.PBP
```

If the build behaves oddly after changing a header, run `make clean` first.

### Put a new version on the PSP: one command

```sh
tools/deploy.sh
```

That builds, packages, copies the new version onto the memory stick and ejects it. Lantern finds the stick as
`/Volumes/NO NAME` (the name it has in Finder), or any other mounted volume that has ARK-4's folder on it.

**If the stick isn't connected,** it builds anyway and then waits up to 2 minutes for the stick to show up, so you can
run it first and plug the PSP in while it compiles (on the PSP: Settings → USB Connection). Press Ctrl-C to give up.
When it gives up, the build is still in `dist/`; connect the stick and run `tools/deploy.sh --no-build`.

Options:

| Option | What it does |
|---|---|
| `--on` | also make Lantern the boot launcher (first install, or after `boot-mode.sh off`) |
| `--wait 300` | wait longer for the stick (default 120 seconds) |
| `--no-wait` | stop straight away if the stick isn't connected |
| `--no-eject` | leave the stick mounted afterwards |
| `--clean` | rebuild everything from scratch (do this after editing a `.h` file) |
| `--no-build` | skip compiling and copy the last build |
| `--stick "/Volumes/OTHER NAME"` | use a different volume (quote names with spaces) |

If you'd rather type `make deploy`, add this to the end of the Makefile (the recipe line starts with a tab), then pass
options as `make deploy ARGS="--on"`:

```make
.PHONY: deploy
deploy:
	@tools/deploy.sh $(ARGS)
```

Exit codes: 0 done, 1 build or copy failed, 2 bad option, 3 stick not connected. Nothing is copied if the build fails.
If the PSP leaves USB mode halfway through a copy, it says so; reconnect and run the same command again.

After it ejects, leave USB mode on the PSP and restart it (or open Lantern from Game → Memory Stick) to see the change.

### Switch the boot mode

`tools/deploy.sh` uses `tools/boot-mode.sh` for the stick part. You can also run that directly:

```sh
tools/boot-mode.sh status     # is Lantern the boot screen? is the stick's copy the same as your latest build?
tools/boot-mode.sh update     # copy the latest build (dist/), font and sounds onto the stick; boot mode unchanged
tools/boot-mode.sh on         # boot into Lantern: keeps ARK's own menu as VBOOT_ARKMENU.PBP, sets `always, launcher, on`
tools/boot-mode.sh off        # boot into the normal XMB: sets `launcher, off` and puts ARK's own menu back
```

It takes the same `--eject`, `--wait [seconds]` and `--stick` options. It never touches her `config.txt`, `save.txt`,
photos or letters, and it runs `dot_clean` for you.

The first time a script writes to the stick, macOS may ask whether Terminal (or VS Code) can access files on a
removable volume. Say Allow, or it will fail with "Operation not permitted".

**With Claude Code on your Mac:** there's a Claude Code skill for this in `tools/claude-skill/boot-mode/`. Copy it into
place (and again whenever it's updated):

```sh
mkdir -p .claude/skills && cp -R tools/claude-skill/boot-mode .claude/skills/
```

Then open Claude Code in this folder and just say "deploy", "put the new build on the PSP", "make Lantern the boot
screen" or "turn Lantern off". It runs the same scripts. (A Claude session in the cloud can't see a stick plugged into your Mac, which is why this
lives in the repo and runs locally.)

Don't copy all of `dist/stick` onto a stick that's in use: it would reset `config.txt` to the one in `data/`.

## Keeping versions

The folder isn't a git repository yet. It's worth making it one so you can always get back to a version that worked:

```sh
git init && git add -A && git commit -m "Lantern Market v1"
```

`.gitignore` already leaves out build output, the test stick and screenshots.

## When something goes wrong on the PSP

- **Black screen, crash, or the PSP keeps restarting into a black screen:** usually a missing file. Check
  `PSP/LANTERN/font.ttf` exists; without the font the program quits at once, and in launcher mode ARK starts it
  again. Hold START while switching on to break out. Run the same build in PPSSPP and look at its log (Settings → Tools → Developer tools
  → Log console) for the error.
- **A photo doesn't show:** files over 1.5 MB are skipped so the PSP doesn't run out of memory. Use
  `tools/prep_photos.sh`.
- **Text shows as nothing:** the character isn't in the font cut. See "The font" in GRAPHICS_AND_SOUND.md.
- **Stuck in the launcher:** hold START while switching on to boot plain ARK, or use START → Back room → Classic menu.
