# 05 — Findings and changed classifications (revised)

Status: **Confirmed** = reproduced. **Inspection** = from source or binary only. **Risk** = not reproduced.
IDs F-xx come from the first pass; N-xx are new in this pass. No P0 (data loss, broken persistence, invalid
export) was observed.

## A. Changed by the new acceptance criteria (not by new evidence)

| ID | Was | Now | Reason |
|---|---|---|---|
| F-01 gameplay limited to stock behaviours | P1 | **Withdrawn**; optional P3 | Health, stomp and score rules written in project code and verified on three profiles |
| F-02 menus / pause / HUD hard-coded | P1 | Runtime part **withdrawn**; split into N-03 (P2) and "no UI layout tool" (P2) | Custom menu and HUD built with `phx::UI` |
| F-03 no save / bindings / settings without C++ | P1 | **Withdrawn**; graphical settings P3 | Save/continue and remap verified from project code |
| F-15 Play/Export need a compiler | P2 | **Withdrawn** | Expected for a C++ developer |
| F-19 component list needs a Build | P2 | P3 | Natural for reflected code; a stock fallback is still nice |
| Gate C | no-code gameplay | gameplay via public API without engine edits | — |

Everything below is unaffected by who writes the gameplay.

## B. P1

### N-01 Adding components can crash the GBA target with a null write — Confirmed
- **Subsystem:** ECS / memory. `engine/ecs/include/phx/ecs/world.h:38-44, 129-135`.
- **Repro:** template + three small `PHX_COMPONENT`s used with `world.each`; `make project-budget
  PROJECT=…` → `FAIL … on the gba profile (exit 139)`. Backtrace: `SparseSet<Hover>::init` ← `World::store`.
- **Expected:** a clear error naming the component and the exhausted budget, or enough headroom.
- **Root cause:** lazy store allocation with no null check; the template alone uses 156,312 / 163,488 arena
  bytes on that profile ([evidence](evidence/template_budget-gba.json)).
- **Project-side workaround (verified):** lower `cfg.max_entities` in `on_configure`; with 64 the same game
  uses 93,560 bytes and passes.
- **Fix:** check the allocation and fail through the log/assert path in every build type; size the GBA
  profile's default entity count to the template's needs; have the Budget view warn above ~80%.
- **Validate:** `project-check` variant that registers N extra components on the GBA profile and expects
  either success or a specific error, never a signal. **Complexity:** S for the check, M with budget tuning.

### F-04 Ticking a component on one prefab changes other prefabs — Confirmed
`tools/phxstudio/ed_table.cpp`, `engine/runtime/src/level.cpp:238`. New column cells are 0 for every other
record; the loader treats a present int/bool/scalar cell as authoritative; re-ticking overwrites existing
values with defaults. Reproduced in the first pass (template slime stopped moving). Applies equally to
developer-defined components. **Fix:** fill new columns with the schema default for every record that lists
the component; never overwrite on tick. **Complexity:** S.

### F-05 Custom prefab types never appear in the map editor's "place" list — Confirmed
`tools/phxstudio/main.cpp:3153` joins project-relative paths to the engine root (`s->root`) instead of the
project root (`s->ws_root`). Fails in an untouched template. Hit again in Test 2. **Fix:** one line plus an
editors-suite case with a project outside the checkout. **Complexity:** S.

### F-06 No import, rename, move or delete of assets — Confirmed (absence)
`tools/phxstudio/workspace.cpp:529-539`. A developer must leave Studio for ordinary file management, and
renames break by-name references silently. **Fix:** Import/Rename/Delete with a "used by" scan.
**Complexity:** M. (Borderline P1/P2: there is a workaround, but it is outside the IDE.)

## C. P2

| ID | Finding | Status | Where | Fix | Size |
|---|---|---|---|---|---|
| N-02 | Schema reports every hash default as 0; inspector cannot show real defaults; a hash cannot be set to "none" | Confirmed (schema), Inspection (loader) | `runtime/src/component_schema.cpp`, `level.cpp:234` | Emit the default as text where the game supplies one, or mark "has default" | S |
| N-03 | `GameFlow` has no render or overlay hook; its font is private. A custom HUD means re-implementing the level render | Confirmed (had to) | `runtime/include/phx/runtime/flow.h` | `render(app, overlay_fn)` or split `begin`/`end`; expose `font()` | S |
| N-04 | Keyboard keys are bound to buttons in the SDL backend; a game can swap logical buttons only | Inspection | `platform/src/sdl/sdl_platform.cpp:378-387` | Data-driven key table read at boot through the desktop seam | M |
| F-07 | New-file dialogs default to the project root, which is not baked | Confirmed | `workspace.cpp:700-970` | Default to the first assets / source root | S |
| F-08 | New project defaults into `examples/`; typed path, no folder picker | Confirmed | `main.cpp` | Sensible default + picker | S–M |
| F-09 | Tile collision flags are per map, not carried with the tileset | Confirmed | `tools/phxtmap/editor.h` | Inherit from maps sharing the image | S |
| F-10 | A new layer becomes the collision layer | Confirmed | `ed_map.cpp` | Insert below the gameplay layer | S |
| F-11 | Reopened map/sprite laid out differently from a new one; wide maps open partly hidden | Confirmed | `ed_map.cpp`, `ed_sprite.cpp` | Fit on first draw | S |
| F-12 | Unset component fields cannot be edited in place | Confirmed | `ed_table.cpp` | Click to materialise with default (with F-04's fix) | S |
| F-13 | Flow table cells are free text; wrong names fail only at runtime | Confirmed | `ed_table.cpp` | Pick-lists by column | M |
| F-14 | Spawn property names are free text | Confirmed | `ed_map.cpp:975` | Offer `Component_field` names from the schema | S |
| F-16 | No reference validation before Play/Export | Inspection | bake + Studio | Problems panel | M |
| F-17 | Developer overlay is in the exported release binary | Inspection (strings in the binary; unconditional install call) | `entry/desktop_main.cpp` | Gate on `!PHX_BUILD_RELEASE` | S |
| — | No visual UI layout tool | Confirmed (absence) | — | Later; code path works | L |
| — | Debugging is batch gdb plus the overlay; no breakpoints/stepping in Studio | Inspection | `Makefile: game-debug` | Later; external debuggers work on the built binary | L |

## D. P3

F-18 (some "New" items missing from the File menu), F-19, float display as `3e+01`, raw console output,
unnamed collision bits, optional no-code rules table, optional graphical game settings.

## E. Risks and unverified items

- Banked counters survive a game over (`flow.cpp`).
- Project name containing a quote breaks generated `main.cpp`.
- Ignored `fclose` on writes in `projectdoc.h`. The 2026-10-24 audit reports a reproduced ignored save error;
  not re-tested here.
- Native GBA text rendering with the default font (reported failing on 2026-10-24; not re-tested).
- Run > Debug behaviour on a crash (reported mislabelled as PASS on 2026-10-24; not re-tested).
- "Play from here" on a map other than the first level.
- Everything about Windows and PSP toolchains.

## F. Architectural answers under the revised goal

| Topic | Answer |
|---|---|
| Unified document model | Not needed; add a scanned reference index for rename/validation |
| Reusable property inspector | The reflection pipeline is sufficient. Finish it: defaults for all users (F-04), in-place override (F-12), hash defaults (N-02), the same widget in the spawn inspector (F-14) |
| Asset registry | Light name → file → users index; stable IDs unnecessary |
| Event/action system | Optional. Project C++ over `Behaviours::hits()` already covers it |
| Prefab expressiveness | Row + per-spawn override is adequate |
| Editor/runtime consistency | Good for maps, sprites, dialogue; none for game-drawn UI, which is acceptable |
| Validation pipeline | Needed: names, and budgets per target (N-01) |
