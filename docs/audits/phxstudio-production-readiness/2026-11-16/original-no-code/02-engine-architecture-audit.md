# 02 — Engine architecture audit

## Map

| Layer | Modules | Role |
|---|---|---|
| L0 | `core` | types, fixed-point, math, caps, log, assert |
| L1 | `memory`, `platform` | arena allocators; C-ABI platform seam (`null`, `sdl`, `gba`, `psp`) |
| L2 | `render`, `input`, `audio`, `resource`, `ecs` | services; soft renderer is the golden reference |
| L3 | `scene`, `physics`, `anim`, `ui` | gameplay systems |
| L4 | `runtime` | `App` loop, `Level`, `Behaviours`, `GameFlow`, `DialogueRunner`, devtools, per-target `main()` |

`make depcheck` reported `OK (33 edges, acyclic, layering respected)` in this run.

## Project life cycle, and who does each step

| Step | Performed by | Needs code? |
|---|---|---|
| New project | Studio (`projectdoc.h: create_project`) writes `phxproject.json`, `src/main.cpp`, 19 asset files | No |
| Authoring | Studio editors write author formats only (`.png`, `.sprdef`, `.tmj`, phxbin `.json`, `.sfx`, `.song`, `.font`, `.dlg`) | No |
| Bake | `make game-assets` → `tools/common/bake_project.py` → converters → `phxpack` → `build/<id>.phxp` | No, but needs the host toolchain |
| Build | `make game`: compiles the project's `src/` against public headers, links the engine | No edits, but **a C++ compile on every project** |
| Runtime load | `ResourceCache::mount`, `GameFlow::start` reads the `flow` table; `Level::load` builds entities from spawns + `prefabs` table | No |
| Gameplay | `Behaviours` system: 8 reflected stock components | **Yes for anything beyond them** |
| Export | `make game-export` → `tools/common/export_project.py` → `dist/<id>-<target>/` + zip | No |

The data-driven core is sound: a spawn names a prefab row, the row names components, component fields come
from `Component_field` columns or per-spawn properties, and `PHX_COMPONENT` reflection makes the same path work
for stock and game-defined components. Verified end to end: a `PlatformerController_speed = 90` spawn property
typed in the map editor showed as `speed 90.00` in the running game's inspector.

## Findings

**Strengths**

- All three gates run here pass: `make check` (all suites, `project-check` on PC/GBA/PSP profiles, 1000-cycle
  reload stress), `make determinism` (17 suite outcomes plus the rendered frame identical across float and
  fixed16), `make sanitize` (ASan+UBSan clean).
- Studio depends on the engine through public headers and the desktop seam; editors emit author formats that
  the bake's own loaders re-read. The Studio never writes a bundle. This is the right coupling.
- The dialogue runtime (`dialogue.cpp`) already contains a tiny integer condition/effect evaluator
  (`DlgOp`: `== != < <= > >=`, `= += -=`) over named variables that are the flow's totals. It is deterministic,
  allocation-free and baked. It is the natural seed for general gameplay rules.
- Fixed capacities fail soft rather than corrupt: counters beyond `kMaxCounters` and totals beyond
  `kMaxTotals` (8) go to a scratch slot.

**Weaknesses that matter to the no-code goal**

- **Presentation is welded into flow logic.** `GameFlow::render` hard-codes `"PRESS START"`, `"PAUSED"`,
  `"UP: TALK"`, `"LIVES"`, HUD positions and colours (`engine/runtime/src/flow.cpp`). None of it is data.
- **Rules are welded into `Behaviours`.** Contact handling is an `if` chain over component types
  (`behaviours.cpp: contacts`). There is no event, condition or action a project can add without C++.
- **Column presence is table-wide.** `level.cpp:238` keeps a component's C++ default only when *no* prefab
  has the column. Once any prefab adds `Patrol_speed`, every prefab's value is read from the column, and
  phxbin has no "absent" cell. This is the root of F-04.
- **Game configuration is code.** Title, resolution, `sim_hz` live in `on_configure`; gravity in
  `FlowOptions`; the bundle path is a string literal in generated `main.cpp`.
- **Input remap exists but is unreachable.** `phx/input/input.h` has `remap()`; nothing in the flow or Studio
  uses it. Keyboard-to-button mapping is fixed in `sdl_platform.cpp:378-387`.
- **Save storage exists but is unreachable.** The platform seam has a key→blob store; `GameFlow` never
  calls it.
- **Developer tools are not gated by build type** (code inspection: no `PHX_BUILD_RELEASE` in
  `devtools.cpp` or `entry/desktop_main.cpp`, and `install_devtools` is called unconditionally). An exported
  PC game would then ship the F1 inspector, which can edit entity values live. Not runtime-verified.

**Risks (not reproduced)**

- `flow.cpp`: totals are cleared only when leaving an `end` screen. A `gameover` row with `next: level1`
  restarts with earlier levels' banked counters intact, so coins can be collected twice.
- `projectdoc.h: create_project`'s `write` lambda ignores the `fclose` result; a late write error would be
  reported as success. The earlier audit reports the same pattern in document saves.
- Generated `main.cpp` substitutes the project name into a C string literal without escaping; `flow.json`
  generation does strip quotes. A name containing `"` or `\` should fail to compile.

## Access boundary

`AccessPolicy` canonicalises paths before checking, limits writes to the project folder and reads to public
headers and docs, and refuses a project inside engine folders. During this audit every open/save stayed in
the project. Note that the New project dialog's default location is `examples`, which is inside the checkout
(allowed by policy, but a poor default for a creator). Launch commands are arbitrary shell by design; opening
an untrusted project and pressing Play runs its commands.

## Sustainability

The architecture does not need a rewrite to reach the goal. The three missing pieces — a rules table, a
screen/HUD table, a project settings block — all fit the existing "phxbin table read by name" pattern and
the existing bake path, cost nothing on targets that do not use them, and stay integer-only for GBA.
