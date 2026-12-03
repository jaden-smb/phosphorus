# 07 — Final verdict (revised)

**Can an independent developer use Phosphorus Studio as their primary IDE to create, program, debug and
export a complete original 2D game without modifying the engine?**

**Partially — yes on Linux for a small game, with three reliability problems to fix before it can be
recommended without caveats.**

## What the evidence supports

1. **The engine never had to be touched.** A game with its own components, AI, contact rules, menu, HUD,
   save/continue and input swap was written in the project's `src/` against `phx/...` headers and built by
   Studio with no build configuration.
2. **Reflection to inspector to runtime works.** Studio listed the game's components after a Build, created
   typed columns with the C++ defaults, kept edited values across reopen, and those values arrived in the
   game's own system (`hp=4`, `score=25`) on PC, GBA-sim and PSP profiles.
3. **The edit → build → fix loop works inside Studio.** A compile error appeared in the console with file
   and line, the link opened the right file at the right line, and the rebuild took about a second.
4. **The export carries the custom game.** Unpacked elsewhere and started from another directory, it ran the
   same self-test and wrote its save beside the executable.
5. **Reliability is not there yet.** Adding three small components crashes the GBA profile with a
   segfault unless the game lowers a budget it has no reason to know about (N-01). Ticking a component can
   silently alter other prefabs (F-04). Custom prefabs cannot be picked when placing spawns (F-05).

## Gates

A PASS · B PASS with limitations · C PASS for the tested game · D PASS with limitations · E PASS (Linux,
tested scope) · **R FAIL** · T UNVERIFIED · V FAIL.

## Classification

| Option | Fits? |
|---|---|
| Engine development/debugging tool | No — project mode is a real game IDE |
| Functional game editor with limitations | Partly |
| **Developer-oriented game creation IDE** | **Yes — best fit** |
| General-purpose no-code 2D editor | Not the goal |
| Production-ready game creation platform | Not until R and T pass |

Scores: engine 76 · Studio 68 · developer workflow 71 · production readiness 55.

## Not established by this audit

- Interactive keyboard navigation of the custom menu and pause menu; audible sound.
- Run > Debug; native GBA execution; any Windows or PSP build.
- A clean-machine run of the export with a real window.
- Budget and Profiler views, Settings dialogs, font editor in the GUI.
- Larger games: one small project does not certify capacity limits (`kMaxComponentTypes`, counters, hits).

## Distance to the goal

Phase 1 of the [roadmap](06-implementation-roadmap.md) is a week or two and removes every confirmed defect
on the main path. Phases 2–3 make the inspector and asset handling match what developers expect from an
IDE. Nothing requires rearchitecting.
