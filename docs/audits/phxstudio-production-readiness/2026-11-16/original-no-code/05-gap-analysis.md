# 05 — Gap analysis

Status: **Confirmed** = reproduced in the running Studio or game. **Inspection** = established from source
only. **Risk** = plausible, not reproduced. No P0 was observed.

## P1 — essential workflow gaps

### F-01 Gameplay ends at eight stock behaviours — Confirmed
- **Where:** `engine/runtime/include/phx/runtime/behaviours.h`, `src/behaviours.cpp` (`contacts`, `control`).
- **Repro:** try to author health, a stompable enemy, a locked door, a timer or a moving platform. No
  component, table or field exists.
- **Root cause:** rules are a C++ `if` chain over component types; there is no event/condition/action data.
- **Fix:** a `rules` table evaluated by `Behaviours` (see roadmap phase 3), plus 4–6 more stock behaviours.
- **Validate:** a fixture project that implements "3 hearts, stomp enemies, collect 3 keys to open the exit"
  with data only, run by `project-check` on all three profiles. **Complexity:** L.

### F-02 Screens, menus and HUD are hard-coded — Confirmed
- **Where:** `engine/runtime/src/flow.cpp` (`render`, `update`).
- **Actual:** fixed strings, positions and colours; title = text + "PRESS START"; pause = "PAUSED".
- **Fix:** a `menu` screen kind (rows: label → action `go <screen>` / `resume` / `restart` / `quit`), a pause
  screen reference, and a small `hud` table (element, variable, anchor, x, y, font). Studio: pick-lists in the
  table editor first, a positioned preview later.
- **Validate:** flow suite cases for menu navigation on both scalar tiers. **Complexity:** M.

### F-03 No save/load, input bindings or game settings without C++ — Confirmed (absence), Inspection (APIs exist)
- **Where:** generated `src/main.cpp` (`on_configure`), `FlowOptions`, `phx/input/input.h: remap`, platform
  blob store in `platform.h`.
- **Fix:** read a `game` settings table at start (title, width, height, gravity, button map); add `save` /
  `continue` flow actions that persist the totals and current row through the existing blob store; surface
  the table as File > Settings > Game.
- **Depends on:** F-02 for a Continue item. **Complexity:** M.

### F-04 Ticking a component on one prefab corrupts every other prefab — Confirmed
- **Where:** `tools/phxstudio/ed_table.cpp` (component tick), `engine/runtime/src/level.cpp:238`.
- **Repro:** template project → open `assets/prefabs.json` → duplicate `slime`, rename → untick and retick
  **Patrol** → save → Play. The original slime no longer moves. Saved data: `Patrol_speed: 0.0` on all other
  rows; the edited row's `Patrol_range` reset from 24 to 32.
- **Root cause:** adding a column gives every record a zero cell, and the loader treats a present column as
  authoritative. Re-ticking overwrites existing values with defaults.
- **Fix (tool side, smallest):** when a component column is created, fill it with the C++ default from
  `components.json` for **every** record that lists the component; never overwrite an existing cell on tick.
- **Validate:** editors-suite case: tick on B leaves A's effective values unchanged after bake + `Level::load`.
  **Complexity:** S.

### F-05 "Place" list never shows the project's prefab types — Confirmed
- **Where:** `tools/phxstudio/main.cpp:3153` — `join_path(s->root, rel)`; `rel` is relative to the project
  (`ws_root`), `root` is the engine checkout.
- **Repro:** any project, map editor, Spawns tab, open the dropdown. Fails in the untouched template.
- **Fix:** use `s->ws_root`. **Validate:** editors-suite case with a project outside the checkout.
  **Complexity:** S (one line + test).

### F-06 No import, rename, move or delete of assets — Confirmed (absence)
- **Where:** `tools/phxstudio/workspace.cpp:529-539` (context menu is New… and Copy path only); dropped files
  are opened in place (`main.cpp:1409`), not copied.
- **Fix:** Import (copy into `assets/`), Rename, Delete with a "used by" list built from the by-name
  references the bake already resolves. **Complexity:** M.

## P2 — important limitations

| ID | Finding | Status | Where | Fix | Size |
|---|---|---|---|---|---|
| F-07 | Every New-file dialog defaults to the project root, labelled "(repo root)"; files there are not baked | Confirmed | `workspace.cpp:700-970` | Default to the first `assets` root (code files: first `source` root) | S |
| F-08 | New project location defaults to `examples` inside the checkout; path is typed, no folder picker | Confirmed | `main.cpp: new_project_dialog` | Default to a user documents folder; add a folder browser | S–M |
| F-09 | Collision flags are stored per map; a new map on an existing tileset starts with none | Confirmed | `tools/phxtmap/editor.h`, New tilemap | Copy flags from another map using the same tileset image, or store them beside the tileset | S |
| F-10 | "+ add" layer makes the new empty layer the collision layer | Confirmed | `ed_map.cpp` Layers tab | Insert new layers below the gameplay layer | S |
| F-11 | A reopened map or sprite is laid out differently from a just-created one; a 48-tile map opens with its left edge hidden | Confirmed | `ed_map.cpp`, `ed_sprite.cpp` initial view | Fit on first draw using the real view rect | S |
| F-12 | Unset component fields ("speed = -") cannot be edited in place; values exist only once a column does | Confirmed | `ed_table.cpp` | Click-to-materialise with the default, per F-04's fix | S |
| F-13 | Flow table is a bare spreadsheet: `kind`, `map`, `next`, `music` are free text; a wrong name is a runtime log line. The prefab COMPONENTS panel shows on it | Confirmed | `ed_table.cpp` | Column-aware pick-lists; hide the panel for non-prefab tables | M |
| F-14 | Spawn property names are free text; nothing offers the prefab's component fields | Confirmed | `ed_map.cpp:975` | Offer `Component_field` names from `components.json` | S |
| F-15 | Play and Export compile C++ and need `make`, `g++`, SDL2 dev files (MinGW/devkitARM/pspsdk for other targets) on the creator's machine | Confirmed | Makefile `game*` rules | Ship a prebuilt generic player per target for data-only projects | L |
| F-16 | No pre-export validation of references (map, sprite, sound, conversation names) | Inspection | bake + Studio | A "Problems" pass over tables/maps before Play/Export | M |
| F-17 | Developer inspector appears to ship in exported PC builds | Inspection | `entry/desktop_main.cpp`, `devtools.cpp` | Gate `install_devtools` on `!PHX_BUILD_RELEASE` | S |
| F-18 | New sound effect / song / font / dialogue are absent from the File menu | Confirmed | `main.cpp:1676+` | Add them | S |
| F-19 | Component list depends on `build/components.json`, i.e. on a prior Build | Inspection | `ed_table.cpp:38` | Fall back to the stock list compiled into Studio | S |

## Risks and unverified concerns

- Banked counters survive game over (`flow.cpp`); coins may be double-counted after a retry.
- Project name containing `"` breaks generated `main.cpp` (`projectdoc.h: main_cpp` substitution).
- Ignored `fclose` results on writes (`projectdoc.h: create_project`).
- "Play from here" may start in the first level regardless of which map is open.
- Default proportional font on native GBA: the earlier audit reports blank text in mGBA; not re-tested here.
- Standalone behaviour of the Linux export; anything about Windows and PSP.

## P3 — polish

- Float fields display as `3e+01`.
- Run console shows raw bake/make output; no summary line for a creator.
- Collision layer/mask are raw bit integers with no names.
- The welcome page is the only place listing every asset type and vanishes once a tab is open.

## Architectural answers (section 13 of the brief)

| Question | Answer |
|---|---|
| Unified document model? | Not needed. Per-format headless models work and persisted correctly in every test. What is missing is a cross-document *reference index* (F-16, F-06). |
| Reusable property inspector? | The reflection pipeline (`PHX_COMPONENT` → `components.json` → table columns → `Level`) already carries types and defaults. It needs F-04/F-12 fixed and to be shown in the spawn inspector too. No new architecture. |
| Asset registry? | A light one: name → file → users, rebuilt by scanning. Stable IDs are unnecessary while assets are addressed by file stem, provided rename rewrites users. |
| Event/action system? | Yes, as a baked table using the dialogue `DlgOp` evaluator. Integer-only, fixed capacity, zero cost when absent. |
| Prefab expressiveness? | Row + per-spawn override is enough for this engine. No inheritance needed yet. |
| Editor/runtime consistency? | Good: map editor draws real tiles and sprite art; dialogue simulator shares the rules. HUD and screens have no preview because they are not data. |
| Validation pipeline? | Missing; highest-value tooling item after the two bugs. |
