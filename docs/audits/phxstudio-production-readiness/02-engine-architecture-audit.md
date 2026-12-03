# Engine architecture and public game API audit

Audit date: 2026-10-24. Checkout: `3245ab0c4e1aa51147a1a1b5d0a0537a0a3d8dba`. Local checkout is the authority for this report; repository documentation and past CI/device claims are not fresh test results. See [execution evidence](04-end-to-end-game-test.md) and [findings](05-gap-analysis.md).

The corrected acceptance model permits project C++ and prohibits required engine changes. Original source findings below remain applicable; new public-API integration evidence is explicitly identified. [Original report](evidence/original-no-code-reports/02-engine-architecture-audit.md).

## Architectural map

| Layer | Modules | Responsibility and principal seams |
|---|---|---|
| L0 | core | Types, fixed-point/scalar math, capabilities, configuration, assertions, logging, time, profiling, pixels |
| L1 | memory; platform | Bounded arena/stack/pool allocation; C ABI for boot, events, input, graphics, audio, files and saves |
| L2 | ecs; render; input; audio; resource | Sparse component stores; bounded draw submission and one backend; canonical buttons/remapping; mixer/queue; mounted baked-resource views |
| L3 | physics; anim; scene; ui | Tile/AABB integration and contacts; clips/transitions; deferred scene stack; immediate-mode bitmap UI |
| L4 | runtime | App lifecycle and fixed-step composition; Level; eight stock behaviors; GameFlow; dialogue; target entries; desktop developer tools |
| Host tools | converters; phxpack; Studio | Author documents, asset compilation, inspection, external build jobs and distribution packaging. Host STL use is outside the portable game path. |

```mermaid
flowchart TD
    Studio[Studio shell and document panels] --> Docs[Author files in project]
    Studio --> Jobs[JobRunner / project launches]
    Jobs --> Config[phxnew normalized ProjectDoc]
    Config --> Make[Generic Make project rules]
    Docs --> Bake[bake_project.py / converters / phxpack]
    Make --> Game[Project-owned Game / PHX_GAME]
    Bake --> Bundle[Per-target .phxp bundle]
    Game --> App[App + target entry]
    Bundle --> Resource[ResourceCache views]
    Resource --> Flow[Optional stock GameFlow]
    Game --> Custom[Project-owned systems / UI / game states]
    Custom --> Level[Level map + prefab + spawn overrides]
    Flow --> Level
    Level --> ECS[ECS components]
    ECS --> Behaviors[Behaviours / Physics / Animation]
    Behaviors --> Renderer[Renderer + selected backend]
    Make --> Export[export_project.py / folder + ZIP]
    Bundle --> Export
```

`tools/common/depcheck.py:17` defines the layers. The executed dependency gate reports **33 edges, acyclic, layering respected**. This verifies the includes that the checker recognizes; its regex searches `phx/<module>/...` includes and is not a proof that arbitrary relative private-header includes cannot bypass the convention. The inspected project build uses public engine include directories (`Makefile:749`). Keep that restriction.

## Project lifetime, end to end

1. **Creation:** `StudioGame::new_project_dialog` (`tools/phxstudio/main.cpp:964`) calls `create_project` (`projectdoc.h:660`). The host generates metadata, assets, flow/prefab tables, and a small C++ `Game` adapter. The generated adapter is a starting point, not the only supported game architecture. Lantern Relay replaces it entirely inside project `src/`, retaining the engine-owned entry and build rules.
2. **Authoring:** workspace factories dispatch by source format (`host.h:149`). Panels own separate headless document models and save author files. `Host` supplies dialogs, path access, status, file opening, preview audio and launch requests. There is no embedded live game World synchronized with every editor change.
3. **Serialization:** PNG, sprite definitions, Tiled JSON, phxbin table JSON, `.sfx`, `.song`, `.font`, `.dlg`. Models support local undo histories; the project settings and cross-document references do not participate in one project-wide transaction.
4. **Baking:** metadata is normalized through the same `ProjectDoc` implementation via `phxnew --project-json`. `bake_project.py` discovers declared roots, routes sources to converters and assembles a per-target bundle; `builders.h` shares compilation code. Name identity is primarily the source stem, then its FNV hash. The creator need not edit `.phxp` internals.
5. **Build:** Make compiles declared source roots and links an engine-owned target entry. The desktop build runs the executable with `PHX_DUMP_COMPONENTS` before opening a game window, generating the schema Studio reads (`Makefile:768`). Console builds embed the bundle and apply profile budgets.
6. **Load:** `ResourceCache::mount` (`engine/resource/src/cache.cpp:41`) keeps a platform file image alive; views point into it or a lazy decompression buffer. `GameFlow::start` reads the flow table, font and optional dialogue. `Level::load` (`level.cpp:80`) resolves map, retained tileset, prefab columns and spawn overrides into ECS components.
7. **Gameplay:** stock components are registered in `behaviours.cpp:11`. The stock fixed update invokes control, patrol, tile/AABB physics, contacts, animation and camera. `GameFlow` owns its own screen sequence, temporary totals, dialogue, pause and fixed HUD. A project may instead compose public Level/PhysicsWorld/AnimationSystem/UI/DialogueRunner itself; the new game does so without calling stock Behaviours::update or GameFlow.
8. **Test/debug:** Studio launches a separate game process. Desktop devtools offer entity inspection, reflected field edits, collision overlay, pause/step, slow motion and traces. Debug launches batch gdb; successful launch and a project crash backtrace were now observed. The crash incorrectly ends with a green PASS job (F19). Runtime edits are temporary; there is no demonstrated save-back to source documents.
9. **Export:** `Makefile:1492` bakes, builds a release executable/console payload, and invokes `export_project.py`. Linux is a native host export requiring installed SDL2. Windows DLL closure is attempted on a Windows host. This is not a general Linux-to-Windows project export UI.

## Runtime engineering assessment

| Area | Evidence and assessment |
|---|---|
| Module boundaries | A strong fit for small portable 2D games. Physics consumes a `TileGrid`, not resource/render internals. Scene uses opaque `EngineCtx`. Composition belongs in runtime. No reason to collapse these modules for editor convenience. |
| Allocation | Arena ownership and bounded arrays make costs predictable. Component stores initialize lazily, including from queries. **Arena exhaustion is not uniformly checked:** the retained diagnostic reaches a null component-array store after successful World creation. This matters more than the absence of a general heap. |
| ECS | Packed sparse sets, deferred despawns, bounded type count. Entity generations are eight bits; long-lived stale handles can alias after wrap. Public `add/get/has` do not themselves validate full entity generations. Treat these as documented caller invariants/risks, not newly reproduced GUI crashes. |
| Lifetime | Resource image lifetime must exceed every view, renderer upload and audio sample reference. Level unload removes its entities and sprite textures; map/tileset pairs remain cached. Recent reload stress tests exercise revisits. A new ninth retained map/tileset pair exceeds `Level::kMapCache`; preflight should report this supported-set limit. |
| Lifecycle/error handling | Startup validates config and returns explicit errors in several places. Some early `App::run` failures return after allocations/platform initialization without reverse cleanup (`app.cpp:46`). The generated adapter ignores `flow.start`'s result, and `GameFlow::enter` logs missing maps then leaves a non-level screen. A process exiting successfully is therefore insufficient proof of successful gameplay. |
| Determinism | Q16 front-end math, fixed simulation steps, stable sprite sorting and host tier gates are valuable. Byte equality is a tested scenario contract, not proof of all possible input/timing sequences. Integer counter additions and extreme authored values deserve overflow/fuzz coverage. |
| Rendering | Software golden, PPU and GU host models, GL implementation; front end shares zoom/parallax/shake intent. Alpha testing and hardware palette/sprite/BG limits are deliberate constraints, not defects. **F16 confirms a target integration failure:** the generated proportional font is skipped by PPU rectangle constraints, producing blank native title/HUD text despite green host budget reports. Editor art previews cannot substitute for a target game render. |
| Physics | AABB/tile collision, one-way tiles, hazard flags and overlap masks fit this scope. Entity contacts are triggers, not a general rigid-body solver. Stock Hazard respawns; a project can implement health/damage/contact responses directly. Lantern Relay verifies this public Hit-list path. No heavy physics dependency is needed. |
| Animation | Clip and trigger transitions are implemented and visually authorable. Custom triggers are ordinary project gameplay code; the tested PlayerSystem invokes the public animation trigger API. A transition table need not be a general gameplay state machine. |
| Audio/threading | SPSC command queue uses acquire/release and keeps game mutations off the callback's mixer state. Studio also uses a worker thread for external jobs. A preview-buffer ownership risk remains when queued StopAll and bundle destruction overlap; this was identified by source inspection, not reproduced as a race. Add a callback acknowledgement or owned sample lifetime before claiming safety. |
| Resource validation | Mount checks header/TOC bounds, CRC when requested, tier compatibility, compression. Font/dialogue accessors validate their substructures. Texture/tilemap/sound extraction is less defensive about inner payload lengths. Fuzz invalid bundles under ASan/UBSan; successful outer mount alone does not certify every asset view. No malformed-bundle exploit was reproduced in this audit. |
| Save seam | Host, GBA and PSP backends have persistence APIs. Generated GameFlow projects do not call a save/load service. The new project uses public App::platform()->save/load with its own versioned 24-byte record. Runtime checks and separate exported processes verify persistence. This is expected game programming, not an engine extension. Native console power-cycle persistence remains unverified for this project. |
| Build reproducibility | One version header and shared metadata parser are good. Sequential check passed. A fresh parallel check has fixture ordering races, and an alternate BUILD root breaks determinism's hardcoded render-output assumption. Record gate configuration and subprocess exit status. |
| Documentation | Extensive usage and architecture guidance. Some design material is stale: README lists tracker music among future work while current tools include bake-time song synthesis; older feasibility guidance describes superseded desktop/editor limits. The example's particle pool is not a general engine particle authoring system. Label design proposals versus current behavior. |

## Studio coupling and access integrity

The panel/Host seam and reuse of author-format compiler models are sound. Host tools directly include other **tool** models; that is not a forbidden engine dependency. Studio uses the engine's public renderer, UI and desktop seam. Shared compiler/preview code reduces serialization drift without putting host dependencies on GBA/PSP.

`AccessPolicy` (`projectdoc.h:83`) canonicalizes paths and distinguishes project writes from read-only engine API/docs. Ordinary workspace opening is checked at `workspace.cpp:153`; sprite-sheet and tileset loading also have explicit checks. It should be retained and expanded, not replaced.

The policy is not applied at every secondary read. Component schema loading (`ed_table.cpp:35`) directly opens `<project>/build/components.json`. `bundle_paths()` accepts explicit canonical external paths, and the Assets shell opens them without a policy check. Spawn-art resolution follows a sprite's sheet path before a Host access decision. These are source-confirmed enforcement gaps; see the diagnostic evidence and finding F08 for the scope actually reproduced. Launch commands intentionally execute project-provided shell code and are explicitly outside this file-access boundary. Do not market this as a sandbox for untrusted projects.

## Public API extensibility — newly exercised

| Project task | Supported seam / responsible public header | New evidence / limits |
|---|---|---|
| Custom game class and boot configuration | `phx/runtime/app.h:27`, `main.h:51`; `Game` hooks and `PHX_GAME` | GUI-created project, replacement Game class, normal target entries and exports; no own OS main/SDK code |
| Custom data components | `phx/ecs/reflect.h:59,114`; `PHX_COMPONENT`, `PHX_FIELD`, `PHX_FIELD_HASH` | Two types compiled once in project .cpp; scalar, i16, bool and hash metadata discovered in Studio |
| Custom systems | `phx/ecs/world.h:81`; public World iteration/add/get and ecs::System | PlayerSystem and EnemySystem tick from the project's fixed update; no global engine system-registration edit required |
| Visual component configuration | `Makefile:768,774`; `runtime/src/component_schema.cpp:50`; `ed_table.cpp:35,423` | Executable emits schema before App startup; checkboxes/typed columns saved/reopened/baked; exact values verified at runtime |
| Input/controller | `phx/input/input.h:40`; App input/input_map | Logical buttons, custom jump/movement, public remap test; arbitrary physical keyboard scancode mapping remains backend-defined, not demonstrated through a public game binding editor |
| Physics and AI | `phx/physics/physics.h:40`; `phx/runtime/level.h:77` | Custom gravity, Body velocity, ground checks, patrol state, Hit contacts, tile hazard query, spawn lookup |
| Graphics/camera/animation | `phx/render/renderer.h`; `phx/anim/anim.h`; `phx/runtime/level.h` | Public render submission, Sprite flip, Animator trigger, Level drawing; original audit separately verifies stock camera/level transitions |
| Audio/resources | `phx/runtime/audio.h`; `phx/resource/cache.h` | Mounted shared baked bundle, jump/pickup/damage sounds and music; queue activity asserted, not a listening-quality test |
| UI/game flow | `phx/ui/ui.h:61`; `phx/runtime/dialogue.h` | Project-owned main/pause/end/lose screens, buttons, HUD and DialogueVars adapter; visual UI authoring still absent |
| Progress saves | `phx/platform/platform.h` public C seam through App | Version/size/magic validation, coin mask/position/health, independent exported save then Continue |
| Packaging custom logic | Generic project rules and target entries | GUI Linux/GBA exports include custom source behavior; independent Linux self-test passes all 13 checks; native GBA fixed-font menu/HUD visible |

Inspection of [final project includes and repository integrity](evidence/revised-ide/source-integrity.txt) found no project include of engine private implementation headers. Compilation naturally links engine implementation objects; that is use of the SDK, not modification of the engine. Project source roots are automatically enumerated, so adding `.cpp` files required no engine Make/CMake edits. The project build uses Make through Studio; CMake is not a separately verified project-build path.

### Boundaries and cases needing engine/editor maintenance

**No tested ordinary Linux mechanic required an engine change.** This is scoped evidence, not proof every conceivable 2D game fits every fixed capacity.

- F01/F05/F10 are engine/tool reliability defects. Games should not have to repair them, although a developer can avoid some triggers by budgeting and materializing values explicitly.
- F16 requires a font bake/backend integration fix to support the default proportional font on native PPU. A public fixed-grid font choice works in project C++, now verified in mGBA. It is a workaround, not an engine fix or proof proportional fonts work.
- Reflection exposes POD integer/bool/scalar/hash fields, not arbitrary C++ objects, pointers, arrays or nested property widgets. The registry holds 32 reflected types (`reflect.h:66`) and silently ignores overflow; ECS has 64 component types. Eight stock reflected types consume registry capacity. Capacity and hash collision diagnostics are needed before claiming unrestricted extension; no overflow failure was induced in this test.
- Level retains eight map/tileset pairs and supports 16 sprite assets/12 clips per sprite. These are explicit bounded helper limits. Public renderer/resource APIs permit an alternate project-owned loader, but that workaround was not implemented or proven for a larger game. Prefer budgeted configurable capacities/eviction over telling authors to edit private constants.
- Arbitrary physical scancode rebinding is not the same as public canonical InputMap remapping. The former lacks a demonstrated game-facing API; expose a portable desktop capability if it is a supported requirement, rather than requiring backend edits.
- Visual UI documents, richer inspector widgets and managed importer operations require Studio/tool development today; the closed document-factory/Host surface has no documented project editor-plugin API. This is an authoring extensibility limit, not a requirement to modify engine runtime to implement the gameplay.

## Recommended architectural improvements

| Recommendation | Reuse and workflow unlocked | Runtime cost / portability / determinism |
|---|---|---|
| Project document coordination | Keep current panel models; add shared validation, save transactions, change notifications and one undoable project operation for rename/move/reference updates. Unlocks reliable iteration and asset organization. | Host-only coordination costs nothing on consoles. Avoid forcing all model state into a runtime scene graph. |
| Reusable property inspector | Extend `FieldInfo`/schema with ranges, labels, asset kinds, units, categories, defaults including hash names. Use it for prefab fields and spawn overrides. Fix default propagation first. | Optional ROM metadata can be stripped; runtime fields remain POD. No reflection heap or dynamic RTTI required. |
| Asset registry | Maintain host-side stable source identity, asset type, logical bake name and references. Bake to existing hashes and views. Refactor-safe rename and missing-reference reports become possible. | Host registry does not ship. Validate collisions offline; preserve explicit target encoding. |
| Optional event/action convenience layer | Reuse public contacts/input/dialogue/animation callbacks if repeated games justify it. Project C++ already implements conditional exits, switches, damage and timers. It is not a mandatory extensibility foundation. | Prefer typed project callbacks or fixed tables first. A graph/VM has no necessary role in current acceptance; any future runtime must bound state/order/work and avoid heap/GC/JIT. |
| Visual UI document | Bake a small rect/label/button screen definition through existing UI/font/controller navigation. Bind typed project callbacks/IDs and scalar values; custom menus/HUD already work in project C++, but this unlocks visual layout. | Fixed element count and bounded text buffers; no CSS/DOM runtime. Scales to console screen/font limits. |
| Validation pipeline | Combine author compiler checks, schema checks, flow/prefab/asset references and target budgets; run before Play and Export with file/entity links. | Expensive analysis stays offline. On-device guards still report bounded-capacity failures. |
| Preview consistency | Use the same resolved prefab defaults, overrides and animation initial clip in map preview. Exercise actual exported gameplay separately. | Host preview change; preserve the existing portable runtime contract. |

An ECS/tilemap game does not need a Unity-style object hierarchy to be useful. A discoverable spawn list, selection, prefab inspector and explicit cross-entity references are sufficient for the current world model. Parent/child transforms are optional until a demonstrated game mechanic needs them.

No invasive runtime rewrite or heavyweight editor toolkit is justified by these findings. Reliability, inspector semantics, visual UI/assets and a stronger C++ iteration loop are the smaller path. A rule language is optional.
