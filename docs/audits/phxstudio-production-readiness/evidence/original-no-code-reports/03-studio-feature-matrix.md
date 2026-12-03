# Studio capability matrix

This matrix separates source implementation from completed workflows. **Y** in Engine means source exists, not that every configuration works. **G** means this audit exercised the graphical surface; **S** means inspected in source only. **H** means a headless integration/profile test; **L** means a live desktop game observation; **P** means a packaged Linux executable was run independently. **U** means unverified. `—` means the column does not apply. Source references follow the tables. GBA build/package evidence is separate from emulator gameplay verification.

“Without code” permits editing typed properties and table cells through Studio. It does not permit opening a raw JSON/C++ editor, changing the generated adapter, or invoking authoring commands in a terminal. Dialogue expression fields are a constrained textual rule surface, not a general visual logic editor.

## Project management

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| New project/template | Y, generated GameFlow adapter | G, name/location dialog | Yes for stock template | Generated files and UI reopen | H/L | P | FUNCTIONAL WITH LIMITATIONS | G01; normal name works; quoted name produces invalid C++; F09 P0 |
| Open/close project | Host model | G, picker and open dialog | Yes | Reopened authored project | — | — | FUNCTIONAL WITH LIMITATIONS | G02; basic persistence established; session restore suppressed by automation, not verified interactively |
| Recent projects | Host settings | S | Yes | Per-user settings | — | — | NOT VERIFIED | Scripted runs deliberately do not update real recent-project preferences |
| Display name/description | ProjectDoc | S, Project settings | Yes | JSON save path inspected | Generated title stays a C++ literal | P retains generated title | FUNCTIONAL WITH LIMITATIONS | M01; metadata rename is not runtime window-title configuration |
| Resolution/simulation rate/gravity | Config / FlowOptions | No dedicated controls | No | In generated C++ / defaults | H at 240×160 | P at 240×160 | ENGINE-ONLY | M02; expose validated project/game settings; F04 P1 |
| Source/assets/bundles/launches | ProjectDoc | S, Project settings | GUI edits exist, technically oriented | Shared normalized metadata | H project configuration tests | P | FUNCTIONAL WITH LIMITATIONS | M01; editable shell commands are not creator-facing build profiles |
| Target selection/SDK paths | Target profiles | G Run; settings source inspected | Yes when SDK installed | Settings model tested | H PC/GBA/PSP; native PC | Native Linux and GBA package | FUNCTIONAL WITH LIMITATIONS | G03, G12; Windows/PSP compiler execution U |
| Build/export presets | Make rules | G, named launch buttons | Standard host PC/GBA/PSP actions | Launch configuration | L | P | FUNCTIONAL WITH LIMITATIONS | No broad cross-host export wizard; native Windows project export U |
| Project-wide undo/redo | No coordinated project transaction | Document histories only | Partial | Project settings save immediately | — | — | PARTIALLY IMPLEMENTED | F12 P2; coordinate metadata/reference operations without replacing document models |

## Scenes and levels

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Create a second level | Level + GameFlow | G, New Tilemap | Yes | `cavern.tmj` reopened | H both map dimensions logged | P bundle/run; second-map packaged traversal U initially | FUNCTIONAL WITH LIMITATIONS | G04/G10; named flow row must be edited separately |
| Tile painting/rectangle | Tilemap | G, brush/rectangle | Yes | 105 painted cells inspected | H authored map loads | P resource included | FUNCTIONAL WITH LIMITATIONS | G04; input scripts and saved map retained |
| Tileset selection | Baked texture references | G, file dropdown | Yes for project PNGs | Correct image reference saved | H | P | FUNCTIONAL WITH LIMITATIONS | No external import-copy workflow; F12 P2 |
| Layer add/delete/reorder | Renderer/loader | S, Layers tab | Yes in source | Model tests | H template back/main | P template layers | NOT VERIFIED | New layer manipulation was not exercised end to end |
| Parallax | Q16 front end | G preview/template; controls S | Yes | Tiled factors | H rendering/determinism | P template backdrop | FUNCTIONAL WITH LIMITATIONS | M03; no target-emulator pixel comparison in this audit |
| Spawn placement/select/drag | ECS + Level | G, T tool and list | Yes | Six authored cavern spawns | H | P | FUNCTIONAL WITH LIMITATIONS | G04/G06; dropdown fails to discover project-only prefab names, F06 P2 |
| Spawn multi-selection | ECS supports many entities | No demonstrated entity multi-select | No complete workflow found | — | — | — | MISSING | Tile selection/stamps are separate; optional productivity, P3 |
| Tile select/copy/paste/stamps | Map document | S | Yes in source | Model tests | — | — | NOT VERIFIED | Useful tool coverage, not exercised here |
| Entity duplicate/copy/paste | Runtime spawning possible | Map operations limited; table duplicate G | Partial via prefab rows/manual placement | Table duplicate verified | H resulting data | P | PARTIALLY IMPLEMENTED | No tested visual multi-entity duplicate workflow, P2/P3 depending project size |
| Drag/drop external files | Host file opening | S, dropped path opens document | Does not import into project | Boundary blocks external file | — | — | FUNCTIONAL WITH LIMITATIONS | Opening a dropped path is not managed import; F12 P2 |
| Grid snap/zoom/pan | Map canvas | G integer zoom/grid; snap placement | Yes | Spawn coordinates persisted; viewport is editor state | H | P | FUNCTIONAL WITH LIMITATIONS | G04; pan/zoom edge cases not exhaustively tested |
| Camera follow/boundaries | CameraFollow + closed TileGrid bounds | G via existing prefab and spawn properties | Offset yes; zoom/shake not wired to stock flow data | Components/properties | H | P default follow | FUNCTIONAL WITH LIMITATIONS | M02/M03; advanced camera settings engine-only |
| Visual collision flags | Physics flags | G none/solid/one-way/hazard buttons | Yes, per tile ID | Saved tileset properties | H physics and authored-map runs | P | FUNCTIONAL WITH LIMITATIONS | Flags affect every use of that tile ID; no arbitrary polygon editor needed for this design |
| Level transitions | Exit / flow row order/targets | G, table row duplication and naming | Yes for named screen transitions | Five flow rows inspected | H both authored maps repeatedly load | P bundle; traversal evidence scope noted in test report | FUNCTIONAL WITH LIMITATIONS | F11 P2: missing names fall back rather than preflight error |
| Scene hierarchy | Scene stack / ECS | Flat spawn list | Adequate for current model | Yes | H | P | FUNCTIONAL WITH LIMITATIONS | Absence of Unity-style hierarchy is not a defect; hierarchical transforms optional |
| Scene validation | Bake structural checks | Source diagnostics plus runtime logs | Partial | — | H invalid pipeline cases | — | PARTIALLY IMPLEMENTED | Needs semantic map/prefab/flow/component validation, F11 P2 |

## Entities, components and prefabs

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Component discovery | Fixed reflection registry | G, after Build | Eight stock types discoverable | Generated schema | H + runtime schema dump | P reflected runtime | FUNCTIONAL WITH LIMITATIONS | G05; first-build dependency and poor missing-schema guidance |
| Attach/remove behavior | Level attaches named components | G, checkboxes | Yes | Checkpoint prefab created | H authored project | P checkpoint data included | FUNCTIONAL WITH LIMITATIONS | F05 P1: numeric field materialization can change other rows |
| Typed component fields | PHX_FIELD scalar/int/bool/hash | G, table record inspector | Yes when columns exist; manual field naming otherwise | Headless and GUI saves | H, spawn speed/jump properties | P older saved defaults initially; final export separately recorded | PARTIALLY IMPLEMENTED | Missing fields display `-` and cannot be directly edited; semantic ranges/asset pickers absent |
| Component defaults | C++ default construction | G list displays fields | Defaults incompletely surfaced | Table-wide columns | Diagnostic reproduces zero override regression | — | BROKEN | F05; `component-defaults.txt` |
| New custom component/system | PHX_COMPONENT/PHX_FIELD | Code editor | No | C++ | H examples | — | ENGINE-ONLY | Reflection describes data; it does not generate gameplay semantics |
| Prefab create/reuse | Table row matched by `type` | G row duplicate/inspector | Yes | `checkpoint` row | H six prefab types | P | FUNCTIONAL WITH LIMITATIONS | G06; explicit `prefabs` table runtime convention; other type tables are not automatically active |
| Spawn overrides | Spawn properties > prefab columns | G, typed property rows | Yes, requires exact property names | Speed 85/jump 220 saved | H final budget runs | Final P verification recorded separately | FUNCTIONAL WITH LIMITATIONS | G07; reflected picker and validation needed, P2 |
| Entity references | Named spawns / hashes / Exit targets | Text names only | Limited | Name strings/hashes | H named exits and lookup tests | — | PARTIALLY IMPLEMENTED | No type-safe entity picker or reference repair; F02/F12 |
| Live field inspection | Desktop devtools | G in separate game window | Runtime edits via keys | Temporary only | L overlay, H devtools source/tests | P overlay also enabled in release | FUNCTIONAL WITH LIMITATIONS | F13 P2: exported player build retains developer controls |
| Editor/runtime synchronization | Rebuild/rebake/relaunch | G | Explicit save/relaunch only | Disk is communication boundary | L | P | FUNCTIONAL WITH LIMITATIONS | No game hot reload or runtime-to-document save-back; do not label this a live scene editor |

## Rendering, animation, physics and input

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Pixel/sprite editing | Texture/sprite assets | G paint, color hex, frame strip | Yes | PNG/definition saved | H pipeline; L player visible | P player visible | FUNCTIONAL WITH LIMITATIONS | G08; four frames painted with a stripe; not all tools/edge cases exercised |
| Sprite-sheet slicing | SprDoc/grid | G visible; edits S | Yes for grid slicing | Model round trips | H sprite suite | P template clips | FUNCTIONAL WITH LIMITATIONS | Arbitrary packed-atlas workflow not established |
| Animation clips/playback | Animator | G list/preview | Yes | Definitions round-trip | H animation/sprite suites | P template animations | FUNCTIONAL WITH LIMITATIONS | Per-frame durations/event tracks not established |
| Animation transitions | Trigger edges / `done` | G list; modifications S | Stock triggers yes | Definition trailer | H animation/behaviors | P template | FUNCTIONAL WITH LIMITATIONS | Custom attack trigger still needs rules/code; F02 P1 |
| Draw ordering | Renderer `(layer,z,texture)` | Prefab `z`; visual map layer list | Partial | Prefab/map data | H | P | FUNCTIONAL WITH LIMITATIONS | Asset sort order has visual implications; no universal alpha blending |
| Palettes/transparency | PPU quantization / alpha test | G palette/GBA options visible | Yes within format | PNG/bake | H PPU/render | GBA package; visual emulator gameplay U | FUNCTIONAL WITH LIMITATIONS | Capability restrictions intentional; advanced blending/lighting outside required scope |
| Sprite batching | Renderer backend | Budget/profiler views | Automatic | — | H rendered suites | P | FUNCTIONAL WITH LIMITATIONS | No creator-facing configuration needed; adversarial ordering performance U |
| AABB/body/collision masks | Physics components | G numeric prefab fields | Yes, technically expressed | Table data | H physics/behaviors | P baseline | FUNCTIONAL WITH LIMITATIONS | Collider shapes not overlaid directly in authoring viewport; F11/P2 inspector improvement |
| Gravity | PhysicsWorld / FlowOptions | No flow/project inspector control | No for template | Generated C++ default | H | P default 420 | ENGINE-ONLY | F04 P1 |
| Overlap contacts/triggers | Physics Hit list | Stock effects only | No arbitrary contact action | Stock components | H | P stock | ENGINE-ONLY | Generic events absent; F02 P1 |
| Hazards / respawn | Tile flags + Hazard | G tile flags; stock behavior | Yes | Map/prefab | H | P stock data | FUNCTIONAL WITH LIMITATIONS | Respawn/life loss, not programmable damage/combat |
| Checkpoint | Checkpoint | G created and placed | Yes | Prefab/spawn saved | H authored map loads; exact respawn checkpoint effect not directly asserted | P data included | FUNCTIONAL WITH LIMITATIONS | Avoid claiming effect verification from entity existence |
| Health/combat/enemy defeat | Can be implemented above ECS/physics | No stock health/attack editor | No | — | — | — | MISSING | Lives suffice for requested basic survival, but ordinary combat customization needs F02 |
| Input buttons/controller | Canonical input + SDL hotplug | Game run, no input-settings panel | Defaults only | Backend mappings | H input/platformer suites; L basic launch | P | FUNCTIONAL WITH LIMITATIONS | Gamepad hardware not exercised |
| Logical remapping/deadzone | InputMap | No creator/game binding UI in generated flow | No | API can serialize POD | H unit/example tests | U for authored game | ENGINE-ONLY | F04 P1; keyboard scancode remapping is also backend-defined |
| Input-to-action binding | Hardcoded PlatformerController | None | No | — | H fixed Left/Right/A | P defaults | MISSING | F02/F04 P1; action layer can retain canonical console buttons |

## Audio, UI, dialogue and gameplay logic

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| SFX synthesis/preview | Bake-time synth, GameAudio | G, frequency changed and Play invoked | Yes | `jump.sfx` freq 360 | H 30 audible mixer commands in profiles | P resources; human listening not claimed | FUNCTIONAL WITH LIMITATIONS | G09; waveform/command execution verified, perceived audio quality U |
| Music tracker | Bake-time `.song` synthesis | G pattern/order/instrument panel | Yes in source | Round-trip tests; existing theme preserved | H theme/audio | P included | FUNCTIONAL WITH LIMITATIONS | No newly composed original song in acceptance run |
| Loop/volume/music changes | Flow music/music_vol; audio APIs | Table fields + song settings | Partial | Flow table | H | P theme | FUNCTIONAL WITH LIMITATIONS | No general fade/crossfade/action authoring; F02 |
| Audio import | WAV decoder/baker | No managed copy/import dialog found | Existing project assets only | Pipeline supported | H WAV suite | P synth output | ENGINE-ONLY | F12 P2; external asset import lifecycle missing |
| Event-triggered audio | Stock component hash fields | G table/property configuration | Stock jumps/pickups/hazards/checkpoints | Yes | H | P stock | FUNCTIONAL WITH LIMITATIONS | Arbitrary trigger/audio routing requires F02 |
| Font authoring / target compatibility | Font asset/proportional loader | S, dedicated editor | Yes in source | Headless round trips | H font/pipeline; GBA native text fails | Linux text works; GBA text missing | BROKEN | Font editor interaction U; generated proportional glyphs are PPU-incompatible, F16 P0 |
| Main/title/end/game-over | GameFlow | G generic table | Text/row order/next/music/lives | Five rows saved | H flow + authored project; L title | P title | FUNCTIONAL WITH LIMITATIONS | These are fixed text screens, not custom menu layouts |
| Pause | GameFlow paused bool | Play testing; no authored pause document | Toggle fixed Start behavior | Runtime only | H flow suite; L displayed pause | P repeated inputs/readback limited | FUNCTIONAL WITH LIMITATIONS | Fixed PAUSED label; no Resume/Restart/Options menu; F03 P1 |
| HUD | Fixed counter/lives rendering | G label/counter/lives cells | One counter/caption plus lives | Flow table | H | P HUD observed | FUNCTIONAL WITH LIMITATIONS | No custom positioning/bindings/multiple gauges; F03 P1 |
| UI labels/buttons/layout/navigation | UI API/focus ring | No visual UI document editor | No | C++ | H ui suite | — | ENGINE-ONLY | F03 P1; reuse current UI rather than add a DOM |
| Dialogue authoring | DialogueRunner | G cards, text, choices, simulator | Yes within expression language | New text saved | H runtime/simulator suite | P dialogue asset included, live NPC conversation U | FUNCTIONAL WITH LIMITATIONS | G09; association to Talk prefab is text; no general gameplay event actions |
| Dialogue conditions/effects | Bounded comparisons/variable ops | G fields; simulator invoked | Constrained text expressions | `.dlg` | H runner/simulator parity | U live exported branch | FUNCTIONAL WITH LIMITATIONS | Effects change flow totals; no generic object activation/spawn action |
| Stock behavior composition | Eight runtime components | G checkbox/table/spawn workflow | Yes within catalog | Yes | H | P stock | FUNCTIONAL WITH LIMITATIONS | Good starting point; fixed semantics and F05 regression limit trust |
| Gameplay variables | Eight flow total slots / counters | Dialogue variables, pickup counter names | Limited | RAM until reset | H | P basic score | FUNCTIONAL WITH LIMITATIONS | No project variable schema or durable saves; capacity overflow has weak reporting |
| Events/signals/actions/conditions | Contacts/animation/dialogue primitives | No unified game-rule editor | No | — | Only stock rules | — | MISSING | F02 P1; smallest portable rule catalog is recommended |
| Timers/custom FSM/behavior trees | Can be C++ systems | Animation graph only | No general logic authoring | — | — | — | MISSING | Compact timers/rules essential; behavior trees and full visual graphs optional |
| Persistent save/load/continue | Platform save seam; example code | No GameFlow save authoring | No | No generated save calls | H engine/example saves | U authored game | ENGINE-ONLY | F04 P1; scene totals/checkpoint are not a save file |
| Restart | End resets totals; game-over retries level1 | G flow table | Limited fixed semantics | Flow data | H flow suite | U all exported branches | FUNCTIONAL WITH LIMITATIONS | No pause-menu Restart action; F03 |

## Assets, development and distribution

| Feature | Engine | Studio UI | Configurable Without Code | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Explorer/tabs/quick open | Host workspace | G | Yes | Documents saved/reopened | — | — | FUNCTIONAL WITH LIMITATIONS | G02/G04; resizable explorer and session restore source-only |
| External managed asset import | Bake accepts source formats | No tested import-copy workflow | No complete GUI workflow found | — | H existing in-project sources | P | MISSING | F12 P2; art drawn in Studio works |
| Rename/move/delete/reference repair | Stem/hash identity | No coordinated operations found | No reliable project-wide workflow | Manual raw edits/code can break names | — | — | MISSING | F12 P2; creator should not understand runtime hashes to rename art |
| Baked assets/previews/Edit source | Resource and preview models | G Assets tab surface; detailed controls S | Yes | Re-scan/rebake | H cache/pipeline | P | FUNCTIONAL WITH LIMITATIONS | No claim every asset preview was interacted with |
| Missing source/resource validation | Strict bake checks | Console errors, links | Partly | Failed bake removes stale output | H pipeline negative tests | P valid | FUNCTIONAL WITH LIMITATIONS | Semantic prefab/flow refs still need F11 |
| Play/Build/Bake | Jobs + Make | G | Yes after environment setup | Reads saved disk | L/H | P | FUNCTIONAL WITH LIMITATIONS | F07 P2: dirty documents not saved/prompted before launches |
| Stop/restart job | JobRunner process groups/job objects | G normal process close; Stop source inspected | Yes | — | L job completion; direct Stop-button interaction U | — | FUNCTIONAL WITH LIMITATIONS | Queue is serial; closing Studio terminates its jobs |
| Pause/step/slow/collision inspector | DevHooks | G overlay/collision/pause; step/slow S | Yes at runtime | Temporary only | L/H | P developer overlay present | FUNCTIONAL WITH LIMITATIONS | No integrated breakpoints/watch expressions/source debugger UI |
| Error console/compiler links | LogRing/diagnostic parser | G output; clickable paths S | Yes | Logs transient | L failed quoted-name compile in separate diagnostic | — | FUNCTIONAL WITH LIMITATIONS | First-time creators still see long compiler/make command lines |
| Profiler/traces | Frame profiling/CSV | S dedicated graph | Profile launch exists | Trace data | H model tests | — | NOT VERIFIED | Budget screen exercised; no fresh Profile trace collected |
| Target budgets | Host profiles/peaks | G Measure budgets and report view | Yes | Three JSON reports | H both authored maps; no warnings/errors | GBA static size gate | FUNCTIONAL WITH LIMITATIONS | Reports are scripted sampling, not exhaustive worst-case proof; GBA arena ~95.6% used |
| Linux export | Release build + bundle + ZIP | G Export for PC | Yes | Folder/ZIP verified | L independent process | P | FUNCTIONAL WITH LIMITATIONS | System SDL2/C++/libc dependencies; no clean-machine portability guarantee; notices absent |
| GBA export | Fixed-point/PPU/ROM embedding | G Export for GBA | Yes with installed devkitARM | ROM/ZIP/size gate | H profile; native mGBA world/player render but text absent | Package builds; text fails | BROKEN | Native emulator screenshots confirm title/HUD omission, F16 P0; physical hardware U |
| Windows export | Native host packaging/DLL walk; engine cross build | Host PC action on Windows | Intended | Source inspected | U | U | NOT VERIFIED | No Windows compiler/runtime in this audit; DLL lookup failures can be non-fatal |
| PSP export | Console entry and packaging | Disabled without SDK | Intended | Source inspected | H profile only | U | NOT VERIFIED | PPSSPP installed; PSP compiler absent |
| Arbitrary packaged game regression test | Unit/integration/profile gates | No new-project-to-export GUI gate | No | — | Audit scripts demonstrate feasibility | One audit project | MISSING | Add reproducible GUI-to-distribution tests, P1 production gate |

## Source and evidence index

| Key | Responsible source / evidence |
|---|---|
| M01 | `tools/phxstudio/projectdoc.h:125` ProjectDoc, `:268` bundles, `:282` sources, `:311` launches, `:660` template; `main.cpp:813` settings, `:964` New project, `:997` Open project |
| M02 | `engine/runtime/src/flow.cpp:44,91,125,188`; `include/phx/runtime/flow.h:47`; `behaviours.cpp:11,93`; `level.cpp:80,212`; `engine/core/include/phx/core/config.h:12` |
| M03 | `tools/phxstudio/ed_map.cpp:172,393,739,919`; `tools/phxtmap/editor.h`; `engine/render/src/renderer.cpp:38,84`; `engine/physics/include/phx/physics/physics.h:40` |
| M04 | `tools/phxstudio/ed_table.cpp:35,387`; `components.h:93`; `engine/ecs/include/phx/ecs/reflect.h:31`; `runtime/src/component_schema.cpp:50` |
| M05 | `tools/phxstudio/ed_sprite.cpp:93`; `pixeldoc.h:143,524`; `ed_dialogue.cpp:56`; `ed_sfx.cpp:52`; `ed_song.cpp:68`; `ed_font.cpp:51` |
| M06 | `tools/phxstudio/main.cpp:2946` launch execution; `jobs.h:54`; `workspace.cpp:153,188,197`; `engine/runtime/src/devtools.cpp:144,399` |
| M07 | `Makefile:768,777,1388,1441,1492,1508`; `tools/common/bake_project.py`; `export_project.py:117,148`; `engine/runtime/src/entry/desktop_main.cpp:22` |
| G01–G03 | `evidence/create-project.gui`, `reopen-export.gui`, `build-and-bake.gui`; screenshots 03–06 |
| G04–G07 | `create-level.gui`, `paint-level.gui`, `connect-levels.gui`, `checkpoint-audio.gui`, `configure-player.gui`; screenshots 07–14, 20, 23 |
| G08–G09 | `customize-assets.gui`, `checkpoint-audio.gui`; screenshots 15–21; saved author formats checked independently |
| G10–G12 | `evidence/authored-game-{desktop,gba,psp}.txt`, `budget-*.json`, export-console images, `gba-size.txt`, live/standalone runtime directories |

See [the game test](04-end-to-end-game-test.md) for exact action logs and which final observations supersede initial automation/readback failures.
