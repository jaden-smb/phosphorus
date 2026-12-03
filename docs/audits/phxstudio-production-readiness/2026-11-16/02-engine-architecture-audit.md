# 02 — Engine architecture and public API audit (revised)

## Map

| Layer | Modules | Role |
|---|---|---|
| L0 | `core` | types, fixed-point, math, caps, log, assert, config |
| L1 | `memory`, `platform` | arenas; C-ABI platform seam (`null`, `sdl`, `gba`, `psp`) |
| L2 | `render`, `input`, `audio`, `resource`, `ecs` | services |
| L3 | `scene`, `physics`, `anim`, `ui` | gameplay systems |
| L4 | `runtime` | `App`, `Level`, `Behaviours`, `GameFlow`, `DialogueRunner`, devtools, per-target `main()` |

`make depcheck`: `OK (33 edges, acyclic, layering respected)`.

## Does a game operate against stable public APIs?

The test game (`evidence/ember_trial_src/`) includes only `phx/runtime/*`, `phx/ecs/reflect.h`,
`phx/resource/cache.h`, `phx/core/log.h` and its own header. What it used, and whether that was enough:

| Need | Public interface used | Enough? |
|---|---|---|
| Game entry, per-target `main()` | `PHX_GAME`, `Game::on_configure/on_start/on_fixed_update/on_render` | Yes |
| Custom components + reflection | `PHX_COMPONENT`, `PHX_FIELD`, `PHX_FIELD_HASH` | Yes |
| Custom systems | `ecs::World::each/get/is_alive/defer().despawn` | Yes |
| Contacts for custom rules | `Behaviours::hits()`, `player()`, `set_counter()` | Yes |
| Entity lookup by prefab | `Level::find`, `PrefabRef` | Yes |
| Physics state | `Transform`, `Body`, `AABBColl` | Yes |
| Animation events | `anim_trigger`, `play_clip` | Yes |
| Audio | `app.audio().play`, `ResourceCache::sound` | Yes (not auditioned) |
| Custom UI | `phx::UI::text/rect/bar`, `load_font` | Yes |
| Screen flow | `GameFlow::go/screen/in_level/paused/total` | Yes for update; **render is closed** (N-03) |
| Save / load | `app.platform()->save/load` | Yes; raw C seam, caller owns format |
| Input remap | `app.input_map().remap/reset` | Logical buttons only (N-04) |
| Budgets | `Config::max_entities` in `on_configure` | Yes — and required on GBA (N-01) |
| Build | `source` roots in `phxproject.json`; new `.cpp` picked up automatically | Yes |

**No situation required modifying the engine.** Four required knowing more about it than a game developer
should need:

1. **N-01** — understanding why the GBA profile segfaults and that `max_entities` is the lever.
2. **N-03** — adding a HUD to a flow-driven level means re-implementing the level render, because
   `GameFlow::render` begins and ends the frame itself and keeps its font private.
3. **N-04** — rebinding to a different *keyboard key* is not possible: the key→button table is fixed in
   `engine/platform/src/sdl/sdl_platform.cpp:378-387`. Only logical button swaps are available. (Inspection.)
4. **F-05** — knowing that a spawn's `type` can be retyped to reach a custom prefab.

## Subsystem findings

**Strengths**

- Gates: `make check`, `make determinism` (17 suite outcomes + frame identical across float and fixed16),
  `make sanitize` all pass on this revision.
- The custom game produced identical self-test logs on the PC, GBA-sim (fixed-point, PPU model) and PSP
  profiles. Project code needed no tier-specific branches.
- Reflection is one mechanism for stock and game components: the build writes `build/components.json`
  from the linked game, Studio reads it, the level loader fills fields by `Component_field` name.
- `make project-budget` gives a headless three-profile run of any project with a memory report — a good
  developer-facing check that already exists.

**Defects and debt**

- **N-01 — unchecked allocation in the ECS store.** `World::store()` allocates lazily and
  `SparseSet::init` (`engine/ecs/include/phx/ecs/world.h:38-44`) loops over the result without checking it.
  On the GBA profile the template alone uses 156,312 of 163,488 arena bytes (host-measured), so the first
  custom component store returns null and the game dies with SIGSEGV. A release build has no assert here.
- **F-04 root cause** — `engine/runtime/src/level.cpp:238`: integer and bool fields keep their C++ default
  only when no prefab has the column; scalar fields read any present cell (`get_q16`). phxbin has no "unset".
- **Hash defaults** — the schema writes `"default": 0` for every hash field (N-02); the loader does keep the
  C++ default for an empty cell, so runtime behaviour is right but tools cannot show it.
- **Developer overlay in release exports** — the string table of the exported binary contains the overlay's
  help text; `install_devtools` is called unconditionally in `entry/desktop_main.cpp`. Not runtime-verified.
- **Risks (not reproduced):** banked counters survive a game over (`flow.cpp`); project names containing a
  quote break generated `main.cpp`; `fclose` results ignored in `projectdoc.h: create_project`.

## Studio ↔ runtime coupling

Sound. Studio links the engine as a client (public headers plus the desktop seam), writes author formats
only, and learns about game code through a file the game itself emits. There is no private-interface
dependency that would make the editor fragile against engine refactors.

## Access boundary

`AccessPolicy` canonicalises paths, limits writes to the project and reads to public headers and docs. All
test projects lived under `build/` (allowed) and every open/save stayed inside them. Launch commands are
arbitrary shell by design: opening an untrusted project and pressing Play runs its commands.

## Portability

The scalar abstraction held for game code. The GBA memory budget is the real constraint: the stock template
sits at 96% of the arena on the host-measured GBA profile, which leaves a developer almost nothing unless they
tune budgets. That figure should be visible and explained before a developer adds their first component.
