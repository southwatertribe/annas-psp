# Screens, buttons and how to add things

Everything here lives in `src/ui.c`. Coordinates are PSP pixels: the screen is **480 × 272**, (0, 0) is the top-left.

## The screens

| Screen (`S.sc`) | Draw / update | What it is | Buttons |
| --- | --- | --- | --- |
| `SC_BOOT` | `draw_boot` | Lantern lights, 灯 stamp, "for Anna", chime. 3.3 s. | any button skips |
| `SC_HOME` | `draw_home` / `update_home` | Contents page, lantern panel, battery dog | ↑↓ move · ○ open · SELECT dog trots by |
| `SC_GAMES` | `draw_games` / `update_games` | The shelf: tabs, list, cover panel, launch animation | ↑↓ move · L/R or ←→ tab · ○ play · △ favourite · × home |
| `SC_PHOTOS` | `draw_photos` / `update_photos` | Contact sheet, 4 × 2 visible, scrolls by rows | d-pad move · ○ look closer · × home |
| `SC_PHOTO` | `draw_photo` / `update_photo` | One photo on a print | ←→ or L/R turn · × back to sheet |
| `SC_LETTERS` | `draw_letters` / `update_letters` | Envelopes; dated ones stay sealed | ↑↓ move · ○ open · × home |
| `SC_LETTER` | `draw_letter` / `update_letter` | The letter page rises; 愛 seal | ↑↓ scroll · × fold back |
| `SC_CLOSET` | `draw_closet` / `update_closet` | Dress the dachshund | ↑↓ scarf/hat row · ←→ change · ○ wear it · × home |
| `SC_CUTS` | `draw_cuts` / `update_cuts` | Cutscenes she has seen in Toffee Underground, "N of 12 found"; empty page says to play the game | ↑↓ move · ○ play · × home |
| `SC_LEAVING` | `draw_center_note` | "Off to the music player" / classic menu, then the XMB after 1.2 s | × cancels (desktop) |
| `SC_INGAME` | `draw_center_note` | Desktop only: stands in for a running game | × back |
| back room | `draw_back` / `update_back` | **An overlay, not a screen**: drawn on top of whatever screen is open when `S.back != 0` | START anywhere opens · ↑↓ · ○ go · × or START close |

How they connect:

```
 BOOT ──► HOME ──01──► GAMES ──○──► (launch) ──► the game ──HOME──► back to GAMES (resume)
           │  ──02──► CUTS ──○──► Toffee Underground plays the scene ──► back to CUTS (resume -2)
           │  ──03──► PHOTOS ──○──► PHOTO
           │  ──04──► LETTERS ──○──► LETTER
           │  ──05──► CLOSET
           │  ──06──► Toffee Underground (always open; shake + note if it isn't on the stick)
           └─ START ─► back room overlay: Classic menu → LEAVING → XMB · Sleep · About
```

## How a screen works

Each screen has two functions:

- **`draw_x()`** draws the whole screen every frame from the current state. It never changes state.
- **`update_x(const int *p)`** looks at `p[B_…]` (buttons pressed this frame) and changes state: moves a selection,
  calls `go(SC_…)` to switch screens, plays `sfx(…)`.

`ui_update()` decides who gets the buttons, in this order: boot → leaving/in-game → a running launch animation →
the back room (if open) → START opens the back room → the current screen's `update_*`.
`ui_draw()` calls the screen's `draw_*`, then the back room on top if it's open.

### Helpers you'll use in every screen

| Helper | Does |
| --- | --- |
| `go(SC_X)` | Switch screen. Resets the "opened at" timer, so the new screen fades up like ink (automatic, see below). |
| `sfx(SFX_OPEN)` | Play a sound. List in `ui.h`: `SFX_MOVE0…7` (koto notes), `OPEN` (chime), `BACK` (paper), `NO`, `YIP`, `YIP2`, `STAMP`, `BOOT`. |
| `say("text", x, y, ms)` | Show a small ink speech box for `ms` milliseconds. The screen's `draw_*` must call `bubble()`. |
| `shake_at(i)` | Shake row `i` for 0.4 s and play `SFX_NO`. In `draw_*`, add `shake_dx(i)` to that row's x. |
| `wrapi(v, n)` | Wrap a selection index around (`-1` → `n-1`). |
| `stripe()`, `label("NO.0X · …")`, `hint("○ open · × home", SUB)` | The coloured top stripe, the small grey issue label, the bottom button hint. |
| `noren(x, w, y)` | The striped awning, swaying gently. |
| `seal(cx, cy, r, "遊", bg, fg, since)` | A round hanko stamp that lands in three steps. `since` = ms since it should land (usually `NOW - S.sel_t`). |
| `lantern()` | The whole right-hand ink panel with lantern, date, clock and snow. |
| `dog(x, y, scale, length, scarf, hat, sleeping, wagging)` | The dachshund. `batt_dog()` draws the battery one. |
| `ellipsize(text, size, maxw, out, n)` | Cut text with "…" so it fits a width. |

`NOW` is the current time in ms. `S.enter` is when the screen opened; `S.sel_t` is when the selection last moved
(stamps use it to re-land).

### The ink-in fade

`ui_draw()` sets `g_alpha` (0→1) and `g_dy` (4→0 px) for the first 350 ms after `go()`. Every drawing call multiplies
by them, so any screen fades up and settles without doing anything. `SC_BOOT` and `SC_LETTER` switch it off because
they have their own entrance.

## Recipes

### Change words, colours or positions

Find the `draw_*` function and edit the call. For example, the home greeting is in `draw_home`:

```c
const char *greet = h < 5 ? "Still up," : h < 12 ? "Good morning," : ...;
text(18, 30, greet, 16, INK, 1, 0);     // x, y, text, size, colour, opacity, letter spacing
```

Colours are the palette names in `gfx.h` (`INK`, `WASHI`, `TOM`, `MUS`, `TEAL`, `ROSE`, `GREY`, `LINE`, `SUB`).
For new Japanese characters, also update the font (GRAPHICS_AND_SOUND.md).

### Change what a home line opens

The six lines are the `HOME[]` table near the top of `ui.c`:

```c
{"02", "Cutscenes", "映", "", TEAL, 0, SC_CUTS},
//  number, name, stamp, (unused), tab colour, dark text on stamp?, screen to open
```

The special case is in `update_home`: line 06 launches Toffee Underground (`play_her_game`).
The music line was replaced by Cutscenes on 2026-12-18; the music player is still on the XMB via the back room's Classic menu. Point a line at a different `SC_…` to open another screen.

### Add a 7th home line

1. Add an entry to `HOME[]` and change `HOME[6]` to `HOME[7]`.
2. In `draw_home` and `update_home`, change the `6`s in the loop and in `wrapi(…, 6)` to `7`
   (better: use `(int)(sizeof HOME / sizeof HOME[0])`).
3. Lines are 22 px apart starting at y = 82, so a 7th line ends at y = 236 and collides with the battery dog at
   y ≈ 214. Move the list up (e.g. start at 72 and shorten the greeting gap) or make rows 20 px.

### Add a new screen

Say, a "Calendar" for line 06:

1. Add `SC_CALENDAR` to the `Screen` enum at the top of `ui.c`.
2. Write the two functions, using an existing screen as a template (`draw_letters`/`update_letters` is a simple one):

   ```c
   static void draw_calendar(void) {
       stripe();
       label("NO.06 · CALENDAR");
       text(18, 40, "Hello", 16, INK, 1, 0);
       hint("× home", SUB);
   }
   static void update_calendar(const int *p) {
       if (p[B_X]) { sfx(SFX_BACK); go(SC_HOME); }
   }
   ```

3. Add `case SC_CALENDAR: update_calendar(p); break;` to the switch in `ui_update`, and
   `case SC_CALENDAR: draw_calendar(); break;` to the switch in `ui_draw`.
4. Point a `HOME[]` entry at `SC_CALENDAR`.
5. Any state the screen needs (a selected index, a timer) goes in the `S` struct.

### Add a button action

In the screen's `update_*`, check another button: `if (p[B_SQ]) { … }`. The names are in `plat.h`:
`B_UP B_DOWN B_LEFT B_RIGHT B_O B_X B_TRI B_SQ B_L B_R B_START B_SELECT`. HOME is owned by the PSP itself
(it opens the "quit" dialog), so we never see it.

### Add an animation

Compute it from time inside `draw_*`. Patterns already in the code:

```c
float t = ease_out((NOW - S.enter) / 400.f);          // 0→1 over 400 ms, slowing down at the end
int step = (NOW - S.enter) >= 280 ? 4 : (NOW - S.enter) * 4 / 280;   // 4 stepped frames, stop-motion style
float glow = 0.88f + 0.12f * (1 - cosf(NOW / 4000.f * 6.2831853f)) / 2;  // breathe every 4 s
```

The design language prefers **stepped** motion (3–6 frames, like stop-motion) for things that land or slide, and smooth
motion only for breathing and fading.

### Save something new

Add a field to `Data` in `data.h`, write it in `data_save()` and read it in `load_save()` (both in `data.c`) as one
`key value` line. Call `data_save()` when it changes. See DATA_AND_LAUNCHING.md.
