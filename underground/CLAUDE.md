# Working on Toffee Underground

This folder is Anna's game, a Christmas gift from Danny. Before any change, read:

1. `docs/DESIGN.md`: what the game is. Follow it; if a request contradicts it, ask Danny.
2. `docs/ROADMAP.md`: milestones and what is built.
3. `docs/CHANGES.md`: Danny's open change requests.
4. `README.md`: how to build, run, and test (keys, `UG_*` test shortcuts, file map).

When you finish a piece of work:
- Tick it in `ROADMAP.md` (`[x]` checked, `[~]` built but not tried on the real PSP).
- Set its row in `CHANGES.md` to `done (date)`; add a row for any new request Danny makes, even if it waits.
- Add a short dated entry to `docs/LOG.md` (what changed, what was decided).
- If a design decision changed, edit `docs/DESIGN.md` too.

Rules:
- Every lost thing needs a row in `src/things.c` (name, owner, where found, description) and a 64x64 drawing in
  `tools/make_assets.py` in the portraits' style, then `python3 tools/make_assets.py`. No lost thing without its card.
- Mac/PSP: `make -f Makefile.desktop && ./underground` to try it; `make -f Makefile.psp` for the EBOOT.
- Keep the same code working on both. PSP-only code goes behind `#ifdef __PSP__`; test shortcuts stay desktop-only.
- Never touch PSP firmware. Everything lives on the Memory Stick (`PSP/GAME/UNDERGROUND/`).
- The launcher (repo root) is a separate program; don't change it from here unless asked.
- Tone: gritty Soviet-cartoon grime, warm underneath. Interface follows the launcher's Lantern Market look (DotGothic16, washi, tomato accents).
- The ending must not point to a real-world present.

## Rewriting dialogue

Danny is rewriting the dialogue with an agent, line by line, so that it sounds like him.

1. Read `docs/VOICE.md` first. It holds what he has said about his voice, and lines he approved or rejected.
2. `docs/SCRIPT.md` is every line in play order, each with an id (`L_A2.1` = array `L_A2`, first line). It is generated: never edit it by hand.
3. Work one scene at a time. Show him the current lines with ids, offer one or two plainer versions, and take his own wording over yours whenever he gives it.
4. To apply a line: edit the string in `src/run.c`, `src/game.c` or `src/things.c`. If a scene gains or loses lines, check the place that plays it (most use `N_LINES`; the `retn[]` table in `game.c` has fixed counts for returned things).
5. Run `python3 tools/make_script.py`, build both targets, and look at one changed line on screen (it must fit 4 rows).
6. Write what you learned about his voice into `docs/VOICE.md`, and log the scenes done in `docs/LOG.md`.
7. Do not touch the letter. Anna is a photographer, not a painter.

