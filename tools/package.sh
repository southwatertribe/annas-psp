#!/bin/bash
# Builds dist/stick/: copy its contents onto the root of the memory stick.
set -e
cd "$(dirname "$0")/.."
rm -rf dist && mkdir -p dist/stick/PSP/GAME/LANTERN dist/stick/PSP/LANTERN/photos dist/stick/PSP/LANTERN/letters
cp EBOOT.PBP dist/stick/PSP/GAME/LANTERN/EBOOT.PBP
cp data/font.ttf dist/stick/PSP/LANTERN/
cp -r data/sfx dist/stick/PSP/LANTERN/
cp data/config.txt dist/stick/PSP/LANTERN/config.txt
cp EBOOT.PBP dist/VBOOT.PBP
echo "dist/ ready"
