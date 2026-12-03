# Studio capability matrix

This matrix separates source implementation from completed workflows. **Y** in Engine means source exists, not that every configuration works. **G** means this audit exercised the graphical surface; **S** means inspected in source only. **H** means a headless integration/profile test; **L** means a live desktop game observation; **P** means a packaged Linux executable was run independently. **U** means unverified. `—` means the column does not apply. Source references follow the tables. GBA build/package evidence is separate from emulator gameplay verification.

The acceptance model permits project-owned C++ gameplay and expects graphical author-data editing. **Authoring route** distinguishes those responsibilities; a code route is not itself a failure. `ENGINE-ONLY` on a visual tool means its runtime API exists while the graphical authoring surface does not. Optional no-code/graph facilities receive no mandatory penalty. `R` identifies the new Lantern Relay tests in [the revised test ledger](04-end-to-end-game-test.md); G01–G15 remain the original visual-authoring evidence.

## Project management

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| New project/template | Y, generated GameFlow adapter | G, name/location dialog | Yes for stock template | Generated files and UI reopen | H/L | P | FUNCTIONAL WITH LIMITATIONS | G01; normal name works; quoted name produces invalid C++; F09 P2 |
| Open/close project | Host model | G, picker and open dialog | Yes | Reopened authored project | — | — | FUNCTIONAL WITH LIMITATIONS | G02; basic persistence established; session restore suppressed by automation, not verified interactively |
| Recent projects | Host settings | S | Yes | Per-user settings | — | — | NOT VERIFIED | Scripted runs deliberately do not update real recent-project preferences |
| Display name/description | ProjectDoc | S, Project settings | Yes | JSON save path inspected | Generated title stays a C++ literal | P retains generated title | FUNCTIONAL WITH LIMITATIONS | M01; metadata rename is not runtime window-title configuration |
| Resolution/simulation rate/gravity | Config / PhysicsWorld / FlowOptions | Code editor; no dedicated settings widgets | Public project C++, expected | Project source | R desktop/GBA/PSP profiles | R Linux/GBA build | FUNCTIONAL WITH LIMITATIONS | F17 P2 visual configuration; no engine edits for title/resolution/gravity |
| Source/assets/bundles/launches | ProjectDoc | S, Project settings | GUI edits exist, technically oriented | Shared normalized metadata | H project configuration tests | P | FUNCTIONAL WITH LIMITATIONS | M01; editable shell commands are not creator-facing build profiles |
| Target selection/SDK paths | Target profiles | G Run; settings source inspected | Yes when SDK installed | Settings model tested | H PC/GBA/PSP; native PC | Native Linux and GBA package | FUNCTIONAL WITH LIMITATIONS | G03, G12; Windows/PSP compiler execution U |
| Build/export presets | Make rules | G, named launch buttons | Standard host PC/GBA/PSP actions | Launch configuration | L | P | FUNCTIONAL WITH LIMITATIONS | No broad cross-host export wizard; native Windows project export U |
| Project-wide undo/redo | No coordinated project transaction | Document histories only | Partial | Project settings save immediately | — | — | PARTIALLY IMPLEMENTED | F12 P2; coordinate metadata/reference operations without replacing document models |

## Scenes and levels

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Create a second level | Level + GameFlow | G, New Tilemap | Yes | `cavern.tmj` reopened | H both map dimensions logged | P bundle/run; second-map packaged traversal U initially | FUNCTIONAL WITH LIMITATIONS | G04/G10; named flow row must be edited separately |
| Tile painting/rectangle | Tilemap | G, brush/rectangle | Yes | 105 painted cells inspected | H authored map loads | P resource included | FUNCTIONAL WITH LIMITATIONS | G04; input scripts and saved map retained |
| Tileset selection | Baked texture references | G, file dropdown | Yes for project PNGs | Correct image reference saved | H | P | FUNCTIONAL WITH LIMITATIONS | No external import-copy workflow; F12 P1 |
| Layer add/delete/reorder | Renderer/loader | S, Layers tab | Yes in source | Model tests | H template back/main | P template layers | NOT VERIFIED | New layer manipulation was not exercised end to end |
| Parallax | Q16 front end | G preview/template; controls S | Yes | Tiled factors | H rendering/determinism | P template backdrop | FUNCTIONAL WITH LIMITATIONS | M03; no target-emulator pixel comparison in this audit |
| Spawn placement/select/drag | ECS + Level | G, T tool and list | Yes | Six authored cavern spawns | H | P | FUNCTIONAL WITH LIMITATIONS | G04/G06; dropdown fails to discover project-only prefab names, F06 P2 |
| Spawn multi-selection | ECS supports many entities | No demonstrated entity multi-select | No complete workflow found | — | — | — | MISSING | Tile selection/stamps are separate; optional productivity, P3 |
| Tile select/copy/paste/stamps | Map document | S | Yes in source | Model tests | — | — | NOT VERIFIED | Useful tool coverage, not exercised here |
| Entity duplicate/copy/paste | Runtime spawning possible | Map operations limited; table duplicate G | Partial via prefab rows/manual placement | Table duplicate verified | H resulting data | P | PARTIALLY IMPLEMENTED | No tested visual multi-entity duplicate workflow, P2/P3 depending project size |
| Drag/drop external files | Host file opening | S, dropped path opens document | Does not import into project | Boundary blocks external file | — | — | FUNCTIONAL WITH LIMITATIONS | Opening a dropped path is not managed import; F12 P1 |
| Grid snap/zoom/pan | Map canvas | G integer zoom/grid; snap placement | Yes | Spawn coordinates persisted; viewport is editor state | H | P | FUNCTIONAL WITH LIMITATIONS | G04; pan/zoom edge cases not exhaustively tested |
| Camera follow/boundaries | CameraFollow + closed TileGrid bounds | G via existing prefab and spawn properties | Offset yes; zoom/shake not wired to stock flow data | Components/properties | H | P default follow | FUNCTIONAL WITH LIMITATIONS | M02/M03; advanced camera settings engine-only |
| Visual collision flags | Physics flags | G none/solid/one-way/hazard buttons | Yes, per tile ID | Saved tileset properties | H physics and authored-map runs | P | FUNCTIONAL WITH LIMITATIONS | Flags affect every use of that tile ID; no arbitrary polygon editor needed for this design |
| Level transitions | Exit / flow row order/targets | G, table row duplication and naming | Yes for named screen transitions | Five flow rows inspected | H both authored maps repeatedly load | P bundle; traversal evidence scope noted in test report | FUNCTIONAL WITH LIMITATIONS | F11 P2: missing names fall back rather than preflight error |
| Scene hierarchy | Scene stack / ECS | Flat spawn list | Adequate for current model | Yes | H | P | FUNCTIONAL WITH LIMITATIONS | Absence of Unity-style hierarchy is not a defect; hierarchical transforms optional |
| Scene validation | Bake structural checks | Source diagnostics plus runtime logs | Partial | — | H invalid pipeline cases | — | PARTIALLY IMPLEMENTED | Needs semantic map/prefab/flow/component validation, F11 P2 |

## Entities, components and prefabs

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Component discovery | Fixed reflection registry | G custom list after Build | PHX_COMPONENT in project C++; GUI thereafter | Generated components.json | R two custom + eight stock | R custom Linux runtime | FUNCTIONAL WITH LIMITATIONS | R02–R05; 32 reflected-type ceiling, scalar/int/bool/hash metadata; no automatic semantic widgets |
| Attach/remove behavior | Level attaches named components | G, checkboxes | Yes | Checkpoint prefab created | H authored project | P checkpoint data included | FUNCTIONAL WITH LIMITATIONS | F05 P1: numeric field materialization can change other rows |
| Typed component fields | PHX_FIELD scalar/int/bool/hash | G record inspector/typed columns | GUI values; project declarations | R saved/reopened | R exact speed96/required2/true/relay_win; jump210 persisted | R Linux all 13 checks | FUNCTIONAL WITH LIMITATIONS | F05 defaults still broken; unmaterialized fields/ranges/asset pickers incomplete |
| Component defaults | C++ default construction | G list displays fields | Defaults incompletely surfaced | Table-wide columns | Diagnostic reproduces zero override regression | — | BROKEN | F05; `component-defaults.txt` |
| New custom component/system | PHX_COMPONENT + World/System APIs | G code editor, Build, prefab list | Project-owned C++ and GUI assignment | Header/.cpp/table/schema | R player/enemy systems on all host profiles | R independent Linux; GBA compiled | FUNCTIONAL WITH LIMITATIONS | Not engine-only: real end-to-end custom component integration; no engine registration/build patch |
| Prefab create/reuse | Table row matched by `type` | G row duplicate/inspector | Yes | `checkpoint` row | H six prefab types | P | FUNCTIONAL WITH LIMITATIONS | G06; explicit `prefabs` table runtime convention; other type tables are not automatically active |
| Spawn overrides | Spawn properties > prefab columns | G, typed property rows | Yes, requires exact property names | Speed 85/jump 220 saved | H final budget runs | Final P verification recorded separately | FUNCTIONAL WITH LIMITATIONS | G07; reflected picker and validation needed, P2 |
| Entity references | Named spawns / NameHash / Level lookup | Text names; no semantic picker | GUI names plus public project C++ | Saved text/hash | R coin/slime/door/sign lookup | R Linux | FUNCTIONAL WITH LIMITATIONS | Typed picker/reference repair remain F11/F12; arbitrary object graphs not certified |
| Live field inspection | Desktop devtools | G in separate game window | Runtime edits via keys | Temporary only | L overlay, H devtools source/tests | P overlay also enabled in release | FUNCTIONAL WITH LIMITATIONS | F13 P2: exported player build retains developer controls |
| Editor/runtime synchronization | Rebuild/rebake/relaunch | G | Explicit save/relaunch only | Disk is communication boundary | L | P | FUNCTIONAL WITH LIMITATIONS | No game hot reload or runtime-to-document save-back; do not label this a live scene editor |

## Rendering, animation, physics and input

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Pixel/sprite editing | Texture/sprite assets | G paint, color hex, frame strip | Yes | PNG/definition saved | H pipeline; L player visible | P player visible | FUNCTIONAL WITH LIMITATIONS | G08; four frames painted with a stripe; not all tools/edge cases exercised |
| Sprite-sheet slicing | SprDoc/grid | G visible; edits S | Yes for grid slicing | Model round trips | H sprite suite | P template clips | FUNCTIONAL WITH LIMITATIONS | Arbitrary packed-atlas workflow not established |
| Animation clips/playback | Animator | G list/preview | Yes | Definitions round-trip | H animation/sprite suites | P template animations | FUNCTIONAL WITH LIMITATIONS | Per-frame durations/event tracks not established |
| Animation transitions | Animator trigger edges / done | G list; modifications S | Visual clips; project code emits triggers | Definitions | H suites; R public anim_trigger | R Linux runs; exact transition pixels U | FUNCTIONAL WITH LIMITATIONS | Project trigger logic is expected programming, not F02 blocker |
| Draw ordering | Renderer `(layer,z,texture)` | Prefab `z`; visual map layer list | Partial | Prefab/map data | H | P | FUNCTIONAL WITH LIMITATIONS | Asset sort order has visual implications; no universal alpha blending |
| Palettes/transparency | PPU quantization / alpha test | G palette/GBA options visible | Yes within format | PNG/bake | H PPU/render | Native original/custom GBA world/player visible | FUNCTIONAL WITH LIMITATIONS | Capability restrictions intentional; advanced blending/lighting outside required scope |
| Sprite batching | Renderer backend | Budget/profiler views | Automatic | — | H rendered suites | P | FUNCTIONAL WITH LIMITATIONS | No creator-facing configuration needed; adversarial ordering performance U |
| AABB/body/collision masks | Physics components | G numeric prefab fields | Yes, technically expressed | Table data | H physics/behaviors | P baseline | FUNCTIONAL WITH LIMITATIONS | Collider shapes not overlaid directly in authoring viewport; F11/P2 inspector improvement |
| Gravity | PhysicsWorld / FlowOptions | Code editor; no dedicated widget | Public project C++, expected | Source | R gravity 420 on all profiles | R Linux/GBA compile | FUNCTIONAL WITH LIMITATIONS | F17 P2 visual setting, no engine modification |
| Overlap contacts/triggers | Public PhysicsWorld Hit list | Code editor plus collider data | Project C++, expected | Code + map/prefabs | R pickup/damage/door/sign contacts | R Linux runtime checks | FUNCTIONAL WITH LIMITATIONS | General visual action editor optional P3; custom logic does not require internals |
| Hazards / respawn | Tile flags + Hazard | G tile flags; stock behavior | Yes | Map/prefab | H | P stock data | FUNCTIONAL WITH LIMITATIONS | Stock respawn/life loss; custom damage/combat uses public project code |
| Checkpoint | Checkpoint | G created and placed | Yes | Prefab/spawn saved | H authored map loads; exact respawn checkpoint effect not directly asserted | P data included | FUNCTIONAL WITH LIMITATIONS | Avoid claiming effect verification from entity existence |
| Health/combat/enemy defeat | Public ECS/physics sufficient for project logic | G source editing | Project C++, expected | Project state/source | R health/damage/loss and enemy patrol | R Linux checks | FUNCTIONAL WITH LIMITATIONS | Enemy defeat/attack animation not implemented in this sample; no stock combat preset required |
| Input buttons/controller | Canonical input + SDL hotplug | Game run, no input-settings panel | Defaults only | Backend mappings | H input/platformer suites; L basic launch | P | FUNCTIONAL WITH LIMITATIONS | Gamepad hardware not exercised |
| Logical remapping/deadzone | InputMap | Code editor; no graphical binding panel | Public project C++, expected | Source or project save | R A-to-B mapping; H unit tests | R Linux mapping check | FUNCTIONAL WITH LIMITATIONS | Physical scancode rebinding is separate and not demonstrated; F17 P2 UX |
| Input-to-action binding | InputState / canonical buttons / project system | Code editor | Project C++, expected | Source | R custom player controller | R Linux | FUNCTIONAL WITH LIMITATIONS | Controller hardware/rebind UI unverified; no mandatory no-code mapping layer |

## Audio, UI, dialogue and gameplay logic

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| SFX synthesis/preview | Bake-time synth, GameAudio | G, frequency changed and Play invoked | Yes | `jump.sfx` freq 360 | H 30 audible mixer commands in profiles | P resources; human listening not claimed | FUNCTIONAL WITH LIMITATIONS | G09; waveform/command execution verified, perceived audio quality U |
| Music tracker | Bake-time `.song` synthesis | G pattern/order/instrument panel | Yes in source | Round-trip tests; existing theme preserved | H theme/audio | P included | FUNCTIONAL WITH LIMITATIONS | No newly composed original song in acceptance run |
| Loop/volume/music changes | GameAudio music/sound APIs | Song/table UI plus code editor | GUI asset settings + C++ events | Assets/source | R theme start and events | R Linux | FUNCTIONAL WITH LIMITATIONS | Crossfade editor not established; no rule VM prerequisite |
| Audio import | WAV decoder/baker | No managed copy/import dialog found | Existing project assets only | Pipeline supported | H WAV suite | P synth output | ENGINE-ONLY | F12 P1 import / P2 organization; external import lifecycle missing |
| Event-triggered audio | Public GameAudio and stock hash fields | G source and prefab properties | Project C++ or stock GUI data | Yes | R jump/pickup/damage enqueue, music | R Linux all checks | FUNCTIONAL WITH LIMITATIONS | Human listening/target audio quality unverified; queue activity verified |
| Font authoring / target compatibility | Font loader, fixed grid, proportional glyphs | Font panel S; code config G | GUI asset + public font choice | Font/source | Original default PPU text fails; R fixed-grid mGBA text works | Linux works; default GBA broken, custom workaround works | BROKEN | F16 target P0 remains for default proportional font; fixed-grid is an explicit project workaround |
| Main/title/end/game-over | Optional GameFlow or project-owned screens | G flow table + code editor | Visual stock data or custom C++ | Table/source | R custom Title/Won/Lost states; title live | R Linux self-test; native GBA title | FUNCTIONAL WITH LIMITATIONS | Visual custom layout missing F03; state tests do not prove all screen pixels |
| Pause | GameFlow or custom project state | Code editor and Play | Public C++ pause/menu | Source/runtime | R physics halts; menu source; live save logs | R Linux; pause screenshot readback stale | FUNCTIONAL WITH LIMITATIONS | Custom Resume/Restart/SaveTitle allowed, not engine modification; visual UI F03 |
| HUD | UI/font APIs and optional fixed flow HUD | Code editor; fixed flow fields | Public C++ HUD or stock data | Source/table | R health/light HUD live | Linux; fixed-grid native GBA HUD visible | FUNCTIONAL WITH LIMITATIONS | No visual positioning/binding tool, F03 P1 |
| UI labels/buttons/layout/navigation | Public UI primitives/focus ring | Code editor; no visual UI document | C++ works; graphical layout absent | Project source | R custom menus/HUD; H UI suite | R Linux title/HUD, GBA fixed-grid | ENGINE-ONLY | Verdict concerns missing visual UI editor; public game UI is functional; F03 P1 |
| Dialogue authoring | DialogueRunner | G cards/text/choice simulator | GUI conversation + public C++ adapter | .dlg/source | H parity; R custom DialogueVars/runner activation | R Linux runner check; live full choice branch U | FUNCTIONAL WITH LIMITATIONS | Project consequences can be C++; no arbitrary gameplay action editor required |
| Dialogue conditions/effects | DialogueVars get/set + runner expression ops | G expression fields | GUI dialogue plus C++ variable adapter | .dlg/source | H parity; R activation | R Linux activation; all branch effects U | FUNCTIONAL WITH LIMITATIONS | Adapter permits custom variables; no general event VM prerequisite |
| Stock behavior composition | Eight runtime components | G checkbox/table/spawn workflow | Yes within catalog | Yes | H | P stock | FUNCTIONAL WITH LIMITATIONS | Good starting point; fixed semantics and F05 regression limit trust |
| Gameplay variables | Project C++ state + optional flow counters | Code editor/dialogue fields | Project C++, expected | Source plus custom save | R coins/health/collected mask/screens | R independent save/Continue | FUNCTIONAL WITH LIMITATIONS | No generic project variable GUI required; visual HUD binding remains F03 |
| Events/signals/actions/conditions | Public input/contact/dialogue/animation seams | Code editor; no visual event editor | Project C++, expected | Source | R custom conditional victory and damage | R Linux | FUNCTIONAL WITH LIMITATIONS | F02 optional P3 convenience; no broad callback-bus API claimed |
| Timers/custom FSM/behavior trees | Project-owned fixed-step state | Code editor; animation transition UI | Project C++, expected | Source | R screen FSM/cooldown; behavior tree U | R Linux | FUNCTIONAL WITH LIMITATIONS | No mandatory behavior-tree runtime or graph editor; optional P3 |
| Persistent save/load/continue | Public platform save/load | G project code editor; no generic save wizard | Project C++, expected | Versioned project record | R checks plus normal second-process restore | R relocated Linux coins=2 hp=3 | FUNCTIONAL WITH LIMITATIONS | F04 mandatory blocker withdrawn; native console save/corruption migration not verified here |
| Restart | Public Level unload/load; custom action | Code editor or flow table | Project C++, expected | Source | R restart/reload and new game | R Linux runtime checks | FUNCTIONAL WITH LIMITATIONS | Full live retry-menu screenshot sequence unverified; visual UI F03 |

## Assets, development and distribution

| Feature | Engine | Studio UI | Authoring route | Persistence | Runtime Verified | Export Verified | Verdict | Evidence / missing work / priority |
|---|---|---|---|---|---|---|---|---|
| Explorer/tabs/quick open | Host workspace | G | Yes | Documents saved/reopened | — | — | FUNCTIONAL WITH LIMITATIONS | G02/G04; resizable explorer and session restore source-only |
| External managed asset import | Bake accepts source formats | No tested import-copy workflow | No complete GUI workflow found | — | H existing in-project sources | P | MISSING | F12 P1 import; art drawn in Studio works |
| Rename/move/delete/reference repair | Stem/hash identity | No coordinated operations found | No reliable project-wide workflow | Manual raw edits/code can break names | — | — | MISSING | F12 P2; creator should not understand runtime hashes to rename art |
| Baked assets/previews/Edit source | Resource and preview models | G Assets tab surface; detailed controls S | Yes | Re-scan/rebake | H cache/pipeline | P | FUNCTIONAL WITH LIMITATIONS | No claim every asset preview was interacted with |
| Missing source/resource validation | Strict bake checks | Console errors, links | Partly | Failed bake removes stale output | H pipeline negative tests | P valid | FUNCTIONAL WITH LIMITATIONS | Semantic prefab/flow refs still need F11 |
| Play/Build/Bake | Jobs + Make | G | Yes after environment setup | Reads saved disk | L/H | P | FUNCTIONAL WITH LIMITATIONS | F07 P2: dirty documents not saved/prompted before launches |
| Stop/restart job | JobRunner process groups/job objects | G normal process close; Stop source inspected | Yes | — | L job completion; direct Stop-button interaction U | — | FUNCTIONAL WITH LIMITATIONS | Queue is serial; closing Studio terminates its jobs |
| Pause/step/slow/collision inspector | DevHooks plus gdb | G overlay; R batch gdb normal/crash | GUI tools + project code | Temporary live values | L/H; R crash backtrace | P dev overlay retained in player | FUNCTIONAL WITH LIMITATIONS | No interactive breakpoint/watch/source stepping UI; new F19 false PASS on inferior crash |
| Error console/compiler links | LogRing / diagnostic parser | G fail line clicked → project source | GUI fix/build workflow | Source saved; log transient | R deliberate #error recovery | Export succeeds after recovery | FUNCTIONAL WITH LIMITATIONS | R06–R07; one test click initially missed due to harness coordinates, corrected pass retained |
| Profiler/traces | Frame profiling/CSV | S dedicated graph | Profile launch exists | Trace data | H model tests | — | NOT VERIFIED | Budget screen exercised; no fresh Profile trace collected |
| Target budgets | Host profiles/peaks | G Measure budgets and report view | Yes | Three JSON reports | H both authored maps; no warnings/errors | GBA static size gate | FUNCTIONAL WITH LIMITATIONS | Reports are scripted sampling, not exhaustive worst-case proof; GBA arena ~95.6% used |
| Linux export | Release custom game + bundle + ZIP | G Export for PC | GUI | Folder/ZIP CRC/modes | R independent native run | R 13 checks and cross-process Continue | FUNCTIONAL WITH LIMITATIONS | System libraries installed; notices missing, no clean-machine guarantee; F13/F15 |
| GBA export | Fixed-point/PPU target entry and ROM bundle | G Export for GBA | GUI installed devkitARM | ROM/ZIP/size gate | Original default font fails; R fixed-grid native render works | Custom C++ ROM compiles; readable title/HUD | FUNCTIONAL WITH LIMITATIONS | F16 default proportional font remains BROKEN; native full gameplay/save/audio and physical hardware U |
| Windows export | Native host packaging/DLL walk; engine cross build | Host PC action on Windows | Intended | Source inspected | U | U | NOT VERIFIED | No Windows compiler/runtime in this audit; DLL lookup failures can be non-fatal |
| PSP export | Console entry and packaging | Disabled without SDK | Intended | Source inspected | H profile only | U | NOT VERIFIED | PPSSPP installed; PSP compiler absent |
| Arbitrary packaged game regression test | Check/profile infrastructure | Audit GUI scripts, no repository CI journey | Audit automation only | Evidence retained | R custom C++ integration, original two maps | R Linux custom game | PARTIALLY IMPLEMENTED | The audit demonstrates feasibility; promote to stable CI gate before production sign-off |

## Source and evidence index

| Key | Responsible source / evidence |
|---|---|
| M01 | `tools/phxstudio/projectdoc.h:125` ProjectDoc, `:268` bundles, `:282` sources, `:311` launches, `:660` template; `main.cpp:813` settings, `:964` New project, `:997` Open project |
| M02 | `engine/runtime/src/flow.cpp:44,91,125,188`; `include/phx/runtime/flow.h:47`; `behaviours.cpp:11,93`; `level.cpp:80,212`; `engine/core/include/phx/core/config.h:12` |
| M03 | `tools/phxstudio/ed_map.cpp:172,393,739,919`; `tools/phxtmap/editor.h`; `engine/render/src/renderer.cpp:38,84`; `engine/physics/include/phx/physics/physics.h:40` |
| R | `evidence/revised-ide/`: source files, schema, authored-prefabs, images 01–13, custom-{desktop,gba,psp}-runtime.txt, exported-runtime.txt, live-new/live-continue logs, author/Linux/GBA ZIPs |
| M04 | `tools/phxstudio/ed_table.cpp:35,387`; `components.h:93`; `engine/ecs/include/phx/ecs/reflect.h:31`; `runtime/src/component_schema.cpp:50` |
| M05 | `tools/phxstudio/ed_sprite.cpp:93`; `pixeldoc.h:143,524`; `ed_dialogue.cpp:56`; `ed_sfx.cpp:52`; `ed_song.cpp:68`; `ed_font.cpp:51` |
| M06 | `tools/phxstudio/main.cpp:2946` launch execution; `jobs.h:54`; `workspace.cpp:153,188,197`; `engine/runtime/src/devtools.cpp:144,399` |
| M07 | `Makefile:768,777,1388,1441,1492,1508`; `tools/common/bake_project.py`; `export_project.py:117,148`; `engine/runtime/src/entry/desktop_main.cpp:22` |
| G01–G03 | `evidence/create-project.gui`, `reopen-export.gui`, `build-and-bake.gui`; screenshots 03–06 |
| G04–G07 | `create-level.gui`, `paint-level.gui`, `connect-levels.gui`, `checkpoint-audio.gui`, `configure-player.gui`; screenshots 07–14, 20, 23 |
| G08–G09 | `customize-assets.gui`, `checkpoint-audio.gui`; screenshots 15–21; saved author formats checked independently |
| G10–G12 | `evidence/authored-game-{desktop,gba,psp}.txt`, `budget-*.json`, export-console images, `gba-size.txt`, live/standalone runtime directories |

See [the game test](04-end-to-end-game-test.md) for exact action logs and which final observations supersede initial automation/readback failures.
