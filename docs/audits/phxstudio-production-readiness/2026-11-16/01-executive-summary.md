# 01 — Executive summary (revised: programmer-facing criteria)

Revision audited: `3245ab0`. Host: Arch Linux, g++, SDL2, devkitARM present; MinGW, pspsdk, Wine absent.
No engine, tool, test, example or build file was changed.

**What changed in this revision.** The acceptance target is now a game developer who writes their own C++
gameplay against public APIs and uses Studio as their IDE. Needing to program the *game* is expected; needing
to modify the *engine* is the failure. The earlier no-code reports are preserved unchanged in
[`original-no-code/`](original-no-code/). Score changes below come from the changed criteria plus one new
test project; **no engine code was fixed between the two passes.** New technical findings are labelled N-xx.

## Verdict

**PARTIALLY — usable today as the primary IDE for a small original 2D game on Linux, not yet
production-qualified.** A game with custom components, custom enemy AI, a contact rule, a custom menu and HUD,
save/continue and an input remap was written in the project's own `src/`, built from Studio, configured in
Studio's inspector, run on all three target profiles and exported. The engine was never touched. Three
reliability problems stand in the way of an unqualified yes: adding components crashes the GBA profile
unless the game shrinks a budget (N-01), and two editor bugs sit on the everyday path (F-04, F-05).

## Four conclusions

| Area | Score | Basis |
|---|---:|---|
| Engine runtime maturity | **76** | `check`, `determinism`, `sanitize` pass; public API covered everything the test game needed; an unchecked allocation turns budget exhaustion into a segfault |
| Studio technical maturity | **68** | Reflection → inspector → runtime works; error navigation works; two confirmed editor defects and several view/default traps |
| Game Developer Workflow Maturity | **71** | Rubric below |
| End-to-end production readiness | **55** | Linux path demonstrated end to end; GBA needs a workaround and was not run natively; Windows/PSP unverified |

## Workflow rubric

| Dimension | Weight | Score | Points | Evidence and limits |
|---|---:|---:|---:|---|
| Engine API extensibility | 20% | 78 | 15.6 | ECS, physics contacts, input map, audio, UI, save store, flow, level queries all public and sufficient. `GameFlow` has no render hook (N-03); keyboard keys are fixed in the SDL backend (N-04) |
| Custom gameplay and ECS integration | 15% | 80 | 12.0 | Three custom components and a custom system run identically on PC, GBA-sim (fixed-point) and PSP profiles. GBA crashes without a project-side budget change (N-01) |
| Visual scene/entity/prefab editing | 15% | 62 | 9.3 | Levels, layers, collision, spawns, overrides all authored and persisted; F-04, F-05 and default-folder traps |
| Editor integration with developer code | 15% | 75 | 11.3 | Auto-discovery of new `.cpp`, schema export, inspector listing, typed columns with C++ defaults, persistence, clickable errors, rebuild. No in-place default override, hash defaults shown as 0, needs a Build first |
| Asset, animation, audio, UI workflows | 10% | 60 | 6.0 | Real editors sharing the bake path; no import/rename/delete, no UI layout tool, audio never auditioned |
| Build, play, debugging | 10% | 70 | 7.0 | Build/Play/error-navigation/live inspector verified; gdb Debug launch not exercised; interactive play of the custom game only partly observed |
| Export and distribution | 10% | 65 | 6.5 | Custom game exported from Studio and run unpacked from another directory; developer overlay is in the release binary; GBA artifact only; Windows/PSP unverified |
| Documentation / developer experience | 5% | 70 | 3.5 | `tools/phxstudio/instructions.md` matched the reflection workflow exactly; budget exhaustion and the flow render limitation are undocumented |
| **Total** | | | **71.2 ≈ 71** | |

## Gates

| Gate | Result | Boundary |
|---|---|---|
| A — create / reopen in Studio | **PASS** | GUI creation verified in the first pass; reopening via `--project` |
| B — visual levels and prefabs without raw file edits | **PASS with limitations** | F-05 needs a retype workaround; F-04 can corrupt data |
| C — project-owned gameplay through public APIs | **PASS for the tested game** | No engine, tool or Makefile edit; only `phx/...` headers included |
| D — Studio builds, runs and diagnoses custom code | **PASS with limitations** | Error → link → fix → rebuild verified; Debug (gdb) not exercised |
| E — standalone export of the custom game | **PASS, Linux tested scope** | Unpacked outside the project, launched from `/`, custom logic and save verified; dummy video driver, same machine, system SDL2 |
| R — reliability of authored data and runtime | **FAIL** | F-04 (inherited defaults zeroed), N-01 (null write on arena exhaustion) |
| T — declared targets qualified | **UNVERIFIED / at risk** | GBA profile crashes without mitigation; native ROM not run; Windows, PSP not built |
| V — complete visual authoring surface | **FAIL** | No UI layout tool, no asset operations, no visual collider editing |

## Priority

1. **N-01, F-04, F-05** — small fixes, each on the main path.
2. Inspector completeness and a render hook on the flow; asset operations.
3. Target qualification and an automated create → code → export gate.

No-code rules, visual scripting and behaviour graphs are **not prerequisites**.

Classification: **developer-oriented game creation IDE with functional visual editors.** An independent audit
on 2026-10-24 (parent folder) reached a similar position (74/100) with a different test game.

Reports: [02](02-engine-architecture-audit.md) · [03](03-studio-feature-matrix.md) ·
[04](04-end-to-end-game-test.md) · [05](05-gap-analysis.md) · [06](06-implementation-roadmap.md) ·
[07](07-final-verdict.md) · [evidence](evidence/README.md)
