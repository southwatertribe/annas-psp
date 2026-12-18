#!/bin/bash
# Linux only (used for automated checks): run the PSP build in PPSSPP under a virtual display and drive it with keys.
# usage: tools/emu.sh "<steps>"   steps: w<ms> | s:<name> | k:<xdotool key> | h:<key>:<ms>   (shots go to shots/emu_<name>.png)
# PPSSPP default keys: arrows = d-pad, z = cross, x = circle, a = square, s = triangle, q = L, w = R, space = start
cd "$(dirname "$0")/.."
PP_BIN=${PPSSPP:-/opt/dl/ppsspp/build/PPSSPPSDL}
export DISPLAY=:78
Xvfb :78 -screen 0 1024x768x24 >/dev/null 2>&1 & XV=$!
sleep 1
mkdir -p shots /tmp/ug_psp && cp EBOOT.PBP /tmp/ug_psp/ && rm -f /tmp/ug_psp/save.txt
[ -n "$UG_SAVE" ] && cp "$UG_SAVE" /tmp/ug_psp/save.txt     # optional: start from a given save file
SDL_AUDIODRIVER=dummy "$PP_BIN" /tmp/ug_psp/EBOOT.PBP > /tmp/ppsspp.log 2>&1 & PP=$!
IFS=',' read -ra ST <<< "$1"
for s in "${ST[@]}"; do
  case "$s" in
    w*) sleep $(echo "scale=3; ${s:1}/1000" | bc) ;;
    s:*) import -window root "shots/emu_${s:2}.png" ;;
    k:*) xdotool keydown "${s:2}" 2>/dev/null; sleep 0.12; xdotool keyup "${s:2}" 2>/dev/null ;;
    h:*) IFS=':' read -r _ key ms <<< "$s"; xdotool keydown "$key"; sleep $(echo "scale=3; $ms/1000" | bc); xdotool keyup "$key" ;;
  esac
done
kill $PP $XV 2>/dev/null; wait 2>/dev/null
