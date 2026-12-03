# Prioritized roadmap — a professional C++ game IDE

The corrected product contract is **project C++ plus graphical authoring, without required engine changes**. The custom-game test shows that public APIs and reflection already support this model. Preserve the runtime layering, bounded memory, target profiles, software reference renderer, author formats and Host/panel seam. Do not add a language runtime to solve a problem that public project C++ already solves.

The first qualification target should be explicit: small single-player 2D tile/sprite games on Linux, with native GBA/PSP/Windows claims gated individually. There is no need to match AAA rendering, Unreal's object model or Unity's hierarchy. A flat spawn list and typed prefab inspector are appropriate.

Effort estimates are rough **engineer effort for engineers familiar with the repository**, including targeted tests/review, not calendar promises. The constrained program below is approximately **11–21 engineer-weeks**. Unknown target defects, broader UI scope or unfamiliar-code onboarding can increase it. Deliver and review each phase; do not start an all-at-once rewrite.

## Dependency graph and smallest release path

```mermaid
flowchart LR
    A[1 Safe saves / correct defaults / target font] --> B[2 Resolved inspector / assets / validation]
    A --> C[3 Reliable C++ edit-build-debug loop]
    B --> D[4 Visual UI + typed project callbacks]
    B --> E[5 Independent distribution qualification]
    C --> E
    D --> E
    Optional[Optional visual rules / graphs] -. not a prerequisite .-> D
```

First: repair persistence and correctness. Second: finish graphical data editing over existing runtime APIs. Third: qualify the custom C++ iteration/export journey, including truthful diagnostics and platform-specific player builds. IDE feedback and release checks can improve incrementally while visual tools are completed.

## Phase 1 — reliability and critical fixes

**Priority:** P0/P1 first, then small high-impact P2 fixes. **Effort:** approximately 3–5 engineer-weeks. **Dependencies:** existing code only.

**Deliverables**

- Shared checked atomic host saves, correct dirty/error state and recoverable multi-file asset writes (F01).
- Preserve inherited and explicit values across component column creation, add/remove/re-add and schema changes (F05). Define default/override semantics before adding widgets.
- Make generated proportional text compatible with tier0 submission, or explicitly select a supported target font in the template; report unsupported submissions accurately (F16). The audit's fixed-grid project workaround is not a regression fix.
- Escape generated project title literals (F09, now recoverable P2); correct project-root prefab discovery (F06); enforce policy on secondary reads (F08).
- One prelaunch Save/Save All/Cancel policy after safe-save semantics exist (F07).
- Fallible ECS store reservation/preflight and a defined exhaustion policy; no hot-path heap allocation (F10).
- Quick fixes: separate player/devtools policy (F13), truthful inferior-crash status (F19), fixture/build-root dependencies (F14).

**Acceptance criteria:** a normal/quoted-name project builds; failed writes retain original data and dirty state; adding a second prefab never changes the first; project prefab appears in the placement list; cancelled/failed save blocks launch/export; generated title/HUD/dialogue are readable on PPU; insufficient arena returns a bounded diagnostic; intentional game abort is not green PASS.

**Tests:** injected write/flush/close/rename failures through every document panel; schema/default round-trips and actual Level values; real Host path/symlink tests; tiny-arena ASan/UBSan tests on both scalar tiers/release; cold serial/parallel check; alternate-root determinism; native mGBA default-font pixels; player/debug control separation.

**Risks:** atomic replacement differs on Windows; sprite pairs need a recovery policy; padded GBA glyphs cost tiles/OBJ slots; changing fallible ECS contracts requires careful compatibility. Preserve the existing memory budget rather than silently raising it.

**Quick wins:** title escaping, root selection, debug result propagation and export devtools policy are small. They should not wait for an inspector or UI redesign. They also do not substitute for safe saves/default semantics.

## Phase 2 — finish visual scene/entity/prefab and asset authoring

**Priority:** P1 graphical workflow, P2 productivity. **Effort:** 3–5 engineer-weeks. **Dependencies:** F01/F05/F06 fixes and agreed inheritance semantics.

**Deliverables**

- A reusable resolved property inspector over PHX_FIELD/schema: labels, types, ranges/units, actual defaults, inherited/overridden indication, reset and meaningful validation.
- Apply the same inspector to prefab records and placed spawns, avoiding manual `Component_field` names. Keep component attachment/removal and expose body/AABB/collision masks with a visual collider rectangle.
- Type-aware sprite/sound/font/component/screen/named-entity pickers and reference errors. Names/hashes remain the compiled representation; designers should choose assets, not calculate hashes.
- Managed import-copy into project roots (F12 P1), then dependency-aware rename/move/delete and undo (P2). Do not automatically rewrite arbitrary C++ expressions; show source uses/unresolved dynamic references explicitly.
- A host-side asset/reference index, change notifications and transactional project operations around existing models. No requirement to replace all panel models with a monolithic scene graph.
- Scene/flow-target selection and validation over current table/map formats. Keep the flat spawn list; multi-select and hierarchical transforms can be later enhancements.
- Capacity diagnostics for reflected types, components, retained maps, sprite clips and target resources. Bounded limits are valid; silent overflow or private-constant editing should not be the normal scaling workflow.

**Acceptance criteria:** developer writes a custom POD component, builds, visually assigns it, edits its fields/collider/resources on two prefabs and individual spawns, saves/reopens/undoes, and observes the same values in game. Imported assets remain project-contained. Rename updates known data references or presents a blocking/use list. Broken screen/resource references link to the authored field before export.

**Tests:** actual Studio Host/panel automation including custom C++ schema; component defaults/overrides across scalar tiers; import boundary/symlink tests; asset rename/reopen/bake/export; preview/runtime default parity; malformed/stale schema and hash collision/capacity diagnostics.

**Risks:** inheritance absence versus explicit zero requires a serialization decision; hash defaults cannot recover original text from the current metadata; dynamic C++ resource references cannot be exhaustively inferred. Keep unsupported cases visible and documented.

## Phase 3 — strengthen the programmer's edit/build/play/debug loop

**Priority:** P2 professional IDE quality; do not recast this as a no-code project. **Effort:** 1–3 engineer-weeks for a constrained first increment. **Dependencies:** safe prelaunch save and correct job result policy; can overlap phase2.

**Deliverables**

- A current guided path: New → custom Game/component/system source → Build → reflected properties → Play → diagnose → export. Use public lifecycle/World/Level APIs; demonstrate that GameFlow is optional.
- Clear schema state: Build required, compiling, loaded/stale, schema export failed, unsupported field/type/capacity. Do not silently keep a stale component palette after failed builds.
- Compact actionable error list with file/line/column, project/public-header navigation and retained compiler output. Existing click-to-error works and should be preserved.
- Explicit Debug/Play/Profile controls and visible saved-state/build identity. Keep stop/restart/cancel behavior consistent across process trees.
- Keep batch crash backtraces as the minimum useful debugger. Decide between a small interactive debugger integration and a supported external source-debugger launch from Studio for breakpoints/watch/step. Do not claim batch gdb is a full source debugger.
- Add symbol navigation/completion incrementally if the primary-IDE experience needs it. Syntax coloring/find/replace already work; an LSP or heavyweight dependency is not mandatory for this phase. No hot reload requirement.

**Acceptance criteria:** a project-only new .cpp compiles without source-list edits; custom fields refresh after Build; intentional compiler error opens the right line, correction rebuilds; normal/nonzero/crashed/cancelled inferior status is accurate; a documented supported route inspects a project variable at a breakpoint. A source debugger may remain an external tool launched from Studio if product scope says so.

**Tests:** compile recovery, stale schema, source-root additions, gdb inferior exit/signals/cancel, source path policy, source-debug workflow on supported host. Preserve compiler and runtime failure evidence separately.

**Risks:** cross-platform debugger control and paths are more expensive than crash collection. If interactive debugging is deferred, label it as a limitation and do not delay core persistence fixes for a complete debugger UI.

## Phase 4 — visual UI and useful project feedback

**Priority:** P1 visual UI completeness (F03), P2 feedback. **Effort:** 2–4 engineer-weeks for bounded bitmap screens. **Dependencies:** asset/property/binding validation from phase2; **no rule VM dependency**.

**Deliverables**

- A small screen document/editor for rect/image/label/button, pixel positioning/simple anchors, font choice, controller focus order and bounded text.
- Bind data to typed project-provided value IDs/callbacks and buttons to named project actions. Register the authoring metadata similarly to components; callbacks execute in project-owned fixed-step logic. A visual graph or runtime C++ interpreter is unnecessary.
- Preview with the same UI/font/capability rules used by the game. Bind score/health, Resume/Restart/Save/Title or other project actions without hand-writing layout JSON.
- Validation/error links to assets, prefabs, spawns and UI fields; progress/cancel during lengthy jobs; explicit temporary live inspection values. Runtime save-back can wait until it has safe transaction semantics.
- Optional graphical project/runtime settings using public Config/InputMap defaults, with clear project-code override rules (F17 P2).

**Acceptance criteria:** visually lay out main/pause/victory/game-over and multi-value HUD; program gameplay/callbacks only in project source; save/reopen and export preserve layout and focus; Linux and PPU-compatible fonts/layouts display correctly. No manual UI data file editing.

**Tests:** document→bake→runtime round-trip, callback IDs/types/missing references, controller/keyboard focus/modal input isolation, long strings/counter limits, duplicate bindings, target pixel/readability and element-budget tests.

**Runtime cost/risks:** immutable screen definitions in bundles/ROM, explicit maximum element/binding counts, fixed text buffers and a bounded action queue. UI actions are consumed in a defined fixed-step phase. No DOM/CSS, GC or per-frame parsing. Measure GBA/PSP RAM and sprite/tile costs before broadening layout features.

## Phase 5 — production and independent distribution qualification

**Priority:** release gate. **Effort:** 2–4 engineer-weeks plus access to supported native platforms. **Dependencies:** reliability and declared visual/editor workflow completed.

**Deliverables**

- Stable CI fixture from New Project through project-only C++, reflection, two original maps, asset editing, save/reopen, diagnostic recovery, Debug, Export, ZIP extraction and standalone checks. Extend the audit's small sample rather than substituting an engine example.
- Validate semantic references, schema and target budgets before export; allow project-provided validators for game-specific rules. Arbitrary C++ behavior cannot be statically guaranteed by Studio.
- Player packages omit dev editing controls, include required notices, declare supported runtime prerequisites and fail clearly on missing non-system dependencies (F13/F15).
- Clean Linux baseline test, Windows restricted-PATH VM/DLL test, native GBA render/gameplay/save test and PSP EBOOT test with actual SDK; separately track physical console verification.
- Current developer guide/tutorial and release packaging that lets the user operate Studio without terminal authoring after installation/toolchain setup.

**Acceptance criteria:** gates A–E pass for a declared complete test game, persistence gate R passes, visual gate V passes, and each advertised target has independent native evidence. Reports distinguish unsupported/unverified platforms. No game-development step requires engine/private build patches. Test games must be human-playable as well as pass forced-contact integration checks.

**Tests:** existing check/determinism/sanitize/release/depcheck in supported roots; GUI save/reopen/export regression; archive CRC/modes/notices; relocated run from empty cwd; failed build/stale bundle protection; normal playthrough and cross-process save migration/corruption handling; console native text/audio/save and worst-case budgets.

**Risks:** host pointer sizes/profile simulation do not certify native graphics or console saves. F16 is the concrete example. Clean-machine Linux and Windows dependency closure require real qualification environments, not just `ldd` on the developer machine.

## Architectural choices and costs

| Improvement | Reuse / unlocked workflow | Runtime, console and determinism implications |
|---|---|---|
| Project document coordinator | Existing models/undo + common save/validation/ref index | Host-only; zero console runtime cost; transaction order defined |
| Generic property inspector | FieldInfo, schema dump, table/spawn resolution | Optional author metadata can be stripped; POD fields remain; no RTTI/heap required |
| Host asset registry | ProjectDoc, bake discovery and existing name/hash bundle lookup | Stable source IDs/reference tracking stay on host; no runtime GUID database; offline collision checks |
| Prefab semantics | Existing component lists, columns and spawn overrides | Correct absent/default/explicit values; bounded ECS unchanged; no inheritance hierarchy required initially |
| Project action/value bindings | Reflection-style metadata + public UI and project callbacks | Fixed IDs/tables and bounded queues; deterministic dispatch phase/order; no VM required |
| Preview/runtime consistency | Shared resolver/compiler and selected capability rules | Host preview only; native export rendering still separately tested |
| Project validation | Existing converters/schema/budget profiles plus semantic references | Heavy analysis offline; cheap runtime guards remain; project callbacks extend game-specific checks |
| Extensibility limits | Public config/reserve/query APIs for capacities and errors | Keep GBA/PSP budgets explicit; do not raise every limit globally or allocate worst-case stores unnecessarily |

## Focused benchmark against established editors

This compares documented workflow philosophy, not fresh hands-on competitor tests. Programming is normal: Godot's first-script lesson attaches and edits scripts in its editor; Unreal documents custom C++ classes and editor reflection after compilation. [Godot first script](https://docs.godotengine.org/en/stable/getting_started/step_by_step/scripting_first_script.html), [Unreal C++ programming](https://dev.epicgames.com/documentation/en-us/unreal-engine/programming-with-cplusplus-in-unreal-engine).

| Workflow | Relevant reference / Phosphorus gap | Classification |
|---|---|---|
| First project/documentation | A current New→custom-code→properties→Play guide; existing template and public docs are a useful base | Essential onboarding, no no-code demand |
| Scene editing | GameMaker room inspector manages sizes/viewports and allows creation code; Phosphorus should expose map/spawn/flow settings coherently. [Room properties](https://manual.gamemaker.io/monthly/en/The_Asset_Editors/Room_Properties/Room_Properties.htm) | Resolved selection/properties essential; Unity-style hierarchy optional |
| Custom classes/components | Unreal's class/metadata integration is the relevant pattern; PHX_COMPONENT already supplies a smaller working route | Existing integration works; correct defaults/metadata essential; full Unreal object model outside scope |
| Component inspection | Unity exposes script variables through its Inspector; Phosphorus needs reliable typed values/overrides and resource picks. [Unity script Inspector](https://docs.unity3d.com/6000.0/Documentation/Manual/inspecting-scripts.html) | Essential graphical authoring; not a requirement to avoid C++ |
| Assets/animation/collision | Phosphorus already provides pixel/clip/map tools; complete import/reference/collider workflows rather than adding unrelated 3D systems | Import/inspectors essential; elaborate timelines/packed-atlas automation important but nonblocking; AAA 3D outside scope |
| Gameplay logic | Public project C++ is a valid primary route; graph languages are alternative authoring conveniences | Visual scripting/behavior trees optional, not blockers |
| UI layout | Public C++ UI works; a visual pixel-layout document is needed under the user's graphical-tool requirement | Essential editor completeness; DOM/CSS framework outside minimum scope |
| Debugging/iteration | Compiler navigation and crash traces exist; truthful status, source-debug route and semantic navigation improve primary-IDE work | Status correctness essential; watches/stepping important; hot reload optional |
| Build/export/error recovery | Godot's export presets report missing requirements; Phosphorus needs truthful preflight and qualified player packages. [Godot exporting](https://docs.godotengine.org/en/stable/tutorials/export/exporting_projects.html) | Essential; cross-target compilation alone is insufficient |

The production criterion is a coherent, reliable programmer-facing journey. It is not feature-count parity or the absence of gameplay programming.
