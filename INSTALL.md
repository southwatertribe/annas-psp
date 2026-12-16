# Putting Lantern Market on the PSP

Everything goes on the memory stick. Nothing touches the PSP's firmware.

## 1. Try it as a normal app first

1. Plug the stick into your Mac.
2. Merge `dist/stick/` into the stick. Don't drag the whole `PSP` folder: Finder offers to *replace* the stick's
   `PSP` folder, which would wipe her games and saves. Either drag the two folders one at a time
   (`dist/stick/PSP/GAME/LANTERN` into the stick's `PSP/GAME/`, and `dist/stick/PSP/LANTERN` into the stick's `PSP/`),
   or in Terminal (it merges and replaces nothing):

       cd ~/code/lantern-launcher
       ditto dist/stick "/Volumes/NO NAME"   # quotes needed: the name has a space

3. In Terminal run `dot_clean "/Volumes/NO NAME"`. This removes the hidden `._` files macOS leaves behind.
4. Eject, then on the PSP go to **Game → Memory Stick → Lantern Market**.

Things to check: her games appear on the shelf, ○ on a game starts it, and quitting the game with HOME
comes back. As an app, quitting a game goes wherever ARK normally sends you; that changes in step 2.

## 2. Make it the first screen she sees

**Shortcut:** with the stick plugged in, run `tools/deploy.sh --on` (or `tools/boot-mode.sh on`) in this folder. It does every step below for you
(and `tools/boot-mode.sh off` undoes them). The manual steps are here so you know what it changes.

ARK-4 boots whatever is in `PSP/SAVEDATA/ARK_01234/VBOOT.PBP` when launcher mode is on.

1. In `PSP/SAVEDATA/ARK_01234/`, rename the existing `VBOOT.PBP` (ARK's own menu) to `VBOOT_ARKMENU.PBP`.
   Keep it: it's the way back.
2. Copy `dist/VBOOT.PBP` into that folder.
3. Open `SETTINGS.TXT` in the same folder. Change the line `always, launcher, off` to `always, launcher, on`
   (add it if it isn't there).
4. Optional: `always, skiplogos, on` skips the Sony logo at power-on, so the lantern appears sooner.
5. `dot_clean` again, eject, and restart the PSP.

Now the PSP powers on into the lantern, games quit back to the shelf, and **START → Back room → Classic menu**
opens the normal XMB (Wi-Fi, settings, music player).

## If something goes wrong

- Hold **START** while switching on: ARK starts plain, without settings, so you land on the normal XMB.
  Then set `always, launcher, off` again in `SETTINGS.TXT`.
- Hold **R** while switching on for ARK's recovery menu.
- To put ARK's own menu back, delete `VBOOT.PBP` and rename `VBOOT_ARKMENU.PBP` back.

## Adding her photos and letters

- Photos: run `tools/prep_photos.sh <folder of photos> /Volumes/<stick>/PSP/LANTERN/photos` on your Mac.
  It shrinks them so the PSP can open them. The file name becomes the caption.
- Letters: one `.txt` file each in `PSP/LANTERN/letters/`. The format is in README.md.
