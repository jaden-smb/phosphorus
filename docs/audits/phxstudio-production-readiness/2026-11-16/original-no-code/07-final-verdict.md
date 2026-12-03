# 07 — Final verdict

**Can someone who has never seen the source launch `phxstudio`, create a project, build a complete original 2D
game, test it and export it, with no code, no hand-edited files and no terminal?**

**Partially — for one kind of game, and with the export's standalone run still unverified.**

## What the evidence supports

1. **The pipeline is real.** A project was created in a dialog; a second level, a sprite, three prefabs, a
   conversation, a sound and a song were authored by pointer and keyboard; the game was played from the Run
   view through title → level 1 → the new level 2 → win; PC and GBA exports were produced by two button
   clicks. Nothing was patched to make this work.
2. **The engine underneath is in good order.** `make check`, `make determinism` and `make sanitize` pass.
3. **The no-code ceiling is low and hard.** Eight behaviours, four screen kinds, one HUD layout. Health,
   defeatable enemies, conditional doors, menus, pause options, saving, key bindings, window title and
   resolution all need C++. The first acceptance item that could not be done was the main menu.
4. **Two bugs sit directly on the happy path.** Custom prefabs do not appear in the placement list (F-05),
   and adding a component to one prefab silently breaks the others (F-04). A new user will hit both in their
   first hour.
5. **A compiler is still required.** Play and Export run `make` and `g++`. A Game Creator must install a C++
   toolchain even though they never write C++.

## Gates

A PASS · B PASS · **C FAIL** · D PASS (Linux, toolchain installed) · E UNVERIFIED.

## Classification

| Option | Fits? |
|---|---|
| Engine development/debugging tool | Too low — project mode is a real game IDE |
| Functional game editor with limitations | Close, for the template genre |
| **Developer-oriented game creation IDE** | **Best fit today** |
| General-purpose no-code 2D game editor | No — Gate C |
| Production-ready game creation platform | No |

## Distance to the goal

About four focused phases (see [06](06-implementation-roadmap.md)): a week of fixes, then the inspector and
settings, then a rules table with a handful of new behaviours, then menus/HUD and validation. None requires
rearchitecting; each extends the "table read by name, baked offline" pattern the engine already uses well.

## What this audit did not establish

- That the exported Linux game runs outside the project (not executed).
- Anything on Windows or PSP; native GBA rendering of the exported ROM.
- Audible correctness of authored sound and music.
- The Budget/Profiler views, the project picker's recent list, Settings dialogs, the font editor and the code
  editor beyond their presence.
- Screenshots were taken throughout but are not retained with this report.
