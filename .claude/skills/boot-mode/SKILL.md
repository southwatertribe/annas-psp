---
name: boot-mode
description: Check or switch whether Anna's PSP boots into Lantern Market, or copy the latest build onto the PSP memory stick, while the stick is mounted on this Mac. Use for "make Lantern the boot screen", "turn Lantern off", "back to the normal XMB", "put the new build on the PSP", "is Lantern on?".
---

# Boot mode for the PSP memory stick

Everything goes through `tools/boot-mode.sh` in this repository. It finds the stick by itself (any volume under
`/Volumes` with `PSP/SAVEDATA/ARK_01234`), so there's nothing to configure.

## Steps

1. Run `tools/boot-mode.sh status` first and tell Danny what it reports, in one or two plain sentences.
   - If it says no stick was found, ask him to plug it in (PSP in USB mode, or the card in a reader) and stop.
   - If more than one stick is mounted, ask which one and pass `--stick /Volumes/NAME` from then on.
2. Do what he asked:
   - **Boot into Lantern:** `tools/boot-mode.sh on`
   - **Back to the normal XMB:** `tools/boot-mode.sh off`
   - **Put the new build on the stick** (boot mode unchanged): first make sure the build is current with
     `make && tools/package.sh` (needs the pspdev toolchain on PATH, see DEVELOPING.md), then `tools/boot-mode.sh update`.
   - Add `--eject` when he says he's done and wants to unplug.
3. Run `status` again and confirm the result to him.

## Rules

- `on` keeps ARK's own menu as `VBOOT_ARKMENU.PBP`; `off` puts it back. Never delete either file yourself.
- The script never touches her `config.txt` (except creating it when missing), `save.txt`, photos or letters. Don't
  copy `dist/stick` wholesale onto a stick that's in use; that would reset her settings.
- If something fails, show the script's error message and stop. Don't edit `SETTINGS.TXT` or move PBP files by hand.
- Remind him: if the PSP ever fails to start, holding START while switching on boots the normal XMB.
