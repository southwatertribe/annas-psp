#!/bin/bash
# usage: tools/shoot.sh "<script>"   (runs the desktop build headless and saves screenshots to shots/)
cd "$(dirname "$0")/.."
SDL_AUDIODRIVER=dummy LANTERN_SCALE=1 LANTERN_SHOTS=shots LANTERN_TIME="${LANTERN_TIME:-2026-12-15 18:31}" LANTERN_SCRIPT="$1" \
  timeout 120 xvfb-run -a -s "-screen 0 1280x720x24" ./lantern
