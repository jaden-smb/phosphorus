# 03 — Studio feature matrix

Evidence key: **GUI** = operated in the running Studio in this audit; **RT** = seen in the running game;
**code** = source inspection only; **—** = not exercised. "No-code" asks whether a Game Creator can do it
without C++ or hand-editing files.

Verdicts: COMPLETE · FUNCTIONAL WITH LIMITATIONS (FWL) · PARTIALLY IMPLEMENTED (PARTIAL) · ENGINE-ONLY ·
UI-ONLY · BROKEN · MISSING · NOT VERIFIED.

## Reality check

| Feature | Engine | Studio UI | No-code | Runtime verified | Export verified | Verdict |
|---|---|---|---|---|---|---|
| New project from template | n/a | Dialog (name + typed path) | Yes | RT | zip produced | FWL — default location is `examples/`, no folder picker |
| Open / close / recent projects | n/a | Picker, File menu | Yes | — | — | NOT VERIFIED (reopened via `--project`) |
| Project settings: name, folders, launches | n/a | File > Settings > Project | Yes | — | — | NOT VERIFIED (code) |
| Game title, resolution, sim rate | `Game::on_configure` | none | **No** | RT (template values) | — | ENGINE-ONLY |
| Target selection / build profiles | Make targets | Run view buttons | Yes | RT (PC), GBA build | zip produced | FWL — needs toolchains; PSP greyed out here |
| Tilemap create | yes | New tilemap dialog | Yes | RT | — | FWL — default folder is project root, which is not baked |
| Tile painting, rect, fill, stamp | yes | Map editor | Yes | RT | — | COMPLETE |
| Per-tile collision (solid / one-way / hazard) | yes | Tiles tab buttons | Yes | RT | — | FWL — flags are per map, not inherited from the tileset |
| Layers, reorder, parallax | yes | Layers tab | Yes | RT | — | FWL — a new layer becomes the collision layer until moved |
| Spawn placement, move, delete | yes | T tool + Spawns tab | Yes | RT | — | FWL — see next row |
| Prefab types in "place" list | n/a | dropdown | — | GUI | — | **BROKEN** (F-05); workaround: retype the spawn's `type` |
| Per-spawn property overrides | `Level` | + property (name/type/value) | Yes, if you know the name | RT (`speed 90`) | — | FWL — names are free text, no picker |
| Camera follow, level bounds | `CameraFollow` | component tick | Yes | RT | — | FWL — no zoom/shake/deadzone exposure |
| Level transitions | `Exit`, flow `next` | table cells | Yes | RT | — | FWL — unconditional only |
| Scene hierarchy | not needed (flat ECS + spawns list) | Spawns list | n/a | — | — | Out of scope; the list is sufficient |
| Multi-select, copy/paste of spawns | — | not seen | — | — | — | NOT VERIFIED |
| Prefab table editing | phxbin | Table editor + inspector | Yes | RT | — | FWL |
| Component attach / remove | `PHX_COMPONENT` | COMPONENTS checkboxes | Yes | RT | — | **PARTIAL** — F-04 corrupts other prefabs; unset fields are not editable until a column exists; list needs a prior Build |
| Custom components | reflection | same checkboxes | **No** (C++ to declare) | — | — | ENGINE-ONLY for creators |
| Sprite create, pixel paint | yes | Sprite / pixel editor | Yes | RT (flag sprite) | — | FWL — reopened view differs from created view |
| Frame clips, fps, loop | yes | Clips tab | Yes | RT (template) | — | NOT VERIFIED beyond template |
| Animation state machine | `Animator` edges | Transitions rows | Yes for stock triggers | RT (template hero) | — | FWL — custom triggers need C++ |
| External image import | PNG baked | none (drop opens in place) | **No** | — | — | MISSING (F-06) |
| Colliders | AABB | `w`,`h` numbers | Yes | RT (F2 overlay) | — | FWL — no visual collider editing in Studio |
| Collision layers / masks | bitmasks | raw integers | Yes, with arithmetic | RT | — | FWL — no named layers |
| Triggers / overlap events | `Hit` list | none | **No** | — | — | ENGINE-ONLY |
| Gravity, physics tuning | `FlowOptions` | none | **No** | — | — | ENGINE-ONLY |
| Input mapping / rebinding | `InputState::remap` | none | **No** | — | — | ENGINE-ONLY |
| SFX authoring | bake-time synth | SFX editor | Yes | bake OK; audio not heard | — | FWL (audible output not verified) |
| Music authoring | bake-time tracker | Song editor | Yes | bake OK; audio not heard | — | FWL (same) |
| Audio triggers | `*_sound` fields, flow `music` | cells / properties | Yes for stock events | — | — | FWL — only jump, pickup, hazard, checkpoint, screen music |
| WAV import | `phxsnd` | none | **No** | — | — | MISSING |
| Fonts | `.font` bake | Font editor | Yes | RT (template font) | — | NOT VERIFIED beyond template; GBA rendering not checked |
| Dialogue: lines, choices, if/do | `DialogueRunner` | Dialogue editor + simulator | Yes | RT (guide conversation) | — | **COMPLETE** for its scope |
| Dialogue consequences | variables = flow totals | `do` field | Yes | — | — | FWL — can change counters only; cannot change level, spawn, or gate an exit |
| Title / end / game-over screens | `GameFlow` | flow table rows | Text only | RT | — | FWL — text + "PRESS START" |
| Main menu with options | none | none | **No** | — | — | MISSING (F-02) |
| Pause menu | text toggle | none | **No** | RT ("PAUSED") | — | MISSING as a menu |
| HUD | one counter + lives | `counter`, `label` cells | Limited | RT | — | PARTIAL |
| Custom UI layout | `phx::UI` | none | **No** | — | — | ENGINE-ONLY |
| Health / damage / defeatable enemies | none stock | none | **No** | — | — | MISSING (F-01) |
| Conditions, timers, variables, rules | dialogue ops only | dialogue only | **No** | — | — | MISSING (F-01) |
| Save / load / continue | platform blob store | none | **No** | — | — | ENGINE-ONLY (F-03) |
| Asset browser + previews | `ResourceCache` | Assets view | Yes | GUI (opened) | — | NOT VERIFIED in depth |
| Rename / move / delete assets | n/a | none | **No** | — | — | MISSING (F-06) |
| Reference tracking / missing refs | by-name hashes | none | **No** | — | — | MISSING — a mistyped map name is a runtime log line |
| Play | make play | Run > Play | Yes | RT | n/a | FWL — compiles C++ each project; ~40 s first run |
| Play from here | `PHX_PLAY_FROM` | map toolbar | Yes | — | n/a | NOT VERIFIED (code suggests it applies to the first level regardless of open map) |
| Stop / restart | job groups | stop button | Yes | job ended on window close | n/a | FWL |
| Runtime inspector | devtools F1–F9 | in-game overlay | Yes | RT (select, live edit, pause) | — | COMPLETE for a dev build; should not ship (code) |
| Profiler / budgets | trace + `project-budget` | Budget view | Yes | — | — | NOT VERIFIED |
| Error console, clickable errors | — | Run console | Yes | GUI (build log shown) | — | FWL — raw make/bake output |
| Export PC (Linux) | `export_project.py` | Run > Export for PC | Yes | — | **artifact only** | NOT VERIFIED as a running standalone |
| Export GBA | devkitARM | Run > Export for GBA | Yes | — | **artifact only** | NOT VERIFIED on emulator |
| Export Windows / PSP | MinGW / pspsdk | buttons | — | — | — | NOT VERIFIED (toolchains absent) |
| Undo/redo of project settings | — | — | — | — | — | NOT VERIFIED |

## Comparison with established editors (relevant features only)

| Area | Phosphorus today | Gap class |
|---|---|---|
| First run | Template is a complete playable game — better than an empty scene | — |
| Level editing | Comparable to GameMaker's room editor for tiles; weaker for instances (F-05, no multi-select seen) | Essential (fix F-05) |
| Component inspector | Checkbox list + table columns; Godot/Unity show every field with defaults, per instance | Essential |
| Gameplay logic | GameMaker events / GDScript / Blueprints vs. eight fixed behaviours | Essential for the stated goal |
| UI editing | None vs. dedicated editors everywhere | Essential (at least menu + HUD tables) |
| Asset handling | No import/rename/delete vs. full asset databases | Essential (basic file ops), Important (reference repair) |
| Debugging | Live inspector, pause/step, collider overlay — good for the scope | Optional polish |
| Export | One click per target; requires compilers locally. Godot ships prebuilt export templates | Important |
| 3D, shaders, skeletal animation | Absent | Out of scope |
