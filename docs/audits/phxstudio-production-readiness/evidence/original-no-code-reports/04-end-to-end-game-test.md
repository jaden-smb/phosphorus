# Phosphorus Adventure — end-to-end test record

## Environment and evidence rules

- Date: 2026-10-24; checkout `3245ab0c4e1aa51147a1a1b5d0a0537a0a3d8dba`; working tree initially clean.
- Linux x86_64, kernel `7.2.11-arch1-1`; g++ `16.2.1`; Python `3.14.8`; SDL2 compatibility installation reports `2.32.74`.
- Desktop sockets: `DISPLAY=:1`, `WAYLAND_DISPLAY=wayland-1`. A real interactive display was available. Studio built and launched successfully. Later tests explicitly selected SDL's installed X11 driver to target only audit windows for input/readback.
- devkitARM `16.1.0` exists at `/opt/devkitpro/devkitARM` despite not being on PATH. mGBA Qt `0.10.5` is installed. PPSSPP is installed, but PSP compiler, Windows cross compiler/Wine, and CMake were unavailable in the inspected environment. No new dependencies were installed.
- Main isolated project: `/tmp/phx-production-audit/phosphorus_adventure`. Diagnostic projects use separate `diagnostic-*` folders. Existing examples and production files were not edited. No commits, pushes or cleanup of unrelated artifacts.
- Studio's built-in `--script` drives real pointer/keyboard events into its panels; authoring scripts use clicks, Quick Open, field input and save commands. They do not write project JSON/C++ directly. The `open` command was used only in the separate boundary diagnostic, not to author the main game.
- The compositor resized Studio to approximately 930×992 window pixels; scale 1 made the canvas the same size. An initial scale-2 click missed the New button because the actual canvas differed from the assumed size. The resulting startup-only image is preliminary evidence, not a failed New Project operation. Subsequent scripts use inspected coordinates.
- Scripted/shot runs suppress real user session/recent-project writes. Consequently normal per-user session restoration and recent-project updates are **UNVERIFIED**, although source/model support exists.
- X11 window captures sometimes lagged the intended event. Captured states and runtime logs are distinguished from input intentions. The final Linux run selected SDL software presentation. Native mGBA screenshots were used to resolve GPU desktop-readback ambiguity.

The `.gui`, `.cpp` and `.py` files in [evidence](evidence/) are audit automation/diagnostics, not changes to the engine. The game's generated adapter was compared byte-for-byte to a newly generated same-name template: [template identity](evidence/template-identity.txt). No gameplay C++ or raw configuration/data file was manually edited in the acceptance project.

## Build and validation ledger

| Operation | Result | Evidence / limits |
|---|---|---|
| `make -j2 studio` | PASS, exit 0 | [Build log](evidence/build-studio.txt); actual SDL window launched |
| `make -j2 check BUILD=build/audit-production` on cold artifacts | FAIL, exit 2 | [Original log](evidence/check.txt); PHXPACK png fixture ordering race, F14 |
| `make check BUILD=build/audit-production` | PASS, exit 0 | [Sequential log](evidence/check-sequential.txt). Includes editors, pipeline, project-check, behaviors, flow, dialogue, all other check suites and depcheck. Unit binary: 197,322 checks / 158 cases. Passing model tests are not GUI proof. |
| `make -j2 determinism BUILD=build/audit-production` | FAIL, exit 2 | [Alternate-root log](evidence/determinism.txt); missing alternate-root render frame, F14 |
| `make -j2 determinism` | PASS, exit 0 | [Normal-root log](evidence/determinism-default.txt); 17 suite outcomes + rendered frame identical across scalar tiers |
| `make -j2 sanitize BUILD=build/audit-production` | PASS, exit 0 | [Sanitizer log](evidence/sanitize.txt), full check suite. Fixtures were already generated; this does not disprove the cold parallel race. Standard target disables leak detection. |
| `make depcheck` | PASS, exit 0 | [Output](evidence/depcheck.txt): 33 edges, acyclic and correctly layered |
| Studio Measure budgets | PASS job; reports populated | 1800 frames each on desktop/GBA/PSP host profiles. Both authored map sizes repeatedly loaded; 30 sounds queued, nonzero mixer peaks, no logged warnings/errors. [Desktop](evidence/authored-game-desktop.txt), [GBA](evidence/authored-game-gba.txt), [PSP](evidence/authored-game-psp.txt). |
| Studio Export for PC | PASS job and package | [Console screenshot](evidence/29-final-export.png), [archive/dependency inspection](evidence/final-export-inspection.txt) |
| Independent exported Linux run | PASS boot, level render, movement/jump and clean exit | [Input log](evidence/final-standalone-input.txt), [runtime log](evidence/final-standalone/standalone-runtime.txt), [gameplay](evidence/final-standalone/runtime-level.png), [after movement](evidence/final-standalone/runtime-after-movement.png). Exact exported branch/complete win-through not asserted. |
| Studio Export for GBA | PASS cross-build/package/size gate | ROM 309,176 bytes; IWRAM static 21,200 bytes; EWRAM static 8 bytes. [Size output](evidence/gba-size.txt), [console](evidence/gba-export-console/studio-before-close.png). Dynamic arena not covered by static size gate. |
| Native mGBA title/HUD | FAIL | [Native title](evidence/gba-runtime/native/phosphorus_adventure-0.png) is blank; [gameplay](evidence/gba-runtime/native/phosphorus_adventure-1.png) renders world/player but no HUD text. F16. Emulator frame rate/title alone was not accepted as proof. |
| Windows/PSP native game export/run | UNVERIFIED | Required compiler toolchains absent. PSP profile is a host simulation, not an EBOOT test. |
| Physical GBA/PSP, clean-machine Linux, Windows restricted-PATH run | UNVERIFIED | Not performed; do not inherit historical README verification claims |

Tests ran sequentially when their generated fixtures could conflict; independent Studio compilation and read-only inspection overlapped. The first check's parallel race and determinism's BUILD issue were retained rather than hidden by patches.

## GUI-only action ledger

| ID | Exact operation / expected behavior | Observed result | Status and source |
|---|---|---|---|
| G01 | Launch Studio → New Project → name “Phosphorus Adventure”, location `/tmp/phx-production-audit` → Create. Expect self-contained project source/assets/metadata. | Project created; Explorer/welcome shown; 11 standard launches. | PASS. [Script](evidence/create-project.gui), [image](evidence/03-created.png). `main.cpp:964`, `projectdoc.h:660`. |
| G02 | Startup picker → Open project → enter main project folder → Enter → Quick Open `cavern.tmj`. Expect saved map/spawns/properties. | Reopened map contains floor/platform/hazard, six spawns and movement overrides. | PASS. [Script](evidence/reopen-export.gui), [image](evidence/25-reopened.png). `main.cpp:997`, `workspace.cpp:153`. |
| G03 | Run view → Build; then Bake assets. Expect compiled project, schema and valid bundle, visible job result. | Build exits 0; converter output and bundle created. Component list becomes available after Build. | PASS with first-build discoverability limitation. [Script](evidence/build-and-bake.gui), [build](evidence/05-build-result.png), [bake](evidence/06-bake-result.png). `Makefile:768,777`. |
| G04 | New Tilemap → name `cavern`, folder `assets`, 32×20 cells, 8×8 tiles → select `tiles.png`; rectangle-paint floor and platform; set solid/hazard flags; place spawns. | Saved 105 nonempty tile cells; tile flags and six spawn records persisted. | PASS. [Create](evidence/create-level.gui), [paint](evidence/paint-level.gui), [map](evidence/23-player-properties.png). `workspace.cpp:912`, `ed_map.cpp:172`. |
| G05 | Quick Open prefabs table; inspect component checkbox list and defaults. | Eight stock types listed after Build. Existing unmaterialized fields show `-`; no semantic asset picker. | LIMITED. [Image](evidence/08-prefabs.png). `ed_table.cpp:387`, `components.h:93`. |
| G06 | Duplicate coin prefab row; rename type `checkpoint`, sprite `sign`; remove Pickup, attach Checkpoint. Place new spawn and set its type. | Checkpoint row and spawn saved. Project prefab name missing from placement dropdown; exact type had to be typed into the spawn inspector. | PASS with disclosed GUI workaround. [Script](evidence/checkpoint-audio.gui), [image](evidence/20-checkpoint-prefab.png), F06. No file/code editing workaround. |
| G07 | Select cavern player → add typed properties `PlatformerController_speed=85`, `PlatformerController_jump=220` → Save. | Properties persisted and reloaded. Requires knowing internal field names. | PASS with usability limitation. [Script](evidence/configure-player.gui), [image](evidence/23-player-properties.png). `ed_map.cpp:919`, `level.cpp:225`. |
| G08 | Quick Open `hero.sprdef`; set color via hex field; draw a stripe in first four frames; Save; inspect clips/transitions. | PNG saved; sheet/frame/clip/transition panels visible. No custom trigger logic authored. | PASS painting/persistence; transition editing not exercised. [Script](evidence/customize-assets.gui), [image](evidence/17-sprite-custom.png). |
| G09 | Dialogue line field → custom greeting → Save → Play simulator. Jump SFX frequency → 360 → Save → Play. Open theme song. | Text/frequency saved; simulator/waveform/song panels operate. Existing choice expressions/theme retained. | PASS scoped editing; human-perceived audio and exported NPC branch not verified. [Dialogue](evidence/18-dialogue-custom.png), [SFX](evidence/19-sfx.png), [song](evidence/21-song.png). |
| G10 | Flow table → select level1 → duplicate row → set name level2, map cavern, banner THE LANTERN CAVERN → Save. | Flow has title, level1, level2, end, gameover. Host runs repeatedly log 30×20 then 32×20 maps. | PASS. [Script](evidence/connect-levels.gui), [image](evidence/14-flow-two-levels.png), profile logs. `flow.cpp:91,125`. |
| G11 | Run → Play; interact with separate test game window. Expect title/game/HUD/debug/pause and game exit. | Title/game/HUD and developer overlay captured. Later exported run confirms motion/jump. Some repeated-key screenshots lag; not all intended actions were credited. | PASS basic run; LIMITED interaction coverage. [Original live level](evidence/play-runtime/runtime-level.png), [live pause/debug](evidence/play-runtime/runtime-pause.png). |
| G12 | Run → Measure budgets → Budget view. | Reports for all three host profiles; both maps exercised; GBA arena yellow near limit. | PASS report workflow. [View](evidence/26-budget-view.png), [reports](evidence/budget-gba.json). Not proof of native glyph correctness. |
| G13 | Run → Export for PC; reopen project through picker and export final saved version. | Linux folder/ZIP generated, final native `.phxp` 237,864 bytes. | PASS packaging. [Script](evidence/reopen-export.gui), [inspection](evidence/final-export-inspection.txt). |
| G14 | Run → Export for GBA. | ROM and ZIP produced with successful static size gate; native text fails afterward. | BUILD PASS / GAME UI FAIL. [Script](evidence/export-gba.gui), F16. This export preceded the final movement-override tuning; the font was unchanged. |
| G15 | Paint one deliberate unsaved extra pixel → Run Bake → return Editor → close tab. | Bake succeeds using saved disk bytes; document remains dirty, disk hash unchanged. Closing tab offers Save/Don't save/Cancel; discard only this deliberate temporary edit. | Save prompt PASS; launch consistency FAIL (F07). [Script](evidence/dirty-launch.gui), [dirty tab](evidence/27-dirty-after-bake.png), [prompt](evidence/28-unsaved-dialog.png), before/after hashes. |

Coordinate corrections while creating spawns were automation corrections, not application failures: after the spawn list grew, two type edits initially landed on the wrong rows/fields. The final saved map was independently read back, the correct types were assigned through the inspector, and the project snapshot retains the corrected result. No raw JSON patch was used.

## Acceptance phases and requested game features

| Phase | GUI-only result | What is still absent/unproven |
|---|---|---|
| A — Project | Created and reopened, metadata/default assets/generated adapter/launches present. Immediately buildable for ordinary title. | Quoted-title edge case fails in separate diagnostic; no general runtime configuration UI. |
| B — Levels | Two maps, original second layout, collision flags, spawns, template background/parallax, row-based transitions, save/reopen. | New layer reordering/multiselect/viewport pan edge cases not exhaustively exercised. Collision and camera previews are limited. |
| C — Player | Template animated sprite edited; stock body/collider/camera retained; per-spawn speed and jump overridden. No custom class written. | GUI input binding settings absent. No direct resolved-default component editing until columns exist. |
| D — Mechanics | Stock coin, hazard, Patrol+Hazard enemy, Exit, Talk sign, lives, and new checkpoint prefab placed. | No general switch/locked-door/conditional victory/timer/combat authoring. Exact checkpoint respawn was not individually asserted in exported game. |
| E — UI/flow | Fixed title, counter/lives HUD, pause label, game-over retry and ending supplied by GameFlow; second screen row inserted. | No custom main/pause menu buttons, layout or arbitrary HUD bindings. Win/game-over/restart semantics covered by existing flow suite, not full exported-game win-through. |
| F — Audio/dialogue | Existing theme visible; jump SFX edited/auditioned; custom greeting saved; Talk association and choices retained. | No new original song composed; no live exported NPC branch demonstrated; arbitrary gameplay consequences not authorable beyond current variable operations. |
| G — Test/debug/save | Play, live overlay, collision view, measured budgets, file save/reopen and unsaved-close prompt observed. | No progress save/load/Continue integration. Full step/slow/halt/gdb workflow not GUI-tested; no live-edit save-back. |
| H — Export | GUI Linux export independently launched, bundle resolved, player/HUD visible, motion/jump observed, clean exit 0. GUI GBA export builds, emulator gameplay graphics appear. | GBA text is broken; Windows/PSP native distributions unverified; complete player journey and clean-machine dependencies not fully qualified. |

**Strict overall acceptance: FAIL.** A substantial stock-platformer subset was built without code, but the requested complete creator workflow was not completed. We did not add C++, manually repair tables/config, substitute an existing example, or use terminal authoring commands to pretend unsupported features worked.

The first requested capability whose available implementation requires project programming is **input-binding configuration in Phase C**. Later decisive blockers are **custom pause/main-menu UI, custom gameplay rules and persistent save/load**. No manual code/config edit was actually performed; those operations remained blocked while supported GUI work continued.

## Diagnostic/manual paths, explicitly outside strict GUI credit

| Probe | Result | Interpretation |
|---|---|---|
| `phxnew` + generic Build for quoted title | Compiler failure | Same shared creator as GUI; proves F09, not a completed GUI project |
| Component model with two prefabs | Existing Patrol defaults become zero | F05 model/runtime-resolution defect; not asserted as a newly observed visual enemy regression |
| Process-local save failure injection | Truncated file, success=true, dirty=false | F01 data loss; no real disk was filled |
| Small-arena ECS probe under UBSan | Null component-array store | F10; standard sanitizer suite passes because this failure path is not covered |
| External schema symlink | Marker appears in component UI | F08 secondary-read bypass; separate diagnostic project only |
| ZIP/dependency inspection and relocated player launch | Native Linux package works with installed libraries | Independent verification is permitted terminal use; no authoring credit claimed |
| Native mGBA F12 screenshots | Text absent, world/player render | Eliminates desktop-GPU readback ambiguity for F16 |

## Distribution inspection and retained artifacts

The final Linux ZIP contains exactly the player executable (1,222,664 bytes), `build/phosphorus_adventure.phxp` (237,864 bytes), and README (422 bytes). ZIP CRC check returned no bad member; executable mode is recorded as 0755. It was copied to `/tmp/phx-audit-final-distribution` and launched with cwd `/tmp`, without Studio. The executable hash matches the copied package; its bundle hash is recorded in [final inspection](evidence/final-export-inspection.txt). System SDL2, libstdc++, libm, libgcc_s and libc remain dependencies. No clean OS image was tested.

- [GUI-authored project snapshot](evidence/phosphorus-adventure-author-project.zip) — author files and unchanged generated C++/metadata; excludes build/dist.
- [Final Linux distribution](evidence/phosphorus-adventure-linux.zip).
- [GBA distribution tested](evidence/phosphorus-adventure-gba.zip) — built before final player speed/jump override tuning; contains the unchanged failing proportional font.
- [Final standalone runtime evidence](evidence/final-standalone-input.txt).
- [Native mGBA screenshot procedure and failures](evidence/mgba-native-probe.txt). Hidden helper-window capture failures were retained; successful native screenshots are the authority for ROM output.

There is no engine license/third-party notice file in the package. Release also retains developer editing controls (F13/F15). Thus a valid Linux launch is evidence of useful export plumbing, not proof of a qualified commercial release.

## Missing automated coverage

Existing suites strongly cover the engine, compiler models and many author-format round trips. `editors` tests the widget/model logic, not the complete shell/Host wiring. `project-check` generates a template and samples runtime behavior; it does not visually author a new project or inspect a player archive. F05/F06/F16 escaped those boundaries.

Add one GUI-to-package regression with source-integrity assertions and actual pixel/state checks for: fresh creation; second level; reflected defaults and overrides; rename/import; rules/UI/save; save failure recovery; Play using dirty edits; export extraction; player build controls; readable title/HUD/dialogue on PPU; deterministic complete win/lose/restart/continue journeys. Keep target emulation and physical hardware qualification separate.
