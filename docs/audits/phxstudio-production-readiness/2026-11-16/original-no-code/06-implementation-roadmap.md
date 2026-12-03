# 06 — Implementation roadmap

Question answered: what is the minimum work before a new developer can make and ship a complete original 2D
game in Studio without touching source?

Effort: S ≈ up to 2 days, M ≈ up to 2 weeks, L ≈ a month or more, for one engineer who knows the codebase.

## Order

```
Phase 1 (bugs, defaults) ──► Phase 2 (inspector, settings, asset ops) ──► Phase 3 (rules + behaviours)
                                        │                                        │
                                        └────────► Phase 4 (menus, HUD, validation) ◄┘
                                                             │
                                                             ▼
                                                   Phase 5 (prebuilt player, release gates)
```

Do first, second, third: **F-04 + F-05**, then **defaults and the inspector**, then **the rules table**.

## Phase 1 — reliability and critical fixes (S each, ~1 week total)

| Deliverable | Finding | Acceptance |
|---|---|---|
| Prefab list reads the project root | F-05 | Custom types appear in "place" for a project outside the checkout; editors-suite test |
| Component tick fills defaults for all users and never overwrites | F-04 | Ticking on prefab B leaves A's runtime values unchanged; test bakes and loads through `Level` |
| New-file dialogs default to `assets/` (or `src/`) | F-07 | A map created with untouched defaults is in the bundle |
| New layer inserted below gameplay layer; first view fits | F-10, F-11 | Scripted Studio check: create, reopen, paint the same cell |
| Devtools off in release exports | F-17 | F1 does nothing in an exported build |
| Escape project name in generated code; check `fclose` | risks | Project named `Bob's "Game"` builds; simulated write failure reports an error |

Risk: low. No runtime behaviour changes for existing projects except F-04's corrected data.

## Phase 2 — visual authoring completeness (M, ~3–4 weeks)

- **Inspector everywhere.** Show a prefab's components with every field and its default; click to override.
  Reuse the same widget in the spawn inspector, writing `Component_field` properties (F-12, F-14).
- **Game settings table** (`assets/game.json`): title, resolution, sim rate, gravity, button map. Generated
  `main.cpp` reads it in `on_configure`/`on_start`; Studio shows it under Settings > Game (F-03, part).
- **Asset operations:** Import (copy in), Rename, Delete, with a "used by" list from a scanned reference
  index (F-06).
- **Tile collision carried with the tileset** (F-09); named collision layers.
- **Pick-lists in the flow table** for `kind`, `map`, `next`, `music`, `dialogue` (F-13).

Acceptance: the section-5 test repeated with no typed asset or component name. Tests: editors-suite cases per
feature; a scripted Studio run in CI under the null desktop backend. Risk: `on_configure` runs before the
bundle is mounted — settings must be readable before boot (bake a tiny side file, or have the desktop entry
mount first).

## Phase 3 — no-code gameplay (L, ~5–7 weeks)

**Design: a baked `rules` table, not a scripting language.**

```
when            if                 do
touch:key       —                  keys += 1, destroy other, sound pickup
touch:door      keys >= 3          go level2
touch:enemy     from_above         destroy other, bounce 160, score += 10
touch:enemy     —                  hp -= 1, respawn
var:hp          hp <= 0            go gameover
timer:60        —                  go timeout
enter:level2    —                  music cave
```

- **Reuse:** conditions and effects are the dialogue `DlgOp` evaluator over the same variables; the dialogue
  editor's expression fields and its Problems list become the rule editor's cells.
- **Events** come from what `Behaviours` already computes each step: contacts by prefab type, counter changes,
  ticks, screen entry, button edges.
- **Actions** are a closed set: variable ops, `go`, `respawn`, `destroy`, `spawn <prefab>`, `sound`, `music`,
  `trigger <anim>`, `talk`, `save`.
- **Cost:** a fixed-size array scanned per event; integer-only; nothing allocated; absent table = zero cost.
  Fits the GBA profile and keeps both scalar tiers identical.
- **Stock behaviours to add** (each a small `PHX_COMPONENT`): `Health`, `Stompable`, `MovingPlatform`,
  `Shooter`/`Projectile`, `Follower`, `TopDownController`. The last one opens a second genre.

Acceptance: a data-only fixture game with health, defeatable enemies, a key-gated exit and a timer passes
`project-check` on PC, GBA-sim and PSP profiles and joins `make determinism`. Risk: scope creep toward a
language — keep the action set closed and add behaviours instead.

## Phase 4 — UI, tooling, debugging (M, ~3–4 weeks)

- `menu` screen kind and a pause-screen reference; `save` / `continue` actions through the existing blob store
  (F-02, F-03).
- `hud` table (text/bar/icon elements bound to variables, anchored); Studio preview at target resolution.
- **Problems panel**: unresolved names in flow, prefabs, spawns, dialogue and rules, run before Play and
  Export (F-16).
- Console summary line per job; component list fallback before first Build (F-19); File-menu completeness
  (F-18).

Acceptance: the complete "Phosphorus Adventure" concept is built with no code. Tests: flow-suite menu
navigation; a seeded-error project must list every problem.

## Phase 5 — production readiness (L, ~4–6 weeks)

- **Prebuilt generic player** per target for data-only projects, so Play and Export need no compiler (F-15).
  Projects with their own C++ keep today's path.
- **CI acceptance gate:** from `phxnew` → scripted Studio authoring → `game-export` → run the unpacked export
  from another directory for N frames with scripted input → compare a frame hash. This closes Gate E
  permanently and is the test this audit could not finish.
- Native checks: mGBA frame capture of the exported ROM (text rendering in particular), Windows export under
  Wine, PSP under PPSSPP.
- A second example made only with Studio; a creator-facing guide separate from the engine docs; licence
  notices in exports.

## Quick wins

F-05 (one line), F-07, F-10, F-17, F-18 — together under a week and immediately visible to a first-time user.

## Not recommended

A visual scripting graph, an embedded script VM, a scene hierarchy, a replacement ECS, or a new UI toolkit.
None is needed for the intended class of games and each would cost the GBA budget or determinism.
