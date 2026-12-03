# Minimum path to a complete creator workflow

Keep the current portable runtime, author formats, engine-owned target entries, software reference renderer and Host/panel architecture. The missing foundation is a coherent creator contract across those pieces. A general scripting VM, arbitrary scene hierarchy, replacement UI toolkit and new renderer are not prerequisites.

The first supported no-code product should be explicit: **small single-player tile-based 2D games with a bounded rule catalog, custom bitmap UI, multiple levels and optional progress saves**. Deliver Linux first while making target incompatibilities explicit; restore GBA text compatibility before calling that target shippable. Windows and PSP need independent platform qualification.

Estimates below are **engineer effort**, not elapsed promises. They assume familiarity with the code, existing build infrastructure and a constrained feature catalog. Approximately **12–23 engineer-weeks** spans all phases; two engineers might achieve a qualified first release in roughly 8–15 calendar weeks, with console/Windows qualification and unfamiliar-code onboarding adding uncertainty. Do not run all phases as one rewrite.

## Dependency graph

```mermaid
flowchart LR
    P1[1 Safe saves, defaults, target fixes] --> P2[2 Resolved inspector + references]
    P1 --> Validate[Shared validation entry point]
    P2 --> P3[3 Bounded rules + variables]
    P3 --> Persist[Progress/input persistence]
    P2 --> P4[4 Data UI + bindings]
    P3 --> P4
    Persist --> P5[5 Export qualification + creator tutorial]
    P4 --> P5
    Validate --> P3
    Validate --> P5
```

## Phase 1 — reliability and critical fixes

**Priority:** P0 first, then high-return P1/P2. **Effort:** 2–3 engineer-weeks.

**Deliverables**

- Atomic checked saves shared across documents/project settings; failed saves preserve original data and dirty state (F01).
- Correct project-title escaping and pre-creation validation/rollback behavior (F09).
- Tier-0 font rectangles compatible with PPU OBJ constraints, and accurate unsupported-draw reporting (F16).
- Component-column creation preserves existing prefab defaults/overrides (F05).
- Correct project-root prefab discovery (F06), secondary-file access checks (F08), and prelaunch save coordination (F07).
- Explicit player-export devtools policy; fix cold parallel fixture dependencies and alternate-root determinism output handling (F13/F14).

**Dependencies:** none beyond current models/compiler/tests. Safe-save behavior is a prerequisite for automatically saving before launch. Default semantics must be fixed before expanding the component editor.

**Acceptance criteria:** a fresh normal/quoted-name project builds; existing data survives injected save failures; adding a second enemy leaves the first unchanged; a new prefab appears in a map's type list; cancelled/failed save blocks export; title/HUD/dialogue are visible on PPU; player builds omit editing controls.

**Recommended tests:** model fault injection plus real panel save/close/reopen; cold `make -j check`; alternate BUILD determinism; ASan/UBSan exhaustion tests; new-project native mGBA text pixel/OAM assertion. Extend fallible ECS store reservation if exhaustion cannot be reported safely (F10).

**Risks:** multi-file sprite writes and Windows atomic replacement need platform-specific host handling; font padding can increase OBJ/tile budgets. Quantify those costs rather than relaxing the GBA budget.

**Quick wins:** wrong-root path, title escaping, exporter tool flag and truthful drop counts are small changes. They do not by themselves establish no-code readiness.

## Phase 2 — complete the visual data-authoring path

**Priority:** P1 inspector correctness, then P2 productivity. **Effort:** 2–4 engineer-weeks.

**Deliverables**

- Reusable resolved-property inspector for a prefab or placed spawn: actual default value, inherited/overridden indicator, reset, semantic range, units, component grouping and validation.
- Add/remove components without knowing `Component_field` names. Include core transform/body/AABB properties and a visual collider rectangle overlay on the map.
- Asset/component/flow-target pickers and named-spawn selection. Restrict COMPONENTS to real prefab tables; a flow screen table should not be described as a prefab table.
- Host asset index and dependency list; initial import-copy and safe rename/move/delete with preview and undo.
- Map navigation and screen-order/transition inspector over existing flow rows. Keep the flat spawn list; hierarchical transforms can wait.
- Central save/validation/change-notification coordination across existing document models.

**Dependencies:** F01/F05/F06 repairs. Extend `FieldInfo`/`CompSchema` with host-friendly metadata; keep runtime fields POD. Asset identity stays host-side and compiles to current runtime names/hashes.

**Acceptance criteria:** a new user creates two maps and a second enemy prefab, configures movement/collider/sounds, places overrides and selects exit destinations without typing internal column names. Renaming an asset updates all known references or blocks with a clear unresolved-use list. Undo/reopen reproduces the same project.

**Recommended tests:** actual Host/panel automation (not only `BinDoc` methods), schema/default round trips, rename dependency repair, missing resource diagnostics and map-to-runtime resolved-value parity.

**Risks:** table-wide defaults/inheritance require a defined serialization policy; arbitrary custom C++ source references cannot all be rewritten safely. Explain and bound what the managed creator path owns. Do not promise automatic C++ refactoring.

## Phase 3 — constrained no-code gameplay

**Priority:** P1, decisive readiness gate C. **Effort:** 5–9 engineer-weeks.

**Deliverables**

- A small event/condition/action document and inspector. First events: level enter, contact enter, interact, canonical action pressed, pickup/counter change, timer elapsed and dialogue outcome.
- Conditions: typed variable comparison, named entity/tag/component presence, overlap and timer state. First actions: set/add bounded variable, play sound, emit animation trigger, activate/deactivate named target, change screen, respawn, start/stop timer and basic damage/destroy. Add spawn only with explicit entity/capacity semantics.
- Reuse current PlatformerController/Patrol/Pickup/Hazard/Checkpoint/Exit/Talk components as high-level presets. Rules complement them; avoid duplicating their movement/physics loops in an unrestricted VM.
- Project variable schema with defaults, scopes and capacity reporting. Distinguish transient level values from persistent progress.
- Data-driven resolution/gravity/canonical input settings read by the generic Game adapter; author the mapping in Studio.
- Opt-in versioned save/load/continue record and actions, including bounded checkpoint/screen/variables/input state.

**Dependencies:** resolved inspector/reference validation from phase 2, and shared errors/save policy from phase 1. Data UI consumes these actions in phase 4.

**Runtime design constraints**

- Put rule evaluation at L4 runtime, after deterministic physics/contact collection and before deferred structural flush. L2 resource defines only the baked POD representation; it must not depend on runtime behavior implementation.
- Bake references, string names, condition operands and action tags offline. Keep immutable rule tables in the mounted bundle/ROM. No dynamic graph allocation, GC, JIT or per-frame string parsing.
- Define event ordering (fixed phase, stable authored spawn identity, rule index) and explicit mutation visibility. Reuse deferred ECS changes. Detect cycles/reentrancy offline and cap runtime operations per fixed step.
- Start with a small bounded runtime state: for example 16 event records, 16 named integer/Q16 variable slots and 8 timers. The mutable rule state can target well under 1 KB before feature-specific state; report actual measured memory. Do not allocate every possible new component at full 256-entity capacity just to evaluate a global rule.
- Overflow is a visible editor/runtime error with a defined fallback, never undefined behavior or silent partial evaluation. GBA profile already measured roughly 95.6% arena use in this audit; remaining headroom must be budgeted deliberately.

**Acceptance criteria:** a GUI creator implements key→locked door, timed switch/hazard, configurable enemy defeat and dialogue reward, chooses a jump action, saves progress, closes the exported game and continues it. No hand edits to code/data/config and no terminal authoring.

**Recommended tests:** bake-time invalid-target/type/cycle checks; fixed-size queue/timer exhaustion; deterministic event/state traces and pixels on both scalar tiers; save corruption/version migration; full GUI rule creation to standalone executable.

**Risks:** an open-ended action catalog rapidly becomes a language. Freeze a minimal useful catalog and explicit limits. Prefer a list-form event editor first; a graph view is optional once semantics are proven.

## Phase 4 — UI, feedback and debugging

**Priority:** P1 UI completeness, P2 iteration. **Effort:** 2–4 engineer-weeks for bounded screens, not a general layout engine.

**Deliverables**

- Serialized screen document with rect/image/label/button, simple anchors/alignment, bitmap font choice, controller focus order and safe text limits.
- Variable bindings for counter/health/lives/visibility; buttons invoke phase-3 actions. Visual main menu, pause Resume/Restart/Options, game-over Retry and victory screen.
- Keep current UI renderer/navigation, dialogue runner and GameFlow screen sequencing. Use data screens as an extension of flow, not a second independent scene runtime.
- Creator-facing validation/error list linked to asset/record/spawn/field, concise progress/cancel feedback, and a saved-state indicator for play/export.
- Separate debug and player launches; expose existing pause/step/inspect/trace features clearly. Runtime edits remain explicitly temporary unless a supported apply-back transaction is implemented.

**Dependencies:** phase-3 action/variable interface; phase-2 asset/property validation. Some editor feedback improvements can ship earlier.

**Acceptance criteria:** the creator lays out and navigates all requested menus/HUD, binds a restart/save action, tests pause/step/colliders and understands a deliberately broken reference without reading engine source. PPU fonts and element budgets pass.

**Recommended tests:** controller/keyboard focus routing, modal input isolation, long labels/extreme counters, multiple bound values, UI round-trip/export pixels, layer/alpha-test limits, error-link navigation.

**Risks:** overbuilding docking/UI styling can consume the phase without unlocking game UI. Ship a small pixel-layout model first. Preserve clear constraints for small console screens.

## Phase 5 — production qualification

**Priority:** release gate, P1/P2. **Effort:** 1–3 engineer-weeks plus access to supported platforms.

**Deliverables**

- Export preflight for semantic references and target capabilities; notices and declared Linux runtime baseline; explicit unresolved Windows DLL failures.
- Reproducible end-to-end acceptance fixture beginning with New Project, authoring two original levels/rules/UI/audio/dialogue and ending with ZIP extraction/run in an empty directory.
- Linux clean-environment test, Windows restricted-PATH VM test, native mGBA text/gameplay/save tests, PSP EBOOT test when SDK available; physical GBA/PSP validation remains separately tracked.
- A creator tutorial for exactly that supported workflow, usable without a terminal after initial installation. Document target limits and failure recovery beside the relevant controls.
- A small complete no-code example as tutorial output; keep C++ examples for the programmer persona separately.

**Acceptance criteria:** mandatory gates A–E pass for the entire declared game, not just template boot. Reopen/export preserves all author intent; safe saves and broken-reference failures are proven; independent player builds have no dev editing tools; target screenshots are readable and correct.

**Recommended tests:** run serial/parallel build gates, determinism, sanitizer/release configurations, source integrity comparison, archive manifest/CRC/permissions and relocatable launch. Retain logs, authored sources, input scripts and frame references in CI.

**Risks:** “works outside the repository on this machine” does not establish a Linux baseline or Windows DLL closure. Profile simulation does not establish PSP/GBA native correctness; F16 demonstrates why.

## Design decisions that should remain small

| Area | Minimum coherent improvement | Cost/compatibility |
|---|---|---|
| Unified project model | Coordinator around existing document models, shared reference/validation index and transactional operations | Host-only; no console cost |
| Property inspector | Extend existing reflection metadata and default/override resolution | Optional metadata in ROM; no RTTI or heap required |
| Asset registry | Host source identity/reference index, compiled to current bundle names/hashes | No runtime GUID registry needed |
| Prefabs | Explicit component composition and per-field/per-spawn overrides, with preserved defaults | Reuses Level and schema trailers; bounded ECS storage |
| Rules | Fixed catalog, ROM tables, bounded mutable state and deterministic ordering | Compatible with both scalar tiers and GBA/PSP budgets if measured |
| UI | Fixed-capacity bitmap screen elements and bindings | Existing portable UI/font/navigation; no heavyweight dependency |
| Validation | Offline structural + semantic + capability analysis, plus runtime guards | Cheap player runtime; catches errors before costly target builds |

## Focused benchmark against established editors

This is a workflow benchmark against official capabilities, not a hands-on retest of competitors or a claim that every engine is intrinsically no-code. Godot's own first 2D tutorial assumes programming experience. Its signals and scene/editor workflow are relevant lessons in discoverable connection points. [Godot tutorial](https://docs.godotengine.org/en/latest/getting_started/first_2d_game/index.html), [signals](https://docs.godotengine.org/en/stable/getting_started/step_by_step/signals.html).

| Workflow | Relevant benchmark | Phosphorus action / gap classification |
|---|---|---|
| First project and onboarding | Clear project/assets/scenes → playable example path | Studio already creates a useful stock game. Add a creator tutorial, remove C++-declaration guidance from first-build empty states. **Essential** for this persona. |
| Scene/entity authoring | GameMaker exposes room properties and instance order through its room/inspector workflow. [Official room properties](https://manual.gamemaker.io/monthly/en/The_Asset_Editors/Room_Properties/Room_Properties.htm) | Keep maps/spawns; fix root/default wiring and a resolved inspector. Unity-style hierarchy is **optional**, not a prerequisite. |
| Custom behavior | GameMaker GML Visual chains actions on object events; Unreal Blueprints expose typed gameplay logic visually. [GML Visual](https://manual.gamemaker.io/monthly/en/Drag_And_Drop/Drag_And_Drop_Overview/DnD_Overview.htm), [Blueprint overview](https://dev.epicgames.com/documentation/unreal-engine/overview-of-blueprints-visual-scripting-in-unreal-engine?lang=en-US) | A small event/action catalog is **essential**; matching their full language/object systems is **outside this minimum scope**. |
| Component inspection | Unity Visual Scripting is an available package surface, not proof a bare Unity project is no-code. [Unity Visual Scripting](https://docs.unity3d.com/Packages/com.unity.visualscripting@1.9/manual/index.html) | Reuse PHX reflection and stock presets. Generic typed property/default editing is **essential**; a large graph canvas is **optional**. |
| UI authoring | Unity UI Builder visually edits UI assets. [Official UI Builder](https://docs.unity.com/en-us/engine/6000.5/manual/uitoolkits/uielements/uibuilder) | An editable pixel UI and action binding are **essential**. Unity's styling/layout breadth is unnecessary here. |
| Animation/collision/assets | The needed outcome is usable clip/collider/reference editing, not a feature-count comparison | Studio already has valuable pixel/clip/map tools. Managed import/rename and validation are **important**; skeletal/3D/AAA rendering is **outside scope**. |
| Testing/debugging | Creator sees runtime state and actionable errors | Existing devtools/budgets are a strong base. Discoverability and validation are **important**; a full source IDE/debugger is **optional** for the no-code path. |
| Export/error recovery | Godot uses export presets with missing-requirement errors; Unreal packages cooked content into standalone builds. [Godot exports](https://docs.godotengine.org/en/stable/tutorials/export/exporting_projects.html), [Unreal packaging](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project) | Preserve one-click exports, add truthful preflight, safe saves, dependency closure and target runtime tests. **Essential**. Do not require a creator to repair generated C++. |

The lesson from these editors is consistent authoring-to-runtime integration and recoverable feedback. Phosphorus can achieve that at a much smaller scale while keeping its specialized console strengths.
