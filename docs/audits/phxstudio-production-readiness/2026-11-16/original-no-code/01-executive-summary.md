# 01 — Executive summary (no-code acceptance audit, 2026-11-16)

Revision audited: `3245ab0` (working tree clean apart from `docs/audits/`). Host: Arch Linux, Hyprland/Wayland,
g++, SDL2, devkitARM present; MinGW, pspsdk and Wine absent. No engine, tool, test or example source was
changed. This run sits beside the 2026-10-24 audit in the parent folder and does not overwrite it.

## Verdict

**PARTIALLY.** A person who never opens the source can launch Studio, create a project, and — entirely through
the GUI — build additional levels, sprites, prefabs, dialogue, sound and music, play the result and export it.
That was done in this audit. What they get, however, is a re-skin and re-layout of **one fixed game**: a
run-and-jump platformer with coins, touch-to-die enemies, checkpoints, doors, sign-style dialogue, a text title
screen, a one-counter HUD and a text "PAUSED" toggle. Roughly a third of the acceptance game ("Phosphorus
Adventure") cannot be expressed without C++: a real main menu, a pause menu, health, enemies that can be
defeated, conditional win/lose rules, custom HUD, save/load, input bindings, and even the window title and
resolution.

**Gate C (gameplay without programming) fails.** The overall score does not override that.

## The four conclusions

| Area | Score | Basis |
|---|---:|---|
| Engine runtime maturity | **78** | `make check`, `make determinism`, `make sanitize` all pass; layering enforced; template runs on PC and bakes for GBA; bounded, deterministic design |
| Studio technical maturity | **68** | Eight real editors, all persisted and re-baked correctly in testing; two confirmed data/integration defects (F-04, F-05) and several view/default traps |
| GUI-only authoring maturity | **50** | Weighted rubric below: strong on levels/assets/dialogue, weak on gameplay logic, UI and configuration |
| End-to-end production readiness | **40** | One narrow genre; Play/Export need a C++ toolchain on the creator's machine; standalone run of the export not verified in this run; Windows/PSP unverified |

Scores are engineering judgements from the evidence in [04](04-end-to-end-game-test.md), not measurements.

## Weighted no-code rubric

| Dimension | Weight | Score | Points |
|---|---:|---:|---:|
| Project creation and configuration | 10% | 60 | 6.0 |
| Visual scene and level authoring | 15% | 70 | 10.5 |
| Entity, prefab and component authoring | 15% | 50 | 7.5 |
| Gameplay logic without programming | 20% | 25 | 5.0 |
| Asset, animation and audio workflow | 10% | 65 | 6.5 |
| UI, dialogue and game flow | 10% | 40 | 4.0 |
| Testing and debugging | 10% | 65 | 6.5 |
| Export and distribution | 10% | 55 | 5.5 |
| **Total** | | | **51.5 ≈ 52** |

## Gates

| Gate | Result | Evidence boundary |
|---|---|---|
| A — create and reopen in Studio | **PASS** | Created through the New project dialog; reopened ~40 times with every edit intact. Reopening used `--project`; the picker's recent list was not clicked |
| B — playable level without file editing | **PASS** | Level 2 (tiles, collision, parallax layer, 9 spawns, properties) authored by pointer/keyboard only and played |
| C — gameplay without programming | **FAIL** | Only eight stock behaviours; no rules, health, menus, save, bindings (F-01, F-02, F-03, F-06) |
| D — build and launch from Studio | **PASS (Linux)** | Run > Play built, baked and ran the authored game; requires `make`, `g++`, SDL2 dev files installed |
| E — standalone export works independently | **UNVERIFIED** | Run > Export for PC and for GBA produced `dist/*-linux.zip` and `dist/*-gba.zip` with the expected contents. Launching the unpacked export outside the project was not executed in this run |

## Major blockers (detail in [05](05-gap-analysis.md))

- **F-01 (P1)** No-code gameplay ends at eight stock behaviours; anything else is C++.
- **F-02 (P1)** Menus, pause, HUD and screens are hard-coded in `flow.cpp`; there is no UI authoring.
- **F-03 (P1)** No save/load, no input binding, no game settings (title, resolution, gravity) outside C++.
- **F-04 (P1, confirmed bug)** Ticking a component on one prefab silently zeroes that component's defaults on
  every other prefab. Reproduced: the template slime stopped moving.
- **F-05 (P1, confirmed bug)** The map editor's "place" list never shows the project's own prefab types
  (`tools/phxstudio/main.cpp:3153` reads from the engine root, not the project).
- **F-06 (P1)** No import, rename, delete or move of assets inside Studio.

No P0 (crash, data loss, broken persistence) was observed in this run.

## Recommendation

Fix F-04 and F-05 first: both are small and both damage the workflow that already works. Then finish the
existing inspector and project settings. Then add a small data-driven rules table that reuses the dialogue
condition/effect evaluator. Visual scripting is not required. See [06](06-implementation-roadmap.md).

Classification today: **a developer-oriented game creation IDE with a genuine no-code path for one template
genre** — not yet a general-purpose no-code 2D editor.

## Reports

[02 architecture](02-engine-architecture-audit.md) · [03 feature matrix](03-studio-feature-matrix.md) ·
[04 end-to-end test](04-end-to-end-game-test.md) · [05 gap analysis](05-gap-analysis.md) ·
[06 roadmap](06-implementation-roadmap.md) · [07 verdict](07-final-verdict.md) · [evidence notes](evidence/README.md)
