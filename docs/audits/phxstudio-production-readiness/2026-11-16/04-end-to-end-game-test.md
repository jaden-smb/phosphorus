# 04 — End-to-end tests

Two tests were run on the same revision. Test 1 (first pass) used no code at all and is summarised here; its
full ledger is in [`original-no-code/04-end-to-end-game-test.md`](original-no-code/04-end-to-end-game-test.md).
Test 2 is new and is the acceptance test for the revised criteria.

## Method

- Studio ran as a real SDL window, driven by its documented `--script` commands (`click`, `key`, `type`,
  `shot`), which feed the normal widget input path. Each step was a new launch that reopened saved files.
- Game windows opened by Run > Play were captured per window. Key injection into the game worked only while
  that window had focus; once it did not, interactive checks were replaced by headless runs.
- Headless runs use the engine's own `make project-budget` / `project-run` (null platform, scripted input,
  PC, GBA-sim fixed-point + PPU model, PSP profiles).
- Constraint kept: code was written only under the test project's `src/`. No engine, tool, Makefile or
  project JSON was edited by hand. Project data was changed only through Studio.

Gates on this revision: `make check` exit 0 with `depcheck: OK`; `make determinism` PASS; `make sanitize`
PASS. `release`, `win`, `size-gate`, `psp` not run.

## Test 1 — "Phosphorus Adventure", GUI only (summary)

Project created in the New project dialog; second level (tiles, collision, parallax layer, nine spawns,
spawn properties), a painted sprite, three prefabs, a conversation, a sound effect and a song authored by
pointer and keyboard; played from Run > Play through title → level 1 → level 2 → win; PC and GBA export
archives produced. Defects found there (F-04, F-05, F-07 … F-14) are tool defects and carry over unchanged.

## Test 2 — "Ember Trial", project-owned C++

Project: `phxnew` template under the gitignored `build/audit-2026-11-16/ember_trial`. Source retained in
[`evidence/ember_trial_src/`](evidence/ember_trial_src/).

**What the project code adds**

- Components `Health {hp, invuln_ticks}`, `Stompable {bounce, score, sound, armoured}`, `Hover {speed, range}`
  registered with `PHX_COMPONENT`.
- A system: hover AI, and a contact rule read from `Behaviours::hits()` — landing on a `Stompable` defeats it
  and scores, touching it otherwise costs a hit point; zero hit points goes to the `gameover` screen.
- A custom main menu (New game / Continue / Jump button / Quit), pause menu (Resume / Save / Menu) and HUD
  (hit points as text and a bar) drawn with `phx::UI`.
- Save and continue through `app.platform()->save/load`; an A/B swap through `app.input_map()`.
- A project-owned self-test (`EMBER_SELFTEST=1`) that calls the game's own functions on fixed frames and logs.

**Ledger**

| # | Step | Result |
|---|---|---|
| 1 | Run > Build with two new source files | PASS first attempt, no build configuration touched |
| 2 | `build/components.json` contains the three components with types and defaults | PASS ([file](evidence/ember_trial_components.json)) |
| 3 | Prefab editor lists them | PASS ([screenshot](evidence/custom-components-in-inspector.png)) |
| 4 | Tick `Health` on `player`; set `Health_hp` = 4 | PASS; columns `Health_hp:i16`, `Health_invuln_ticks:i16` |
| 5 | New prefab `ember`: untick `Hazard`, tick `Stompable` | PASS; `Stompable_bounce:f32 = 160`, `score = 10` filled from C++ defaults ([file](evidence/ember_trial_prefabs.json)) |
| 6 | Place an `ember` in the map editor | PASS only via the F-05 workaround (place `enemy`, retype) |
| 7 | Spawn property `Stompable_score = 25` | PASS, saved as a Tiled property |
| 8 | Run > Play | PASS; custom menu drawn ([screenshot](evidence/custom-menu-in-game.png)) |
| 9 | Navigate the menu / pause menu by keyboard | **NOT VERIFIED** — injected keys were not received after the window lost focus |
| 10 | Headless desktop run, scripted input | PASS; log `ember: stomp #1 score=25` (inspector override reached project code) |
| 11 | Headless GBA profile | **FAIL: exit 139** — `SparseSet<ember::Hover>::init`, `world.h:43` (N-01) |
| 12 | Project-side fix: `cfg.max_entities = 64` on small targets, in `on_configure` | PASS on GBA (arena 93,560 / 163,488) and PSP; re-run without it still exits 139 |
| 13 | Self-test on desktop, GBA-sim and PSP profiles | PASS, identical on all three: `remap A<-5 B<-4`, `new game hp=4`, `hurt #1 hp=3`, `save rc=0 hp=3`, `continue ok=1 hp=3` |
| 14 | Type a bad line in Studio's code editor, save, Build | PASS; console shows `…/src/gameplay.cpp:74:14: error: 'oops' was not declared` and `Build: FAIL (exit 2)` ([screenshot](evidence/compile-error-in-console.png)) |
| 15 | Click the error | PASS; `gameplay.cpp` opened with the caret on line 74 (delete-line removed exactly that line) |
| 16 | Save, Build again | PASS; binary rebuilt one second after the save |
| 17 | Run > Export for PC | PASS; `dist/ember_trial-linux.zip` (executable, `build/ember_trial.phxp`, README) |
| 18 | Unpack elsewhere, launch from `/` with the self-test | PASS; same log lines as step 13, exit 0, save written beside the executable |
| 19 | Run > Debug (gdb), Export for GBA of this game, native emulator run | NOT RUN |

**Boundaries of step 18.** The unpack directory was outside the project but inside the repository's
`build/` tree; SDL used its dummy video and audio drivers, so no window or sound device was involved; the
machine has SDL2 installed. It shows the packaged binary finds its bundle from its own folder and that the
custom logic and save path are in it. It does not show a clean-machine install or real presentation.

**Boundaries of the self-test.** It calls game functions and moves entities directly rather than pressing
keys, so it verifies the rules, save format and API behaviour, not the menu's input handling.

## Where engine knowledge was needed

Nowhere was an engine edit needed. Engine knowledge beyond the public docs was needed twice: diagnosing the
GBA crash (a backtrace into `world.h`), and realising a HUD cannot be layered onto `GameFlow::render`.
