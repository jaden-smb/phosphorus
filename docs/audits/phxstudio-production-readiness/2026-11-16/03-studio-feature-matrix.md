# 03 — Capability matrix (revised)

Evidence: **GUI** operated in the running Studio · **RT** seen in a running game window · **HL** headless
run of the real game on the null platform · **code** source inspection · **—** not exercised.
"In code" is an accepted answer under the revised criteria; "needs engine change" is not.

Verdicts: COMPLETE · FWL (functional with limitations) · PARTIAL · ENGINE-ONLY · BROKEN · MISSING ·
NOT VERIFIED.

## 1. Game programming and extensibility

| Capability | How | Evidence | Verdict |
|---|---|---|---|
| Own C++ gameplay classes, multiple files | `src/*.cpp`, auto-discovered from `source` roots | GUI Build | COMPLETE |
| Custom ECS components and systems | `PHX_COMPONENT`, `World::each` | HL on 3 profiles | FWL — GBA needs a budget change (N-01) |
| Custom player controller / enemy AI | project system over `Transform`/`Body` | HL (`Hover`, contact rule) | COMPLETE for tested scope; a full replacement controller was not written |
| Custom mechanics (health, stomp, score) | `Behaviours::hits()` + own components | HL: `hurt #1 hp=3`, `stomp #1 score=25` | COMPLETE |
| Input | `app.input()`, `input_map()` | HL remap check | FWL — logical buttons only; keyboard keys fixed in backend (N-04, code) |
| Physics | components + contact list | HL | FWL — AABB + tiles only; no custom collision callbacks, which is by design |
| Audio | `app.audio()` | compiled; not auditioned | NOT VERIFIED audibly |
| Animation | `anim_trigger`, sprite state machine | compiled | NOT VERIFIED visually for the custom trigger |
| Rendering / custom UI | `Renderer`, `phx::UI` | RT (custom menu) | FWL — no render hook in `GameFlow` (N-03) |
| Resources | `ResourceCache` by name hash | HL | COMPLETE |
| Save / load | `platform()->save/load` | HL + exported binary | COMPLETE (raw blob; game owns format) |
| Compile without engine changes | generic project rules | GUI Build | COMPLETE |
| Debug game code | Run > Debug (gdb batch), live overlay | overlay RT; gdb — | PARTIAL — no breakpoints or stepping in Studio |
| Package custom logic | Run > Export for PC | exported binary ran self-test | FWL — Linux only verified |

## 2. Studio and custom-code integration

| Capability | Evidence | Verdict |
|---|---|---|
| Discover developer-defined components | GUI: `Health`, `Stompable`, `Hover` listed after Build | COMPLETE — requires a successful Build first |
| Show reflected properties | GUI: field names, counts, values once a column exists | PARTIAL — unset fields show "= -" and cannot be clicked (F-12); hash defaults unknown (N-02) |
| Assign custom components to prefabs | GUI checkbox → `components` column + typed columns with C++ defaults | FWL — F-04 affects other prefabs using the same component |
| Configure properties visually | GUI: `Health_hp` 3 → 4 in Record inspector | COMPLETE |
| Per-entity override | GUI: spawn property `Stompable_score = 25` | FWL — free-text name, no picker (F-14) |
| Persist across save / reopen | GUI + file read-back | COMPLETE |
| Values reach custom code | HL: `new game hp=4`, `score=25` | COMPLETE |
| Compiler diagnostics | GUI: red `file:line:col: error` and `Build: FAIL (exit 2)` | COMPLETE |
| Navigate to the error | GUI: click opened `gameplay.cpp`; deleting the caret line removed line 74 | COMPLETE |
| Rebuild and run | GUI: fixed, rebuilt in ~1 s incremental; Play ran it | COMPLETE |
| Edit / build / play loop speed | incremental build ~1–2 s; first build ~40 s; restart per change | FWL — no hot reload, no build-on-play prompt for unsaved tabs checked |
| Code intelligence | lexical highlighting only | Out of scope for now; external editors remain usable |

## 3. Editor completeness (visual authoring)

| Feature | Engine | Studio UI | Verified | Verdict |
|---|---|---|---|---|
| New project | n/a | dialog | GUI | FWL — defaults into `examples/`, no folder picker (F-08) |
| Tilemap paint, collision flags, layers, parallax | yes | map editor | GUI + RT | FWL — F-07, F-09, F-10, F-11 |
| Spawn placement and properties | yes | T tool, inspector | GUI + RT | FWL |
| Custom prefab types in "place" list | n/a | dropdown | GUI | **BROKEN** (F-05) |
| Prefab table | phxbin | table editor | GUI + RT | FWL (F-04) |
| Sprite / pixel / clips / transitions | yes | sprite editor | GUI + RT (paint); clips template-only | FWL |
| Collider authoring | AABB | numeric `w`,`h` | GUI | PARTIAL — no visual handles |
| Collision layers | bitmasks | raw integers | GUI | PARTIAL — no names |
| SFX, music | bake-time synth | editors | GUI create + bake | FWL — not auditioned |
| Fonts | `.font` | font editor | — | NOT VERIFIED |
| Dialogue | runner | editor + simulator | GUI + RT | COMPLETE |
| UI layout | `phx::UI` in code | none | — | MISSING as a tool (P2); fully available in code |
| Screen flow | `GameFlow` table | table editor | GUI + RT | FWL — free-text cells (F-13) |
| Asset import / rename / delete / move | n/a | none | GUI (absence) | MISSING (F-06) |
| Reference validation | by-name | none | code | MISSING (F-16) |
| Project configuration | `phxproject.json` | Settings > Project | — | NOT VERIFIED; game title/resolution live in code, which is acceptable |
| Run / Play / Stop | make | Run view | GUI + RT | FWL |
| Runtime inspector | devtools | in-game overlay | RT | COMPLETE for dev builds |
| Budget view / profiler | budget.h | Budget tab | HL reports generated; view — | NOT VERIFIED in GUI |
| Export PC | script | button | GUI + standalone run | FWL |
| Export GBA | devkitARM | button | GUI (artifact, template game) | NOT VERIFIED natively |
| Export Windows / PSP | toolchains | buttons | — | NOT VERIFIED |

## 4. Comparison (workflow philosophy, relevant items only)

| Area | Phosphorus | Class of gap |
|---|---|---|
| Component → inspector | Works via reflection, one Build behind; Unity/Godot show defaults and per-field override in place | Important |
| Scene editing | Tile-first editor is good; instance editing weaker (F-05, no multi-select seen) | Essential (bug), Important |
| Asset database | None; file-stem names | Important |
| UI editor | None | Important, not blocking — code path works |
| Debugger | Batch gdb + live overlay vs. integrated breakpoints | Important |
| Hot reload | None | Optional |
| Export templates | Compile locally per target | Optional for programmers |
| Memory budgets surfaced | Budget view exists; crash instead of a message at the limit | Essential |
| Visual scripting | None | Out of scope |
