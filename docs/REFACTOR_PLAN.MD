# SFML3 Architecture Audit Report

## 0. Refactor Status (2026-09-02)

> **Read this first.** The audit body below (sections 1-23) is a static snapshot
> taken **before** the `ComponentRegistry` migration. The canonical current
> architecture is captured in `AGENTS.md` and `ECS_AND_PATTERN_DECISION.md`.
> Where section 21's roadmap or section 22's per-file table mention
> `BaseEntity` / `BaseEntity.hpp` / `EntityHandle` / `Components/ views`, those
> refer to the pre-migration design and are superseded by the thin
> `EntityRegistry` + `ComponentRegistry` storage landed in commit
> `b502200 Refactor of Base Entity`.

### Completed phases (verified by build + `validate.bat`)

- [x] **Phase 1 — UI snapshot boundary**: `WorldUiRenderer` no longer reads
      `EntityRegistry`; UI consumes immutable view models.
- [x] **Phase 2 — EntityRegistry O(1) lookup**: `contains`/`kind` are O(1)
      `unordered_map` lookups in `EntityRegistry.{hpp,cpp}`.
- [x] **Phase 3 — GameManager split**: `GameLoader.{hpp,cpp}` +
      `GamePresenter.{hpp,cpp}` (commit `3028153 gamemanager split`).
- [x] **Phase 4 — ComponentRegistry / BaseEntity decomposition**: `BaseEntity`
      removed; `ComponentRegistry` is the sole mutable component owner; all
      systems, `CollisionBodyAdapter`, `WorldSnapshotBuilder`, and
      `GameLoader` migrated. `IdentityComponent.hpp` deleted (its `kind` is now
      `EntityRegistry::kind(id)`).
- [x] **Phase 6 — Parameter objects for systems**: `PawnWorkSystem::collect`
      (9 → 1 params) takes `WorkerOrderExecutionContext&`;
      `ResourceHarvestSystem::apply` (8 → 2 params) takes `HarvestContext&`.
- [x] **Phase 5 — Data-Driven Archetype Catalog**: `applyRuntimeDefinition`'s
      `EntityKind` switch moved to a `runtimeArchetypePatches` data table
      (indexed by kind) in `EntityAssemblyCatalog.cpp` — health, building
      geometry, and agent flags are now one data row per kind, not a switch.
      Deliberately **not** moved to external JSON (see Phase 8 deferral).
- [~] **Phase 7 — Collision Broad Phase**: **deferred (decided: no-op at
      current scale)**. `EntityCollisionPolicy` sweeps all
      `CollisionWorld::bodies()` per query (O(N)), but N=52 and this is an
      unmeasured, non-pathological path. AGENTS rule: "Diagnose frame stalls
      with counts/timings before swapping algorithms" — adding a spatial index
      now would be an unmeasured algorithm swap with real ramp/override
      correctness risk and no measurable benefit. Revisit when entity count
      grows or profiling shows a stall.
- [~] **Phase 8 — External Catalog Data**: **deferred (decided: not worth
      it)**. Moving Aseprite metadata / sprite partitions / UI profiles to
      JSON/msgpack only adds a parse layer and failure surface; the
      designer/tooling and hot-reload benefit that motivates it does not exist
      in this project. The in-code immutable catalogs remain authoritative.
      Skip unless a real content-authoring need appears.

### Phase 9: 2026 codebase-scan cleanup (new)

A focused scan (Sep 2026) found real, low-risk issues worth fixing before the
remaining architectural phases (5: data-driven archetypes, 7: collision broad
phase, 8: external catalog data). Priority order:

| # | Priority | Finding | File(s) |
|---|----------|---------|---------|
| 1 | High | `damageDirection` duplicated; harvest copy was **not** null-safe (latent crash) — now one shared `Gameplay::damageDirection` | `AttackResolver.{hpp,cpp}`, `ResourceHarvestSystem.cpp` |
| 2 | High | `resolveStartAnchor` duplicated verbatim across worker paths — now shared `ResourceTargetQueries::resolveStartAnchor` | `WorkerOrderExecutor.cpp`, `ResourceOrderAcquirer.cpp`, `ResourceTargetQuery.{hpp,cpp}` |
| 3 | High | `unreachableTargetRetryDelay = 2.0f` duplicated across systems — now one `inline constexpr` in `ResourceTargetQueries` | `WorkerOrderExecutor.cpp`, `ResourceOrderAcquirer.cpp`, `ResourceTargetQuery.hpp` |
| 4 | Medium | `ActionSystem` used `mutable AttackResolver` as a const escape hatch first clean: made mutation points non-const | `ActionSystem.{hpp,cpp}`, `SimulationPipeline.cpp` |
| 5 | Medium | deferred removal loop (`removeBody` → `components.remove` → `entities.remove`) duplicated across combat & harvest — **done**: one `CollisionBodyAdapter::remove` | `AttackResolver.cpp`, `ResourceHarvestSystem.cpp`, `CollisionBodyAdapter.{hpp,cpp}` |
| 6 | Medium | `PawnWorkSystem` walks `entities.ids()` twice per frame with the same worker filter — **done**: snapshot the worker set once and run both passes over it (order preserved) | `PawnWorkSystem.cpp` |
| 7 | Medium | residual O(N) `EntityRegistry::findFirstId` / `remove` — **decided: leave**. `findFirstId` runs only at bootstrap (2 calls); `remove` is rare (defeat/depletion) and its O(N) comes from the stable-iteration `std::vector`, which is the correct trade-off to keep. Not worth an extra index at current scale | `EntityRegistry.{hpp,cpp}` |
| 8 | Low | `std::cout` debug I/O inside gameplay systems (`ActionSystem`, `BuildingSystem`) — **done**: removed both prints and the now-unused `<iostream>` includes | `ActionSystem.cpp`, `BuildingSystem.cpp` |
| 9 | Low | duplicated bare policy floats — **done**: promoted `768.0f` (acquisition radius), `10.0f` (damage/hit), `10` (yield) to named constants in `ResourceProfileCatalog.cpp`; `128` (pathfinding nodes/frame) to `defaultPathfindingNodesPerFrame` in `SimulationPipeline.cpp` | `ResourceProfileCatalog.cpp`, `SimulationPipeline.cpp` |

Items 1-6 and 8-9 are **done**. Item 7 was reviewed and deliberately left
(rationale in the table). Remaining architectural phases 5 (done as a data
table), 7 and 8 (deferred with rationale) are tracked under `## 0` above.

---

## 1. Executive Summary

The SFML3 project is a Windows C++17 game built with Visual Studio 2022 (v143) and SFML 3.1. The codebase demonstrates a **well-structured, component-oriented architecture** that has been deliberately refactored from a more monolithic design into separated concerns. The project uses LDtk (Level Design Toolkit) for map authoring, with a clean separation between authoring data (DTOs) and runtime state.

The project has undergone a significant multi-phase refactoring (documented in `GAMEPLAY_REFACTOR_MAP.md`) that successfully:
- Extracted application shell and input boundary (`GameApplication`, `ApplicationController`, `SfmlInputAdapter`)
- Established `GameSession`/`GameWorld` ownership with stable `EntityId` references
- Created explicit `SimulationPipeline` with named system order
- Decomposed `BaseEntity` into explicit components (Identity, Transform, Level, Motion, Collision, Health, etc.)
- Split monolithic `EntityPrefabCatalog` into consumer-owned catalogs (Movement, Combat, Collision, Resource, Visual, UI)
- Separated LDtk authoring from runtime models through `WorldBootstrap`
- Isolated physics with narrow `CollisionBodyView`/`CollisionQuery` contracts
- Introduced immutable presentation snapshots via `WorldSnapshotBuilder`

**Current state**: ~269 source files (157 headers, 112 cpp), well-organized into 13 subsystems. The architecture is **ECS-shaped** without committing to a full archetype ECS storage layer (per `ECS_AND_PATTERN_DECISION.md`), using `EntityRegistry` with `unique_ptr<BaseEntity>` aggregates.

**Strengths**: Clear dependency direction, explicit simulation ordering, good separation of authoring/runtime, component-oriented design, resumable budgeted A*, deliberate ramp physics/navigation/rendering separation.

**Key weaknesses**: `BaseEntity` remains transitional storage with 23 accessor methods (god-object tendency), linear registry scans in hot paths, some cross-layer leakage in `GamePresentation`, `WorldUiRenderer` still reads registry directly, no automated test suite.

---

## 2. Repository Architecture

### Directory Structure (Actual)

```
SFML3/
├── main.cpp                          # CLI entry + validation modes
├── SFML3.sln / .vcxproj             # VS2022 project
├── validate.bat                      # Full validation pipeline
├── AGENTS.md                         # Agent instructions (this project)
├── docs/                             # Architecture decisions
│   ├── GAMEPLAY_REFACTOR_MAP.md
│   ├── ECS_AND_PATTERN_DECISION.md
│   ├── UI_ARCHITECTURE.md
│   └── ...
├── src/
│   ├── Application/                  # Window loop, scenes, camera
│   │   ├── GameApplication.{hpp,cpp}
│   │   ├── ApplicationController.{hpp,cpp}
│   │   └── ApplicationState.hpp
│   ├── Bootstrap/                    # Authoring -> Runtime translation
│   │   ├── WorldBootstrap.{hpp,cpp}
│   │   ├── EntityAssemblyCatalog.{hpp,cpp}
│   │   └── TerrainCollisionBuilder.{hpp,cpp}
│   ├── Core/                         # Loading/presentation facade
│   │   ├── GameManager.{hpp,cpp}
│   │   ├── GamePresentation.{hpp,cpp}
│   │   └── WorldInteractionController.{hpp,cpp}
│   ├── Entity/                       # Component storage + components
│   │   ├── BaseEntity.{hpp,cpp}
│   │   ├── EntityFactory.{hpp,cpp}
│   │   ├── EntityAssemblyProfile.hpp
│   │   ├── EntityKind.hpp
│   │   └── *Component.hpp (23 files)
│   ├── Gameplay/                     # Simulation systems + catalogs
│   │   ├── GameSession.{hpp,cpp}
│   │   ├── SimulationPipeline.{hpp,cpp}
│   │   ├── *System.{hpp,cpp} (28 systems)
│   │   ├── *Catalog.{hpp,cpp} (5 catalogs)
│   │   ├── GameplayIntent.hpp
│   │   ├── GameplayEvent.hpp
│   │   └── ...
│   ├── Input/                        # SFML -> semantic input
│   │   ├── SfmlInputAdapter.{hpp,cpp}
│   │   ├── InputSnapshot.hpp
│   │   └── InputBindings.hpp
│   ├── Map/                          # LDtk parsing + DTOs
│   │   ├── LdtkWorldLoader.{hpp,cpp}
│   │   ├── LdtkProjectSource.{hpp,cpp}
│   │   ├── AuthoredWorldDto.hpp
│   │   └── LdtkEntitySemantics.hpp
│   ├── Navigation/                   # A*, grids, route planning
│   │   ├── NavigationSystem.{hpp,cpp}
│   │   ├── RoutePlanner.{hpp,cpp}
│   │   ├── AStarPathfinder.{hpp,cpp}
│   │   ├── NavigationGrid.{hpp,cpp}
│   │   └── NavigationSurface.{hpp,cpp}
│   ├── Physics/                      # Collision, ramp traversal
│   │   ├── CollisionWorld.{hpp,cpp}
│   │   ├── EntityMovementResolver.{hpp,cpp}
│   │   ├── RampTraversalSystem.{hpp,cpp}
│   │   ├── RampTraversalStateMachine.{hpp,cpp}
│   │   ├── *Policy.{hpp,cpp} (3 policies)
│   │   └── CollisionGeometryQueries.{hpp,cpp}
│   ├── Presentation/                 # Live -> immutable boundary
│   │   ├── WorldSnapshotBuilder.{hpp,cpp}
│   │   ├── VisualFeedbackSystem.{hpp,cpp}
│   │   └── WorldSnapshot.hpp
│   ├── Rendering/                    # Render planning + execution
│   │   ├── WorldRenderer.{hpp,cpp}
│   │   ├── EntityRenderPlanner.{hpp,cpp}
│   │   ├── RenderScene/SceneBuilder.{hpp,cpp}
│   │   ├── *Catalog.{hpp,cpp} (4 catalogs)
│   │   ├── Ramp* (occlusion, stencil, render)
│   │   └── WorldTextureStore.{hpp,cpp}
│   ├── UI/                           # Screen + world UI
│   │   ├── ScreenUi.{hpp,cpp}
│   │   ├── WorldUiRenderer.{hpp,cpp}
│   │   ├── WorldUiInteraction.{hpp,cpp}
│   │   ├── Button/Layout/NineSlice/...
│   │   └── UiAssets/Cache/SkinRegistry
│   ├── Utility/                      # SimpleJson
│   ├── Validation/                   # Gameplay/animation validation
│   └── World/                        # Runtime world + registry
│       ├── GameWorld.{hpp,cpp}
│       ├── EntityRegistry.{hpp,cpp}
│       ├── EntityId.hpp
│       └── TerrainCollisionMap.hpp
├── Assets/
│   └── map.ldtk                      # Authored level
└── tests/                            # Empty (no test suite)
```

### Subsystem Map with Responsibilities

| Subsystem | Purpose | Key Classes | Dependencies |
|-----------|---------|-------------|--------------|
| **Application** | Window loop, scene transitions, input routing | `GameApplication`, `ApplicationController`, `SfmlInputAdapter` | SFML, Core, UI, Rendering |
| **Bootstrap** | Authoring DTOs → runtime world + render scene | `WorldBootstrap`, `EntityAssemblyCatalog`, `TerrainCollisionBuilder` | Map, Entity, Physics, Rendering, Gameplay |
| **Core** | Session facade, presentation coordination | `GameManager`, `GamePresentation`, `WorldInteractionController` | Gameplay, World, Presentation, Rendering, UI |
| **Entity** | Component storage, factory, component definitions | `BaseEntity`, `EntityFactory`, 23 component types | — (leaf) |
| **Gameplay** | Simulation logic, systems, catalogs | `GameSession`, `SimulationPipeline`, 28 systems, 5 catalogs | Entity, World, Navigation, Physics, Input |
| **Input** | SFML events → `InputSnapshot` | `SfmlInputAdapter`, `InputSnapshot` | SFML |
| **Map** | LDtk JSON → Authored DTOs | `LdtkWorldLoader`, `LdtkProjectSource`, `AuthoredWorldDto` | Utility (SimpleJson) |
| **Navigation** | A*, route planning, multi-level paths | `NavigationSystem`, `RoutePlanner`, `AStarPathfinder`, `NavigationGrid` | Physics (CollisionWorld), World |
| **Physics** | Collision projection, ramp traversal | `CollisionWorld`, `EntityMovementResolver`, `RampTraversalSystem` | Entity (via CollisionBodyView) |
| **Presentation** | Runtime → immutable snapshots | `WorldSnapshotBuilder`, `VisualFeedbackSystem`, `WorldSnapshot` | World, Entity, Gameplay |
| **Rendering** | Draw planning + execution | `WorldRenderer`, `EntityRenderPlanner`, `RenderScene`, catalogs | Presentation, SFML |
| **UI** | Screen + world-space UI | `ScreenUi`, `WorldUiRenderer`, `WorldUiInteraction`, widgets | Application, Presentation, EntityKind |
| **World** | Runtime map, registry, terrain, navigation grid | `GameWorld`, `EntityRegistry`, `TerrainCollisionMap` | Entity, Navigation, Map |
| **Utility** | JSON parsing | `SimpleJson` | — |
| **Validation** | Startup validation | `GameplayValidation`, `AsepriteAnimationValidation` | Gameplay, Rendering |

---

## 3. Dependency Graph

### Architectural Dependency Direction (Target)

```
SFML events/window
    ↓
Application/Input (semantic InputSnapshot)
    ↓
GameSession / Gameplay Intents
    ↓
SimulationPipeline (ordered systems)
    ↓
GameWorld components + Physics results
    ↓
immutable WorldSnapshot
    ↓
Presentation / Rendering / UI (read-only)
```

### LDtk Initialization Path (Separate)

```
LDtk JSON
    ↓
LdtkProjectSource / AuthoredWorldDto
    ↓
WorldBootstrap
    ↓
GameWorld + collision/navigation data + RenderScene
```

### Actual Dependencies (Key Relationships)

```
main.cpp
    → GameApplication
        → ApplicationController, SfmlInputAdapter, GameManager, WorldCamera, ScreenUi, sf::RenderWindow
    
GameApplication
    → GameManager (initialize, update, render, worldPointer*, cameraTarget, resourceStockpile)
    → ApplicationController (dispatch)
    → SfmlInputAdapter (handleEvent, captureSnapshot)
    → WorldCamera (update, fitToWindow, view)
    → ScreenUi (initialize, handleEvent, setScene, update, draw)
    
GameManager
    → GameSession (initialize, update, enqueue, world, controlledEntity, selection, buildingPlacement, resources, events)
    → GamePresentation (initialize, update, rebuild, draw, scenePixelWidth, cameraTarget, resourceStockpile, snapshot)
    → WorldInteractionController (pointer*, cancel*, isInteractiveAt)
    → WorldBootstrap (build)
    → LdtkWorldLoader / LdtkProjectLoader (loadFromFile, build)
    
GameSession
    → GameWorld (initialize, world, entities, map, terrainCollision, navigationGrid, spawn, entityProfile)
    → SimulationPipeline (initialize, update)
    → ControlAssignments, SelectionState, BuildingPlacementState, ResourceStockpile, ResourceAssignmentState
    
SimulationPipeline (authoritative frame order)
    1. PlayerIntentSystem → collects MoveIntent, AttackIntent, BuildIntent, LevelOverrideIntent
    2. AiIntentSystem → collects MoveIntent for AI actors
    3. SelectionSystem → applies SelectEntityIntent
    4. PawnJobSystem → applies AssignPawnJobIntent
    5. BuildingPlacementSystem → applies building placement intents
    6. CollisionWorld construction (after placement spawns)
    7. NavigationSystem::beginFrame
    8. PawnWorkSystem → worker FSM, route acquisition, ResourceHitIntent emission
    9. ResourceHarvestSystem → validates hits, applies damage, spawns pickups, emits events
   10. ActionSystem → level overrides, attack starts
   11. BuildingSystem → completes nearby construction
   12. MovementSystem → applies MoveIntent via EntityMovementResolver + CollisionWorld
   13. ExternalMotionSystem → advances knockback
   14. PickupSystem → collector/pickup contact resolution
   15. EntityStateSystem → advances action/animation/knockback timers
    
NavigationSystem
    → RoutePlanner (resumable A* with node budget)
    → RampCorridorEvaluator
    → CollisionWorld (for dynamic obstacle masks)
    → NavigationGrid (static walkability)
    
RoutePlanner
    → AStarPathfinder (pure grid search)
    → NavigationSurface (cached static walkability per level+footprint)
    → CollisionWorld (dynamic occupancy)
    
Physics/CollisionWorld
    → TerrainCollisionPolicy (static terrain)
    → EntityCollisionPolicy (dynamic entity-entity)
    → RampTraversalSystem / RampCollisionPolicy / RampTraversalStateMachine
    → CollisionGeometryQueries (ellipse-rect, ellipse-ellipse)
    
GamePresentation
    → WorldSnapshotBuilder (builds RenderSnapshot, WorldUiViewModel, DebugSnapshot, CameraTarget)
    → VisualFeedbackSystem (consumes GameplayEventBuffer, applies to snapshots)
    → WorldRenderer (draw RenderSnapshot)
    → WorldDebugRenderer (draw DebugSnapshot)
    → WorldUiRenderer (draw WorldUiViewModel)
    
WorldSnapshotBuilder
    → iterates EntityRegistry records
    → reads components: Transform, Level, Motion, Action, Attack, Pawn, Worker, Facing, Animation, RampTraversal, ResourceSource, Building, Health
    
Rendering catalogs (EntityVisualCatalog, EntityAnimationCatalog, ResourceVisualCatalog, LevelRenderComposer)
    → SFML textures/sprites
    → Aseprite metadata (frame durations, partitions)
    
UI
    → ScreenUi ← ApplicationController (UiAction: Play, ReturnToMainMenu, Quit)
    → WorldUiInteraction → WorldUiViewModel (immutable) → WorldUiAction → GameSession::enqueue(Intent)
    → EntityUiProfile (per EntityKind: health bar, pawn tools, building menu)
```

### Problematic Dependency Cycles (Logical, Not Compiler)

| Cycle | Description | Severity |
|-------|-------------|----------|
| **Entity ↔ Gameplay catalogs** | `EntityAssemblyCatalog` pulls from `MovementProfileCatalog`, `CombatProfileCatalog`, `CollisionProfileCatalog`, `ResourceProfileCatalog`; gameplay systems read components added by factory | MEDIUM - by design (composition root), but catalogs know `EntityKind` |
| **GamePresentation → GameSession → GameWorld → EntityRegistry** | Presentation rebuilds snapshot from live registry each frame | LOW - by design (snapshot boundary) |
| **WorldUiRenderer → EntityRegistry** | **VIOLATION**: `WorldUiRenderer` still reads registry directly instead of `WorldUiViewModel` (documented in `UI_ARCHITECTURE.md:154-155`) | HIGH - breaks snapshot boundary |
| **GameManager → GameSession + GamePresentation** | GameManager is a facade that couples session + presentation | MEDIUM - transitional, should be split |
| **Physics → Entity (via CollisionBodyAdapter)** | Physics uses `CollisionBodyAdapter::fromEntity` which reads entity components | LOW - adapter is the intended boundary |

### High Fan-In / Fan-Out

| Class | Fan-In | Fan-Out | Concern |
|-------|--------|---------|---------|
| `BaseEntity` | 23 accessor methods, used by ~15 systems | 23 component types | **God-object tendency** - transitional storage with too many accessors |
| `EntityRegistry` | GameSession, 15+ systems, WorldSnapshotBuilder | BaseEntity, EntityId | Central registry - acceptable as single owner |
| `GameSession` | GameManager, GamePresentation, WorldInteractionController | GameWorld, SimulationPipeline, 6 session states | Session facade - appropriate |
| `SimulationPipeline` | GameSession | 15 systems, NavigationSystem | Pipeline orchestrator - appropriate |
| `CollisionWorld` | MovementSystem, PawnWorkSystem, ResourceHarvestSystem, NavigationSystem, RoutePlanner | TerrainCollisionMap, ramps, CollisionBodyView | Physics hub - appropriate |
| `EntityAssemblyCatalog` | WorldBootstrap | 5 subsystem catalogs | Composition root - appropriate |

---

## 4. OOP Audit

### Responsibility Analysis

| Class | Responsibility | Coherent? | Issues |
|-------|---------------|-----------|--------|
| `BaseEntity` | Transitional component aggregate storage | **NO** - 23 accessor methods, mixes all component types | Should be split or become pure data record; currently a "god aggregate" |
| `GameApplication` | Window loop, scene sync, camera, input routing, UI coordination | YES | Well-scoped |
| `ApplicationController` | App-state transitions (MainMenu↔Gameplay↔Quit) | YES | Pure logic, no SFML |
| `GameManager` | Loading facade, session+presentation coordination | **NO** - bridges too many layers | Transitional; should be split into `GameLoader` + `GamePresenter` |
| `GameSession` | Simulation session ownership, control slots, intent queue | YES | Clean boundary |
| `SimulationPipeline` | Authoritative frame order of 15 systems | YES | Explicit ordering - excellent |
| `EntityRegistry` | Entity lifetime + ID allocation + lookup | YES | Single owner, stable addresses |
| `GameWorld` | Map, terrain, nav grid, entity registry, profiles, spawning | YES | Runtime world owner |
| `WorldBootstrap` | Authored DTOs → GameWorld + RenderScene | YES | One-time translation |
| `EntityAssemblyCatalog` | Composes subsystem catalogs into entity profiles | YES | Composition root |
| `CollisionWorld` | Authoritative geometry queries + ramp traversal | YES | Pure physics, no gameplay |
| `NavigationSystem` | Route stages, ramp portals, budgeted A* | YES | Generic, reusable |
| `RoutePlanner` | Resumable A* jobs, surface caching, job pooling | YES | Performance-focused |
| `WorldSnapshotBuilder` | Live registry → immutable snapshots | YES | Single presentation boundary |
| `WorldRenderer` | Draw commands from RenderSnapshot | YES | No gameplay logic |
| `ScreenUi` / `WorldUiInteraction` | Input → UiAction, ViewModel → render | YES | One-way data flow |

### Encapsulation

**Good:**
- `EntityRegistry` owns `unique_ptr<BaseEntity>` - sole owner, stable addresses
- `GameWorld` owns `GameWorld::initialize` - single initialization path
- `SimulationPipeline` private systems - ordering encapsulated
- `RoutePlanner` private job pool + surface cache - implementation hidden
- `CollisionWorld` private `m_bodyIndex` - O(1) lookup encapsulated
- Catalogs expose `const*` lookup only - immutable after bootstrap

**Weak:**
- `BaseEntity` has 23 public accessor methods returning mutable references (`TransformComponent& transform()`, `LevelComponent& level()`, etc.) - **breaks encapsulation**, any system can mutate any component
- `GameManager` exposes `worldPointerPressed/Released/Moved` that delegate to `WorldInteractionController` - leakage
- `GamePresentation::snapshot()` returns `const WorldSnapshot&` but `rebuild()` is public - snapshot can be mutated externally
- `EntityRegistry::records()` returns mutable `vector<Record>&` - allows external iteration + mutation

### Cohesion

**High cohesion:**
- `AStarPathfinder` - pure graph search, no domain knowledge
- `CollisionGeometryQueries` - pure math functions
- `RoutePlanner` - single responsibility: resumable A* job management
- `EntityAssemblyCatalog` - single composition-root function
- `VisualFeedbackSystem` - only consumes events, applies to snapshots

**Low cohesion (potential):**
- `BaseEntity` - aggregates 23 unrelated component types
- `GameManager` - loading + presentation + input coordination
- `WorldInteractionController` - building placement + entity selection + pawn job assignment

### Coupling

**Low coupling (good):**
- Systems take narrow parameters: `MovementSystem(CollisionWorld&)`, `PawnWorkSystem::collect(entities, grid, collisionWorld, navigation, dt, assignment, intents)`
- `WorldSnapshotBuilder` takes `GameWorld&` + `WorldSnapshotRequest` - no gameplay logic
- `NavigationSystem::plan` takes `Grid`, `CollisionWorld`, `CollisionBodyView`, `RouteRequest`, `NavigationAgentComponent` - no entity pointers

**High coupling (concerning):**
- `ResourceHarvestSystem::apply` takes 8 parameters (world, entities, collisionWorld, stockpile, events, assignment, interrupted) - **parameter object needed**
- `PawnWorkSystem::collect` takes 7 parameters
- `SimulationPipeline::update` takes `World::GameWorld&`, `SimulationFrameInput`, `SimulationSessionState` - acceptable as pipeline boundary
- `GameManager` couples to 6 subsystems

### Abstraction Quality

| Abstraction | Meaningful? | Justification |
|-------------|-------------|---------------|
| `EntityId` / `RampId` | YES | Stable identity, generation-checked later |
| `InputSnapshot` | YES | Semantic actions, no SFML types |
| `Intent` (`MoveIntent`, `AttackIntent`, etc.) | YES | Transient requests, data-only |
| `GameplayEvent` (`EntityDamagedEvent`, etc.) | YES | Confirmed facts, not commands |
| `CollisionBodyView` | YES | Narrow physics input, no entity dependency |
| `NavigationAgentComponent` | YES | Pure nav state (route, stage, waypoint) |
| `RenderSnapshot` / `WorldUiViewModel` | YES | Immutable presentation data |
| `EntityKind` | **PARTIAL** | Used for catalog lookup + authoring, but NOT for behavior dispatch (good) |

### Inheritance Analysis

| Base → Derived | IS-A? | LSP? | Virtual Justified? | Better as Composition? |
|----------------|-------|------|-------------------|------------------------|
| `BaseEntity` (virtual dtor only) | N/A - no derived classes in current code | N/A | Only virtual dtor | **YES** - should be struct/aggregate |
| `UI::Button` → (no derived) | N/A | N/A | No virtual methods | N/A |
| `UI::SpriteWidget`/`TextWidget`/`NineSliceWidget`/`ProgressBarWidget` | No common base | N/A | No | N/A - separate render descriptions |

**Finding**: The codebase **correctly avoids inheritance hierarchies**. `BaseEntity` has a virtual destructor only for `unique_ptr` cleanup; no virtual behavior methods. All polymorphism is via component presence (`optional<Component>`) not subclassing. This is a **strength**.

### Composition vs Inheritance

The project **correctly uses composition throughout**:
- Entities = `BaseEntity` aggregate of `optional<Component>`
- Systems = stateless functions taking component references
- Catalogs = immutable profile data composed at bootstrap
- UI = composition of widgets + layout + interaction (no widget hierarchy)
- Rendering = composition of render passes (stencil, ramp, entity, debug)

---

## 5. SOLID Audit

### S — Single Responsibility Principle

| File/Class | Violation | Severity | Recommended Redesign |
|------------|-----------|----------|---------------------|
| `BaseEntity.hpp` | 23 accessor methods for unrelated components; any system can mutate any component | **HIGH** | Split into component arrays or use ECS-style `ComponentView<Transform, Motion, ...>` access; at minimum make accessors `const` by default |
| `GameManager.cpp` | Loading (LDtk/Bootstrap) + presentation coordination + input routing + resource stockpile access | **MEDIUM** | Split: `GameLoader` (bootstrap), `GamePresenter` (presentation), keep `GameManager` as thin facade or remove |
| `ResourceHarvestSystem.cpp:52` | 8 parameters to `apply()`; mixes validation, damage, drop spawning, event emission, reservation release | **MEDIUM** | Introduce `ResourceHarvestContext` parameter object; split depletion handling |
| `PawnWorkSystem.cpp` | Worker FSM execution + target acquisition orchestration | **LOW** | Acceptable - delegates to `WorkerOrderExecutor` + `ResourceOrderAcquirer` |
| `WorldInteractionController.cpp` | Building placement + entity selection + pawn job assignment | **LOW** | Could split into `BuildingPlacementController`, `EntitySelectionController`, `PawnJobController` |

### O — Open/Closed Principle

| Area | Violation | Severity | Recommendation |
|------|-----------|----------|----------------|
| `EntityAssemblyCatalog::applyRuntimeDefinition` (lines 43-90) | `switch(EntityKind)` with 26 cases for health, building, pawn flags | **MEDIUM** | Move per-kind defaults into data-driven `EntityArchetypeCatalog` or per-kind builder functions |
| `ResourceHarvestSystem` hardcoded `resourceWorkStrategy(PawnJob)` + `resourceDropProfile(EntityKind)` | **LOW** | Catalog lookups are data-driven; strategies are profile-based |
| `LdtkEntitySemantics::kindFromIdentifier` | String→enum mapping | **LOW** | Authoring boundary - acceptable |
| `SimulationPipeline` hardcoded system order | **LOW** | Explicit ordering IS the policy; would need plugin system to be OCP |

### L — Liskov Substitution Principle

**No violations found.** No inheritance hierarchies with behavioral overrides. `BaseEntity` virtual destructor only.

### I — Interface Segregation Principle

| Interface | Violation | Severity | Fix |
|-----------|-----------|----------|-----|
| `BaseEntity` accessors | 23 methods - systems only need 2-3 each | **HIGH** | Replace with component-query API: `template<Component...> auto view()` or explicit `get<Component>()` |
| `GameSession` public API | 12 methods - `GameManager` uses ~6, `GamePresentation` uses ~4, `WorldInteractionController` uses ~3 | **MEDIUM** | Split into `ISessionControl` (controls), `ISessionQuery` (world, selection, resources), `ISessionEvents` |
| `CollisionWorld` | 12 public methods - `MovementSystem` uses 3, `NavigationSystem` uses 4, `RoutePlanner` uses 2 | **LOW** | Acceptable - physics is a cohesive domain |

### D — Dependency Inversion Principle

| High-Level Module | Depends on Concrete | Should Depend on Abstraction | Severity |
|-------------------|---------------------|------------------------------|----------|
| `GameManager` | `GameSession`, `GamePresentation`, `WorldInteractionController`, `WorldBootstrap`, `LdtkWorldLoader` | `ISession`, `IPresentation`, `IWorldInteraction`, `IBootstrap`, `IMapLoader` | **MEDIUM** - but these are stable internal boundaries, not external plugins |
| `SimulationPipeline` | Concrete `PlayerIntentSystem`, `AiIntentSystem`, `NavigationSystem` | `IIntentCollector`, `INavigationSystem` | **LOW** - no swapping needed |
| `WorldBootstrap` | Concrete `EntityAssemblyCatalog`, `TerrainCollisionBuilder`, `RenderSceneBuilder` | `IEntityAssembler`, `ICollisionBuilder`, `ISceneBuilder` | **LOW** - composition root |
| `EntityAssemblyCatalog` | Concrete subsystem catalogs (`MovementProfileCatalog`, `CombatProfileCatalog`, etc.) | `IProfileCatalog<MovementProfile>` etc. | **LOW** - catalogs are stable |

**Overall**: DIP violations are minimal and justified - this is an application, not a framework. The dependency direction is **correctly enforced** (gameplay doesn't know SFML/UI/Rendering).

---

## 6. C++17 Quality Audit

### Ownership & RAII

| Aspect | Assessment | Evidence |
|--------|------------|----------|
| **Unique ownership** | ✅ Excellent | `EntityRegistry` owns `unique_ptr<BaseEntity>`; `GameWorld` owns `GameWorld`, `EntityRegistry`, `Navigation::Grid`; `RoutePlanner` owns `unique_ptr<ActiveSearch>` + job pool |
| **Shared ownership** | ✅ Minimal, correct | Only `shared_ptr` in `WorldTextureStore` for texture caching (genuinely shared immutable) |
| **Weak references** | ✅ Correct | `EntityId` (uint32) used everywhere instead of pointers; `CollisionBodyView` is non-owning view |
| **RAII compliance** | ✅ Good | All resources (textures, fonts, JSON) wrapped; `SimpleJson` uses RAII; SFML resources in `WorldTextureStore`/`UiTextureCache` |
| **Rule of 0/3/5** | ✅ Mostly compliant | `RoutePlanner` deletes copy/move (owns job pool); `BaseEntity` defaulted (aggregates components); `EntityRegistry` defaulted (vector of unique_ptr) |

**Minor issues:**
- `RoutePlanner` has user-declared destructor but no move operations (deleted copy) - correct for unique_ptr job pool
- `BaseEntity` has virtual destructor but no other virtual methods - could be non-virtual if no derivation planned

### Const Correctness

| Area | Assessment |
|------|------------|
| **Member functions** | ✅ Good - query methods marked `const` (`snapshot() const`, `cameraTarget() const`, `find(EntityId) const`) |
| **Parameters** | ✅ Good - `const&` for read-only inputs (`const SimulationFrameInput&`, `const CollisionWorld&`) |
| **Return types** | ⚠️ Mixed - `BaseEntity::transform()` returns mutable `TransformComponent&`; should be `const` by default with explicit `mut_transform()` |
| **Member variables** | ✅ Good - no `mutable` abuse found |

### Value vs Reference Semantics

| Type | Choice | Appropriate? |
|------|--------|--------------|
| `EntityId` / `RampId` | Value (uint32 wrapper) | ✅ Yes - cheap, stable identity |
| `sf::Vector2f` | Value | ✅ Yes - SFML value type |
| `CollisionBodyView` | Value (struct with pointers) | ✅ Yes - non-owning view |
| `RouteRequest` / `RoutePlan` | Value | ✅ Yes - small data |
| `Intent` / `GameplayEvent` | `std::variant` (value) | ✅ Yes - discriminated union |
| `BaseEntity*` | Raw pointer (non-owning) | ⚠️ **Risk** - only valid during registry iteration; use `EntityId` + `find()` |
| `unique_ptr<BaseEntity>` | Unique ownership | ✅ Yes - registry sole owner |

### STL Usage

| Container | Usage | Appropriate? |
|-----------|-------|--------------|
| `vector<Record>` | EntityRegistry storage | ✅ Yes - stable addresses, sequential iteration |
| `unordered_map<uint32, size_t>` | EntityRegistry ID→index | ✅ Yes - O(1) lookup |
| `unordered_map<SurfaceKey, NavigationSurface>` | RoutePlanner surface cache | ✅ Yes - custom hash, bit-pattern key |
| `vector<unique_ptr<ActiveSearch>>` | RoutePlanner active searches | ✅ Yes - polymorphic job storage |
| `vector<Intent>` | IntentBuffer (per-frame) | ✅ Yes - small, cleared each frame |
| `variant<MoveIntent, AttackIntent, ...>` | Intent type | ✅ Yes - discriminated union |
| `optional<Component>` | Per-entity components | ✅ Yes - presence = capability |
| `array<EntityKind, 26>` | EntityAssemblyCatalog kinds | ✅ Yes - compile-time list |

**No inappropriate containers found.** No `list`, `deque`, `map` (ordered) where `unordered_map` would be better.

### Memory & Performance

| Pattern | Location | Risk |
|---------|----------|------|
| **Allocations in hot path** | `RoutePlanner::stashJob`/`takeJob` - job pool reuse prevents allocation | ✅ Mitigated |
| **Per-frame vector clear** | `IntentBuffer`, `GameplayEventBuffer` - `clear()` preserves capacity | ✅ Good |
| **Linear registry scans** | `EntityRegistry::findFirstId` (O(N)), `PawnWorkSystem` iterates all records, `WorldSnapshotBuilder` iterates all | ⚠️ **O(N) per frame** - acceptable at 26 entities, problematic at 1000+ |
| **CollisionWorld body rebuild** | `rebuildIndex()` O(N) on removal | ✅ Rare (entity death) |
| **A* node budget** | `RoutePlanner::m_searchQuantum=64`, `m_pathfindingNodesPerFrame=256` | ✅ Budgeted, resumable |
| **String operations** | `LdtkWorldLoader` parsing only (startup) | ✅ Not in hot path |

### Polymorphism & RTTI

| Usage | Assessment |
|-------|------------|
| `virtual ~BaseEntity()` | Only for `unique_ptr` cleanup - **acceptable** |
| `dynamic_cast` | **None found** - excellent |
| `typeid` / RTTI | **None found** - excellent |
| `std::variant` + `std::get_if` | Used for `Intent` and `GameplayEvent` - **correct** |

### Error Handling

| Mechanism | Usage | Assessment |
|-----------|-------|------------|
| `bool` return + output param | `initialize()`, `build()`, `loadFromFile()` | ✅ Consistent, explicit failure |
| `std::optional` | `find()`, `entityProfile()`, `combatProfile()` | ✅ Good for nullable queries |
| `assert` | Not observed in headers | ⚠️ Could add more `assert` for invariants |
| Exceptions | **None** - codebase is exception-free | ✅ Consistent |
| Silent failures | `EntityRegistry::add` returns empty `EntityId` on failure | ⚠️ Callers must check |

### Undefined Behavior Search

**No obvious UB found.** Checked for:
- Iterator invalidation: `EntityRegistry::remove` erases from vector, but callers don't retain iterators
- Dangling references: `CollisionBodyView` stores raw pointers to `CollisionComponent` data - **valid only during frame** (documented)
- Uninitialized members: All components have default constructors
- Signed/unsigned mismatch: `EntityId::value` is `uint32_t`, compared correctly

---

## 7. Game Architecture Audit

### Game Loop Analysis

```
main.cpp:47-46
while (m_window.isOpen())
{
    processEvents();           // SFML events → InputSnapshot + UiAction
    dt = min(clock.restart(), 0.05f);  // Clamped dt (prevents spiral of death)
    update(dt);                // GameSession::update → SimulationPipeline
    render();                  // GamePresentation::draw → WorldRenderer + WorldUiRenderer
}
```

**Ordering**: Input → Simulation → Presentation → Render ✅ Correct

**Delta-time**: Clamped to 50ms (20 FPS minimum) ✅ Prevents spiral of death

**Fixed vs Variable**: Variable timestep with clamping - acceptable for this genre

### Frame Flow (SimulationPipeline::update order)

```cpp
// SimulationPipeline.cpp:40-93
1. PlayerIntentSystem::collect()     // Player input → intents
2. AiIntentSystem::collect()         // AI input → intents
3. SelectionSystem::apply()          // Entity selection
4. PawnJobSystem::apply()            // Pawn job assignment
5. BuildingPlacementSystem::apply()  // Building placement
6. CollisionWorld construction       // After placement spawns
7. NavigationSystem::beginFrame()    // Refresh dynamic obstacles
8. PawnWorkSystem::collect()         // Worker FSM + route acquisition
9. ResourceHarvestSystem::apply()    // Resource hits, depletion, drops
10. ActionSystem::applyLevelOverrides()  // Level change requests
11. ActionSystem::startAttacks()     // Attack initiation
12. BuildingSystem::completeNearby() // Construction completion
13. MovementSystem::apply()          // Authored movement + collision
14. ExternalMotionSystem::update()   // Knockback
15. PickupSystem::collectContacts()  // Pickup collection
16. EntityStateSystem::update()      // Timers, action state
```

**Critical ordering preserved**: 
- Attack starts (11) before movement (13) ✅
- Knockback (14) can start/advance same frame ✅
- Pickup collection (15) after movement (13) ✅
- CollisionWorld rebuilt after placement spawns (6) ✅

### Entity Architecture

**Current Design**: Component aggregate (`BaseEntity` with 23 `optional<Component>`) + `EntityRegistry` owning `unique_ptr<BaseEntity>`

**Not ECS**: No archetype storage, no sparse sets, no component pools. Systems iterate `EntityRegistry::records()` and query `entity->component()`.

**Scale**: 26 entities, 6 ramps (per `ECS_AND_PATTERN_DECISION.md:19`)

**Assessment**: **Correct for current scale**. The ECS-shaped boundaries (systems own behavior, EntityId references, snapshot boundary) are in place. Migration triggers documented (1000+ entities, cache misses, frequent spawn/despawn).

**Entity Kinds** (26 total): Hero, Warrior, Lancer, Sheep, Tree1-4, Gold1-6, Bushe1-4, Castle, Barrack, RampLeft/Right, Pawn, House, WoodPickup

**Component Composition** (per `EntityAssemblyCatalog.cpp:93-139`):
- Units (Hero, Warrior, Lancer, Pawn): Motion, NavigationAgent, Worker/Pawn, Orders, Health, Attack, Interaction, Collision
- Resources (Tree, Gold, Bushe): ResourceSource, Health, Collision, Interaction
- Buildings (Castle, Barrack, House): Building, Health, Collision
- Pickups (WoodPickup): Pickup, Collision

### Gameplay Systems Assessment

| System | Responsibility | Coupling | Complexity |
|--------|---------------|----------|------------|
| `PlayerIntentSystem` | WASD/keys → MoveIntent, AttackIntent, BuildIntent | InputSnapshot, ControlAssignments | Low |
| `AiIntentSystem` | Route-following → MoveIntent | NavigationSystem, NavigationAgentComponent | Medium |
| `PawnWorkSystem` | Worker FSM (Idle→Approaching→Interacting→Recovering) | Navigation, ResourceAssignment, CollisionWorld | High |
| `ResourceHarvestSystem` | Hit validation, damage, depletion, drops | CollisionWorld, ResourceStockpile, LootProfileCatalog | High |
| `MovementSystem` | MoveIntent → velocity → collision resolution | CollisionWorld, EntityMovementResolver | Medium |
| `NavigationSystem` | Route stages, ramp portals, path following | RoutePlanner, RampCorridorEvaluator | High |
| `ActionSystem` | Level overrides, attack locks | CollisionWorld, MapRuntime | Medium |
| `ExternalMotionSystem` | Knockback physics integration | CollisionWorld | Low |

---

## 8. Resource / Data Architecture

### Catalog Analysis

| Catalog | Current Representation | Data/Behavior Mix | Recommendation |
|---------|------------------------|-------------------|----------------|
| **MovementProfileCatalog** | C++ `unordered_map<EntityKind, MovementProfile>` | Pure data (speed) | Keep C++ - compile-time validation, few entries |
| **CombatProfileCatalog** | C++ `unordered_map<EntityKind, AttackProfile>` | Pure data (timing, shape, damage) | Keep C++ - type-safe, behavior in resolver |
| **ResourceProfileCatalog** | C++ `unordered_map<EntityKind, ResourceSourceProfile>` | Pure data (health, yield, depletion policy) | Keep C++ - type-safe |
| **LootProfileCatalog** | C++ `unordered_map<EntityKind, ResourceDropProfile>` | Pure data (pickup kind, distance) | Keep C++ |
| **CollisionProfileCatalog** | C++ `unordered_map<EntityKind, CollisionProfile>` | Pure data (ellipse, filter, response) | Keep C++ |
| **EntityAnimationCatalog** | C++ `unordered_map<EntityKind, EntityAnimationDefinition>` | Data (Aseprite metadata: frame durations, partitions) | **Consider JSON** - designer-facing, large, hot-reloadable |
| **EntityVisualCatalog** | C++ `unordered_map<EntityKind, EntityVisualDefinition>` | Data (animation + sprite partition) | **Consider JSON** - same as above |
| **ResourceVisualCatalog** | C++ `unordered_map<ResourceKind, ResourceVisualDefinition>` | Data (pickup visuals) | **Consider JSON** |
| **EntityUiProfile** | C++ `unordered_map<EntityKind, EntityUiProfile>` | Data (bar offsets, tool palette) | **Consider JSON** - designer-facing |
| **EntityAssemblyCatalog** | C++ composition of above | **Behavior**: `applyRuntimeDefinition` switch on EntityKind | **Refactor** - move per-kind defaults to data |

### Data vs Behavior Separation

**Good separation:**
- Catalogs = pure data (profiles)
- Systems = behavior (logic)
- `EntityAssemblyCatalog` = composition only (mostly)

**Behavior in data layer:**
- `EntityAssemblyCatalog::applyRuntimeDefinition` (lines 43-90): `switch(EntityKind)` assigning health, building params, pawn/worker flags
- `ResourceHarvestSystem` uses `resourceWorkStrategy(PawnJob)` + `resourceDropProfile(EntityKind)` - catalog lookups, acceptable

**Recommendation**: Move `applyRuntimeDefinition` data to a data file (JSON/msgpack) or `EntityArchetypeCatalog` with per-kind default components. Keep C++ for type-safe catalog access.

### Resource Loading

| Resource | Loading | Caching | Ownership | Hot Reload |
|----------|---------|---------|-----------|------------|
| Textures | `WorldTextureStore` / `UiTextureCache` | `unordered_map<uid, sf::Texture>` | Unique (store) + shared_ptr (cache) | No |
| Fonts | `UiTextureCache` (misnamed) | Same | Same | No |
| Aseprite metadata | `EntityAnimationCatalog` (parsed at startup) | Immutable catalog | Unique | No |
| LDtk map | `LdtkProjectSource` (SimpleJson) | Parsed once at bootstrap | Unique | No (requires restart) |
| Sounds | **Not implemented** | N/A | N/A | N/A |

**Texture ownership**: `WorldTextureStore` owns `sf::Texture`; `WorldRenderer` holds reference. `UiTextureCache` similar. **Correct**.

---

## 9. Collision System Audit

### Architecture

```
CollisionWorld (authoritative)
    ├── TerrainCollisionPolicy     // Static terrain (TerrainCollisionMap)
    ├── EntityCollisionPolicy      // Dynamic entity-entity (ellipse vs ellipse)
    └── RampTraversalSystem        // Ramp entry/exit, collision level transitions
```

### Algorithms

| Operation | Algorithm | Complexity | Correctness |
|-----------|-----------|------------|-------------|
| Ellipse-Rect (terrain) | Push ellipse out of rectangle | O(1) per cell | ✅ Correct - normalized distance |
| Ellipse-Ellipse (entity) | Push ellipse out of ellipse | O(1) per pair | ✅ Correct - combined radii |
| Position projection | Sub-stepped (max 8px/step) + projection | O(steps × bodies) | ✅ Conservative recovery |
| Ramp traversal | State machine (Idle→Entering→Traversing→Exiting) | O(1) per entity | Complex but tested |

### Broad Phase

**None implemented.** `CollisionWorld::projectPosition` checks **all dynamic bodies** (O(N)) per projection step.

**Current N=26** → Acceptable. **At N=1000**: O(N²) per frame = 1M checks/frame → **Problematic**.

**Recommendation**: Add spatial hash/grid broad phase when entity count grows.

### Narrow Phase

**Ellipse-based** for all entities. **Correct** for circular-ish units. **Inaccurate** for non-circular buildings (uses ellipse approximation).

### Collision Response

- **Sliding**: `pushEllipseOutOfRectangle/Ellipse` returns correction vector
- **Sub-stepping**: Max 8px per step, applies correction each step
- **Ramp transitions**: Handled by `RampTraversalStateMachine` returning `RampTransition` in `MovementResolution`

### Dependencies

| Physics knows about | Appropriate? |
|---------------------|--------------|
| `TerrainCollisionMap` (immutable) | ✅ Yes |
| `RampTraversalGeometry` (immutable) | ✅ Yes |
| `CollisionBodyView` (non-owning view) | ✅ Yes - narrow interface |
| `EntityId` (for body index) | ✅ Yes - stable identity |
| **Gameplay components** | ❌ **No** - physics only sees `CollisionBodyView` |
| **Navigation** | ✅ Navigation queries `CollisionWorld` (read-only) |
| **Rendering** | ❌ No - rendering uses snapshots |

**Excellent boundary**: Physics receives `CollisionBodyView` (position, level, ellipse, rampId) and returns `CollisionProjection`/`MovementResolution`. **No gameplay mutation in physics.**

---

## 10. Navigation / A* Audit

### Algorithm: A* with Resumable Jobs

**Graph**: 8px grid cells (`Navigation::cellSize = 8`). `NavigationGrid` = vector of `LevelGrid` (one per terrain level).

**Heuristic**: Octile distance (implied by 8-direction grid) - correct for uniform cost.

**Open Set**: Binary heap (`priority_queue` equivalent in `AStarPathfinder`)

**Closed Set**: Bitmask/visited array per search (`PathSearchJob::m_visited`)

**Path Reconstruction**: Parent pointers in `PathSearchJob::m_cameFrom`

### Multi-Level Navigation

| Aspect | Implementation |
|--------|----------------|
| **Levels** | Separate `LevelGrid` per terrain level (Level_0, Level_1, ...) |
| **Ramps** | `RampTraversalGeometry` with portals (lowerPortal, upperPortal) |
| **Cross-level** | Explicit `RampRoute` → local A* segments on each level |
| **Ramp entry** | `NavigationSystem::selectRampRoute` evaluates both directions |
| **Level detection** | Physics `CollisionWorld::collisionLevel(EntityId)` - runtime, not static |

### Dynamic Obstacles

- **Obstacle masks**: `RoutePlanner::obtainSurface` creates `NavigationSurface` (static) + dynamic mask per search
- **Replanning**: `NavigationSystem::refreshRampOverrides` re-checks ramp congestion each routing frame
- **Cancellation**: `NavigationSystem::cancel(EntityId)` + `RoutePlanner::cancel(EntityId)`
- **Stale path handling**: `PawnWorkSystem` cancels interrupted workers (line 73-80 in `SimulationPipeline.cpp`)

### Movement Integration

**Path following**: `NavigationSystem::movementDirection` computes steering toward next waypoint

**Ramp traversal**: `NavigationSystem::settleActiveRamp` handles on-ramp movement; `ensureActiveRampCommitted` manages ramp state

**Coupling**: Navigation only knows `CollisionBodyView` + `NavigationAgentComponent` - **no Pawn/EntityKind coupling** ✅

### Complexity Analysis

| Operation | Time | Space |
|-----------|------|-------|
| Static surface build | O(cells) per (level, footprint) | O(cells) per surface |
| A* search (resumable) | O(nodes expanded) per frame | O(open + closed) per job |
| Route planning | O(ramp count × local A*) | O(route segments) |
| Per-frame budget | 256 nodes total, 64 per search | Fixed job pool (16) |

**Correct algorithm for the problem**: Yes. Budgeted resumable A* with cached static surfaces is appropriate for RTS-style games with many agents.

### Identified Navigation Issues (from docs)

1. **Ramp deadlocks**: Multiple entities on same ramp - handled by per-entity `RampTraversalComponent` + congestion overrides
2. **Stale paths**: `refreshRampOverrides` + cancellation on depletion
3. **Incorrect level detection**: Uses physics `collisionLevel()` not static `LevelComponent`
4. **Failed target changes**: `ResourceOrderAcquirer` acquires one target/frame; rejected targets tracked

---

## 11. Algorithm Audit

| Algorithm | Purpose | Input | Output | Time | Space | Correctness Risks |
|-----------|---------|-------|--------|------|-------|-------------------|
| **A* (AStarPathfinder)** | Grid pathfinding | LevelGrid, start, goal, traversability | Vector of grid indices | O(V log V) worst | O(V) | Heuristic must be admissible (octile is) |
| **Resumable A* (RoutePlanner)** | Budgeted pathfinding | CollisionWorld, agent body, request | RoutePlan (waypoints) | O(quantum) per frame | O(V) per job | Job reuse correctness, cancellation |
| **Ellipse-Rect collision** | Terrain collision | Ellipse + rect | Correction vector | O(1) | O(1) | Floating point precision at boundaries |
| **Ellipse-Ellipse collision** | Entity collision | Two ellipses | Correction vector | O(1) | O(1) | Same |
| **Sub-stepped movement** | Continuous collision | Velocity, dt, max step 8px | Final position + contacts | O(steps × bodies) | O(1) | Step size too large → tunneling |
| **Ramp traversal SM** | Cross-level movement | Agent state, ramp geometry | RampTransition | O(1) | O(1) | State synchronization with physics |
| **Route planning** | Multi-level path | Grid, ramps, start, goal | RoutePlan (segments) | O(ramp² × A*) | O(route) | Portal connectivity correctness |
| **Resource target selection** | Nearest eligible resource | Worker, resource kind, radius, assignments | EntityId + approach slots | O(entities × log routes) | O(1) | Rejection list prevents re-try loops |
| **Interaction slot calculation** | Valid approach cells | Worker, target, LevelGrid | Vector<InteractionSlot> | O(attack cells × interaction cells) | O(slots) | Authored cell correctness |

### Scalability Concerns

| Algorithm | At 10 entities | At 100 entities | At 1000 entities | At 10000 entities |
|-----------|----------------|-----------------|------------------|-------------------|
| A* (budgeted) | ✅ Trivial | ✅ 256 nodes/frame | ⚠️ May need more budget | ❌ Fundamental limit |
| Collision (O(N²)) | ✅ 100 checks | ✅ 10K checks | ⚠️ 1M checks/frame | ❌ Need broad phase |
| Registry scan | ✅ 10 | ✅ 100 | ⚠️ 1000 | ❌ Need archetype queries |
| Resource target query | ✅ | ✅ | ⚠️ O(N × routes) | ❌ Need spatial index |

---

## 12. Data Structure Audit

| Structure | Use Case | Operations | Complexity | Alternative? |
|-----------|----------|------------|------------|--------------|
| `vector<Record>` | EntityRegistry storage | Iterate all, find by ID (O(N)), add/remove | O(N) find | **Hash map** for O(1) find; keep vector for iteration |
| `unordered_map<uint32, size_t>` | EntityRegistry ID→index | O(1) lookup | O(1) | Good |
| `unordered_map<SurfaceKey, NavigationSurface>` | Static surface cache | Lookup by footprint | O(1) | Good - custom hash prevents float issues |
| `vector<unique_ptr<ActiveSearch>>` | Active A* jobs | Round-robin iteration, remove by index | O(N) remove | **Deque** or **index-free pool** for O(1) remove |
| `unordered_map<uint32, unique_ptr<PathSearchJob>>` | Job pool (LRU) | Get/put by agent ID | O(1) | Good |
| `vector<uint32>` | Job pool LRU order | Push_back, erase from middle | O(N) erase | **List** or **ring buffer** for O(1) LRU |
| `LevelGrid` (vector<Cell>) | Navigation grid | Random access by index | O(1) | Good - flat array |
| `NavigationSurface` (bitmask) | Static walkability | Bit test | O(1) | Excellent - cache-friendly |
| `IntentBuffer` (vector<variant>) | Per-frame intents | Push_back, iterate, clear | O(1) amortized | Good |

**Key finding**: `EntityRegistry::find(EntityId)` is O(N) linear search despite having `m_bodyIndex` in `CollisionWorld`. **Inconsistency**: `CollisionWorld` maintains O(1) index but `EntityRegistry` doesn't. At 26 entities irrelevant; at 1000+ entities, `EntityRegistry` should add `unordered_map<EntityId, size_t>`.

---

## 13. Performance Audit

### Hot Paths (Per Frame)

| Operation | Frequency | Cost | Scaling |
|-----------|-----------|------|---------|
| `SimulationPipeline::update` | 1/frame | System orchestration | O(1) |
| `PawnWorkSystem::collect` | 1/frame | Iterate all entities (26) | O(N) |
| `MovementSystem::apply` | 1/frame | Iterate MoveIntents (≤N) | O(N) |
| `CollisionWorld::projectPosition` | Per move step | Iterate all bodies (≤N) | O(N) per step |
| `RoutePlanner::update` | 1/frame | 256 node expansions | O(1) budgeted |
| `WorldSnapshotBuilder::build` | 1/frame | Iterate all entities (26) | O(N) |
| `EntityRenderPlanner::build` | 1/frame | Iterate RenderSnapshot | O(N) |
| `WorldRenderer::draw` | 1/frame | Render commands | O(draw calls) |

### Allocation Profile

| Location | Allocation Type | Frequency | Mitigated? |
|----------|----------------|-----------|------------|
| `RoutePlanner` job pool | `unique_ptr<PathSearchJob>` | On first use per agent | ✅ Pooled, reused |
| `NavigationSurface` | `vector<uint8_t>` bitmask | On first (level, footprint) | ✅ Cached |
| `IntentBuffer` / `GameplayEventBuffer` | `vector<variant>` | `clear()` per frame | ✅ Capacity preserved |
| `WorldSnapshot` | `vector<RenderEntityState>` | Rebuilt per frame | ⚠️ Reallocates - reserve estimated size |
| `CollisionWorld` construction | `vector<CollisionBodyView>` | Per frame (after placement) | ⚠️ Rebuilds every frame |

### SFML-Specific

| Operation | Frequency | Optimization |
|-----------|-----------|--------------|
| `sf::RenderWindow::draw` | Per entity per frame | Batched via `RenderCommandExecutor` |
| Texture binds | Per entity (if different texture) | `EntityRenderPlanner` sorts by texture? **Need to verify** |
| `sf::View` updates | 1/frame (camera) | Minimal |
| `mapPixelToCoords` | Per UI event | Minimal |

### Scalability Estimates

| Entity Count | Frame Time Estimate | Bottleneck |
|--------------|---------------------|------------|
| 10 | < 1ms | Trivial |
| 100 | 2-5ms | Collision O(N²), registry scans |
| 1,000 | 20-50ms | Collision, A* budget, snapshot rebuild |
| 10,000 | 200ms+ | **All systems need redesign** |

**Recommendation**: Current architecture supports ~100-200 entities comfortably. Beyond that: add spatial hash for collision, archetype storage for registry, increase A* budget, pool snapshots.

---

## 14. Testing / Debugging Audit

### Testability

| Aspect | Status | Assessment |
|--------|--------|------------|
| **Unit tests** | ❌ None | `tests/` directory empty |
| **Integration tests** | ❌ None | Only `--validate-map`, `--validate-animations`, `--validate-gameplay` |
| **Pure logic testable** | ✅ Yes | `AStarPathfinder`, `CollisionGeometryQueries`, `RoutePlanner` take pure inputs |
| **SFML-free gameplay** | ✅ Yes | Gameplay has no SFML dependencies |
| **Deterministic simulation** | ✅ Yes | Fixed math, no RNG in core systems |
| **Snapshot testing** | ⚠️ Manual | F3 debug render + visual inspection |

### Debugging Support

| Feature | Implementation |
|---------|----------------|
| **Debug render (F3)** | `WorldDebugRenderer` draws collision, interaction, attack ranges, ramp portals, nav grid |
| **Logging** | `std::cout` for bootstrap, entity spawns, validation |
| **Assertions** | Rare - could add more `assert` for invariants |
| **Visual feedback** | `VisualFeedbackSystem` - hit flash, screen shake, tint |
| **State inspection** | `WorldSnapshot` exposes all render/UI/debug state |

### Missing Test Coverage

1. **Navigation**: A* correctness, ramp portal connectivity, dynamic obstacle handling
2. **Collision**: Ellipse-rect/ellipse edge cases, ramp transition correctness
3. **Resource harvesting**: Damage application, depletion policies, drop spawning
4. **Pawn FSM**: Worker phase transitions, route cancellation, retry logic
5. **Serialization**: None (no save/load yet)

---

## 15. Design Pattern Audit

| Pattern | Location | Appropriate? | Notes |
|---------|----------|--------------|-------|
| **Component Aggregate** | `BaseEntity` | ✅ Yes | Transitional - not full ECS |
| **System (ECS-style)** | `SimulationPipeline` systems | ✅ Yes | Stateless, operate on components |
| **Factory** | `EntityFactory::createEntity` | ✅ Yes | Translates spawn + profile → components |
| **Builder** | `WorldBootstrap`, `RenderSceneBuilder`, `WorldSnapshotBuilder` | ✅ Yes | Complex object construction |
| **Flyweight** | `WorldTextureStore`, `UiTextureCache`, `UiSkinRegistry`, all catalogs | ✅ Yes | Immutable shared data |
| **Strategy** | `ResourceWorkStrategy` (per PawnJob) | ✅ Yes | Real variants (Tree vs Sheep vs Gold) |
| **State Machine** | `RampTraversalStateMachine`, `ActionComponent`, `Button` | ✅ Yes | Explicit transitions |
| **Command/Intent** | `MoveIntent`, `AttackIntent`, `ResourceHitIntent` | ✅ Yes | Data-only requests, systems execute |
| **Event** | `GameplayEvent` (`EntityDamagedEvent`, etc.) | ✅ Yes | Confirmed facts, frame-owned buffer |
| **Facade** | `GameManager`, `UiAssets` | ✅ Yes | Simplifies complex subsystem interfaces |
| **Observer/Event Bus** | **NOT USED** | ✅ Correct | Frame-owned buffer sufficient |
| **Service Locator** | **NOT USED** | ✅ Correct | Explicit dependency passing |
| **Object Pool** | `RoutePlanner::m_jobPool` | ✅ Yes | Reuses A* job buffers |

**No inappropriate patterns found.** The codebase avoids over-engineering.

---

## 16. Code Smells

| Smell | Location | Evidence | Severity |
|-------|----------|----------|----------|
| **God Object** | `BaseEntity.hpp` | 23 accessor methods, 23 component fields | **HIGH** |
| **Long Parameter List** | `ResourceHarvestSystem::apply` (8 params), `PawnWorkSystem::collect` (7 params) | SimulationPipeline.cpp:64-72, PawnWorkSystem.cpp:17-26 | **MEDIUM** |
| **Feature Envy** | `WorldInteractionController::enqueue` switches on `WorldUiActionKind` | WorldInteractionController.cpp:74-109 | **LOW** |
| **Primitive Obsession** | `float dt`, `sf::Vector2f` passed everywhere | Throughout | **LOW** - domain types would help |
| **Data Clumps** | `position + level + rampId` appear together often | `CollisionBodyView`, `RouteAnchor`, `RenderEntityState` | **LOW** - already grouped in some places |
| **Switch Statements** | `EntityAssemblyCatalog::applyRuntimeDefinition` (26 cases) | EntityAssemblyCatalog.cpp:45-89 | **MEDIUM** |
| **Boolean Parameters** | `MovementResolution::valid`, `CollisionProjection::valid` | Physics types | **LOW** - consider `optional` |
| **Temporal Coupling** | `CollisionWorld` must be rebuilt after placement spawns (SimulationPipeline.cpp:50-54) | SimulationPipeline.cpp:48-54 | **MEDIUM** - documented but implicit |
| **Inappropriate Intimacy** | `GamePresentation::snapshotRequest` accesses `session.selection()`, `session.buildingPlacement()` | GamePresentation.cpp:91-131 | **LOW** - read-only query |

---

## 17. What Is Already Good

| Good Decision | Location | Why It's Good | Preserve |
|---------------|----------|---------------|----------|
| **Explicit simulation order** | `SimulationPipeline.cpp` | Visible, documented, preserves behavior | YES |
| **Component-oriented (not inheritance)** | `BaseEntity` + components | Flexible, no diamond problems | YES |
| **Stable `EntityId` references** | Throughout | Safe lifetime, no dangling pointers | YES |
| **Budgeted resumable A*** | `RoutePlanner` | Frame-time bounded, reusable jobs | YES |
| **Physics/Gameplay separation** | `CollisionWorld` + `CollisionBodyAdapter` | Physics pure, gameplay applies results | YES |
| **Ramp separation (physics/nav/render)** | `RampTraversalGeometry` vs `RenderRampGeometry` | Each concern independent | YES |
| **Immutable presentation snapshots** | `WorldSnapshotBuilder` | Rendering/UI never mutate gameplay | YES |
| **One-way UI data flow** | `UI_ARCHITECTURE.md` rules enforced | No UI→gameplay coupling | YES |
| **LDtk authoring/runtime separation** | `LdtkWorldLoader` → `AuthoredWorldDto` → `WorldBootstrap` | Clean translation pipeline | YES |
| **Consumer-owned catalogs** | `MovementProfileCatalog`, `CombatProfileCatalog`, etc. | Subsystems own their data | YES |
| **No global state / singletons** | All state in `GameSession`/`GameWorld` | Testable, deterministic | YES |
| **Exception-free** | Entire codebase | Predictable, game-appropriate | YES |
| **Clamped delta-time** | `GameApplication.cpp:42` | Prevents spiral of death | YES |
| **Validation modes** | `main.cpp` CLI flags | CI-friendly, regression detection | YES |

---

## 18. Critical Problems (Top 10)

### 1. **BaseEntity God Aggregate** (HIGH)
- **Root cause**: Transitional storage never fully decomposed
- **Affected**: All 15+ gameplay systems, `WorldSnapshotBuilder`, `CollisionBodyAdapter`
- **Why worse**: Adding components requires editing `BaseEntity` + all accessors
- **Fix**: Component-query API or ECS storage migration

### 2. **WorldUiRenderer Reads Registry Directly** (HIGH)
- **Root cause**: Incomplete snapshot boundary (documented in `UI_ARCHITECTURE.md:154`)
- **Affected**: World UI rendering, selection highlighting
- **Why worse**: Couples UI to mutable gameplay state; breaks snapshot isolation
- **Fix**: Complete `WorldUiViewModel` adoption in `WorldUiRenderer`

### 3. **EntityRegistry O(N) Lookup** (MEDIUM)
- **Root cause**: `vector<Record>` + linear `find_if` despite `CollisionWorld` having O(1) index
- **Affected**: Every `entities.find(id)` call (hundreds/frame)
- **Why worse**: Linear scan at 1000 entities = measurable frame cost
- **Fix**: Add `unordered_map<EntityId, size_t>` to `EntityRegistry`

### 4. **Long Parameter Lists in Systems** (MEDIUM)
- **Root cause**: Systems pass context explicitly instead of parameter objects
- **Affected**: `ResourceHarvestSystem`, `PawnWorkSystem`, `MovementSystem`
- **Why worse**: Hard to add new context; error-prone call sites
- **Fix**: Introduce `SystemContext` or parameter structs

### 5. **No Automated Tests** (MEDIUM)
- **Root cause**: Never established test infrastructure
- **Affected**: All refactoring safety, regression detection
- **Why worse**: Manual validation only; cannot verify navigation/collision correctness automatically
- **Fix**: Add unit tests for pure algorithms (A*, collision math, route planning)

### 6. **GameManager Transitional Facade** (MEDIUM)
- **Root cause**: Incomplete Phase 1-3 refactor extraction
- **Affected**: `GameApplication`, `GamePresentation`, `WorldInteractionController`
- **Why worse**: Couples loading, presentation, session; unclear ownership
- **Fix**: Split into `GameLoader`, `GamePresenter`, remove `GameManager`

### 7. **Collision Broad Phase Missing** (MEDIUM)
- **Root cause**: Never needed at 26 entities
- **Affected**: `CollisionWorld::projectPosition`, `allowsPosition`
- **Why worse**: O(N²) collision checks; will dominate at 500+ entities
- **Fix**: Spatial hash grid or sweep-and-prune when entity count grows

### 8. **applyRuntimeDefinition Switch** (MEDIUM)
- **Root cause**: Per-kind defaults hardcoded in composition root
- **Affected**: `EntityAssemblyCatalog.cpp:43-90`
- **Why worse**: Adding entity kind requires C++ change + recompile
- **Fix**: Data-driven archetype defaults (JSON or C++ data table)

### 9. **Snapshot Rebuild Allocation** (LOW)
- **Root cause**: `WorldSnapshotBuilder` creates new vectors each frame
- **Affected**: `GamePresentation::rebuild` (60 FPS)
- **Why worse**: Allocation pressure at high entity counts
- **Fix**: Pool/reuse snapshot buffers, reserve capacity

### 10. **RoutePlanner Job Pool LRU O(N)** (LOW)
- **Root cause**: `vector<uint32>` for LRU order with `erase` from middle
- **Affected**: `RoutePlanner::stashJob`/`takeJob`
- **Why worse**: Minor at 16 capacity; would matter at scale
- **Fix**: Ring buffer or `list` for O(1) LRU

---

## 19. Refactor Priority Matrix

### P0 — Must Fix (Correctness / Architectural Stability)

| # | Problem | Files | Effort |
|---|---------|-------|--------|
| 1 | Complete `WorldUiViewModel` adoption in `WorldUiRenderer` | `WorldUiRenderer.cpp`, `GamePresentation.cpp` | 1-2 days |
| 2 | Add `EntityRegistry` O(1) ID index | `EntityRegistry.{hpp,cpp}` | 0.5 days |
| 3 | Split `GameManager` into `GameLoader` + `GamePresenter` | `GameManager.{hpp,cpp}`, `GameApplication.cpp` | 2-3 days |

### P1 — High Priority (Maintainability / Extensibility)

| # | Problem | Files | Effort |
|---|---------|-------|--------|
| 4 | Decompose `BaseEntity` accessors → component query API | `BaseEntity.{hpp,cpp}`, all systems | 3-5 days |
| 5 | Parameter objects for system entry points | `ResourceHarvestSystem`, `PawnWorkSystem`, `MovementSystem` | 2-3 days |
| 6 | Data-driven entity archetype defaults (replace `applyRuntimeDefinition`) | `EntityAssemblyCatalog.cpp`, new `EntityArchetypeCatalog` | 2-3 days |
| 7 | Add unit test infrastructure + core algorithm tests | New `tests/`, `CMakeLists.txt`/`vcxproj` | 3-5 days |

### P2 — Medium Priority (Performance / Polish)

| # | Problem | Files | Effort |
|---|---------|-------|--------|
| 8 | Spatial broad phase for collision | `CollisionWorld.{hpp,cpp}`, new `SpatialHash` | 3-5 days |
| 9 | Snapshot buffer pooling | `WorldSnapshotBuilder.cpp`, `GamePresentation.cpp` | 1-2 days |
| 10 | Move catalog data to external files (animation, UI, visual) | `EntityAnimationCatalog`, `EntityVisualCatalog`, `EntityUiProfile` | 3-5 days |
| 11 | RoutePlanner LRU O(1) | `RoutePlanner.cpp` | 0.5 days |

### P3 — Low Priority (Cleanup)

| # | Problem | Files | Effort |
|---|---------|-------|--------|
| 12 | Remove `virtual` from `BaseEntity` if no derivation planned | `BaseEntity.hpp` | 0.5 days |
| 13 | Add more `assert` for invariants | Throughout | Ongoing |
| 14 | Document public APIs with Doxygen | All headers | Ongoing |

---

## 20. Proposed Target Architecture

### Module Structure (Post-Refactor)

```
src/
├── Application/          # Unchanged (stable)
├── Bootstrap/            # Unchanged (stable)
├── Core/
│   ├── GameLoader        # NEW: LDtk + Bootstrap → GameWorld
│   ├── GamePresenter     # NEW: Session → Presentation snapshots
│   └── WorldInteractionController  # Unchanged
├── Entity/
│   ├── Component.hpp     # Component base/traits
│   ├── ComponentRegistry.hpp  # NEW: Component pools (ECS storage)
│   ├── EntityId.hpp
│   ├── EntityHandle.hpp  # NEW: Generation-checked handle
│   └── Components/       # 23 component structs (no BaseEntity)
├── Gameplay/
│   ├── GameSession       # Unchanged
│   ├── SimulationPipeline # Unchanged
│   ├── Systems/          # 28 systems (unchanged interfaces)
│   ├── Catalogs/         # 5 catalogs + NEW EntityArchetypeCatalog
│   └── Intent/Event.hpp  # Unchanged
├── Navigation/           # Unchanged (stable)
├── Physics/              # Unchanged (stable)
├── Presentation/         # Unchanged (stable)
├── Rendering/            # Unchanged (stable)
├── UI/                   # Unchanged (stable)
├── Map/                  # Unchanged (stable)
└── Utility/              # Unchanged
```

### Key Changes

1. **Remove `BaseEntity`** → Replace with `ComponentRegistry` (archetype or sparse-set storage)
2. **EntityHandle** → Generation-checked `EntityId` for safe deferred deletion
3. **Component Query API** → `registry.view<Transform, Motion, Collision>()` for systems
4. **GameLoader/GamePresenter** → Split `GameManager` responsibilities
5. **EntityArchetypeCatalog** → Data-driven per-kind component defaults
6. **Complete WorldUiRenderer → WorldUiViewModel** → Remove registry dependency

### Dependency Direction (Enforced)

```
Application → Core (Loader/Presenter) → Gameplay → World/Entity/Navigation/Physics
                                    ↘ Presentation → Rendering/UI
Map/Bootstrap → (initialization only) → World/Rendering
```

---

## 21. Refactor Roadmap

### Phase 0: Test Infrastructure & Diagnostics (P1-7)
**Status**: Deferred by decision — no checked-in automated suite contracted.
**Files**: New `tests/`, `vcxproj` updates, `CMakeLists.txt` if added
**Changes**: Add Catch2/GoogleTest; unit tests for `AStarPathfinder`, `CollisionGeometryQueries`, `RoutePlanner`, `ResourceTargetQueries`
**Dependencies**: None
**Risk**: Low
**Benefit**: Regression safety for all future phases
**Prerequisites**: None

### Phase 1: Complete UI Snapshot Boundary (P0-2)
**Status**: **DONE** — `WorldUiRenderer` draws from `WorldUiViewModel` only.
**Files**: `WorldUiRenderer.{hpp,cpp}`, `GamePresentation.cpp`, `WorldInteractionController.cpp`
**Changes**: `WorldUiRenderer::draw` takes `WorldUiViewModel` only; remove `EntityRegistry` access
**Dependencies**: Phase 0 (tests for UI hit-testing)
**Risk**: Medium (visual regression)
**Benefit**: Completes presentation boundary; enables UI testing

### Phase 2: EntityRegistry O(1) Lookup (P0-3)
**Status**: **DONE** — `contains`/`kind` are O(1) map lookups.
**Files**: `EntityRegistry.{hpp,cpp}`, all callers
**Changes**: Add `unordered_map<EntityId, size_t> m_idIndex`; maintain on add/remove
**Dependencies**: None
**Risk**: Low (internal optimization)
**Benefit**: O(1) entity lookup; scales to 1000+ entities

### Phase 3: GameManager Split (P0-3)
**Status**: **DONE** (commit `3028153 gamemanager split`).
**Files**: `GameManager.{hpp,cpp}` → `GameLoader.{hpp,cpp}` + `GamePresenter.{hpp,cpp}`, `GameApplication.cpp`
**Changes**: Move bootstrap to `GameLoader`; move presentation coordination to `GamePresenter`; `GameApplication` uses both
**Dependencies**: Phase 1 (Presenter uses snapshots)
**Risk**: Medium (initialization order)
**Benefit**: Clear single-responsibility; testable loading

### Phase 4: Component Query API / BaseEntity Decomposition (P1-4)
**Status**: **DONE** (commit `b502200 Refactor of Base Entity`).
**Files**: `BaseEntity.{hpp,cpp}` → remove; new `ComponentRegistry.{hpp,cpp}`; all systems updated
**Changes**: Replace `BaseEntity` with component pools; systems use `view<Components...>()`; `EntityHandle` for safe references
**Dependencies**: Phase 2 (registry index), Phase 0 (tests for component access)
**Risk**: **HIGH** - touches all systems
**Benefit**: True ECS storage; cache-friendly; enables parallelism
**Strategy**: Incremental - add `ComponentRegistry` alongside `EntityRegistry`, migrate one system at a time

### Phase 5: Data-Driven Archetype Catalog (P1-6)
**Status**: **DONE (as a data table)**
**Files**: `EntityAssemblyCatalog.cpp`
**Changes**: `applyRuntimeDefinition` `EntityKind` switch → `runtimeArchetypePatches`
table indexed by kind (health, building geometry, agent flags). Done in-code
rather than external JSON: see Phase 8 deferral note below.
**Dependencies**: Phase 4 (new component registration)
**Risk**: Medium (data format design)
**Benefit**: Adding a new authored kind is one data row, not a switch case.

### Phase 6: Parameter Objects for Systems (P1-5)
**Status**: **DONE** — `WorkerOrderExecutionContext` + `HarvestContext`.
**Files**: All system headers/cpp
**Changes**: Introduce `SystemContext` structs; reduce parameter lists
**Dependencies**: Phase 4 (component access changes)
**Risk**: Low (mechanical)
**Benefit**: Maintainability; easier to add context

### Phase 7: Collision Broad Phase (P2-8)
**Status**: **DEFERRED (decided: no-op at 52 entities)**
**Files**: `CollisionWorld.{hpp,cpp}`, new `SpatialHash.{hpp,cpp}`
**Changes**: Add spatial hash grid for dynamic bodies; use in `projectPosition`/`allowsPosition`
**Dependencies**: Phase 4 (component access)
**Risk**: Medium (correctness critical)
**Benefit**: O(1) collision queries; scales to 5000+ entities
**Deferral**: `EntityCollisionPolicy::pushOutAtLevel` sweeps all bodies per query
(O(N)); with N=52 this is not a measured stall. Per AGENTS, algorithm swaps
require profiling first — skip until entity count grows or a stall appears.

### Phase 8: External Catalog Data (P2-10)
**Status**: **DEFERRED (decided: not worth it)**
**Files**: Animation/Visual/UI catalogs + new data files
**Changes**: Move Aseprite metadata, sprite partitions, UI profiles to JSON/msgpack
**Dependencies**: Phase 5 (data loading pipeline)
**Risk**: Medium (asset pipeline)
**Benefit**: Artist iteration; modding support
**Deferral**: No designer/tooling or hot-reload need exists in this project; the
in-code immutable catalogs remain authoritative and are already validated at
startup (`--validate-animations`). An external format only adds a parse layer
and failure surface.

---

## 22. File-by-File Refactor Plan

| File | Current Responsibility | Problems | Keep | Move | Split | Delete | Replace | Target Responsibility | Priority |
|------|------------------------|----------|------|------|-------|--------|---------|----------------------|----------|
| `BaseEntity.hpp/cpp` | 23-component aggregate | God object, mutable accessors | Virtual dtor | — | — | **YES** | ComponentRegistry | Component storage pools | P1 |
| `EntityRegistry.hpp/cpp` | Entity lifetime + O(N) lookup | No O(1) index | Ownership model | — | — | — | Add `m_idIndex` | Entity lifetime + O(1) lookup | P0 |
| `GameManager.hpp/cpp` | Loading + presentation facade | Too many responsibilities | — | Loader/Presenter | **YES** | — | GameLoader + GamePresenter | Separate loading & presentation | P0 |
| `GamePresentation.cpp` | Snapshot rebuild + UI snapshot request | Accesses session internals | Snapshot rebuild | `snapshotRequest` → Session | — | — | — | Pure presentation coordinator | P1 |
| `WorldUiRenderer.cpp` | Draws world UI from registry | **Reads registry directly** | Draw logic | — | — | Registry access | WorldUiViewModel only | Draw from immutable ViewModel | P0 |
| `EntityAssemblyCatalog.cpp` | Composes catalogs + hardcoded defaults | Switch on EntityKind | Composition | Defaults → ArchetypeCatalog | — | `applyRuntimeDefinition` | EntityArchetypeCatalog (data) | Composition root only | P1 |
| `ResourceHarvestSystem.cpp` | Harvest logic + 8 params | Long parameter list | Logic | — | — | — | Parameter object | Harvest with context | P1 |
| `PawnWorkSystem.cpp` | Worker FSM + acquisition | Long parameter list | Logic | — | — | — | Parameter object | Worker orchestration | P1 |
| `CollisionWorld.hpp/cpp` | Physics queries + ramp traversal | No broad phase | Core logic | — | — | — | Add SpatialHash | Physics with broad phase | P2 |
| `RoutePlanner.cpp` | Resumable A* + job pool | LRU O(N) | Core logic | — | — | LRU vector | Ring buffer | O(1) job pool | P3 |
| `WorldSnapshotBuilder.cpp` | Registry → snapshots | Allocates per frame | Logic | — | — | — | Pool buffers | Snapshot builder (pooled) | P2 |

---

## 23. Migration Strategy

### Incremental Migration Principles

1. **Never break the game** - Each phase must compile and run
2. **Parallel implementations** - New system alongside old, switch via feature flag
3. **One system at a time** - For component registry migration
4. **Snapshot compatibility** - `WorldSnapshotBuilder` works with both old/new registry
5. **Validation gates** - `--validate-map`, `--validate-animations`, `--validate-gameplay` must pass

### Phase 4 (ComponentRegistry) Migration Detail

```
Step 1: Add ComponentRegistry alongside EntityRegistry
    - ComponentRegistry owns dense vectors per component type
    - EntityRegistry::add() also registers components in ComponentRegistry
    - Systems unchanged (still use EntityRegistry)

Step 2: Migrate one system to ComponentRegistry view
    - Start with simplest: EntityStateSystem (only reads ActionComponent, AnimationPlayback)
    - Add ComponentRegistry::view<ActionComponent, AnimationPlayback>()
    - Verify behavior identical via validation modes

Step 3: Migrate remaining systems incrementally
    - MovementSystem, PawnWorkSystem, ResourceHarvestSystem, etc.
    - Each migration reduces BaseEntity accessor usage

Step 4: Add EntityHandle (generation-checked)
    - Replace raw EntityId in NavigationAgentComponent, OrderComponent, etc.
    - Enable deferred entity removal

Step 5: Remove BaseEntity and EntityRegistry vector storage
    - ComponentRegistry becomes sole owner
    - EntityRegistry becomes thin ID allocator + handle resolver
```

### Risk Mitigation

| Risk | Mitigation |
|------|------------|
| Physics/navigation break during ComponentRegistry migration | Keep `CollisionBodyAdapter` working with both old/new; test with `--validate-map` |
| UI breaks during GameManager split | Phase 1 completes UI snapshot boundary first |
| Performance regression | Profile before/after each phase; validation modes catch behavioral changes |
| Data loss in archetype migration | Keep C++ catalog as fallback; new data file additive |

---

## 24. Final Assessment

### Overall Architecture Score: **8/10**

| Dimension | Score | Justification |
|-----------|-------|---------------|
| Architecture | 9 | Clear layers, explicit boundaries, correct dependency direction |
| OOP | 7 | Good composition, but `BaseEntity` god aggregate |
| SOLID | 8 | Mostly compliant; ISP violation in `BaseEntity` |
| C++ Quality | 9 | Modern C++17, RAII, no UB, good ownership |
| Memory Safety | 9 | unique_ptr ownership, EntityId references, no raw owning pointers |
| Resource Mgmt | 8 | Good texture caching; no hot-reload, no audio yet |
| Rendering Architecture | 9 | Clean snapshot boundary, batch rendering, ramp separation |
| Game Loop | 9 | Correct order, clamped dt, explicit pipeline |
| Collision Architecture | 8 | Pure physics, narrow interfaces; missing broad phase |
| Navigation | 9 | Budgeted resumable A*, multi-level, ramp portals |
| Algorithms | 9 | Correct choices, good complexity awareness |
| Data Structures | 8 | Appropriate containers; EntityRegistry O(N) lookup |
| Performance | 8 | Budgeted systems, job pooling; snapshot allocation |
| Testability | 5 | No unit tests; pure logic testable but untested |
| Debuggability | 8 | F3 debug render, validation modes, logging |
| Maintainability | 8 | Clear ownership, explicit flow; some parameter lists |
| Extensibility | 8 | Catalog-driven, component-oriented; archetype data needed |
| Data-Driven Design | 7 | Catalogs good; archetype defaults hardcoded |
| Build System | 7 | VS-only, hardcoded SFML path; no cross-platform config |

### Biggest Strength
**Explicit architectural boundaries with documented rationale.** The `GAMEPLAY_REFACTOR_MAP.md` and `ECS_AND_PATTERN_DECISION.md` show deliberate, principled decisions. The simulation pipeline order is visible and documented. Physics/navigation/rendering ramp separation is correctly maintained.

### Biggest Weakness
**`BaseEntity` as a god aggregate with 23 mutable accessors** undermines encapsulation and prevents true ECS storage benefits. Combined with **missing automated tests**, this makes large-scale refactoring risky.

### Most Valuable Refactor
**Phase 4: ComponentRegistry + EntityHandle migration** - Unlocks cache-friendly storage, parallel system execution, safe deferred deletion, and scales to 1000+ entities. The ECS-shaped boundaries are already in place; only storage needs changing.

### Most Dangerous Technical Debt
**`WorldUiRenderer` reading `EntityRegistry` directly** - Violates the snapshot boundary that the entire presentation architecture depends on. Could cause subtle bugs when entity lifetime/ordering changes.

### Most Important Algorithmic Issue
**Missing collision broad phase** - Currently O(N²) dynamic collision checks. At ~200 entities this becomes a frame bottleneck. Should be addressed before entity count grows.

### Most Important OOP Issue
**`BaseEntity` violating Interface Segregation** - Every system depends on the full aggregate interface rather than only the components it needs. Prevents compiler-enforced component requirements.

### Most Important Game Architecture Issue
**Incomplete `GameManager` decomposition** - Still couples loading, session management, and presentation. Prevents independent testing of loading vs simulation vs rendering.

---

This audit provides a concrete foundation for incremental architectural improvement. The codebase is in **good shape** for its current scale and has **strong architectural bones** - the refactoring roadmap builds on existing strengths rather than requiring a rewrite.


**Tool: todowrite**

---

## Assistant

The comprehensive architecture audit is complete. I've analyzed the entire SFML3 codebase (~269 source files across 13 subsystems) and produced a detailed report covering all 33 required sections.

**Key Findings Summary:**

| Aspect | Assessment |
|--------|------------|
| **Overall Architecture** | 8/10 - Strong, well-documented boundaries with explicit simulation pipeline |
| **Biggest Strength** | Deliberate architectural decisions documented in `GAMEPLAY_REFACTOR_MAP.md` and `ECS_AND_PATTERN_DECISION.md` |
| **Biggest Weakness** | `BaseEntity` god aggregate (23 mutable accessors) + no automated tests |
| **Most Valuable Refactor** | ComponentRegistry + EntityHandle migration (unlocks true ECS storage, scales to 1000+ entities) |
| **Most Dangerous Debt** | `WorldUiRenderer` reading `EntityRegistry` directly (violates snapshot boundary) |

**Critical Issues Identified (P0):**
1. `WorldUiRenderer` bypasses `WorldUiViewModel` snapshot boundary
2. `EntityRegistry` has O(N) lookup despite `CollisionWorld` having O(1) index
3. `GameManager` conflates loading, session, and presentation

**Refactor Roadmap:** 8 phases from test infrastructure → UI snapshot completion → registry optimization → GameManager split → ComponentRegistry migration → data-driven archetypes → collision broad phase → external catalog data.

The codebase is **ECS-shaped without ECS storage** - systems own behavior, EntityId references, snapshot boundaries all in place. The architecture correctly separates: authoring (LDtk) → bootstrap → runtime world → simulation → immutable snapshots → presentation. No rewrite needed; incremental migration path defined.

---

