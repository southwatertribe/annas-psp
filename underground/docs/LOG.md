# Toffee Underground: log

What happened and what was decided, newest at the bottom. One short entry per working session.

## 2026-12-16
- Picked Toffee Underground from five concepts. Designed story, cast, layers, run loop, progression, controls, graphics and sound with Danny (see `DESIGN.md`).
- Neighbours: Lupe (Cellar), Greg/Grisha (Pipes), Mercedes (Metro), Sammy (Frozen Spring), Anna (Deep Garden).
- Code goes in `underground/` at the root of the launcher repo.

## 2026-12-17
- Built milestone 1, the Cellar slice. Checked every screen on the desktop build and the title, flat and a run in PPSSPP.
- PSP makefile is `Makefile.psp` (tools can't write a file called `Makefile` in this repo).
- Copied `EBOOT.PBP` to the stick at `PSP/GAME/UNDERGROUND/`. First real-PSP playtest started.
- Set up this tracking: `DESIGN.md`, `ROADMAP.md`, `CHANGES.md`, `LOG.md`, and `CLAUDE.md` for agents.
- Danny played all of milestone 1 on the PSP. Changes #5 to #7: window smoke prompt, a proper smoke scene (cut to a camera outside the block), and a developer menu (SELECT) with `DEV=0` for Anna's copy.
- Change #8: shelf cards for lost things (hand-drawn picture + description). Now a rule for every layer.
- Change #9: bark and howl at the moon before the match in the window smoke scene.
- Change #10: built milestone 2, the Old Pipes. Floors are numbered straight through (1-4 Cellar, 5-8 Pipes). Decided with Danny: Momo's death opens a drain (ladder home keeps everything, the drain goes on), a slide scene joins the layers, and Greg's service shaft is the shortcut from the flat.
- Prices: Greg's tools 30 / 60 (lamp), 35 / 70 (shovel), 50 (steam boots). Foreman 40 HP. Steam boots make vent steam harmless, including the Foreman's main valve: watch this in playtesting.
- Checked on the desktop build: every Pipes screen, both rats, vents, Greg's talks and shop, the dig choice, the cards, the Foreman fight, his death and homecoming, the slide. Checked in PPSSPP: flat with Greg, dig choice, a Pipes floor. Not checked: real PSP, sound by ear.
- First PSP playtest of the Pipes: very laggy (change #11). Rule from now on: no sinf/cosf per sample in `audio.c` music (use `fsin`), and keep phases wrapped. Added a speed readout and a music switch to the developer menu to check speed on the real PSP. Name tag is Grish (#12).
- Danny confirmed the Pipes lag is gone on the PSP after change #11. Change #13: Grish redrawn (longer fat face, stubble, no moustache, GRISH name patch in the portrait and on the model).
- Change #14: built milestone 3, the Metro (floors 9-11, Chief Inspector on 12). Prices: permits 40 / 60 / 35 / 30. Chief 50 HP. The fine is 4 cigarettes. Triangles per frame 3,500-3,800 on Metro floors, about 1,900 in the ticket hall.
- Checked on the desktop build: Metro floors, trolley, inspector and busker, Mercedes' bench talk, the brick arch (with and without the shovel), handcar ride, Chief fight and death, win screen, homecoming, permits shop, night permit switch, dig choice with three starts, paged shelf, green card, developer menu. Checked in PPSSPP: flat with Mercedes, dig choice, Metro floor 1. Not checked: real PSP, sound by ear, the Chief and the ride in PPSSPP.
- Change #15: Danny wants a reminder after the final level to ask about the inspector rats and their mechanic (CHANGES #15).
- Change #16: built milestone 4, the Frozen Spring (floors 13-15, Ice Ataman on 16). Prices: Sammy's moves 40 / 50 / 45 / 60. Ataman 60 HP. Triangles per frame about 2,400-3,300 on ice floors, about 2,100 on the lake.
- Checked on the desktop build: ice floors, both rats, icicles, holes with and without the jump, wall kick, Sammy's bench talk, turnstile prompts, ice slide, Ataman fight (aim, charge, dizzy, drill), his death and the frozen statue, win screen, homecoming, Sammy in the flat and her shop, dig choice with four starts, her shelf page and a card, developer menu. Checked in PPSSPP: flat with all four neighbours, Sammy's visit talk, dig choice, ice floor 1. Not checked: Ataman and ice slide in PPSSPP, sound by ear, how the ice feels on the real PSP.
- Fixed while testing: a roll that ended against snow counted as falling in a hole ("Splash!"). The check now only runs after a jump.
- Change #17: built milestone 5, the Deep Garden and the ending (floors 17-19, the Chairman on 20). Prices: Anna's lantern colours 30 each. Chairman 45 HP, dazzled for 6 s. Triangles per frame about 3,700-4,200 on Garden floors (the highest so far; trim if the PSP slows), about 1,900-2,100 in the boiler room.
- Checked on the desktop build: Garden floors, lantern lighting, the pool ring round the hatch, clerk and stoker, Anna's first talk with the green card, the dive, the Chairman (spit, sweep, tink, dazzle, gavel, bites landing, death), all four ending scenes, the flat with Anna, her shop, the letter replay, both shelf cards, the window scene with Anna, dig menu with five starts, night shift and records, developer menu. PPSSPP: Garden floor 1, the flat with Anna, her shop, the letter.
- Not checked: the revive at a lantern, Anna's talks 2-4, the duck pocket item, a night-shift guardian; the Chairman, dive, roof and credits in PPSSPP; sound by ear; anything on the real PSP.
- Fixed while testing: a pounce that ended inside something solid that was not water said "Splash!". Dig menu rows overlapped with five starts. Anna stood on the hole, then behind Lupe; she is by the right wall now.
- Change #18: Anna is a photographer now (Danny: she is one in real life). Change #19: `docs/SCRIPT.md` lists every line in play order with ids; regenerate with `python3 tools/make_script.py`. Change #20: `docs/VOICE.md` started for the dialogue rewrite with Danny.
- Change #21: Momo redrawn as a Maine Coon, model and portrait. Momo floor draws about 2,000 triangles, as before. Added `UG_VIEW=momo` (desktop only) to look at a model up close.
- Change #22: bigger Christmas flat (13x9). Positions in game.c: LUPE 8.3,2.4; GREG 4.25,1.75; MERC 1.15,3.1; SAMMY 6.6,7.0; ANNA 11.0,6.7; dog bed 3.3,7.9; tree 11.7,1.3; sofa on the right wall; TV 9.9,0.5. Bulbs are single quads to keep the triangle count down. Checked: desktop screenshots, the window smoke scene, Mercedes' shop, PPSSPP render.
- Change #23: Grish is Greg everywhere except the GRISH patch on his portrait.

## 2026-12-18
- Change #24: way-down hints and guardian-room starts. game.c: `guardian_dead()`, `way_blocked()` (declared in ug.h), `way[]` table (layer -> item bit, seller shop_who), L_WAY_GREG/MERC/SAMMY, `!` marker in flat_hud, shop greeting and mustard row, dig menu `dig_boss[]` toggle. run.c: reworded blocked prompts, `way_hint` dialogue after boss_down. Checked on desktop: Foreman death -> hint lines; arch prompt; flat with Greg (line, marker, shop row); four markers/rows; dig menu toggles; dig into the Chief's hall (Chief gone, ladder home). PSP EBOOT builds clean (809,800 bytes).
- Change #25: pickup popup for lost things. run.c `found_card`/`found_t` pause run_update and draw `thing_card(i, 1, t)`; game.c card_draw now calls `thing_card(shelf_sel, 0, 0)`; audio.c `f_found`/S_FOUND; `UG_WARP=lost`. Checked on desktop: popup for ribbon, whistle, photograph; ○ closes it and play goes on. PSP EBOOT builds clean (813,200 bytes).
- Change #26: combat feel. draw.c: P_DROP (falls, leaves a splat), P_FLASH (additive pop), Splat ring buffer drawn in fx_draw_blend (2 quads each, lit), fx_spray/fx_splat/fx_flash. run.c: Feel table + impact(), strike() takes a move, hitstop/kick_x/kick_z/hurt_t, red edge vignette. Desktop: bite, combo, charged bite, pounce screenshots; tris 3,674-3,690 on Cellar 1 with stains. PSP EBOOT builds clean (820,504 bytes). Not checked in PPSSPP or on the PSP: how the freeze feels at 60 fps, additive flash on sceGu.
- Changes #27, #28: Elorea and Miyagi drawn (tiny_text gained E L O W T D Y and space), things/returns/windowsill added; lost things now show in levels as sprites of their drawings (sheet built in draw.c at init from art_pix; transparent = palette 0, 2, 3). Checked on desktop: sprites on Cellar, Pipes, Metro, Ice, Garden floors; Miyagi popup card; flat windowsill with everything returned. PSP EBOOT builds clean.
- Change #31: hit stop out; Feel table now has stun and sound per move; audio.c f_crunch/f_thud/f_pop (bit-crushed square + held noise, pre-synthesised). Desktop bite/combo screenshots fine. PSP EBOOT builds clean (834,488 bytes).
- Change #20 finished: dialogue pass with Danny scene by scene. Changed: L_FIRST_VISIT.1, L_G3.1 (no Mama), lighter engraving and L_LIGHTER, L_M3.2 (his words), L_A1.1 cut. Everything else kept. See docs/VOICE.md.
- Change #32: reunion cutscene (run.c reunion_start/place/update/end/draw_2d, cs_* state, camera pulls in via cz). Test: UG_START=run18 UG_WARP=bench, then ○ (sv.anna must be 0). Desktop screenshots of every beat. Fixed blend for 2D overlays in run_draw (d_blend(1) around vignette/cutscene).
- Change #33: Anna's floor hatch lock (run.c anna_lock, blk_t popup, "?" via world_to_screen, m_toffee pose 3 wag, audio.c f_huh S_HUH). Desktop: popup and ? on run18 hatch, normal "go deeper" on run17, sniff points to Anna. PSP EBOOT builds clean (848,576 bytes).
- Change #34: shelf counter uses LOST_COUNT (23) instead of a hard-coded 80; docs updated.
- Change #35: Chispa smoke secret (L+R+△ by her bed) + bed moved clear of the hole. Desktop: every beat of the scene, trigger from the flat, return next to the bed. PSP EBOOT builds clean (871,760 bytes). Not checked in PPSSPP/PSP: the extra light count on the stoop.
- Change #36: Chispa wanders (chw state in game.c), prompt added, bed moved to x 8.8. Desktop: wandering, prompt, trigger, return. PSP EBOOT builds clean.
