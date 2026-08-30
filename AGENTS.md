# SFML3 Project Agent Guide

This file is the persistent project context for coding agents working in this
repository. Follow it before making changes. If implementation and an older
document disagree, inspect the current code and treat the implementation as
authoritative; update documentation when the architectural rule itself
changes.

OpenCode scope note: keep rules that apply to the whole repository here.
Introduce a nested `AGENTS.md` only when one subtree needs genuinely different
instructions. Use `.opencode/skills/<name>/SKILL.md` for an optional,
repeatable workflow that should be loaded on demand, not for baseline project
architecture or safety rules.

## Project snapshot

- This is a Windows C++17 game built with Visual Studio 2022 (`v143`) and
  SFML 3.1.
- The solution is `SFML3.sln`; the primary project is `SFML3.vcxproj`.
- The main authored world is `Assets/map.ldtk` (LDtk 1.5.x JSON).
- The runtime is intentionally component/system-oriented without a full ECS.
  `EntityRegistry` owns `BaseEntity` aggregates; systems own behavior.
- World positions and collision geometry use SFML value types, but gameplay
  must not depend on SFML window/event/render APIs.
- The active working tree is often intentionally dirty. Existing changes are
  user work unless proven otherwise.

## Mandatory workspace rules

1. Prefix every shell command with `rtk`. This applies to PowerShell, `rg`,
   Git, MSBuild, executables, and batch files. Examples are provided below.
2. Do not inspect, decode, OCR, or open `.png`, `.jpg`, or `.jpeg` files unless
   the user explicitly asks to inspect that specific image. Asset paths and
   textual metadata may still be inspected.
3. Use `rg` and `rg --files` for repository searches. Avoid broad recursive
   PowerShell enumeration when a targeted search is sufficient.
4. Preserve unrelated work. Never reset, checkout, delete, or rewrite user
   changes to make the tree clean.
5. Use narrow patches. Inspect the relevant call chain before editing and
   inspect the final diff before handing off.
6. Do not introduce a new framework, event bus, service locator, full ECS, or
   dependency merely to make one feature look more abstract.
7. Do not couple a reusable system to `Pawn`, `Hero`, or one `EntityKind` when
   the behavior is actually a capability shared by units.
8. Visual Studio project XML uses LF line endings. For `SFML3.vcxproj` and
   `SFML3.vcxproj.filters`, avoid fragile multi-line exact-string replacements:
   re-read the current local context and apply the smallest anchored patch. If
   a patch misses, re-read the file instead of retrying the same `oldString`.

## Fast start for every task

Before changing code:

1. Run `rtk git status --short` and preserve every unrelated modification.
2. Locate the owning subsystem and its direct callers with `rtk rg`.
3. Read the relevant component, system, catalog, and pipeline code together.
4. Identify whether the requested value is authored data, immutable catalog
   data, runtime component state, a transient intent, or a confirmed event.
5. State any assumption that changes gameplay behavior, especially around
   level/ramp selection, collision, interaction geometry, or animation time.

When adding `.cpp` or `.hpp` files, also add them to both:

- `SFML3.vcxproj`
- `SFML3.vcxproj.filters`

## Build, validation, and run commands

The checked-in project currently points to SFML at
`C:\SFML-3.1.0\SFML-3.1.0`. If that installation differs, report the
environment mismatch rather than hardcoding another user's path into source.

Preferred complete validation:

```powershell
rtk cmd /c validate.bat
```

Equivalent Debug x64 build:

```powershell
rtk powershell -NoProfile -Command "& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' 'SFML3.sln' '/p:Configuration=Debug' '/p:Platform=x64' '/m'"
```

Focused validators after a successful build:

```powershell
rtk .\x64\Debug\SFML3.exe --validate-map
rtk .\x64\Debug\SFML3.exe --validate-animations
```

Run the game:

```powershell
rtk .\x64\Debug\SFML3.exe
```

Run another map by passing it as the first argument:

```powershell
rtk .\x64\Debug\SFML3.exe path\to\map.ldtk
```

There is currently no checked-in automated test suite under `tests/`.
Verification is therefore proportional to the change:

- Documentation-only change: inspect the rendered Markdown and diff.
- C++ change: build Debug x64 at minimum.
- LDtk/bootstrap/catalog change: build and run `--validate-map`.
- Animation metadata/catalog change: build and run
  `--validate-animations`; usually run `--validate-map` too.
- Movement, collision, navigation, ramp, rendering, or UI behavior change:
  also provide a focused manual smoke-test checklist.

Do not claim runtime behavior was verified if only compilation was performed.

## Repository map and ownership

### Composition and application

- `main.cpp`: composition/CLI entry point and validation modes only.
- `src/Application/`: window loop, application scenes, SFML event routing,
  camera/update/render orchestration.
- `src/Input/`: converts SFML input into semantic `InputSnapshot` values.
- `src/Core/GameManager.*`: current loading/presentation facade. It connects
  the session, immutable snapshots, world UI, renderer, and visual feedback.
  Do not move gameplay policy back into it.

### World and bootstrap

- `src/World/GameWorld.*`: owns map runtime data, terrain collision,
  navigation grid, entity registry, and runtime entity spawning.
- `src/World/EntityRegistry.*`: sole runtime entity owner. Cross-system
  references use `EntityId`, not cached `BaseEntity*` values.
- `src/Bootstrap/WorldBootstrap.*`: translates authored DTOs into world,
  collision, entity profiles, and render-scene definitions.
- `src/Bootstrap/EntityAssemblyCatalog.*`: combines consumer-owned catalogs
  into component recipes.
- `src/Bootstrap/TerrainCollisionBuilder.*`: compiles LDtk terrain semantics
  into immutable collision topology.

### Entity data

- `src/Entity/BaseEntity.*`: transitional component storage, not a behavior
  superclass.
- `src/Entity/*Component.hpp`: runtime mutable state/capabilities.
- `src/Entity/EntityAssemblyProfile.hpp`: complete component recipe for an
  entity kind.
- `src/Entity/EntityFactory.*`: instantiates components from a spawn/profile.
- `src/Entity/EntityKind.hpp`: identity/authoring vocabulary, not the default
  mechanism for behavior dispatch.

### Gameplay

- `src/Gameplay/GameSession.*`: owns one simulation session and session state.
- `src/Gameplay/SimulationPipeline.*`: authoritative per-frame system order.
- `src/Gameplay/GameplayIntent.hpp`: transient requested actions.
- `src/Gameplay/GameplayEvent.hpp`: confirmed facts emitted by simulation.
- `src/Gameplay/*Catalog.*`: immutable gameplay definitions and strategies.
- `src/Gameplay/PawnWorkSystem.*`: worker target/order/FSM orchestration.
- `src/Gameplay/ResourceHarvestSystem.*`: validates resource impacts, applies
  damage/depletion, spawns drops, and emits facts.
- `src/Gameplay/PickupSystem.*`: generic collector/pickup overlap resolution.

### Navigation and physics

- `src/Navigation/NavigationGrid.*`: immutable 8 px, per-level terrain and
  ramp-portal topology.
- `src/Navigation/AStarPathfinder.*`: pure resumable grid search.
- `src/Navigation/NavigationSurface.*`: cached static walkability for a level
  and agent footprint.
- `src/Navigation/RoutePlanner.*`: budgeted local A* jobs, dynamic obstacle
  masks, job reuse, and route conversion.
- `src/Navigation/NavigationSystem.*`: route stages and ramp-portal traversal.
- `src/Physics/CollisionWorld.*`: authoritative geometry queries/projection
  over immutable body views plus synchronized runtime bodies.
- `src/Physics/Ramp*`: runtime ramp entry, collision-level, traversal, and
  transition policy. This is distinct from ramp rendering.

### Rendering, presentation, and UI

- `src/Presentation/WorldSnapshotBuilder.*`: the live-world to immutable
  presentation boundary.
- `src/Presentation/VisualFeedbackSystem.*`: consumes gameplay events and
  applies temporary presentation effects to render snapshots.
- `src/Rendering/RenderSceneBuilder.*`: translates authored/static visual
  data into render prototypes; it should not contain gameplay decisions.
- `src/Rendering/*Catalog.*`: immutable animation, entity, resource, and
  partition definitions.
- `src/Rendering/EntityRenderPlanner.*`: converts immutable snapshots and
  scene definitions into render plans.
- `src/Rendering/RampOcclusionComposer.*` and related ramp passes: delicate
  presentation-only ordering/mask code.
- `src/UI/`: layout, widgets, assets, hit testing, world UI actions, and
  rendering. UI emits typed actions and consumes immutable view models.

### Authoring and documentation

- `src/Map/`: parses LDtk into authoring DTOs and semantic runtime inputs.
- `Assets/map.ldtk`: authored source of entity instances, levels, tags,
  collision cells, interaction cells, attack-range cells, and ramp metadata.
- `docs/GAMEPLAY_REFACTOR_MAP.md`: architecture history and intended
  dependency direction; some progress counts may become stale.
- `docs/ECS_AND_PATTERN_DECISION.md`: accepted storage/pattern decision.
- `docs/UI_ARCHITECTURE.md`: UI dependency and one-way data-flow rules.

## Dependency direction

Keep the following direction:

```text
SFML events/window
  -> Application/Input
  -> semantic input and typed UI actions
  -> GameSession / gameplay intents
  -> SimulationPipeline systems
  -> GameWorld components + Physics results
  -> immutable WorldSnapshot
  -> Presentation / Rendering / UI
```

LDtk follows a separate initialization path:

```text
LDtk JSON
  -> LdtkProjectSource / AuthoredWorldDto
  -> WorldBootstrap
  -> GameWorld + collision/navigation data + RenderScene
```

Hard boundaries:

- Gameplay must not include SFML event/window/draw APIs, UI widgets, textures,
  render planners, or LDtk parser types.
- Rendering and UI must not mutate `EntityRegistry` or gameplay components.
- Physics calculates `MovementResolution`, collision levels, and ramp
  transitions; gameplay adapters apply accepted results to entity state.
- The world owns lifetime. Store `EntityId`; resolve an entity only for the
  duration of the operation that needs it.
- Runtime systems depend on capabilities/components, not subclasses or
  concrete entity names.
- Subsystem catalogs own their definitions. Bootstrap composes them; one
  catch-all prefab/catalog must not absorb gameplay, physics, rendering, and
  UI definitions.

## Order, intent, event, and state vocabulary

Use these terms consistently. They are related but not interchangeable.

### Order

An `AgentOrder` is a persistent autonomous goal that outlives one frame, such
as `GatherResourceOrder { source, resource }`.

- It belongs to an actor with `OrderComponent`.
- It says what should keep being pursued, not what happens this exact frame.
- Navigation path, retry timer, current waypoint, and worker phase are
  execution state, not additional orders.
- The current code has no separate `OrderSystem`; `PawnWorkSystem` currently
  translates gather orders and worker state into transient intents.
- Player-controlled Hero movement does not need a persistent AI order. If a
  future controllable/AI actor shares an ability, model the ability as a
  component/system and choose whether player input emits a direct intent or
  AI maintains an order.

### Intent

An `Intent` is a typed, transient request for the current simulation update.
Examples: move, attack, assign job, select, build, or apply the animation-timed
resource hit.

- Intents carry `EntityId`, values, and small typed payloads; never raw entity
  pointers.
- Intents contain no executable behavior and are not classic `ICommand`
  objects.
- The receiving system validates legality and owns mutation.
- UI and input end at typed actions/intents; they never invoke entity methods
  directly.

### Event

A `GameplayEvent` is a confirmed fact after authoritative mutation, such as
damage applied, entity defeated, resource dropped, or pickup collected.

- Consumers must not reinterpret an event as permission to perform the
  original action.
- Presentation, sound, particles, logging, and read-model consumers may react
  without coupling back to the producer.
- Do not build a global event bus. Keep the frame-owned typed event buffer
  until a real lifetime or fan-out requirement justifies more machinery.

### Component/FSM state

State that must persist across updates belongs in components/session state:
worker phase, action timing, navigation job state, order, selection,
reservations, cooldowns, ramp traversal, and animation playback.

Do not encode persistent state by repeatedly rediscovering it from events or
recreating an intent every frame from scratch.

## Authoritative simulation flow

`SimulationPipeline::update` is the source of truth for frame order. Preserve
its order unless the task explicitly changes gameplay policy. At the time of
writing the relevant flow is:

1. Gather external, player, and authored-route AI intents.
2. Apply selection, pawn job assignment, and building placement input.
3. Construct/synchronize the collision view after possible placement spawns.
4. Advance budgeted navigation and worker FSM logic.
5. Validate and apply resource hits; handle depletion, drops, and stale routes.
6. Apply level overrides and start attacks.
7. Resolve building work, authored movement, and external motion.
8. Collect pickups after movement.
9. Advance entity/action state.
10. Outside simulation, consume confirmed events and rebuild/apply immutable
    presentation snapshots.

When adding a system, document why its position is correct. Avoid hidden
ordering through unrelated vector passes or direct cross-system calls.

## Resource work and pickup flow

The intended reusable resource path is:

```text
UI job choice
  -> AssignPawnJobIntent
  -> Pawn job/worker state
  -> target acquisition + GatherResourceOrder
  -> NavigationAgent route
  -> WorkerPhase: Idle/Approaching/Interacting/Recovering
  -> ResourceHitIntent at authoritative impact time
  -> ResourceHarvestSystem validates overlap and applies damage
  -> GameplayEvents + depletion policy + optional runtime pickup spawn
  -> Collector/Pickup contact after movement
  -> stockpile deposit + PickupCollectedEvent + pickup removal
```

Rules:

- Target discovery and assignment policy belong to gameplay, not A*.
- `ResourceWorkStrategy` owns job-specific timing/damage/target data. Do not
  duplicate tree/sheep/gold loops.
- Interaction slots derive from authored attack/interaction cells so a pawn
  approaches from visually valid sides rather than attacking through the
  target or from an arbitrary rear position.
- Animation is not authoritative damage timing. Gameplay timing mirrors
  validated authored metadata but emits the hit itself.
- A depleted source follows its `ResourceDepletionPolicy`: it may remain with
  a depleted collider/visual or be removed.
- Runtime drops are normal entities assembled from catalogs. Collection is a
  generic `CollectorComponent` + `PickupComponent` capability, not Hero-only
  logic.
- Do not deposit a dropped resource directly into the stockpile as well; that
  would double-award it.

## Navigation and performance rules

Navigation is designed to be reusable by any navigation-capable entity.

- Grid cell size is `Navigation::cellSize == 8` pixels.
- `AStarPathfinder` is pure: it sees a `LevelGrid` and traversability
  callbacks, not pawns, resources, rendering, or LDtk.
- Static terrain/bounds/ramp exclusions are cached in `NavigationSurface` per
  level and footprint.
- Dynamic entity occupancy is layered per search by obstacle masks.
- A* jobs are resumable and advanced with a global node budget plus a
  per-search quantum. Never replace this with an unbounded search inside one
  frame.
- Pending searches are round-robin; reusable job buffers and surfaces prevent
  allocation spikes. Preserve those safeguards when changing requests.
- Resource acquisition is also staggered: at most a bounded number of workers
  should begin expensive target/route work in one frame.
- Connectivity/goal filtering should reject impossible work before detailed
  expansion when correctness allows it.
- Request identity must be stable. Do not cancel/reseed an identical search
  every frame because that prevents a resumable job from finishing.
- Failed routes use retry/rejection state; never busy-loop until a route is
  found.
- Profile before replacing A*. Ellipse collision is not a reason to run exact
  collision projection for every node; use the cached footprint surface and
  dynamic mask boundary.

For target selection, compare reachable route results/costs, not only direct
Euclidean distance. The chosen target's approach goals are the cells where the
actor's attack range overlaps the target interaction area.

## Ramp rules: physics, navigation, and rendering are separate

Ramps are the highest-risk subsystem. Preserve their three distinct concerns.

### Physics/traversal

- `RampTraversalGeometry`, `CollisionWorld`, `RampCollisionPolicy`, and the
  traversal state machine own runtime entry, barriers, collision level, and
  accepted transitions.
- An actor on a ramp can have a collision/effective level determined by the
  authored boundary; do not infer it only from `LevelComponent`.
- Ramp state is per entity. One rider must never alter another rider's ramp
  state or the shared map collider.
- Do not mutate global collision/map geometry to make one A* request work.

### Navigation

- Local A* stays on one level and keeps ordinary paths out of ramp corridors.
- Cross-level movement is an explicit route through ramp portals and local
  A* segments.
- A same-level destination may still require a ramp detour when the valid
  route temporarily changes level. Do not add a rule that forbids ramp entry
  merely because target level equals start level.
- While already on a ramp, use the runtime collision level and active ramp to
  resolve the route anchor/commit to the correct portal side.
- If a dynamic obstacle blocks a ramp approach/traversal, invalidate the
  affected segment, reject/retry that ramp as designed, and permit another
  portal route. Do not repeatedly drive into the obstacle or force a level.
- Keep route planning generic through `CollisionBodyView` and
  `NavigationAgentComponent`; do not special-case Pawn resource jobs inside
  A*.

### Rendering/occlusion

- Ramp stencil masks, pentagonal occlusion regions, `OnRampP1`, overlay tiles,
  level ordering, and sprite partitioning are presentation rules.
- Do not change `RampOcclusionComposer`, ramp mask predicates, or render
  ordering as a side effect of navigation/collision work.
- Visual helper layers such as `OnRampP1` and inferred `TilesN` level layers
  must not silently become gameplay collision layers.
- Any intentional ramp-render edit requires manual checks for actors on both
  sides of the boundary, actors inside/outside the mask, matching logical
  levels, both ramp directions, and entry/exit transition frames.

## LDtk and asset authoring rules

- Treat `Assets/map.ldtk` as authored source, not a generic runtime database.
- Parse identifiers/tags once in `src/Map`, translate them in bootstrap, and
  use typed runtime IDs/values afterwards.
- `Level_N` IntGrid layers describe terrain levels. Maintain the loader's
  distinction between walkable terrain and wall roles.
- Tileset enum tags provide collision, `Interaction_Range`, `Attack_Range`,
  and ramp markers. Keep semantic parsing centralized in the loader.
- Interaction and attack-range cells are local authored geometry. Unit
  profiles currently use `AreaOrientationPolicy::MirrorHorizontal`; facing
  should transform the geometry, not merely flip the PNG.
- LDtk entity size/pivot and PNG sheet dimensions are different concepts.
  Sprite partitions use visual/source-frame geometry; collision and
  interaction use authored entity-local cells.
- Do not hand-format or broadly rewrite the large LDtk JSON. Make the smallest
  intentional edit and validate the map.
- Do not inspect raster assets unless the user explicitly requests the
  specific image. Prefer Aseprite metadata, source rectangles, LDtk JSON, and
  catalog definitions for ordinary code work.

## Rendering and animation rules

- Gameplay action/impact timing and presentation frame sampling are separate.
- `AsepriteAnimationValidation` is the canonical startup validation for
  export dimensions, frame counts, and authored frame durations.
- `AnimationSampling` chooses frames from validated uniform or per-frame
  durations; avoid hardcoded `frameIndex = elapsed * arbitraryRate` logic.
- Entity visuals belong in `EntityVisualCatalog`; resource overlays/depleted
  or runtime pickup visuals belong in `ResourceVisualCatalog`.
- `RenderSceneBuilder` may materialize runtime-only visual prototypes from
  catalog data, but it must not decide resource damage, collection, or entity
  lifetime.
- Temporary hit squash/tint/shake belongs in `VisualFeedbackSystem`, driven
  by confirmed gameplay events and applied to snapshots.
- Sprite partitions must preserve the entity pivot. For tree sway, keep the
  root partition stationary and transform only the intended upper partition.
- Presentation consumers use immutable snapshot data. Never retain a live
  entity pointer in a render command or UI view model.

## UI-to-logic rules

Use one-way communication:

```text
SFML pointer/key event
  -> ScreenUi or WorldUiInteraction
  -> typed UI action
  -> GameManager/application translation
  -> GameSession::enqueue(Intent)
  -> authoritative gameplay system

domain state/events
  -> immutable view model/snapshot
  -> UI/rendering/visual feedback
```

- Screen UI gets first chance to consume pointer events.
- Convert mouse pixels through the active world camera before world hit tests.
- Buttons own interaction state, not textures or gameplay mutation.
- World UI hit-tests `WorldUiViewModel`, not `EntityRegistry`.
- UI actions describe user choice. Gameplay systems validate the action; UI
  must not call `BaseEntity`, stockpile, navigation, or collision methods.

## Component and catalog extension checklist

When adding a new entity or resource kind, inspect all applicable steps; do
not blindly add every step.

1. Add the typed identity to `EntityKind`/`ResourceKind` if truly new.
2. Map the LDtk identifier in `LdtkEntitySemantics` for authored entities.
3. Add gameplay data to the correct catalog (movement, combat, resource,
   loot/pickup) rather than a broad switch in a system.
4. Add physics geometry/filter data to `CollisionProfileCatalog`.
5. Compose required capabilities in `EntityAssemblyCatalog` and ensure
   `EntityFactory` materializes them generically.
6. Add visual/animation/partition data to the rendering catalogs.
7. Add UI profile data only if the entity has UI.
8. Ensure runtime-only entities have a render prototype and do not require an
   LDtk level instance.
9. Update `SFML3.vcxproj` and `.filters` for new source/header files.
10. Build and run the relevant validators.

Prefer adding one immutable profile entry and reusing an existing system over
adding an `EntityKind` branch in movement, navigation, harvesting, rendering,
or UI orchestration.

## C++ conventions

- Match surrounding formatting: 4-space indentation, braces on their own
  lines, and one declaration/operation per readable block.
- Headers use `#pragma once`.
- Use `[[nodiscard]]` for queries whose ignored result is likely a bug.
- Prefer value types, `std::optional`, and `std::variant` for finite domain
  alternatives.
- Use `std::unique_ptr` for sole ownership. Do not add shared ownership where
  immutable catalog references or stable IDs suffice.
- Use `const` references/views for read-only inputs and narrow mutable
  references for owned mutations.
- Keep anonymous-namespace helpers local to a `.cpp` until there is a real
  reusable contract.
- Prefer typed IDs and enums over strings after bootstrap.
- Avoid `dynamic_cast` and virtual capability checks. Query optional
  components instead.
- Do not hide authoritative frame ordering behind callbacks or a global bus.
- Comments should explain invariants, ownership, or non-obvious policy, not
  restate syntax.

## Performance discipline

- Diagnose frame stalls with counts/timings before swapping algorithms.
- Expensive searches must be resumable, budgeted, cached, or explicitly
  staggered across frames.
- Avoid rebuilding static grids/surfaces and reallocating per-cell arrays for
  every actor/target request.
- Avoid whole-registry scans inside another whole-registry scan when a
  reservation/index already owns the relationship.
- Defer entity removals until iteration over registry records is complete.
- Synchronize `CollisionWorld` after accepted movement, spawn, depletion, or
  removal when later systems in the same frame need the new state.
- Never fix a stall by adding an unbounded retry loop or a very large node
  budget. A temporary failure should yield to the next frame.

## Change discipline and definition of done

Before handoff:

1. Re-read the edited call chain and check ownership/dependency direction.
2. Run `rtk git diff --check` and inspect the focused diff.
3. Run verification proportional to the change.
4. Report exactly what was changed, what was run, and any unverified manual
   behavior.
5. Mention newly created/removed runtime entities or assets explicitly.

A change is not complete merely because it compiles. It is complete when the
requested behavior is implemented, the authoritative subsystem owns it, no
unrelated user work was overwritten, and the relevant validators/manual
checks are clear.
