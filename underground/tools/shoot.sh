#!/bin/bash
# Take automated screenshots of the desktop build.
# usage: tools/shoot.sh "<script>" [VAR=value ...]     e.g. tools/shoot.sh "w60,s:title" UG_START=flat
# Shots land in shots/<name>.png (needs ImageMagick for the PNG conversion; otherwise you get .ppm files).
cd "$(dirname "$0")/.."
mkdir -p shots
script="$1"; shift
env "$@" UG_SCRIPT="$script" ./underground
for f in shots/*.ppm; do [ -f "$f" ] && command -v convert >/dev/null && convert "$f" "${f%.ppm}.png" && rm "$f"; done
exit 0
