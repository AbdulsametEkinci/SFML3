# Gameplay separation-of-concerns refactor map

This document defines how to separate the current application, gameplay,
world, physics, rendering, and authoring responsibilities without changing
the behavior that has already been established.

Design patterns are deliberately the last decision in this plan. First we
make ownership, data flow, and dependency direction explicit. A pattern is
introduced only when a remaining variation or lifetime problem calls for it.

## Goals

- Keep current movement, attack, building, ramp, rendering, camera, and UI
  behavior while responsibilities move behind clearer boundaries.
- Remove SFML input, LDtk authoring details, rendering, and UI from gameplay
  rules.
- Replace raw cross-system entity pointers with stable entity identity.
- Make frame order explicit instead of encoding it in command-vector passes.
- Let systems operate on the state they require, instead of depending on the
  full `BaseEntity` object.
- Reach an architecture where a future ECS is an optional storage change, not
  a required rewrite.

## Non-goals for the first passes

- Do not rewrite the ramp render algorithm or ramp collision behavior.
- Do not replace every class with an interface.
- Do not add a generic event bus, service locator, or dependency-injection
  framework.
- Do not convert the project to a full archetype ECS yet.
- Do not make every asset a `shared_ptr`. Shared immutable data and shared
  ownership are different problems.
- Do not data-drive every constant before its owning subsystem is known.

## Implementation progress

- Phase 1 application and input boundary is implemented on the
  `seperation-of-concerns` branch.
- `main.cpp` is now the composition/CLI entry point.
- `GameApplication` owns the frame, window, camera, and screen orchestration.
- `ApplicationController` owns scene transitions without depending on SFML or
  UI widgets.
- `SfmlInputAdapter` owns key bindings and edge detection; `GameManager`
  receives only an `InputSnapshot`.
- Phase 2 world/session ownership and stable request identity is implemented.
- `GameWorld` owns the map, derived terrain collision data, and entity
  registry; `GameSession` owns simulation updates and control-slot mappings.
- Gameplay requests carry `EntityId`, which is resolved only when a system
  executes a request. `GameManager` no longer caches Hero/Lancer pointers.
- Knockback is an ordered `ExternalMotionSystem` tick rather than one synthetic
  command per entity.
- Phase 3 controller/intent extraction and the explicit simulation pipeline
  is implemented.
- `PlayerIntentSystem` and `AiIntentSystem` emit the same intent vocabulary;
  neither controller mutates entities.
- Route point/cursor state is owned by the AI route binding and processed by
  `RouteFollowerSystem`, not by `SceneEntity`.
- `SimulationPipeline` exposes the authoritative order: level overrides,
  attacks, buildings, movement, external motion, then entity state updates.
- The old command variant/processor was removed because those structs were
  data-only requests rather than executable Command objects.
- Phase 4 explicit component extraction from `BaseEntity` is implemented.
- Runtime entity state is now named as identity, transform, level, motion,
  collision, interaction, health, building, attack, action, knockback, ramp
  traversal, facing, and animation playback components.
- `BaseEntity` is transitional component storage only. It no longer owns
  movement/attack/knockback policy or virtual capability detection.
- `ActionSystem`, `MovementSystem`, `ExternalMotionSystem`, physics, rendering,
  debug rendering, and world UI query the components they require.
- Gameplay facing and action timing are independent of animation playback;
  presentation only samples them to choose and flip frames.
- Phase 5 consumer-owned definition catalogs are implemented.
- The combined `EntityPrefabCatalog` was removed. World archetype defaults,
  movement, combat, collision, and entity visuals now live in their owning
  subsystem catalogs.
- `Hero` and `SceneEntity` subclasses were retired; `EntityFactory` composes
  the requested components into a normal `BaseEntity` instance.
- Combat target and effect selection are explicit profile data. The resolver
  no longer contains a concrete `Lancer -> Hero` attacker/target branch.
- Building candidate selection is isolated in `BuildingSystem`, while
  `ActionSystem` handles only level overrides and attack starts.
- Phase 6 LDtk authoring/runtime separation is implemented.
- `LdtkWorldLoader` now produces `AuthoredWorldDto`; `WorldBootstrap` is the
  only place that assigns `EntityId`/`RampId` and creates runtime world,
  collision, and render outputs.
- LDtk instance IDs and identifiers remain in authored entity/ramp DTOs. The
  runtime `EntitySpawn`, registry, traversal state, and render queue use typed
  IDs only; Hero follows the same spawn path as every other entity.
- Ramp data is split into physics-owned `RampTraversalGeometry` and
  presentation-owned `RenderRampGeometry`. The existing mask, OnRampP1, and
  traversal behavior is preserved without sharing one catch-all structure.
- Upper-level terrain topology is compiled once by
  `TerrainCollisionBuilder`; collision runtime only queries the resulting
  walkability grids.
- Map selection is injected at the application boundary, and
  `--validate-map [path]` now validates the complete authoring/bootstrap/render
  translation pipeline.
- Phase 7 narrow physics contracts and entity-independent ramp transitions
  are implemented.
- Physics consumes immutable `CollisionBodyView` values and explicit
  `CollisionQuery` objects. `CollisionWorld` no longer receives an
  `EntityRegistry` or any `BaseEntity`.
- Position projection returns `CollisionProjection`; sub-stepped movement
  returns `MovementResolution`, including the resulting `RampTransition`.
  Physics never writes transform, level, motion, or ramp components.
- `RampTraversalStateMachine` is now a pure transition calculator. Gameplay's
  `CollisionBodyAdapter` is the single boundary that projects entity
  components into physics inputs and applies accepted movement results.
- Collision bodies carry an explicit ramp-corridor response capability rather
  than making runtime policy decisions from `EntityKind` or a concrete entity
  subclass.
- The collision snapshot is synchronized after level overrides and every
  accepted authored/external movement, preserving same-frame entity/entity
  collision behavior.
- Phase 8 immutable presentation snapshots are implemented.
- `WorldSnapshotBuilder` is the single live-world-to-presentation boundary and
  produces separate render, world-UI, debug, and camera read models in one
  pass.
- Rendering, world-space UI, F3 entity diagnostics, and camera tracking no
  longer receive `EntityRegistry` or `BaseEntity`. Render-plan ownership uses
  `EntityId` plus copied frame state; static render/map definitions remain
  immutable scene inputs.
- Phase 9 pattern/storage reassessment is complete. The measured current map
  has 26 entities and 6 ramps, so a full ECS migration is deliberately
  deferred until profiling or scale demonstrates a storage/query bottleneck.
- The accepted choices, query audit, migration triggers, and future ECS path
  are recorded in `docs/ECS_AND_PATTERN_DECISION.md`.
- All nine phases in this separation-of-concerns plan are complete.

## Baseline architecture audit

This section records the architecture that existed when the refactor branch
started. The implementation-progress section above is the current state.

### Dependency graph

The current source-level dependencies include:

```text
Core      -> Entity, Gameplay, Map, Physics, Rendering, UI
Entity    -> Map, Prefab
Gameplay  -> Entity, Physics, Prefab
Map       -> Entity, Utility
Physics   -> Entity, Map
Prefab    -> Entity, Rendering
Rendering -> Entity, Map, Prefab
UI        -> Entity
```

The most important cycles in meaning, even where the compiler does not see a
literal include cycle, are:

```text
Entity <-> authoring data
Entity <-> prefab data
Gameplay -> prefab -> rendering definitions
Physics -> complete runtime entities
Presentation -> complete runtime entities
```

This makes a small gameplay change capable of reaching loading, physics,
animation, rendering, and UI.

### Runtime flow today

```text
main.cpp
  |- polls SFML events and reads hardcoded keys
  |- owns application scene transitions
  |- initializes gameplay before the main menu is entered
  |- updates the camera
  `- calls GameManager

GameManager::update
  |- discovers special actors by pointer/kind/dynamic_cast
  |- generates player and route-following commands
  |- constructs CollisionWorld
  |- constructs GameplayCommandProcessor
  |- queues attack/build/movement/knockback together
  |- mutates every entity
  `- later exposes the same registry to rendering and world UI
```

`GameplayCommandProcessor` then performs four passes over the command vector:
attack, build, movement, and knockback. That ordering is a real gameplay rule,
but it is currently hidden inside a variant processor.

### Main responsibility hotspots

| Area | Current responsibility leak | Consequence |
| --- | --- | --- |
| `main.cpp` | Window lifecycle, key bindings, input sampling, scene flow, camera, composition | Platform code decides gameplay/application policy |
| `GameManager` | Loading, world ownership, input latches, AI, command scheduling, simulation, rendering, debug | Central change hotspot with no stable boundary |
| `BaseEntity` | Transform, level, collision, interaction, health, building, ramp state, velocity, animation action lock, knockback | Every system sees and can mutate almost all entity state |
| `SceneEntity` | Runtime entity plus LDtk route-following controller | Authored route AI is coupled to entity representation |
| Commands | Carry raw `BaseEntity*` | Lifetime and target validity are implicit even though `EntityId` exists |
| `AttackResolver` | Geometry plus `Lancer -> Hero` target/effect rule | Adding an attack or target requires editing a concrete resolver |
| Build command | Searches every entity and completes any nearby unfinished building | Selection and construction policy are implicit and hardcoded |
| `EntityPrefabCatalog` | Physics, movement, combat, health, animation, sprite partitions, building | Gameplay depends indirectly on rendering definitions |
| `MapRuntime` | Terrain, spawn DTOs, ramp collision data, ramp render masks | Authoring translation and multiple runtime concerns share one model |
| Physics | Collision algorithms receive and mutate `BaseEntity` | Geometry, collision policy, and gameplay state transition are coupled |
| Rendering/UI | Read `EntityRegistry` and `BaseEntity` directly | Presentation depends on mutable domain implementation |

There are currently no files in `tests/`. Existing map validation and F3
visual diagnostics are therefore the immediate regression tools. Pure
geometry and policy tests become useful only after those seams are extracted.

## Target dependency direction

```text
Platform/SFML
     |
     v
Application -----------------> Presentation/UI
     |                              ^
     v                              |
Gameplay use cases ----------> read-only snapshots
     |
     v
World state and components
     |
     v
Geometry and small domain value types

Infrastructure/LDtk + asset files
     |
     v
Authoring DTOs -> World bootstrap -> World state + presentation definitions
```

Rules:

1. Gameplay must not include SFML window/event APIs, rendering, UI, or LDtk
   loader types.
2. The world owns entity lifetime. Commands and cross-system references use
   `EntityId`, not raw owning or cached pointers.
3. A system may mutate only the components named by its contract.
4. Collision geometry calculates results; a simulation system applies those
   results to world state.
5. Rendering and UI consume immutable per-frame snapshots. They do not query
   or mutate the gameplay registry.
6. LDtk identifiers and instance IDs are translated once during bootstrap.
   They are not general gameplay APIs.
7. Subsystem order is explicit in one simulation pipeline.

## Proposed runtime ownership

| Owner | Owns | Must not own |
| --- | --- | --- |
| `GameApplication` | Window loop, application state, input adapter, screen UI, camera, game session | Combat, movement, collision policy |
| `ApplicationController` | Main-menu/gameplay/quit transitions and UI action routing | SFML widgets or entity mutation |
| `GameSession` | Loaded `GameWorld`, simulation pipeline, session lifecycle | Window, keyboard keys, draw calls |
| `GameWorld` | Entity registry/components, terrain runtime, ramps, stable IDs | LDtk parser objects, textures, UI widgets |
| `SimulationPipeline` | Named and ordered gameplay systems | Entity storage or presentation |
| `WorldBootstrap` | Translation from authored DTOs and definitions into runtime state | Frame updates |
| `WorldSnapshotBuilder` | Read-only render/UI/camera projections of world state | Gameplay decisions |
| Render/UI adapters | Textures, visual definitions, draw planning | Mutable gameplay state |

## Target frame flow

```text
SFML events/keyboard
  -> InputAdapter
  -> InputSnapshot + UiAction list
  -> ApplicationController
  -> player Intent list

GameSession::update
  1. PlayerIntentSystem
  2. AiIntentSystem
  3. ActionSystem        (attack/build acceptance and action locks)
  4. MovementSystem      (desired velocity and collision projection)
  5. RampTraversalSystem (explicit traversal transitions)
  6. CombatSystem        (hits/effects)
  7. ExternalMotionSystem (knockback)
  8. Lifetime/StateSystem

GameWorld
  -> WorldSnapshotBuilder
  -> RenderSnapshot / WorldUiViewModel / CameraTarget
  -> presentation
```

The exact ordering must preserve current behavior. For example, attack starts
before authored movement is accepted, and knockback can start and advance in
the same frame today. If that behavior is changed later, it should be an
explicit gameplay decision rather than a side effect of refactoring.

## Refactor phases

Each phase should compile and retain a runnable game. The phases are ordered
by dependency and risk, not by design-pattern category.

### Phase 0 - Freeze behavior and seams

Before moving code, record the behavior that must survive:

- WASD controls Hero; arrows control the current Warrior test actor.
- Attack input locks authored movement for the action duration.
- Collision projection provides wall/entity sliding.
- Two entities can occupy and traverse a ramp according to their own state.
- Ramp traversal chooses collision level independently per entity.
- Existing ramp occlusion masks, OnRampP1 composition, sprite partitions,
  global entity sorting, and F3 diagnostics remain unchanged.
- Main menu, gameplay return, world camera, building preview, and bars remain
  operational.

Keep `--validate-map` and an explicit manual smoke checklist. Add small
automated tests only when a pure extracted unit makes the test cheap; do not
build a test framework before the architectural seam exists.

### Phase 1 - Extract the application shell and input boundary

Create:

```text
src/Application/GameApplication.*
src/Application/ApplicationController.*
src/Input/InputSnapshot.hpp
src/Input/SfmlInputAdapter.*
src/Input/InputBindings.hpp
```

Responsibilities:

- Move the frame loop and application-state transition logic out of
  `main.cpp` into `GameApplication`.
- Keep `main.cpp` as the composition root plus `--validate-map` entry.
- Convert SFML events and continuous keyboard state into semantic actions such
  as `MovePrimary`, `MoveDebugUnit`, `AttackPrimary`, `Build`, `ToggleDebug`,
  `Return`, and `Quit`.
- Put edge detection in the input adapter. Remove key-down latch members from
  `GameManager`.
- Route existing `ScreenUiEventResult` through `ApplicationController`; a
  typed `UiAction` can replace that temporary enum without letting UI call the
  game session.

This phase changes no gameplay rules. It only prevents key codes and window
operations from entering the simulation.

### Phase 2 - Establish `GameSession`, `GameWorld`, and stable identity

Create:

```text
src/Gameplay/GameSession.*
src/World/GameWorld.*
src/World/EntityId.hpp
src/World/EntityRegistry.*
```

Migration:

- Split `GameManager` into session ownership/update and presentation facade
  responsibilities. Remove `GameManager` after callers migrate.
- Move map, terrain collision data, ramps, and entities under `GameWorld`.
- Keep registry ownership as `unique_ptr` initially; this is safe and already
  expresses a single owner.
- Change movement, attack, and build request payloads to carry `EntityId`.
- Do not queue `KnockbackCommand` for every entity. Knockback is component
  state advanced by its own system.
- Replace cached `Hero*` and `SceneEntity* m_lancer` with role/control mapping:

```text
ControlSlot::Primary   -> EntityId
ControlSlot::DebugUnit -> EntityId
```

- Resolve an ID only inside the system that executes the operation. Never
  retain a pointer across structural registry changes.

If entity removal becomes frequent later, add generation-checked handles.
There is no need to introduce that complexity before removal exists.

### Phase 3 - Extract controllers and make simulation order explicit

Create:

```text
src/Gameplay/Intent.hpp
src/Gameplay/PlayerIntentSystem.*
src/Gameplay/AiIntentSystem.*
src/Gameplay/RouteFollowerSystem.*
src/Gameplay/SimulationPipeline.*
```

Migration:

- Move `SceneEntity::routeVelocity` and movement-point cursor state into a
  route-following component/system.
- Remove `dynamic_cast<SceneEntity*>` and `EntityKind::Lancer` controller
  selection from the frame loop.
- Let player and AI controllers emit the same small intent vocabulary.
- Replace the four hidden command-vector passes with named system calls in
  `SimulationPipeline`.
- Keep commands for requested actions, not for automatic per-frame work.

At the end of this phase, adding a new controllable unit should require a
control binding and data, not a branch in `GameManager`.

### Phase 4 - Turn `BaseEntity` data into explicit components

Do this incrementally; do not jump directly to an archetype ECS.

Initial components:

```text
Identity          EntityKind, authored source ID/tags
Transform         world position
Level             current logical/collision level
Motion            velocity and movement capability
Collider          ellipse/tile-mask shape and collision filter
Interaction       interactable area and categories
Health            current/max health
Building          footprint and construction state
ActionState       current action, facing, duration/lock
Knockback         remaining external motion
RampTraversal     active RampId and traversal state
RouteFollower     points and next point
```

Guidelines:

- First make these named values with narrow access, even if they are still
  stored together in the registry.
- Systems query the components they need. Avoid virtual `getMovementSpeed`,
  `tryStartAttack`, and `isMovingUnit` as capability detection.
- Retire `Hero` and catch-all `SceneEntity` only after their behavior has moved
  to components/systems. `EntityKind` can remain presentation/authoring data;
  it should not be the primary behavior dispatch mechanism.
- Keep animation clip selection in presentation. Keep action timing and
  movement lock in gameplay so animation cannot become the gameplay clock.

This produces ECS-shaped boundaries without committing to a particular ECS
storage layout.

### Phase 5 - Separate gameplay definitions from presentation definitions

Split the current `EntityPrefabCatalog` by consumer:

```text
World/EntityArchetypeCatalog      identity and component presence/defaults
Gameplay/MovementProfileCatalog  speed and movement parameters
Gameplay/CombatProfileCatalog    attack timing, shape, target/effect data
Physics/CollisionProfileCatalog  collider shape/filter/response
Rendering/EntityVisualCatalog    clips, textures, sprite partitions
UI/EntityUiProfile               bars and world-UI presentation (already split)
```

An authored archetype may reference these profile IDs, but it must not expose
one giant struct to every subsystem.

Move hardcoded rules out of concrete entity classes:

- `Lancer attacks only Hero` becomes explicit combat target/effect data or a
  small `CombatRules` policy.
- Nearby construction candidate selection becomes `BuildSystem` policy and
  uses interaction/query data.
- Movement speed comes from `Motion`/movement definition, not a global catalog
  lookup inside an entity virtual method.

Immutable textures and definitions can be cached once and referenced by
stable handles or non-owning references whose owner outlives the session.
Use `shared_ptr` only if ownership is genuinely shared and independent.

### Phase 6 - Separate LDtk authoring from runtime models

Create a one-way loading pipeline:

```text
LdtkProjectSource
  -> LdtkWorldLoader
  -> AuthoredWorldDto
  -> WorldBootstrap
  |- GameWorld data
  `- RenderScene definitions
```

Migration:

- Make Hero a normal entity spawn with a role/tag rather than a separate
  `HeroSpawn` output channel.
- Keep LDtk entity identifier mapping in the LDtk adapter.
- Translate LDtk instance IDs once to `EntityId`/`RampId` during bootstrap.
- Separate ramp collision/traversal geometry from render pivot, occlusion mask,
  and protected visual cells.
- Move `TerrainCollisionMap::blockUpperTerrain`-style authored topology rules
  to world bootstrap. Collision runtime should consume the result, not infer
  LDtk semantics.
- Inject the selected map path/configuration; do not hardcode
  `Assets/map.ldtk` in gameplay/session code.

This also removes the current conceptual `Entity <-> Map` dependency.

### Phase 7 - Isolate physics and ramp state transitions

This is high risk and comes after entity state and IDs are stable.

Keep the pure geometry functions in `CollisionGeometryQueries` and
`RampGeometryQueries`. Introduce narrow inputs/results around them:

```cpp
struct CollisionBodyView;
struct CollisionQuery;
struct CollisionProjection;
struct Contact;
struct RampTransition;
```

Desired flow:

```text
MovementSystem
  -> collision query using body/world views
  -> projection + contacts + optional ramp transition
  -> MovementSystem applies Transform/Motion/RampTraversal changes
```

- Physics must not call setters on `BaseEntity`.
- Replace entity-kind and `isMovingUnit` collision exceptions with explicit
  collision filters and responses.
- Preserve the entity-local ramp state rule: one rider's ramp state must not
  change another rider's collision behavior.
- Preserve the current corridor/portal and vertical-level behavior behind an
  adapter until equivalent results are verified.
- Keep rendering-specific ramp occlusion entirely outside physics.

### Phase 8 - Feed presentation with snapshots

Add immutable frame data:

```text
RenderSnapshot
  EntityVisualState { EntityId, visual profile, transform, level,
                      action/facing/frame state, ramp traversal state,
                      building preview state }

WorldUiViewModel
  EntityUiState { EntityId, transform, health ratio, construction state }

CameraTarget
  position + optional bounds
```

Migration:

- Adapt `EntityRenderPlanner` to `RenderSnapshot` rather than
  `EntityRegistry`/`BaseEntity`.
- Adapt `WorldUiRenderer` to `WorldUiViewModel`.
- Preserve the existing render queue, sprite partition, ramp occlusion, level
  composition, and debug visuals. Only their input boundary changes.
- Replace render-plan owner pointers and LDtk instance-string joins with stable
  presentation IDs.

The snapshot builder is a deliberate read-model adapter. It should not become
a second mutable world.

### Phase 9 - Reassess patterns and ECS

Only now select patterns for observed variation:

| Pattern/tool | Appropriate use here | Avoid |
| --- | --- | --- |
| Command | Player/AI action requests with `EntityId` and typed payloads | Commands for every automatic system tick |
| State | Application scenes, action state, and ramp traversal transitions | A state class for every boolean |
| Strategy | Swappable targeting, collision response, or AI policy with real variants | Interfaces that have one implementation |
| Observer/event queue | Cross-boundary facts such as entity damaged, construction completed, scene requested | A global synchronous event bus for core frame order |
| Factory/builder | Translating archetypes/spawns into component sets | Hiding runtime mutation behind factories |
| Flyweight | Immutable textures, animation definitions, UI skins, and profiles | Assuming `shared_ptr` itself creates a flyweight |
| ECS | Dense storage/query scheduling after component/system contracts stabilize | Rewriting behavior and storage simultaneously |

The likely first useful patterns are Command for intent, explicit State for
actions/ramp traversal, Factory/Builder for bootstrap, and Flyweight for
immutable presentation data. They are consequences of the boundaries above,
not the boundary design itself.

Decision: retain the current registry/component aggregate storage. The
request vocabulary remains data-only intents because systems own validation
and execution; a classic executable Command hierarchy currently has no undo,
history, or interchangeable execution requirement to justify it. State,
Factory/Builder, and Flyweight are retained where the concrete variation and
ownership warrant them. See `ECS_AND_PATTERN_DECISION.md` for the query audit
and the conditions that would reopen an ECS migration.

## Recommended commit sequence

Keep each commit behavior-preserving and reviewable:

1. `Document gameplay boundaries and regression scenarios`
2. `Extract application controller and SFML input adapter`
3. `Introduce GameSession and GameWorld ownership`
4. `Use EntityId in gameplay commands and control slots`
5. `Extract player and route-following intent systems`
6. `Replace command passes with explicit simulation pipeline`
7. `Extract combat and building policies`
8. `Decompose BaseEntity state into components`
9. `Split gameplay, physics, and visual profile catalogs`
10. `Separate LDtk DTO translation from world bootstrap`
11. `Introduce collision body views and ramp transition results`
12. `Introduce render and world-UI snapshots`
13. `Review storage needs and decide whether an ECS migration pays off`

Do not combine phases 7, 8, and a full ECS conversion in one branch. The ramp
and render behavior is too valuable and too subtle to change alongside data
layout.

## Priority and risk

| Priority | Work | Risk | Reason |
| --- | --- | --- | --- |
| P0 | Input boundary, application shell, `GameSession` | Low | Removes platform/UI leakage without changing rules |
| P0 | `EntityId` commands and removal of cached raw pointers | Low-medium | Establishes safe lifetime and system boundaries |
| P0 | Player/AI intent extraction and explicit pipeline | Medium | Removes the largest hardcoded orchestration |
| P1 | Combat/build policies and component extraction | Medium | Makes new gameplay behavior local and composable |
| P1 | Catalog split and LDtk bootstrap boundary | Medium | Removes cross-layer authoring dependencies |
| P2 | Physics body views and ramp transitions | High | Touches hard-won collision behavior |
| P2 | Presentation snapshots | Medium-high | Touches complex render/ramp ordering inputs |
| P3 | ECS storage/performance work | Unknown | Should be justified by measured entity count/workload |

## First implementation slice

The first code change on this branch should be Phase 1 only:

1. Introduce `InputSnapshot` and semantic actions.
2. Move SFML key mapping and edge detection out of `GameManager`.
3. Introduce `ApplicationController` for menu/gameplay/quit transitions.
4. Move the frame loop from `main.cpp` into `GameApplication` while keeping
   `main.cpp` as the composition root.
5. Leave `GameManager::update`, entity storage, physics, and rendering behavior
   unchanged behind a temporary adapter.

That slice gives the rest of the refactor a clean caller without touching the
highest-risk gameplay code.

## Completion criteria

The separation refactor is complete when:

- Gameplay code has no SFML window/event, UI, rendering, or LDtk includes.
- Application code does not inspect entity kinds or mutate components.
- Commands and persistent references use stable IDs.
- Player and AI produce the same intent types.
- Simulation order is named and visible in one place.
- Entity capability comes from components, not subclasses or kind switches.
- Physics returns results rather than mutating complete entities.
- LDtk data is translated once at the infrastructure boundary.
- Rendering and UI consume immutable snapshots.
- Existing ramp, sorting, collision, menu, camera, and UI behavior remains
  visually and mechanically intact.
- An ECS decision can be made from profiling and query needs without changing
  gameplay contracts again.
