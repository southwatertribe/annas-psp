---
name: boot-mode
description: Build and deploy Lantern Market onto Anna's PSP memory stick ("NO NAME"), or check or switch whether the PSP boots into Lantern. Use for "deploy", "put the new build on the PSP", "make Lantern the boot screen", "turn Lantern off", "back to the normal XMB", "is Lantern on?".
---

# Deploy and boot mode for the PSP memory stick

Two scripts in this repository do the work:

- `tools/deploy.sh` builds (`make`), packages (`tools/package.sh`) and copies the result onto the stick, then ejects it.
- `tools/boot-mode.sh` checks or switches the boot mode (`status`, `on`, `off`, `update`).

The stick mounts as `/Volumes/NO NAME` (with a space: always quote it). Both scripts find it by themselves, falling back
to any volume with `PSP/SAVEDATA/ARK_01234`, so there's nothing to configure.

## Steps

1. **Deploy a new version** (the usual request after a code change):
   `tools/deploy.sh --wait 90`
   - Add `--on` if he also wants Lantern as the boot screen, `--clean` if a `.h` file changed, `--no-eject` if he
     wants to keep the stick mounted.
   - Exit code 3 means the stick isn't connected. The build is still done; tell him to plug the PSP in and choose
     Settings > USB Connection, then run `tools/deploy.sh --no-build --wait 90` once he says it's connected.
   - Exit code 1 with compiler errors means nothing was copied. Show him the first error and offer to fix it.
2. **Check or switch the boot mode:** run `tools/boot-mode.sh status` first and tell him what it reports in one or two
   plain sentences. Then:
   - Boot into Lantern: `tools/boot-mode.sh on`
   - Back to the normal XMB: `tools/boot-mode.sh off`
   - Add `--eject` when he says he's done and wants to unplug.
   - Run `status` again and confirm the result.
3. If more than one PSP stick is mounted, ask which one and pass `--stick "/Volumes/NAME"` from then on.

## Rules

- Keep waits under 100 seconds (`--wait 90`) so the command finishes inside Claude Code's time limit.
- `on` keeps ARK's own menu as `VBOOT_ARKMENU.PBP`; `off` puts it back. Never delete either file yourself.
- The scripts never touch her `config.txt` (except creating it when missing), `save.txt`, photos or letters. Don't
  copy `dist/stick` wholesale onto a stick that's in use; that would reset her settings.
- If something fails, show the script's error message and stop. Don't edit `SETTINGS.TXT` or move PBP files by hand.
- If "Operation not permitted" appears, macOS is blocking access to the removable volume: he needs to allow it for
  the app running Claude Code (System Settings > Privacy & Security > Files and Folders).
- Remind him: if the PSP ever fails to start, holding START while switching on boots the normal XMB.
