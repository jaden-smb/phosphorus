# Gap analysis and finding register

Revision audited: `3245ab0c4e1aa51147a1a1b5d0a0537a0a3d8dba`, 2026-10-24. No production source was changed to obtain these results. **Confirmed GUI**, **confirmed diagnostic**, **source-confirmed gap**, and **unverified risk** have different evidentiary meanings. Diagnostic reproductions are distinct from GUI observations. Project C++ is now authorized; lack of no-code gameplay is not a failure. The original report is archived verbatim.

Complexity estimates are implementation effort ranges for an engineer familiar with the tree, not commitments. Validation and review are included at a rough level; cross-device qualification can add calendar time.

## Revised disposition register

Changed severity below reflects the new programmer persona, not fixes. Existing detailed reproductions remain valid unless explicitly withdrawn. The [archived report](evidence/original-no-code-reports/05-gap-analysis.md) preserves the original classifications.

| ID | Revised severity/disposition | Reason / evidence origin |
|---|---|---|
| F01 | P0 retained | Confirmed diagnostic data-loss path; programming permission does not repair it |
| F02 | P3 optional, former P1 withdrawn | Custom game C++ is intended and newly verified |
| F03 | P1 visual-authoring gap retained | Public custom UI works; visual layout still missing |
| F04 | Mandatory blocker withdrawn; optional P3 presets | Public save/load and exported Continue newly verified |
| F05 | P1 retained | Numeric default materialization corrupts existing prefabs |
| F06 | P2 retained | Wrong-root project prefab discovery |
| F07 | P2 retained | Dirty launches silently use saved disk state |
| F08 | P2 retained | Secondary schema read bypasses declared boundary |
| F09 | P2, former scoped P0 | Broken accepted title is recoverable in allowed project source; creation bug remains |
| F10 | P2 retained | Confirmed allocation-exhaustion diagnostic, not default GUI crash |
| F11 | P2 retained | Missing semantic/target preflight and capacity diagnostics |
| F12 | P1 import / organization work P2 | Managed external import is an essential graphical workflow; no new bug reproduction claimed |
| F13 | P2 retained | Player exports retain dev editing hooks |
| F14 | P2 retained | Cold parallel/build-root gate failures |
| F15 | P2 retained | Missing notices/dependency qualification; Windows details source risk |
| F16 | Target P0 retained | Default native GBA text broken; public fixed-grid workaround now verified |
| F17 | P2 UX, former P1 withdrawn | Public configuration/logical remapping works; physical mapping scope separate |
| F18 | P3 retained | Stale status material/onboarding |
| F19 | P2 new confirmed finding | gdb inferior crashes but Studio says PASS |

## P0 — critical failures

### F01 — A failed buffered save reports success and clears the dirty flag

- **Status/subsystem:** confirmed diagnostic; document persistence.
- **Source:** `tools/phxstudio/textdoc.h:89`, particularly ignored `fclose` at `:94`; similar direct truncating writers in `projectdoc.h:257`, `pixeldoc.h:524`, `tools/phxtmap/editor.h:497`, `tools/phxentity/editor.h:350`, `ed_dialogue.cpp:56`, `ed_sfx.cpp:52`, `ed_song.cpp:68`, `ed_font.cpp:51`.
- **Reproduce:** compile/run [save-failure.cpp](evidence/save-failure.cpp). It limits only its own output-file size to 32 bytes, attempts to save a 256-byte document under `/tmp`, then restores the limit for reporting. It does not fill a disk.
- **Expected / actual:** failed save retains dirty state and the previous file. Actual: 32 bytes persisted; `save_file=true`, `dirty=false`, empty error. [Output](evidence/save-failure.txt).
- **Root cause:** `fwrite` succeeds into a stdio buffer; the later flush/close error is discarded. Opening the destination with `wb` also destroys the original before replacement is proven.
- **Solution/dependencies:** shared host-side atomic save helper; write sibling temporary file, check write/flush/close, atomically replace, clear dirty state only after success. Preserve multi-file sprite assets coherently. No runtime/module changes needed.
- **Validation:** injected short write, close failure, replace failure and recovery after restart; verify original bytes remain and dirty prompt persists. Exercise every document format through its panel.
- **Complexity:** medium, roughly 4–8 engineer-days across all writers.

### F16 — Exported GBA projects silently lose title/HUD text

- **Status/subsystem:** confirmed native emulator screenshot plus source tracing; font baking/PPU integration. **Target-specific P0.**
- **Source:** generated font `tools/phxstudio/projectdoc.h:550`; glyph measurement `tools/phxpack/font.h:72,87,95`; `engine/ui/src/ui.cpp:55`; `engine/render/src/gba/gba_ppu.cpp:479` (dimension/alignment rejection at `:484`).
- **Reproduce:** create the normal project, export for GBA in Studio, launch its ROM in mGBA. Use mGBA's native F12 screenshot, then press Start and take another. The audit project uses the generated proportional font unchanged.
- **Expected / actual:** readable title, HUD and game-over/dialogue text. Actual title frame is blank; after Start the map/player render while HUD text is absent. Native frames: [title](evidence/gba-runtime/native/phosphorus_adventure-0.png), [gameplay](evidence/gba-runtime/native/phosphorus_adventure-1.png). ROM and static-memory gates pass.
- **Root cause:** proportional font glyphs use cropped source widths/origins. PPU submission skips rectangles that are not 8-pixel aligned/sized. Those skips do not increment `sprites_dropped`, so the budget report reports zero drops.
- **Solution/dependencies:** make tier-0 font baking emit compatible padded/aligned cells with separate proportional advances, or add an explicitly budgeted compatible glyph path. Preserve the backend boundary; do not add platform branches to game/UI logic. Count/report unsupported draws.
- **Validation:** assert visible title/HUD/dialogue pixels in the generated project on the PPU host model **and** native mGBA VRAM/OAM/render output. Compare to a target-appropriate reference, not just submitted-sprite counts.
- **Revised scope/workaround:** Lantern Relay sets public `BitmapFont::glyphs=nullptr` and `advance=6`. Its native mGBA title/HUD are readable ([title](evidence/revised-ide/gba-fixed-font/native/lantern_relay-0.png), [HUD](evidence/revised-ide/gba-fixed-font/native/lantern_relay-1.png)). This permits a game-level workaround without engine modification; it does not qualify the default proportional path. Retain target P0 for the generated-project contract.
- **Complexity:** medium, 3–7 engineer-days plus device regression.

## P1 — essential visual-authoring and correctness gaps

### F03 — Custom UI layouts have no visual authoring document

- **Status/subsystem:** source-confirmed visual-authoring gap; runtime custom UI now verified in project C++. **P1 editor completeness**, not an engine extensibility blocker.
- **Source:** `engine/runtime/src/flow.cpp:188` hardcodes HUD positions, title prompts and PAUSED label; UI primitives at `engine/ui/include/phx/ui/ui.h:61,76`; Studio document dispatch at `tools/phxstudio/host.h:149` has no UI document.
- **Reproduce:** attempt to add Resume/Restart/Options buttons to pause, position two counters, or create a selectable main menu. Inspect the flow table and New document choices.
- **Expected / actual:** configurable UI elements, navigation and action bindings. Actual flow text/music/next/lives/counter cells select fixed layouts; there is no visual custom screen editor. The public UI API does allow project C++ menus, HUD, navigation and callbacks, demonstrated by Lantern Relay. Stock GameFlow is optional.
- **Root cause:** GameFlow renders fixed UI in C++; general UI API exists without a serialized creator surface.
- **Solution/dependencies:** small screen document with rect/label/image/button, anchors/alignment, bounded value bindings and typed project callback/action IDs. A general F02 rule engine is not a dependency. Reuse UI focus navigation/fonts. No HTML/CSS framework or new engine layer required.
- **Validation:** GUI-only menu, custom HUD, pause restart, game-over and ending on Linux and PPU-compatible target layouts; round-trip and exported-input tests.
- **Complexity:** medium/large, 2–4 engineer-weeks for a constrained pixel-layout model and project callback/binding contract.

### F05 — Adding a behavior can reset existing prefabs' numeric defaults

- **Status/subsystem:** confirmed model diagnostic; prefab inspector semantics.
- **Source:** `tools/phxstudio/components.h:93,113,116`; `tools/phxentity/editor.h` field creation; runtime `engine/runtime/src/level.cpp:225`.
- **Reproduce:** two prefabs, old enemy already has Patrol but no authored speed/range columns. Add Patrol to the new enemy through `set_record_component`, the model invoked by the UI checkbox. [Probe](evidence/component-defaults.cpp), [output](evidence/component-defaults.txt).
- **Expected / actual:** old enemy retains defaults 30/32. Actual adding global columns creates old row values 0/0 while new row gets 30/32. Runtime sees those columns and applies zeroes to the old enemy.
- **Root cause:** table-wide materialization and per-record defaults/inheritance are conflated. The component list also displays absent fields as `-` without an editable default widget.
- **Solution/dependencies:** preserve absent/default semantics per record or initialize every existing record using that component when creating a column. Reuse a resolved-field inspector with explicit reset/override state. No ECS rewrite.
- **Validation:** add/remove/re-add components across multiple prefabs, undo/redo and reload; verify old authored and inherited runtime values on both tiers.
- **Complexity:** medium, 3–6 engineer-days.

### F12 — Asset organization has no coherent managed lifecycle

- **Severity/disposition:** **P1** for missing managed external import, an ordinary visual asset workflow; reference-safe rename/move/delete are P2 productivity work within this finding. Raised from the old aggregate P2 classification to reflect the corrected graphical-authoring requirement.
- **Status/subsystem:** source-confirmed editor gap; asset/project UX.
- **Source:** `tools/phxstudio/workspace.cpp:153,693,912`; `project.h:93` stem-based asset source matching; `tools/common/bake_project.py`; `host.h:79` file listing.
- **Reproduce:** attempt external import-copy, rename a hero and repair its sprite/prefab references, or move/delete a referenced tileset through Explorer. Document opening and New asset creation do not provide these coordinated operations.
- **Expected / actual:** references remain valid with undoable managed changes. Actual authors must know file/name conventions and rely on outside file management/manual repairs; raw hashed bundle identities are not an appropriate creator burden.
- **Solution/dependencies:** host asset registry/source IDs, typed reference pickers, dependency-aware import/rename/move/delete, project-level undo transaction. Compile back to existing hashes; no runtime GUID database required.
- **Validation/complexity:** import, rename, move, undo, reload, bake and export a referenced sprite/map/audio asset. Medium/large, 2–4 engineer-weeks.

## P2 — important limitations and reliability defects

### F09 — Quoted project titles generate uncompilable C++

- **Severity/disposition:** **P2**, revised from P0: the accepted title still generates invalid code, but the programmer can repair the title literal in project-owned source through Studio. It is a creation-quality defect, not a demonstrated need to change engine internals. Fix early because the correction is small.
- **Status/subsystem:** confirmed diagnostic on the same creator called by the GUI; project creation/build.
- **Source:** `tools/phxstudio/projectdoc.h:404,660,685`; GUI `main.cpp:964`.
- **Reproduce:** create a separate project named `Adventure "Deluxe"` with `phxnew`, then invoke its normal generic Build. The New Project dialog forwards the same unrestricted display-name string to this function.
- **Expected / actual:** accepted display name produces a playable project. Actual generated line is `cfg.title = "Adventure "Deluxe"";`; compilation fails with a string-literal-operator error. [Creation](evidence/title-template.txt), [build log](evidence/title-build.txt).
- **Root cause:** raw replacement into a C++ string literal; slug normalization does not escape the separate title literal.
- **Solution/dependencies:** encode C++ literals independently from filesystem slugs/JSON; validate control characters. Fail before partial creation when unsupported input is accepted nowhere. No engine rewrite.
- **Validation:** GUI create/build/export titles with quotes, backslashes, punctuation and permitted non-ASCII input. Verify literal title rather than merely successful compilation.
- **Complexity:** small, 1–2 engineer-days.



### F17 — Graphical runtime/input settings are incomplete; public programming is supported

- **Severity/status/subsystem:** **P2**, source-confirmed settings UX gap; former P1 code prohibition withdrawn.
- **Source:** `tools/phxstudio/main.cpp:813,863`; `engine/runtime/include/phx/runtime/app.h:75`; `flow.h:47`; `engine/input/include/phx/input/input.h:40`; physical mapping `platform/src/sdl/sdl_platform.cpp:374`.
- **Reproduce:** open Project settings; title metadata/source/assets/bundles/launches exist but no complete game configuration/input inspector. Compare public Config/PhysicsWorld/InputMap API.
- **Expected / actual:** common settings should be discoverable and target-validated. Current project C++ configuration is legal and works: Lantern Relay sets title/resolution/arena/entities/gravity and verifies logical A-to-B remapping on all host profiles and exported Linux. Missing graphical settings do not force engine changes.
- **Distinct boundary:** InputMap remaps canonical console-style buttons. Arbitrary physical keyboard scancode/action rebinding has no demonstrated game-facing API/UI; do not conflate the two. Gamepad hardware was not tested.
- **Solution/dependencies:** optional runtime-settings document/inspector over Config and logical action defaults; clearly separate metadata display name from runtime title. If arbitrary physical bindings are supported, expose a desktop capability through a public seam rather than instructing games to edit the backend.
- **Validation:** GUI settings round-trip/export; project C++ override precedence; canonical mappings on PC/GBA/PSP; target-incompatible values rejected; physical mappings tested only when implemented.
- **Complexity:** medium, 1–2 engineer-weeks for constrained settings; physical-input API scope requires a separate decision.

### F06 — Map prefab discovery reads from the engine checkout

- **Status/subsystem:** confirmed GUI plus source; map/prefab integration.
- **Source:** `tools/phxstudio/main.cpp:3146` joins `s->root` with project-relative paths, while `StudioHost::root()` at `:3128` returns `ws_root`; fallback vocabulary in `ed_map.cpp:393`.
- **Reproduce:** create a checkpoint prefab in the project; open a new map's spawn dropdown. Screenshot [12](evidence/12-prefab-dropdown.png) contains only player/coin/enemy/spike before other map-local types exist.
- **Expected / actual:** project prefab names are selectable. Actual project-only names are missing; selecting a spawn and typing its exact type manually works (used openly in the acceptance run).
- **Root cause/solution:** wrong root in the host adapter. Resolve through the project root and access policy; test the real Host wiring, not only a synthetic table model.
- **Dependencies/test/complexity:** no runtime dependency; GUI add prefab → dropdown → place → run regression; small, 1–2 engineer-days.

### F07 — Build/Bake/Play/Export consume saved disk state without a dirty-document decision

- **Status/subsystem:** source-confirmed behavior, GUI Bake reproduction retained; iteration workflow.
- **Source:** `tools/phxstudio/main.cpp:2946` queues launches directly; `workspace.cpp:197` save-all exists; map Play-from saves its map separately.
- **Reproduce:** paint an unsaved sprite, invoke Bake from Run, return to Editor. The file remains dirty; the disk hash is unchanged. See `dirty-launch.gui` and matching evidence. Closing that tab does ask to save.
- **Expected / actual:** save/prompt/cancel decision before disk-based operations, or a clear saved-state warning. Actual a successful job can build/export older content silently.
- **Root cause/solution:** launches bypass the existing document save coordination. Apply one prelaunch save policy consistently, including failures and multi-file sprite documents.
- **Dependencies/test/complexity:** depends on F01 safe saves; verify unsaved sprite/map/table/audio edits reach Play/export and cancelled/failed saves block the launch. Small/medium, 2–4 engineer-days.

### F08 — Secondary file reads bypass the project boundary

- **Status/subsystem:** confirmed GUI diagnostic for component schema; source-confirmed additional paths. File access integrity.
- **Source:** `tools/phxstudio/ed_table.cpp:35`; `projectdoc.h:268`; `main.cpp:1056`; `spawnart.h:67,102`; `ed_map.cpp:130`.
- **Reproduce:** isolated diagnostic project has `build/components.json` symlinked to `/tmp/phx-audit-outside-schema.json`. The marker `OutsideProjectMarker` appears in its component panel [24](evidence/24-boundary-schema.png). Ordinary workspace opening of that same external file is refused.
- **Expected / actual:** every secondary read uses canonical AccessPolicy. Actual schema loading directly opens the constructed path. Explicit external bundle paths and referenced spawn sheets have additional unchecked reads in source; those extra paths were not separately exploited.
- **Root cause/solution:** callers mix checked Host operations with raw fopen/model helpers. Require policy decisions for all reads/writes, including schema, manifests, preview sheets and cached budget/trace files. Preserve the intentional project-launch exception.
- **Dependencies/test/complexity:** extend current policy tests to actual panels/Host with symlinks; medium, 3–6 engineer-days. This boundary is not a sandbox for untrusted shell launch commands.

### F10 — Lazy ECS storage can dereference null on arena exhaustion

- **Status/subsystem:** confirmed UBSan diagnostic; ECS allocation/error handling.
- **Source:** `engine/ecs/include/phx/ecs/world.h:38,45,129`.
- **Reproduce:** [ecs-exhaustion.cpp](evidence/ecs-exhaustion.cpp) creates a valid World in an 8192-byte arena, then adds a component whose capacity-sized array exceeds the remaining arena.
- **Expected / actual:** bounded failure reported before corruption/crash. Actual UBSan reports a store to a null component pointer at `world.h:50`. [Output](evidence/ecs-exhaustion.txt). Not an observed default-project GUI crash.
- **Root cause/solution:** lazy store initialization does not check every allocation, and `add` returns a reference. Add fallible reserve/register/preflight paths and a defined failure policy without hot-path heap allocation; avoid half-installed stores.
- **Dependencies/test/complexity:** portable API/error-contract review; inject exhaustion at each store allocation under debug/release and both tiers. Medium/large, 1–2 engineer-weeks.

### F11 — Project validation misses semantic and capability errors

- **Status/subsystem:** source-confirmed coverage gap; native font omission confirms one escaping incompatibility.
- **Source:** `runtime/src/flow.cpp:64,91,125`; `level.cpp:99,124,212`; `level.h:89,142`; `tools/common/bake_project.py`; PPU skips in F16.
- **Reproduce:** a mistyped `next`/Exit target falls back to row order; unknown component warns at runtime; a newly retained ninth map/tileset pair cannot load; PPU-incompatible glyphs are silently skipped. These are distinct from strict source-format/texture-reference bake checks, which are strong.
- **Expected / actual:** preflight links bad references/capacities to authored records before export. Actual some problems degrade only at runtime, and dropped-draw statistics undercount unsupported shapes.
- **Solution/dependencies:** host validation graph covering active prefab table, schemas, named screens/assets/components, single-player prerequisites, counter/clip/map limits, target font/OBJ/BG constraints. Include any future visual UI bindings and project-declared validation callbacks; surface errors in panels. A generic event-rule interpreter is not required.
- **Validation/complexity:** intentionally break each reference/cap; export must block with actionable paths. Medium, 1–3 engineer-weeks, incremental.

### F13 — Player exports keep the live developer inspector and editing controls

- **Status/subsystem:** confirmed exported executable observation/source; release configuration.
- **Source:** `engine/runtime/src/entry/desktop_main.cpp:37`; `devtools.cpp:144,399`; `Makefile:1492`.
- **Reproduce:** export for PC (RELEASE=1), launch independently, press F1/F2. The developer overlay appears; implementation retains pause/step/slow and numeric edit handlers. [Final standalone](evidence/final-standalone/runtime-after-movement.png).
- **Expected / actual:** distinct creator debug run and player package policy. Actual release strips assertions/logging floors but installs all dev hooks unconditionally.
- **Solution/dependencies:** explicit player/developer-tools build option, with export defaulting to player mode; retain creator Debug/Profile launches. No need to remove tooling from debug builds.
- **Validation/complexity:** exported player build ignores F1/F2/edit keys, debug run retains them, gameplay input unchanged. Small, 1–3 engineer-days.

### F14 — Test gates are configuration/order-sensitive

- **Status/subsystem:** confirmed command failures; build/test orchestration.
- **Source:** `Makefile:519,529,1536,1560`; `tests/suites/render_test.cpp` writes literal `build/render_out.ppm`.
- **Reproduce:** on fresh artifacts `make -j2 check BUILD=build/audit-production` fails PHXPACK png because fixture creation has not run. Sequential identical gate passes. `make determinism BUILD=build/audit-production` then fails copying a nonexistent alternate-root render frame. Normal-root determinism passes.
- **Expected / actual:** declared prerequisites and supported build-root use produce reproducible gates. Actual fixture execution ordering is implicit; output paths disagree.
- **Root cause/solution:** declare fixture-producing suite dependencies or generate isolated fixtures; thread output paths into suites. Preserve subprocess failure status in determinism pipelines rather than relying only on grep/diff; that status issue is a source risk, not an injected false-green reproduction here.
- **Validation/complexity:** cold serial/parallel check, alternate BUILD, sanitize, deliberate child failure and both-tier render output. Medium, 2–5 engineer-days.

### F15 — Distribution packaging lacks notices and has incomplete dependency failure reporting

- **Status/subsystem:** confirmed Linux archive contents; Windows behavior is a source-only risk. Export packaging.
- **Source:** `tools/common/export_project.py:41,70,117,148`; repository `LICENSE`.
- **Reproduce:** inspect the actual Linux ZIP. It contains executable, `.phxp` and README, with no engine LICENSE/third-party notices. `ldd` shows system SDL2, C++ runtime, libc and other dependencies.
- **Expected / actual:** package contains the relevant redistribution notices and states/verifies runtime prerequisites. Actual README mentions SDL2; clean-machine compatibility is not tested. Windows missing objdump warns and missing imported DLL searches can finish without reporting every unresolved dependency.
- **Solution/dependencies:** notice manifest, explicit platform prerequisite policy, fail/report unresolved non-system DLLs, clean-machine package smoke tests. Do not claim static/self-contained Linux distribution merely because it runs outside the checkout.
- **Validation/complexity:** archive manifest/license presence, relocated extraction, supported Linux baseline and Windows restricted-PATH VM. Small/medium, 3–7 engineer-days plus Windows qualification.

### F19 — Debug reports PASS when the game crashes under gdb

- **Severity/status/subsystem:** **P2**, newly confirmed GUI negative test plus source; debugging/job-result integrity.
- **Source:** `Makefile:786–789` runs gdb in batch mode with run/backtrace; `tools/phxstudio/jobs.h:230` derives Pass/Fail solely from subprocess status; `main.cpp:2968` displays it.
- **Reproduce:** in an isolated project source, add the [audit-only abort probe](evidence/revised-ide/diagnostic-crash.cpp). It skips PHX_DUMP_COMPONENTS so Build still succeeds. Run Studio Debug with PHX_RELAY_CRASH=1. Then remove the probe through the code editor (performed in this audit).
- **Expected / actual:** crashed inferior yields a failed/crashed debug result while retaining source backtrace. Actual console shows SIGABRT and project `src/diagnostic.cpp:7`, followed by green `Debug: PASS (exit 0)`. [Screenshot](evidence/revised-ide/12-crash-debug.png), [script](evidence/revised-ide/crash-debug.gui).
- **Root cause:** normal gdb batch exit status describes debugger execution, not the inferior's success; no inferior-status propagation or distinct crashed result exists in the launch.
- **Solution/dependencies:** explicitly propagate inferior exit/signal status and distinguish normal finish/crash/cancel; keep the useful backtrace and navigable source. No gameplay runtime or no-code subsystem needed.
- **Validation:** normal exit0, deliberate nonzero exit, abort/segfault and Stop/cancel from a project source. GUI status must match the inferior result; backtrace remains visible and links inside project policy.
- **Complexity:** small, 1–2 engineer-days plus platform-specific debugger result tests. Interactive breakpoint/watch/step UI is separate P2 professional-IDE work, not claimed present.

## P3 — documentation and optional improvements

### F02 — Optional data-authored gameplay rules (former P1 withdrawn)

- **Severity/status:** **P3 optional enhancement**, not a mandatory missing runtime facility. The original finding described a real absence of a general visual event editor but applied the wrong acceptance criterion.
- **Source:** `behaviours.cpp:11,93`; public `World`, `PhysicsWorld::step`, `InputState`, `DialogueVars`; Studio code editor and component inspector.
- **Reproduce / expected / actual:** a visual rule graph is absent. Under the corrected requirement the expected path is project C++; Lantern Relay implements custom movement, patrol, contacts, victory, health, pause and saves through public APIs. All 13 integration checks pass in exported Linux. No engine registration or build patch is necessary.
- **Recommendation/dependencies:** consider typed callback tables or reusable project libraries only when repeated games justify them. Visual scripting, behavior trees, a rule VM and complete graphs are not required production gates. Any optional catalog should reuse public seams and bound queues/state/work on consoles.
- **Validation/complexity:** existing C++ end-to-end fixture is the mandatory regression. If an optional rules feature is chosen later, define its separate deterministic/overflow tests and scope estimate; a useful first catalog/editor could take 4–7 engineer-weeks, outside the minimum roadmap.

### F04 — Stock flow save/Continue omission (mandatory blocker withdrawn)

- **Status/subsystem:** retained template limitation, **not an unresolved mandatory finding**. Save schema and game progression policy are valid project responsibilities; neither a universal save model nor a no-code save wizard is required.
- **Source:** public `engine/platform/include/phx/platform/platform.h` save/load through App; optional `GameFlow` and generated adapter.
- **Expected / actual under revised criteria:** project can persist its own state without platform/backend modifications. Lantern Relay writes a versioned magic/size-checked 24-byte record. Both the game-owned integration check and separate exported Linux processes restore progress; the normal second launch logs coins 2/health 3.
- **Evidence:** [save](evidence/revised-ide/live-new/standalone-runtime.txt), [Continue](evidence/revised-ide/live-continue/standalone-runtime.txt), [project source](evidence/revised-ide/main.cpp). Console persistence and corrupt-save/migration behavior for this custom project remain unverified.
- **Recommendation/dependencies/validation/complexity:** document a public save example and backend limits, optionally provide a small versioned-record helper; no mandatory engine implementation estimate. Keep platform save regression tests and add game-specific cross-process/corruption tests. Graphical slot/Continue presets are optional P3.

### F18 — Current behavior and historical design material are mixed

- **Status/subsystem:** source/document comparison; onboarding documentation.
- **Source:** `README.md:161`; `docs/09-roadmap.md:85`; `docs/gui-editor-feasibility.md:120`; current `tools/phxstudio/ed_song.cpp`, bake-time song synthesis and desktop seam.
- **Reproduce / expected / actual:** read the current status/old feasibility sections beside source. Some features described as future or absent now exist. A beginner needs one current supported-workflow guide rather than inferred status from proposals.
- **Root cause/solution:** proposals were not consistently labeled/retired as implementations landed. Add evidence/status dates and one programmer-facing tutorial from New through custom component/system/property editing to export, explicitly listing supported APIs, target limits and recovery procedures.
- **Dependencies/test/complexity:** after the functional contract is chosen; perform the tutorial with a new user and retain its exported project; small, 2–4 engineer-days.

No Unity-style hierarchy, heavyweight graph UI, docking framework, AAA 3D renderer, visual behavior tree, or VM is required to resolve these blockers. Multi-selection, richer docking and hot reload are useful later enhancements, not substitutes for safe saves, correct component data, visual authoring, useful C++ diagnostics and validated exports.

## Unverified architectural risks (not confirmed defects)

| Risk | Evidence / follow-up |
|---|---|
| Resource inner payload validation | Texture/tilemap/sound accessors trust more inner fields than font/dialogue accessors (`engine/resource/src/cache.cpp:201`). Fuzz malformed bundles under ASan/UBSan; no exploit claimed. |
| Preview/audio sample lifetime | Queue stop is asynchronous while some bundle preview resources are cleared (`main.cpp:1074`). Audition buffers have explicit shared ownership, which is a mitigation for that path. Prove all bundle-preview owners outlive callback reads; no reproduced race claimed. |
| App early-failure cleanup | Returns after memory/platform setup do not consistently reverse prior initialization (`app.cpp:46`). Leak checking is disabled by the standard sanitizer gate. Add failure-injection lifecycle tests; no default startup leak quantified here. |
| Entity stale handles/counter overflow | Eight-bit generation wrap and unvalidated direct component access need caller contracts; totals have bounded slots and int32 additions. Add long-run/exhaustion tests before representing safety as unconditional. |
| Hardware/Windows/PSP completeness | Native GBA boot exposed F16; physical hardware, Windows player packaging and PSP EBOOT execution remain unverified. Past repository documentation is not current audit evidence. |
