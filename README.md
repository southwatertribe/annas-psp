# Lantern Market

A custom launcher for Anna's PSP-3000 (6.61, ARK-4). It replaces the XMB as the first thing she sees: a magazine-style
contents page with a paper lantern, her games shelf, photographs, letters, a closet for the dachshund, and a back room
with the normal PSP menu.

Written in C with SDL2. The same code builds for the PSP and as a desktop app on your Mac for quick testing.

## Docs

| Doc | For |
| --- | --- |
| [ARCHITECTURE.md](ARCHITECTURE.md) | **Start here.** How the pieces fit, the file map, what happens each frame, at power-on and when a game starts. |
| [DEVELOPING.md](DEVELOPING.md) | Setting up your Mac, the desktop test build, building for the PSP, updating the stick, troubleshooting. |
| [SCREENS.md](SCREENS.md) | Every screen and its buttons, the helpers, and recipes: change text, add a home line, add a screen, animate. |
| [GRAPHICS_AND_SOUND.md](GRAPHICS_AND_SOUND.md) | Drawing shapes and text, the palette, the font cut, sounds, covers and photos. |
| [DATA_AND_LAUNCHING.md](DATA_AND_LAUNCHING.md) | The stick layout, `config.txt`, `save.txt`, how games are found and launched, photos, letters. |
| [INSTALL.md](INSTALL.md) | Putting it on the memory stick and making it the boot screen. |

The design it follows is the clickable prototype in `docs/prototype.html` (open it in a browser).

## Quick start

```sh
# desktop test build (brew install sdl2 sdl2_ttf sdl2_image sdl2_mixer)
python3 tools/make_test_stick.py ms0
make -f Makefile.linux && ./lantern

# PSP build, copied straight onto the stick ("NO NAME") and ejected
tools/deploy.sh
```

## Credits

- Font: [DotGothic16](https://fonts.google.com/specimen/DotGothic16) by Fontworks, SIL Open Font License 1.1.
- Game launching follows ARK-4's own menu ([PSP-Archive/ARK-4](https://github.com/PSP-Archive/ARK-4)).
- Sounds are synthesised by `tools/make_sounds.py`.
