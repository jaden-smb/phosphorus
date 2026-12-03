# 06 — Implementation roadmap (revised)

Goal: an independent developer writes their game in C++ against public APIs and uses Studio for everything
else, on every declared target, without reading engine internals.

Effort: S ≤ 2 days, M ≤ 2 weeks, L ≥ 1 month, one engineer familiar with the code.

## Order and dependencies

```
P1 reliability ─► P2 code integration ─► P3 visual authoring ─► P4 debugging/iteration ─► P5 qualification
   (N-01,F-04,F-05)    (inspector, hooks)     (assets, flow, maps)                              │
        └──────────────────────────── acceptance gate in CI (starts in P1, grows) ◄─────────────┘
```

First: **N-01, F-04, F-05**. Second: **inspector completeness + flow render hook**. Third: **asset
operations and validation**.

## Phase 1 — reliability (≈ 1–2 weeks, all S unless noted)

| Deliverable | Finding | Acceptance |
|---|---|---|
| ECS store allocation checked; clear error with component name and budget in every build type | N-01 | The Ember Trial sources without the `max_entities` change end with a message and non-zero exit on the GBA profile, never a signal |
| GBA profile default leaves headroom (template ≤ ~70% of the arena) | N-01 | `project-check` asserts headroom; M if it needs entity-count tuning |
| Component tick fills schema defaults for all users, never overwrites | F-04 | Editors-suite: tick on B, bake, `Level::load`, A's fields unchanged |
| Prefab list reads the project root | F-05 | Editors-suite with a project outside the checkout |
| New-file defaults, layer insertion, first-view fit | F-07, F-10, F-11 | Scripted Studio check: create → reopen → paint same cell |
| Overlay off in release exports | F-17 | Overlay text absent from an exported binary |
| Escape project name in generated code; check close results on writes | risks | Quoted name builds; injected write failure is reported |

Risk: low. F-04's fix changes data written by Studio only.

## Phase 2 — editor integration with developer code (≈ 3 weeks)

- **Inspector:** every field of a ticked component shown with its default; click to override; reset to
  default; the same widget in the spawn inspector writing `Component_field` properties (F-12, F-14). M.
- **Schema:** carry hash defaults and an explicit "unset" so tools and loader agree (N-02). S.
- **Flow hooks:** overlay callback or split render on `GameFlow`, public `font()` (N-03). S.
- **Budgets in the loop:** after Build, show per-target arena use and the cost of each component store;
  warn above 80% (extends the existing Budget view). M.
- **Stock component list available before the first Build** (F-19). S.

Acceptance: repeat Test 2 with no typed field name, no retype workaround, and a HUD added in under ten
lines. Tests: editors-suite cases; `project-check` gains a custom-component fixture project run on all
three profiles and added to `make determinism`.

## Phase 3 — visual authoring completeness (≈ 4 weeks)

- Asset Import / Rename / Delete with a "used by" list (F-06). M.
- Problems panel: unresolved names across flow, prefabs, spawns, dialogue; run before Play and Export
  (F-16). M.
- Flow table pick-lists (F-13); tile collision carried with the tileset (F-09); named collision layers;
  visual collider box on the sprite editor. M in total.
- Folder picker and sane default for New project (F-08). S.

Acceptance: Test 1 repeated with no typed asset name and no file manager.

## Phase 4 — debugging and iteration (≈ 3–4 weeks, lower priority)

- Run > Debug reports a crash as a failure and links frames (re-test the 2026-10-24 report first). S.
- "Play from here" for any level in the flow. S.
- Keyboard binding table through the desktop seam (N-04). M.
- Optional: breakpoint/step UI over gdb/MI; asset hot reload on save. L each — only if demand is shown.
- Optional: a simple UI layout tool emitting a table that `phx::UI` code reads. L.

## Phase 5 — production qualification (≈ 4 weeks)

- **CI acceptance gate:** `phxnew` → add a fixture `src/` with custom components → scripted Studio session
  (tick, set, place) → Build → headless three-profile self-test → `game-export` → run the unpacked export.
  This is Test 2 automated.
- Native checks: exported GBA ROM in mGBA with a frame comparison (text included); Windows export under Wine;
  PSP under PPSSPP.
- Export hygiene: licence notices, dependency note per platform, no developer overlay.
- A developer guide separate from engine docs: "your first component", "budgets per target", "replacing the
  stock flow screens", with the Ember Trial sources as the worked example.

## Optional, explicitly not prerequisites

No-code rules table, visual scripting, behaviour graphs, a prebuilt player for data-only projects, a scene
hierarchy, an embedded scripting language.

## Quick wins (under a week together)

F-05, F-07, F-10, F-17, N-03, and the null check in N-01.
