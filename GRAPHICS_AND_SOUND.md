# Drawing, text, the font and sounds

## Drawing (`src/gfx.c`)

All drawing uses SDL2's renderer. There are no image files for the interface: the lantern, stamps, awning, envelopes
and the dog are all built from a few shape functions, so they stay crisp and are easy to recolour.

| Function | Draws |
| --- | --- |
| `gfx_clear(col)` | Fill the whole screen. |
| `rect(x, y, w, h, col, a)` | Rectangle. `a` is opacity 0–1. |
| `rrect(x, y, w, h, radius, col, a)` | Rounded rectangle (the dog's body). |
| `circle(cx, cy, r, col, a)` / `ellipse(cx, cy, rx, ry, col, a)` | Filled circle or ellipse. |
| `ring(cx, cy, r, thickness, col, a)` | Circle outline. |
| `tri(x1, y1, x2, y2, x3, y3, col, a)` / `quad4(points, col, a)` | Triangle / four-point shape (the awning stripes). |
| `thickline(x1, y1, x2, y2, width, col, a)` | Straight line of any width. |
| `qbez(x0, y0, cx, cy, x1, y1, width, col, a)` | Curved line (the tail and the scarf). |
| `blit(texture, x, y, w, h, a)` | A picture (game covers, photos). |
| `tex_from_file(path, &w, &h)` / `tex_from_mem(bytes, len, &w, &h)` | Load a PNG/JPG into a texture. |

Colours are `0xRRGGBB` numbers. The palette is defined at the top of `gfx.h`:

| Name | Hex | Used for |
| --- | --- | --- |
| `INK` | `#1C1B22` | text, the right-hand panel, the dog |
| `WASHI` | `#F3EDE1` | paper background |
| `TOM` | `#E4472F` | lantern, stamps, selection |
| `MUS` | `#F2B632` | mustard marks, the dog's default scarf |
| `TEAL` | `#2A8C82` | music tab, stripe |
| `ROSE` | `#F2A7B5` | letters, favourites |
| `GREY` / `LINE` / `SUB` | | secondary text, dividers, hints |

Three globals affect everything that's drawn: `g_alpha` (overall opacity), `g_dx` and `g_dy` (shift). The UI uses them
for the ink-in fade and for sliding panels. If you set them, put them back afterwards (see `draw_back` in `ui.c`).

> **PSP quirk:** on the PSP's SDL renderer, a plain `SDL_RenderFillRect` drawn right after a shape made of triangles
> was being dropped (the dog lost its legs). That's why `rect()` is also drawn with triangles. If you call SDL
> directly, prefer `SDL_RenderGeometry` for flat shapes.

## Text

```c
text(x, y, "Good evening,", 16, INK, 1, 0);   // top-left at (x, y), size 16 px, opacity 1, no extra letter spacing
text_w("Games", 12, 0);                       // width in pixels, without drawing
text_h(12);                                   // line height for a size
text_center(cx, cy, "遊", 10, WASHI, 1, 1);    // centred on a point; last value scales it (used by stamps)
text_vert(x, y, "十二月十五日", 16, WASHI, 1, 2.4f); // top-to-bottom, for the date on the lantern
wrap(text, size, max_width, buf, sizeof buf, lines, max_lines);  // split into lines that fit, returns the count
```

How it's done: each distinct (text, size) is put together once from the baked glyphs in `font.bin` into a white image, cached (512 entries), and
tinted to the requested colour when drawn. So drawing the same words every frame is cheap. Letter spacing above 0
draws one character at a time.

The characters **◀ ▶** aren't in the font, so `text()` draws them as small triangles. Use them freely in hints.

## The font

[DotGothic16](https://fonts.google.com/specimen/DotGothic16) (SIL Open Font License) is a dot-matrix gothic drawn on a
16-pixel grid. It only looks sharp at **16 and 32**. Smaller sizes are drawn from the 16 px glyphs and shrunk
smoothly (sizes above 32 would be the 32 px glyphs scaled up). The design uses sizes 8, 12, 16 and 32.

`data/font.ttf` is a **cut-down copy** (44 KB instead of 1.9 MB) holding only ASCII, accented Latin letters, and the
Japanese characters and symbols the launcher uses. **A character that isn't in the cut draws as nothing.**
To use a new one (say 春 for a spring greeting):

1. Add it to the `EXTRA` string in `tools/make_font.py`.
2. Run `python3 tools/make_font.py`. It warns if DotGothic16 doesn't have the character at all.
3. Run `tools/bake_font.sh` (needs SDL2_ttf and fontTools on the Mac). It renders every glyph at 16 and 32 px into
   `data/font.bin`, checks that strings drawn from the baked glyphs match SDL_ttf pixel for pixel, and packs it.
4. Copy the new `data/font.bin` to `PSP/LANTERN/font.bin` on the stick (`tools/package.sh` and `boot-mode.sh` do).

Why baked (2026-12-18): SDL_ttf pulled FreeType and HarfBuzz into the PSP file, about 2.3 MB that the PSP had to
read on every power-on (it reads the stick at roughly 1.5 MB/s). The launcher no longer links SDL_ttf or SDL_mixer;
`font.ttf` stays in `data/` only as the source for the bake.

The font also holds one hand-drawn glyph, 🙂 (U+1F642, `smile_dot` in `make_font.py`), for the letter the game writes.

## Sounds

The sounds are short WAV files in `data/sfx/`, made by `tools/make_sounds.py` (it synthesises a koto-like pluck, a
glass chime, a paper slide and the little dog yip from sine and triangle waves, so there's nothing to license).
`main.c` loads them from `PSP/LANTERN/sfx/` (the boot chime first, the rest during the intro) and mixes them itself
(`mix_cb`, 12 voices at 3/4 volume). The WAVs are 22050 Hz mono; they are doubled to 44100 Hz stereo when loaded,
which is much faster on the PSP than SDL's converter.

Start-up timing: every start appends a line to `PSP/LANTERN/boot_log.txt` (ms from the PSP's restart to `main()`,
then each step, and the slowest frame in the next 8 s). Toffee Underground adds its own line there too.

| Sound | Plays when |
| --- | --- |
| `move0`–`move7` | moving a selection: each is a note of a Japanese-style scale, so moving through a list plays a little tune |
| `open` | opening anything |
| `back` | going back (paper slide) |
| `no` | something locked |
| `stamp` | opening a home line, saving in the Closet, marking a favourite |
| `yip`, `yip2` | the dog |
| `boot` | the power-on chime, with the yip hidden in its last note |

**To replace a sound** with your own recording: save it as a WAV (mono or stereo, 16-bit, any rate up to 44.1 kHz)
under the same name in `data/sfx/`, and copy it to `PSP/LANTERN/sfx/` on the stick. Nothing else changes.

**To add a new sound:**

1. Put `mysound.wav` in `data/sfx/`.
2. In `src/ui.h`, add `SFX_MYSOUND` to the enum **just before `SFX_COUNT`**.
3. In `src/main.c`, add `"mysound"` at the end of the `names[]` list in `load_sounds()`. The two lists must stay in the
   same order.
4. Call `sfx(SFX_MYSOUND)` where it should play.

**To tweak the generated sounds** (pitch, length, volume), edit `tools/make_sounds.py` and run
`python3 tools/make_sounds.py data/sfx`.

## Pictures

- **Game covers** are each game's own `ICON0.PNG` (144 × 80), read straight out of the ISO or EBOOT the first time the
  game is selected. Games without one get a coloured block with their first letter.
- **Photos** are loaded from `PSP/LANTERN/photos/` when the Photographs screen first shows them. Keep them small
  (`tools/prep_photos.sh` makes them 600 px); anything over 1.5 MB is skipped.
- **`data/ICON0.PNG`** is the launcher's own icon in the XMB's Game menu (144 × 80). Replace it and rebuild to change it.
