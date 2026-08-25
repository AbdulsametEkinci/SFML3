# Small SoC refactoring plan

Status: phases 1-6 implemented on `small-SoC`.

This plan makes ownership and dependency direction explicit while preserving
the current game behavior. It is intentionally smaller than a framework or
engine rewrite: concrete systems stay concrete, the simulation order remains
visible, and new abstractions are introduced only at real cross-layer seams.

The earlier `SystemContext`, generic gameplay event queue, gameplay-owned UI
view model, and Hero-owned resource component experiments were rejected. They
increased access and coupling instead of narrowing it.

## Scope and non-goals

In scope:

- explicit source dependency and ownership rules;
- narrow simulation-frame contracts;
- a presentation-owned snapshot request;
- later separation of render-scene building, texture storage, stencil setup,
  and draw-command execution;
- later cleanup of the entity assembly boundary.

Not in scope:

- automated tests or a test framework;
- a full ECS or component-pool rewrite;
- a virtual `System` base class;
- a universal `SystemContext`, service locator, or DI framework;
- a generic gameplay event bus;
- a global asset manager or converting all textures to `shared_ptr`;
- ramp render/collision algorithm changes;
- resource collection, costs, spending, generation, or persistence on this
  branch.

## Dependency direction

```text
Platform / SFML
       |
       v
Application -----------------------------+
       |                                  |
       v                                  v
Core facade ------------------------> Presentation
       |                                  |
       +------> Bootstrap                 +------> Rendering
       |                                  |
       +------> Gameplay                  +------> UI
                    |
                    +------> World
                    |
                    +------> Physics
                    |
                    +------> Input value types

World ------> Entity + Map runtime data
Physics ----> narrow World/Entity identity and geometry values
Bootstrap --> Map authoring + World construction + RenderScene construction
```

`Core` and `Bootstrap` are composition boundaries. They may depend on both
domain and presentation modules to connect them. That permission must not
leak down into gameplay or entities.

### Allowed dependencies

- Application -> Core, Input adapter, Screen UI, Camera
- Core -> Bootstrap, Gameplay session, Presentation snapshots, render/UI
  facades
- Gameplay -> World, Physics, semantic input values
- World -> Entity storage/components, runtime map data
- Presentation -> const World state and entity value/component types
- Rendering/UI -> immutable Presentation snapshot types
- Bootstrap -> authored map DTOs, runtime world outputs, static render scene

### Forbidden dependencies

- Gameplay -> Presentation, Rendering, or UI
- Gameplay -> SFML window/event/texture/sprite APIs
- Entity components -> Gameplay systems, Rendering, or UI
- Physics algorithms -> mutable `BaseEntity` or `EntityRegistry`
- Rendering/UI -> mutable `GameSession` or `GameWorld`
- UI widgets -> gameplay mutation
- individual gameplay systems -> a universal frame context

SFML vector/rectangle types are currently accepted as geometry value types.
This plan forbids platform and draw ownership in the domain, not all numeric
SFML value types.

## Ownership map

| Owner | Owns | Does not own |
| --- | --- | --- |
| `GameApplication` | window loop, scenes, camera, SFML input adapter | simulation policy |
| `GameManager` | boundary orchestration and current presentation snapshot | movement/combat/resource rules |
| `GameSession` | session state, controls, pending external intents, pipeline | UI widgets, textures, camera |
| `GameWorld` | entity registry, map runtime, terrain collision | authored LDtk parser, render assets |
| `SimulationPipeline` | authoritative phase order | world lifetime or generic services |
| `WorldSnapshotBuilder` | const world -> immutable presentation projection | gameplay mutation or UI drawing |
| `WorldRenderer` | static render scene and world draw facade | gameplay decisions |
| `ScreenUi` | screen-space composition and pointer routing | world/domain ownership |

## Phase 1 - Explicit rules and removal of false abstractions

Implemented:

- removed the experimental universal `SystemContext`;
- removed the unused generic gameplay event queue;
- removed gameplay-owned UI projection types;
- removed the unfinished resource component/system from this branch;
- restored the existing explicit simulation system signatures;
- recorded the allowed dependency direction and ownership table here.

Decision: explicit dependencies mean the smallest readable function contract,
not placing every possible dependency in one struct.

## Phase 2 - Narrow simulation boundary

Implemented in `SimulationPipeline.hpp`:

```cpp
struct SimulationFrameInput
{
    const ControlAssignments& controls;
    const InputSnapshot& input;
    const IntentBuffer& externalIntents;
    float dt;
};

struct SimulationSessionState
{
    SelectionState& selection;
    BuildingPlacementState& buildingPlacement;
};
```

These types are accepted only by `SimulationPipeline`. They are not passed to
individual systems. Each system retains its narrow contract, for example:

```cpp
PlayerIntentSystem::collect(input, controls, output);
SelectionSystem::apply(intents, entities, selection);
MovementSystem::apply(intents, entities, dt);
```

This makes pipeline inputs and mutable session state explicit without giving
every subsystem access to the complete world and all session data.

The authoritative order remains directly visible in `SimulationPipeline.cpp`:

```text
collect player intents
collect AI intents
selection
pawn jobs
building placement
construct collision snapshot
level overrides
attack starts
building completion
movement
external motion
entity state update
```

## Phase 3 - Presentation-owned snapshot request

Implemented with `Presentation::WorldSnapshotRequest`.

Before this phase, `WorldSnapshotBuilder` included and interpreted
`Gameplay::BuildingPlacementState`. Presentation therefore knew the concrete
gameplay state machine.

The application/Core boundary now translates that state once into:

```cpp
struct WorldSnapshotRequest
{
    EntityId cameraTarget;
    EntityId selectedEntity;
    bool pawnToolPaletteOpen;
    EntityId buildingMenuOwner;
    optional<BuildingPlacementSnapshotInput> buildingPlacement;
};
```

`WorldSnapshotBuilder` receives only const world state plus this
presentation-owned request. It still performs one registry traversal and
produces render, world-UI, debug, and camera projections. No duplicate UI
projection is built in `GameSession`.

## Phase 4 - Render implementation separation

Implemented while preserving the existing render algorithms:

```text
RenderScene.cpp
    RenderScene model lookup only

RenderSceneBuilder.cpp
    AuthoredWorldDto -> static RenderScene

AnimationSampling.cpp
    animation frame/timing sampling

WorldRenderer
    facade
    |
    +-- WorldTextureStore
    +-- RampStencilPass
    +-- RenderCommandExecutor
```

Concrete ownership after extraction:

- `RenderScene` owns static render data and lookup operations only;
- `RenderSceneBuilder` converts the authored LDtk DTO into that static model;
- `AnimationSampling` owns generic clip timing and source-rectangle sampling;
- `WorldTextureStore` discovers and owns only textures required by the scene;
- `RampStencilPass` allocates the existing maximum of eight mask bits and
  writes the unchanged ramp polygons to the stencil buffer;
- `RenderCommandExecutor` converts the already sorted queue into SFML draw
  calls and applies the existing inside/outside stencil policy;
- `WorldRenderer` remains a small facade that builds the queue, prepares the
  stencil pass, and delegates command execution.

Rules:

- `RenderQueueBuilder`, entity planning, level composition, ramp occlusion,
  and sprite partition algorithms are preserved;
- stencil mask limits and bit behavior are unchanged;
- no virtual render-pass interface is introduced;
- each extraction is a mechanical move before any algorithm cleanup.

No render-pass interface, global asset service, ownership indirection, or
sorting/ramp policy change was introduced.

## Phase 5 - Core facade clarification

Implemented without adding another coordinator class. `GameManager` remains the
application/runtime boundary facade, with its internal operations made
explicit:

```text
initialize
    -> initializeRuntime
         load LDtk source
         build authored DTO
         bootstrap runtime world + render scene
         initialize presentation facades

update
    -> updateSession
    -> rebuildSnapshot

world UI release
    -> typed UI action
    -> enqueueWorldUiAction
    -> typed gameplay intent

render
    -> drawPresentation
```

`snapshotRequest()` is the single gameplay-to-presentation translation point.
Gameplay policy remains in `GameSession`/systems; SFML drawing remains in the
presentation facades.

Keep `GameManager` as the application/runtime boundary facade. Clarify its
private operations as:

```text
initialize runtime outputs
update session
translate typed world-UI actions into gameplay intents
build the presentation snapshot
invoke presentation facades
```

Do not move gameplay policies into `GameManager`. Extract a new class only if
one of these operations gains independent state or lifetime; a smaller method
is preferred first.

## Phase 6 - Entity assembly boundary

Implemented with an explicit assembly recipe:

```text
Gameplay movement/combat profiles ----+
Physics collision profiles -----------+--> Bootstrap::EntityAssemblyCatalog
Runtime component defaults -----------+              |
                                                      v
                                           EntityAssemblyProfile[]
                                                      |
                                                      v
                                             GameWorld::initialize
                                                      |
                                                      v
                                         EntityFactory(spawn, profile)
```

- `EntityAssemblyProfile` is an Entity-owned component recipe value;
- Bootstrap is the only layer that combines gameplay, physics, health,
  building, pawn, and default collider definitions;
- Bootstrap constructs the complete `GameWorld` before handing it to
  `GameSession`;
- `GameSession` receives a ready runtime world and has no dependency on
  assembly profiles;
- `GameWorld` retains the profiles for later runtime spawns, so placed
  buildings use the same recipe as LDtk-spawned buildings;
- `EntityFactory` no longer includes or queries Gameplay, Physics, or World
  catalogs;
- the former `World::EntityArchetypeCatalog` was removed;
- building placement reads the selected building definition from the world’s
  immutable assembly profile instead of a global catalog.

Existing movement speeds, attack data, health, building footprints, preview
opacity, pawn marker, collider ellipses, authored tile masks, and interaction
areas are preserved.

## Resulting runtime flow

```text
GameApplication
    -> GameManager                         boundary facade
        -> WorldBootstrap                 composition root
            -> GameWorld                  entities + map + collision
            -> RenderScene                static presentation data
        -> GameSession
            -> SimulationPipeline         authoritative gameplay order
        -> WorldSnapshotBuilder           immutable projection
        -> WorldRenderer / WorldUiRenderer
```

The next gameplay feature branch can add resource ownership as session/faction
state without reopening EntityFactory, rendering, or UI mutation boundaries.

## Resource domain placeholder

Resource gameplay belongs on the later `resource-system` branch. No compiled
resource source is retained here.

Accepted future ownership:

```text
GameSession / Player or Faction state
    `-- EconomyState
          `-- ResourceStockpile { wood, meat, gold }
```

Resources are not a Hero `BaseEntity` component. The controlled actor can
change independently from player/faction economy ownership.

Future one-way presentation flow:

```text
EconomyState
    -> immutable ResourceHud view data
    -> ScreenUi
    -> ResourceHud
```

Future building flow:

```text
Building cost definition
    -> spatial placement validation
    -> affordability check
    -> atomic spawn + spend
```

No collection, spending, event, or HUD binding behavior is implemented in
this branch.

## Validation policy

No automated tests are added in this refactor. Every phase must instead pass:

```text
Debug x64 build
--validate-animations
--validate-map Assets/map.ldtk
git diff --check
manual gameplay/visual smoke check by the user
```

Manual smoke coverage should include menu/gameplay transitions, camera,
Hero and Lancer movement/attack, Pawn selection/tools, building placement,
F3 diagnostics, Water Foam, entity animation, sprite partitions, and right/
left ramp traversal/occlusion.
