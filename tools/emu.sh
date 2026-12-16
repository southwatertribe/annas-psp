#!/bin/bash
# Run the PSP build in PPSSPP under a virtual X display and drive it with keys.
# usage: tools/emu.sh "<steps>"   steps: w<ms> | s:<name> | k:<xdotool key>   (shots go to shots/emu_<name>.png)
cd "$(dirname "$0")/.."
export DISPLAY=:77
Xvfb :77 -screen 0 1024x768x24 >/dev/null 2>&1 & XV=$!
sleep 1
SDL_AUDIODRIVER=dummy /opt/dl/ppsspp/build/PPSSPPSDL ~/.config/ppsspp/PSP/GAME/LANTERN/EBOOT.PBP > /tmp/ppsspp.log 2>&1 & PP=$!
IFS=',' read -ra ST <<< "$1"
for s in "${ST[@]}"; do
  case "$s" in
    w*) sleep $(echo "scale=3; ${s:1}/1000" | bc) ;;
    s:*) import -window root "shots/emu_${s:2}.png" ;;
    k:*) xdotool keydown "${s:2}" 2>/dev/null; sleep 0.12; xdotool keyup "${s:2}" 2>/dev/null ;;
  esac
done
kill $PP $XV 2>/dev/null; wait 2>/dev/null
