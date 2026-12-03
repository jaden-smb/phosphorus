# End-to-end tests — visual authoring and custom C++ IDE workflow

## Corrected acceptance test: Lantern Relay

**New acceptance:** project-owned C++ is permitted and expected; engine/tool/build-infrastructure edits are prohibited. Visual author-data tasks still use Studio. The original Phosphorus Adventure record below is retained as historical evidence of the narrower GUI-only experiment, not as the current mandatory gameplay criteria. The [original report](evidence/original-no-code-reports/04-end-to-end-game-test.md) remains verbatim.

New isolated project: `/tmp/phx-ide-audit/lantern_relay`. Same engine revision/toolchain/display as the original test. No dependencies were installed. Studio's native script driver performs GUI input; `paste_source.py` supplies prepared C++ to the clipboard and invokes ordinary New File/Quick Open/Select All/Paste/Save commands. Preparing project C++ is now authorized authoring, not a workaround. The harness does not directly write project files. JSON was read independently for verification, never manually patched.

### Revised action ledger

| ID | Operation and expected result | Observed result / evidence | Status and source |
|---|---|---|---|
| R01 | New Project → Lantern Relay, `/tmp/phx-ide-audit` → Create | Metadata, default level/assets, source and launch actions created. [Script](evidence/revised-ide/create-game.gui), [log](evidence/revised-ide/gui-create.txt) | PASS; `main.cpp:964`, `projectdoc.h:660` |
| R02 | New C++ source/header in Studio; paste custom classes/systems/Game; save; Run Build | All source files automatically compiled against public includes without metadata/build changes. [Header](evidence/revised-ide/01-header.png), [Build PASS](evidence/revised-ide/02-custom-build.png) | PASS; `workspace.cpp:912`, `ed_code.cpp:498`, `Makefile:745,768` |
| R03 | Declare RelayAgent/RelayEnemy once with PHX_COMPONENT and typed fields; Build | Generated [components.json](evidence/revised-ide/components.json) lists both custom and eight stock components with supported types/defaults | PASS; `reflect.h:114`, `component_schema.cpp:50`, `Makefile:774` |
| R04 | Prefabs: remove stock controller/camera from player, attach RelayAgent; speed96/jump210/required2/enabled1/goal relay_win. Slime: remove Patrol, add RelayEnemy speed24/range28, retain Hazard. Save/Bake | GUI checkboxes/typed fields persisted. [Player](evidence/revised-ide/03-player-component.png), [enemy](evidence/revised-ide/04-enemy-component.png), [saved data](evidence/revised-ide/authored-prefabs.json) | PASS with existing F05 default caveat; `ed_table.cpp:423`, `components.h:93`, `level.cpp:212` |
| R05 | Close/reopen Studio; open prefabs; Play custom game | Values survived [reopen](evidence/revised-ide/06-reopened-properties.png). GUI Play console reports 13 runtime checks PASS. [Console](evidence/revised-ide/05-custom-runtime-checks.png) | PASS; no Behaviours::update/GameFlow dependency in custom code |
| R06 | New project source `diagnostic.cpp` containing deliberate #error; Build | 1 error/0 warnings; source path/line/message and failed job visible. [Image](evidence/revised-ide/07-compiler-error.png) | PASS negative test, not an engine compile defect |
| R07 | Click compiler diagnostic; edit it to a comment; Save/Build | Correct project file opened at line1/column2; subsequent Build PASS. [Navigation](evidence/revised-ide/08b-error-navigation.png), [recovered](evidence/revised-ide/09b-build-recovered.png) | PASS; `main.cpp:3054`, `workspace.cpp:153`; initial wrong-coordinate attempt retained separately |
| R08 | Run → Debug, with game-owned runtime checks enabled | gdb launched, all checks passed, inferior exited normally. [Image](evidence/revised-ide/10b-debug.png) | PASS scoped batch-debug launch; `Makefile:786` |
| R09 | Export for PC in Studio | Release binary, bundle and ZIP generated. [Image](evidence/revised-ide/11-linux-export.png), [ZIP](evidence/revised-ide/lantern-relay-linux.zip) | PASS build/package; `Makefile:1492`, `export_project.py:117` |
| R10 | Extract ZIP to unrelated `/tmp` folder, run with cwd `/tmp`, no Studio required | Exit0; all 13 checks pass in exported binary. [Runtime log](evidence/revised-ide/exported-runtime.txt), [inspection](evidence/revised-ide/export-inspection.json) | PASS independent integration; SDL dummy video/audio used for this automated run, not visual rendering proof |
| R11 | Separate normal desktop run of same exported binary; Z to Play, arrows/jump, Start pause, select Save and Title | Visible title/level/HUD; runtime log records `relay save: OK coins=2 hp=3`. [Input](evidence/revised-ide/live-new-input.txt), [log](evidence/revised-ide/live-new/standalone-runtime.txt), [title](evidence/revised-ide/live-new/runtime-title.png) | PASS basic interaction/save; some X11 frames are stale, so pause/menu/movement screenshots alone are not credited as exact state proof |
| R12 | Exit and launch another normal process; Down/Z Continue | `relay continue: coins=2 hp=3`, exit0. [Log](evidence/revised-ide/live-continue/standalone-runtime.txt) | PASS cross-process Linux persistence; no source/config edits between runs |
| R13 | Add temporary project-only abort probe through Studio; Debug | Backtrace identifies `src/diagnostic.cpp:7`; GUI nevertheless says Debug PASS exit0. [Image](evidence/revised-ide/12-crash-debug.png), [probe](evidence/revised-ide/diagnostic-crash.cpp) | Backtrace PASS / status FAIL, **new F19**. Probe removed through Studio before GBA export/final source snapshot |
| R14 | Export for GBA through Studio after resolving probe | Custom source cross-compiles; ROM 316320 bytes; size gate PASS. [Image](evidence/revised-ide/13-gba-export.png), [ZIP](evidence/revised-ide/lantern-relay-gba.zip) | PASS build/package; real devkitARM, not host-only simulation |
| R15 | Native mGBA boot; F12 title screenshot, A to Play, F12 gameplay | Fixed-grid custom title, menu labels and HUD visible. [Title](evidence/revised-ide/gba-fixed-font/native/lantern_relay-0.png), [game](evidence/revised-ide/gba-fixed-font/native/lantern_relay-1.png), [probe log](evidence/revised-ide/mgba-fixed-font.txt) | PASS narrow native render; project explicitly selects public fixed-grid font; original F16 remains open |
| R16 | Independent public-profile test of custom project | All 13 checks PASS on desktop, GBA fixed-point/PPU and PSP host profiles. [Desktop](evidence/revised-ide/custom-desktop-runtime.txt), [GBA](evidence/revised-ide/custom-gba-runtime.txt), [PSP](evidence/revised-ide/custom-psp-runtime.txt) | PASS diagnostic integration, not native PSP/GBA save/audio qualification |
| R17 | Rerun full required gate | `make check BUILD=build/audit-production` PASS, including editors/pipeline/project-check and depcheck 33 edges. [Log](evidence/revised-ide/check.txt) | PASS warm sequential gate; original cold parallel issue remains |
| R18 | Inspect includes and production source diff | Only public engine/local headers; no engine/tools/tests/examples/Make/CMake source changes. [Record](evidence/revised-ide/source-integrity.txt) | PASS scoped engine independence |

### Custom game and integration assertions

The game owns its Game subclass, controller/enemy ECS systems, screen FSM, UI, health/damage, collectible-gated exit, pause/restart, versioned save data, dialogue-variable adapter, music and SFX calls. It reuses generated project art/map/audio, **not an existing demonstration game**. The code replaces the template's GameFlow adapter and does not run the stock behavior system. The saved Hazard tag on the slime is not responsible for custom damage.

The 13 checks assert: (1) GUI speed96/required2/enabled/hash values, (2) custom enemy attachment, (3) controller jump/motion, (4) enemy patrol initialization, (5) paused physics, (6) coin contacts, (7) gated victory, (8) health/loss, (9) save success, (10) restored progress, (11) dialogue activation, (12) logical input remapping, (13) queued audio events. Restart/load is exercised by repeated new games but is not counted as a separate assertion. GUI jump210 is persisted; the test does not independently assert its exact numeric value.

`PHX_RELAY_TEST` is a game-owned test hook, not an engine facility. It injects deterministic input and teleports to contacts, then quits after 55 updates. This tests integration quickly but bypasses navigation difficulty and does not prove human-completable level design. Exported normal-process save/Continue is separate evidence. No human-perceived audio quality, full NPC choice consequence, every victory/menu pixel, controller hardware or exhaustive playthrough is claimed.

**Game scope:** Lantern Relay is a small one-level custom-code game loop. It does not implement the entire original multi-level Adventure wishlist. The prior GUI project independently proves two-map authoring and stock transitions. Combining those results is evidence of complementary capabilities, not a claim that one newly tested game contains every feature. Completing a commercial game, every scene tool and all failure paths remains beyond the tested sample.

### How far engine-independent development progressed

Creation → project C++ authoring → automatic schema → visual custom prefab properties → save/reopen → Bake/Build/Play → compiler-error recovery → gdb backtrace → Linux/GBA export → independent Linux execution/save/Continue all completed without engine or build-infrastructure edits. **No exercised gameplay task first required an internal engine modification.** Custom UI was written in permitted project C++; its missing visual layout editor remains a separate graphical-authoring gap. Default GBA proportional text requires an engine/tool fix or the disclosed fixed-grid project choice.

Independent verification commands (`make project-run`, target bake, ZIP inspection, logs and relocated launches) are diagnostic checks, not substituted Studio authoring steps. The full engine sanitizer/determinism gates below were already run on this unchanged engine revision; they were not needlessly repeated after documentation/project-only work.

### Artifacts and reproducibility

- [Final project author snapshot](evidence/revised-ide/lantern-relay-author-project.zip), excluding build/dist/save files. Final diagnostic.cpp is a resolved comment.
- [Linux distribution](evidence/revised-ide/lantern-relay-linux.zip); executable 1422816 bytes, bundle 236216 bytes, README 401 bytes; CRC good, executable 0755. Requires installed SDL2/C++/C runtime; no notices or clean-machine baseline (F15).
- [GBA distribution](evidence/revised-ide/lantern-relay-gba.zip); fixed-font choice in project code, not an engine patch.
- [Prepared source](evidence/revised-ide/main.cpp), [component/system source](evidence/revised-ide/gameplay.cpp), [header](evidence/revised-ide/gameplay.h). GUI paste adds a trailing newline; source snapshot is the authority for exact saved bytes.
- [Native script](evidence/revised-ide/configure-components.gui), [corrected diagnostic/debug/export script](evidence/revised-ide/diagnostic-recover-corrected.gui), [crash/GBA script](evidence/revised-ide/crash-debug.gui). Coordinates depend on observed canvas size.
- First diagnostic-recover attempt clicked a non-diagnostic row. Build/Debug/Export consequently retained the intentional compiler failure. Logs/images07–10 preserve that harness error; `08b/09b/10b` are the corrected successful observations. Do not classify the missed click as an application defect.
- mGBA's hidden helper windows failed ImageMagick readback as before; native F12 images from the owned emulator process are the render authority.
- All original evidence is unchanged; the revised evidence has its own manifest. Scripted Studio runs suppress real user session/recent-project writes.

## Historical experiment: Phosphorus Adventure under the original GUI-only constraint

The following original ledger describes observations at the original scope. Its unimplemented C++ gameplay tasks are no longer mandatory blockers under the corrected requirements.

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

**Historical GUI-only acceptance: FAIL under the superseded criterion.** This describes the original experiment only. The new programmer-facing test above completes custom-code workflows without engine changes; the old result does not imply public API extensibility fails.

Historically the first requested capability needing project C++ was input-binding configuration. That is now permitted and tested. Custom gameplay, menus and saves are no longer rejected merely for using public project code; visual UI layout remains an editor requirement. The original project was left unchanged to preserve its evidence.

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

Add one GUI-to-package regression with source-integrity assertions and actual pixel/state checks for: fresh creation; second level; reflected defaults and overrides; rename/import; custom project C++/visual UI/project-owned saves; save failure recovery; Play using dirty edits; export extraction; player build controls; readable title/HUD/dialogue on PPU; deterministic complete win/lose/restart/continue journeys. Keep target emulation and physical hardware qualification separate.
