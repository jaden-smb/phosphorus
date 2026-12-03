# 04 — End-to-end game test: "Phosphorus Adventure"

## Environment and method

- `make studio` (incremental relink, zero warnings) → `build/phxstudio`.
- Studio was run as a real SDL window on the Wayland session with `--scale 1`. Input came from Studio's
  documented `--script` facility (`click`, `drag`, `key`, `type`, `shot`), which feeds the same widget input
  path as a real pointer and keyboard. Each step was a fresh launch reopening the saved project, so every
  result below also exercises save → reopen.
- The running **game** window (opened by Run > Play) was driven by sending key-state events to that one window
  through the compositor, and captured with a region screenshot of that window only.
- The Studio configuration directory was redirected so the user's recent-project list was not touched.
- The test project lived in a temporary directory outside the repository and was compared against an
  untouched copy of the freshly generated template.
- Strict rule kept: no project file was edited by hand, no C++ was written, no terminal command performed an
  authoring step. The terminal was used to launch Studio, read saved files back, and run gates.

Limits: audio was never listened to. The temporary directory holding the project and ~70 screenshots was
withdrawn before the end of the session, so **screenshots are not attached**; see [evidence](evidence/README.md).
The step that would have unpacked and launched the Linux export outside the project was not executed.

## Gates run

| Command | Result |
|---|---|
| `make check` | exit 0; all suites; `depcheck: OK (33 edges, acyclic, layering respected)`; `project-check` passed on PC, GBA and PSP profiles incl. 1000 reload cycles |
| `make determinism` | `DETERMINISM PASS (17 suite outcomes + the rendered frame identical across tiers)` |
| `make sanitize` | `SANITIZE PASS (full check suite clean under ASan+UBSan)` |
| `make release`, `win`, `size-gate`, `psp` | not run |

## Strict GUI-only ledger

| # | Operation | Expected | Observed | Result |
|---|---|---|---|---|
| A1 | Launch with no project | Picker | Picker with New / Open, examples list | PASS |
| A2 | New project… → name, typed location → Create | Project on disk, opened | 19 asset files, `src/main.cpp`, `phxproject.json` with 11 launches; Explorer and welcome page shown | PASS. Location field defaults to `examples` (inside the engine checkout); there is no folder browser |
| A3 | Run > Play on the untouched project | Playable | Built, baked, window opened in ~40 s; title → level → dialogue with choices → pause → coins (incl. the 5-value override) → death/lives → win → restart all seen | PASS |
| B1 | File > New tilemap… (name, folder `assets`, 48×20, tileset `tiles.png`) | New map opens | Created and opened | PASS. Folder defaults to the project root ("(repo root)"), which the bake ignores (F-07) |
| B2 | Set collision on 5 tiles | Saved as tile properties | Saved; identical to template's | PASS. A new map starts with **no** flags even when it reuses a flagged tileset (F-09) |
| B3 | Paint ground, platform, bricks, spikes with the rectangle tool | Cells set | First attempt painted the wrong cells: a reopened map is positioned differently from a just-created one and its left edge sits under the tool strip. After clicking **fit**, correct | PASS with defect F-11 |
| B4 | Layers: add, move below, rename, parallax 0.5, paint | Backdrop layer | Saved as `back` with `parallaxx: 0.5` | PASS. "+ add" makes the new empty layer the collision layer until moved (F-10) |
| B5 | Spawns: place player, coins, enemies, others with T | Spawns saved | 9 spawns saved | PASS for placement |
| B6 | Choose own prefab types (`bat`, `flag`, `npc`, `door`) in the "place" list | Listed | **Only `player, coin, enemy, spike` plus types already in the map.** Same in the untouched template | **FAIL — F-05** |
| B6w | Workaround inside the GUI: place a placeholder, retype its `type` field | Type changes | Worked | PASS (workaround) |
| B7 | + property on a spawn (`Hazard_sound`=`hurt`; `PlatformerController_speed`=90 float) | Saved as Tiled properties | Saved | PASS. Property names are free text |
| C1 | Prefab table: duplicate record, rename, edit fields in the Record inspector | New prefab rows | `bat`, `flag`, `npc` rows saved | PASS |
| C2 | Tick a component for the new `bat` (untick/retick Patrol) | Columns for `bat` | `Patrol_speed` column created with 30 for `bat` **and 0.0 for every other row**; `bat`'s existing `Patrol_range` reset 24 → 32 | **FAIL — F-04** |
| C3 | Click an unset field ("speed = -") to give it a value | Editable | Nothing happens | FAIL (F-12) |
| C4 | Player movement speed, jump | Configurable | Yes, via column or spawn property | PASS |
| C5 | Input bindings, collision shape editing, gravity | Configurable | No UI exists | NOT POSSIBLE |
| D1 | Collectibles, hazards, patrol enemy, checkpoint, exit, talk NPC | Stock behaviours | All placed and seen running | PASS |
| D2 | Enemy that can be defeated; health; "collect N to open the door"; timer | Configurable | No behaviour, rule or condition exists for these | **NOT POSSIBLE — F-01** |
| E1 | Flow table: duplicate the level row, set name/map/text/music | New level in sequence | Saved; level 2 followed level 1 | PASS. Cells are free text with no validation or pick-lists |
| E2 | Main menu with items; pause menu; custom HUD; victory/game-over layout | Authorable | Title/end are text plus a hard-coded "PRESS START"; pause is a hard-coded "PAUSED"; HUD is one counter and lives | **NOT POSSIBLE — F-02** |
| F1 | New sprite → paint in pixel editor → save | PNG + `.sprdef` | Saved; flag appeared in game | PASS (same reopen-view shift as B3) |
| F2 | New sound effect, New song | Files created | `hurt.sfx`, `cave.song` created and baked | PASS; not auditioned. These two "New" items are missing from the File menu |
| F3 | Dialogue editor: new conversation, two lines, an `if` and two `do` | Saved | Saved exactly as typed | PASS |
| G1 | Play the authored game | Runs | Level 2 banner, terrain, parallax, sprites, NPC dialogue, moving `bat`, win screen | PASS |
| G2 | Runtime inspector | Entity values | F1 overlay showed components; F5 pause; live edit of Transform moved the player | PASS |
| G3 | Save/load, restart menu | Present | No save feature; restart only by reaching an end screen | NOT POSSIBLE — F-03 |
| H1 | Run > Export for PC | `dist/` folder + zip | `phosphorus_adventure-linux/` (executable, `build/*.phxp`, README) + 858 KB zip | PASS (artifact) |
| H2 | Run > Export for GBA | ROM + zip | `phosphorus_adventure.gba` + 359 KB zip | PASS (artifact) |
| H3 | Launch the export outside the project, without Studio | Plays | **Not executed** | UNVERIFIED |
| H4 | Windows, PSP export | — | Toolchains absent; PSP buttons greyed out | UNVERIFIED |

## Runtime observations of the authored game

- Spawn property → component → runtime: inspector showed `PlatformerController speed 90.00` in level 2 and
  `70.00` in level 1.
- F-04 at runtime: the template slime stood still at x = 100 in every frame after the `bat` edit; before the
  edit it patrolled.
- Checkpoint: after moving the player onto the flag and walking into spikes, three deaths occurred within the
  0.6 s key hold. That is consistent with respawning at the flag 24 px from the spikes, but is indirect.
- Game over → Start → level 1, as the `gameover` row's `next` says.

## How far Studio alone went

Everything in the acceptance concept that the eight stock behaviours and four screen kinds cover was built
without code. **The first operation that required code was "make a main menu"** (E2); the first that required
knowledge of internals to get around a bug was B6.

## Diagnostic path (not GUI results)

- gdb breakpoints inside `StudioHost::prefab_types` showed `assets/prefabs.json` reached the loop but was
  never classified as a table: the path is built with `s->root` (engine checkout) instead of the project root.
- Source reading established the F-04 mechanism (`engine/runtime/src/level.cpp:238`).
