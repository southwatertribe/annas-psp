#!/bin/bash
# Shrinks photos so the PSP can show them (it runs out of memory on full-size camera files).
# Usage on a Mac:  tools/prep_photos.sh ~/Desktop/anna-photos  /Volumes/<stick>/PSP/LANTERN/photos
# File names become captions: "03 Ferry, June.jpg" shows as "Ferry, June" (the number sets the order).
set -e
src="$1"; dst="$2"
[ -d "$src" ] && [ -n "$dst" ] || { echo "usage: $0 <folder of photos> <PSP/LANTERN/photos folder>"; exit 1; }
mkdir -p "$dst"
for f in "$src"/*.{jpg,jpeg,JPG,JPEG,png,PNG,heic,HEIC}; do
  [ -e "$f" ] || continue
  name="$(basename "${f%.*}")"
  sips -s format jpeg -s formatOptions 85 -Z 600 "$f" --out "$dst/$name.jpg" >/dev/null
  echo "ok  $name"
done
