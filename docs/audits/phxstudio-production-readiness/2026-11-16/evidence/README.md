# Evidence guide (2026-11-16)

## Retained here (second pass, "Ember Trial")

| File | What it shows |
|---|---|
| `ember_trial_src/` | The project-owned C++ (three files). Only `phx/...` public headers are included |
| `ember_trial_components.json` | Schema the built game exported: custom + stock components, types, defaults |
| `ember_trial_prefabs.json` | Prefab table as saved by Studio after ticking custom components and editing values |
| `custom-components-in-inspector.png` | Studio's prefab inspector listing `Health`, `Stompable`, `Hover` |
| `custom-components-assigned.png` | The `ember` record after ticking `Stompable` (typed columns, defaults) |
| `compile-error-in-console.png` | Run view console with the project compile error and `Build: FAIL` |
| `custom-menu-in-game.png` | The game launched by Run > Play showing the project-drawn menu (and the dev overlay) |
| `template_budget-gba.json` | Untouched template on the GBA profile: arena 156,312 / 163,488 |
| `ember_trial_budget-gba.json` | Ember Trial with `max_entities = 64`: arena 93,560 / 163,488 |

The working project is in the gitignored `build/audit-2026-11-16/ember_trial` and will disappear on
`make clean`.

## Not retained (first pass, "Phosphorus Adventure")

The first pass's project, ~70 screenshots, gate logs and export archives were in a session temporary
directory that was withdrawn. Those results are described in `original-no-code/` without attachments.

## Reproducing the key results

These are the commands that were run, against the working project while it exists:

```bash
make project-budget PROJECT=build/audit-2026-11-16/ember_trial    # builds the three headless runners; all ok

cd build/audit-2026-11-16/ember_trial/build/run-gba
EMBER_NO_SHRINK=1 PHX_MAX_FRAMES=200 PHX_PROFILE=gba ./game       # N-01: Segmentation fault, exit 139
EMBER_SELFTEST=1  PHX_MAX_FRAMES=200 PHX_PROFILE=gba ./game       # self-test log lines, exit 0
```

`EMBER_NO_SHRINK` disables the project's `max_entities = 64` line, restoring the first failing state. To
rebuild the project from scratch, create one named "Ember Trial" with `phxnew` (the sources mount
`build/ember_trial.phxp`), copy `ember_trial_src/` into its `src/`, and repeat the Studio steps in report 04.

**F-05:** any project → map editor → Spawns tab → "place" dropdown shows only `player, coin, enemy, spike`
and types already in the map (`tools/phxstudio/main.cpp:3153`).

**F-04:** prefab table → duplicate `slime` → untick/tick **Patrol** → save. Other rows gain
`"Patrol_speed": 0.0`; the original slime no longer moves in game.

## Gate output quoted in the reports

- `make check`: exit 0, `depcheck: OK (33 edges, acyclic, layering respected)`
- `make determinism`: `DETERMINISM PASS (17 suite outcomes + the rendered frame identical across tiers)`
- `make sanitize`: `SANITIZE PASS (full check suite clean under ASan+UBSan)`

## Relation to the 2026-10-24 audit

The parent folder holds an independent audit that was also rescored to programmer-facing criteria. Nothing
there was modified. Where these reports mention its results (GBA font rendering, ignored save error, Debug
labelling), they are marked as not re-tested.
