# Executive summary — revised programmer-facing acceptance criteria

**Verdict: PARTIALLY. Studio can serve as the primary IDE for a small original C++ 2D game without engine modifications. It is not yet a production-qualified development platform.** New tests demonstrate public-API gameplay, custom ECS reflection, graphical property configuration, compilation, debugging and independent Linux export. Reliability and visual-authoring gaps still prevent an unrestricted production recommendation.

Revision: `3245ab0c4e1aa51147a1a1b5d0a0537a0a3d8dba`. Both audit stages ran on 2026-10-24 local time (America/Bogota; some timestamps fall on October 25 UTC). No engine, tool, test, example or build-infrastructure source was changed. This is an audit, not an implementation.

## Changed acceptance criteria

The intended user programs **the game**, using public C++ APIs, while Studio supplies visual authoring and iteration tools. Custom controllers, enemy AI, game states, saves and UI behavior are legitimate project responsibilities. They do not establish a need to program the engine.

The original seven reports are preserved byte-for-byte in [the original-report archive](evidence/original-no-code-reports/), with their hash manifest. Original evidence and distribution snapshots remain in `evidence/`. New tests are in [revised-ide](evidence/revised-ide/). The original no-code score and mandatory no-code gates are superseded, not presented as newly fixed software.

- **F02:** general no-code rules/visual scripting moves from P1 to optional P3.
- **F04:** missing generated Continue/save actions is withdrawn as a mandatory blocker. Project C++ save/load works through the public platform seam.
- **F17:** C++ configuration and logical input mapping are supported game programming. Better graphical settings remain a P2 usability improvement.
- **F03:** visual UI layout remains P1 for the requested graphical toolset; custom UI works in project C++, making this an editor gap, not a missing runtime facility.
- **F09:** accepted-title generation remains a bug, now P2 because the allowed project-source literal repair is straightforward. **F12:** managed external import is prioritized P1; reference-safe organization remains P2.
- The persistence, defaults, path-boundary, build, packaging and target-correctness findings retain their evidence. Permission to program games does not fix them.

## Additional functional evidence

A fresh **Lantern Relay** project was created through Studio. Project-owned `gameplay.h`, `gameplay.cpp` and replacement `main.cpp` were created/edited/saved through Studio's code editor using ordinary clipboard commands. No project metadata, Makefile or raw asset JSON was patched. Only public `phx/...` headers and a project header are included.

Build automatically compiled the new source files and exported the custom `RelayAgent` and `RelayEnemy` schema. In the prefab editor, the audit removed stock controller/patrol components, attached custom components, changed scalar/integer/boolean/hash fields, saved, reopened and baked. Runtime checks confirmed those exact values reached the custom systems. This is a reflection-to-inspector-to-runtime path, not an inference from macros.

Thirteen project-owned integration checks passed on desktop, GBA fixed-point/PPU host and PSP host profiles, and in the relocated exported Linux executable. They exercised custom controller/AI, physics contacts, collectible-gated victory, health/loss, pause, restart/reload, versioned save/load, dialogue, input remapping and audio events. They deliberately inject inputs/positions/state; they are integration evidence, not a manual complete-game playthrough.

Normal exported-game keyboard interaction separately produced `relay save: OK coins=2 hp=3`; a second process logged `relay continue: coins=2 hp=3`. Studio navigated a deliberate compiler error to its project source line, recovered after editing, and ran gdb. An intentional project crash yielded a source backtrace, but the GUI misleadingly labeled the debug job PASS (**new F19**).

GBA export compiled the custom C++ and passed static size checks. Native mGBA screenshots show readable custom title/HUD using the public fixed-grid font option. This is a verified project workaround for F16; the unchanged default proportional-font export still fails. Windows and PSP native exports remain UNVERIFIED because their compiler toolchains were absent.

## Four maturity conclusions

| Area | Score | Interpretation |
|---|---:|---|
| Engine runtime maturity | **75/100** | Sustainable bounded 2D design and useful public APIs; default GBA font and exhaustion/error paths still need hardening |
| Studio technical maturity | **70/100** | Working multi-file editing, reflected schema, graphical documents and external jobs; save/default/access defects prevent qualification |
| Game Developer Workflow Maturity | **74/100** | Weighted rubric below; strongest new evidence is project C++ → GUI properties → exported runtime |
| End-to-end game production readiness | **60/100** | Tested Linux path is viable; reliability gates fail and platform/release qualification is incomplete |

Scores are approximate engineering judgments, not measured failure probabilities. Changes from the original report reflect changed acceptance criteria and additional evidence, **not code fixes**. The three non-weighted scores summarize integration, reliability and qualification. Untested platforms receive no verified-success credit. Rounding avoids implying statistical precision.

## Revised weighted workflow rubric

| Dimension | Weight | Score | Points | Evidence and limits |
|---|---:|---:|---:|---|
| Engine API extensibility | 20% | 85 | 17.00 | Public lifecycle/ECS/physics/input/audio/UI/animation/resources/save seams used; capacity/error contracts need improvement |
| Custom gameplay and ECS integration | 15% | 85 | 12.75 | Two custom components/systems and game states run across scalar profiles; no engine patches; arbitrary large games not certified |
| Visual scene/entity/prefab editing | 15% | 65 | 9.75 | Two-map original test plus custom prefab assignment; defaults/root discovery/low-level overrides remain problematic |
| Editor integration with developer-defined code | 15% | 75 | 11.25 | Source creation/build, schema discovery, property persistence and error navigation verified; semantic code tools/live synchronization limited |
| Asset, animation, audio and UI workflows | 10% | 65 | 6.50 | Real asset editors/shared bake path; visual UI and managed import/reference operations incomplete |
| Build, play and debugging workflow | 10% | 70 | 7.00 | GUI builds/play/gdb work; dirty-state launches, batch-only debugging and false success on crash |
| Export and distribution | 10% | 65 | 6.50 | Relocated custom Linux game passes; GBA build/fixed-font render demonstrated; default font, notices/dependencies and native Windows/PSP qualification remain |
| Documentation/developer experience | 5% | 70 | 3.50 | Public reflection/game documentation matches tested path; fragmented onboarding and stale status material |
| **Total** | **100%** | | **74.25 → 74/100** | No score overrides failed reliability gates |

## Revised mandatory gates

| Gate | Result | Evidence boundary |
|---|---|---|
| A — Create/reopen in Studio | **PASS** | Both projects, normal names; quoted-title failure remains F09 |
| B — Visual levels/prefabs without raw file editing | **PASS with limitations** | Original two-map test and new custom component editing; visual UI is separately incomplete |
| C — Project-owned gameplay through public APIs | **PASS for tested game** | Thirteen checks across three host profiles; public-header inspection; no engine/tool/build edits; not universal extensibility proof |
| D — Studio builds/runs/diagnoses custom code | **PASS with limitations** | Error navigation/recovery, Play and gdb; crash success indicator defective; interactive source debugging absent |
| E — Independent standalone custom game | **PASS — Linux tested scope** | Extracted outside repository, runtime checks and cross-process Continue; installed system libraries, no clean-machine baseline |
| R — Author-data persistence/reliability | **FAIL** | F01 ignored late save error and F05 inherited-default corruption |
| T — Declared native targets qualified | **FAIL / UNVERIFIED** | Default GBA font fails; fixed-grid custom game renders; Windows/PSP native and physical consoles unverified |
| V — Complete requested visual authoring surface | **FAIL** | Visual custom UI absent; component/collider/asset-reference workflows incomplete |

## Priority and recommendation

First fix **F01 safe saves, F09 title generation, F05 defaults and F16 default GBA text**, then launch/save consistency, file-policy coverage and debug/player-export correctness. Next finish the existing reflection inspector, visual collision/UI tools and managed asset operations. Finally qualify the programmer workflow with a reproducible custom-component GUI-to-export gate and supported-platform distributions.

A no-code rule VM, visual scripting, full behavior graphs and a replacement ECS are **not prerequisites**. Strengthen the public C++ workflow already demonstrated.

Best current classification: **developer-oriented game creation IDE with functional visual editors**, suitable for programmer-led development with known limitations. Production-platform sign-off should wait for reliability and release gates.

## Reports

1. [Architecture and public API audit](02-engine-architecture-audit.md)
2. [Complete capability matrix](03-studio-feature-matrix.md)
3. [Original and revised end-to-end tests](04-end-to-end-game-test.md)
4. [Findings and changed classifications](05-gap-analysis.md)
5. [Prioritized implementation roadmap](06-implementation-roadmap.md)
6. [Final verdict](07-final-verdict.md)
