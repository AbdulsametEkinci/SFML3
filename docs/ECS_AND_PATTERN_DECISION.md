# ECS and gameplay pattern decision

Status: accepted on 2026-08-20.

## Decision

Keep `EntityRegistry` as the runtime ownership boundary and keep the current
component aggregate storage for now. Do not migrate this branch to an
archetype ECS or sparse-set implementation.

This is a storage decision, not a retreat from component/system design. The
gameplay contracts are already ECS-shaped: systems own behavior, entities own
named component state, cross-system references use `EntityId`, physics uses
narrow body views/results, and presentation consumes immutable snapshots.
Changing storage later will not require changing those boundaries.

## Evidence

The complete map validation currently builds 26 runtime entities and 6 ramps.
The relevant access patterns are:

| Consumer | Current query | Frequency |
| --- | --- | --- |
| Action, movement, and controls | Resolve a small number of `EntityId` values | Per request |
| Collision | Build one narrow `CollisionBodyView` list | Once per simulation frame, then synchronized after accepted movement |
| Entity state and external motion | Linear scan of eligible components | Once per simulation frame |
| Combat and construction | Linear candidate scan when an action is requested | On attack/build request |
| Presentation | Build render, world-UI, debug, and camera projections in one registry scan | Once per simulation frame |

At this size there is no measured storage or cache bottleneck. A full ECS
would add entity generations, component-pool lifetime rules, join/query
machinery, and structural-change handling without addressing an observed
problem.

`std::unique_ptr<BaseEntity>` also gives current per-frame component views
stable addresses. The registry remains the single owner. Presentation no
longer depends on this representation because `WorldSnapshotBuilder` is the
only presentation boundary that reads it.

## Pattern choices

Use the smallest pattern that matches an existing variation:

- **Intent/request objects:** `MoveIntent`, `AttackIntent`, `BuildIntent`, and
  `LevelOverrideIntent` carry typed requests and `EntityId`. They are not
  classic executable Command objects because execution, validation, and
  ordering belong to the systems in `SimulationPipeline`. Add command history
  or undo only if gameplay later requires it.
- **Value-state machines:** application scene, action, animation playback,
  facing, and ramp traversal state remain explicit values with focused
  transition systems. No class hierarchy is needed for boolean-like states.
- **Factory and builder:** `EntityFactory`, `WorldBootstrap`, render-scene
  builders, and `WorldSnapshotBuilder` translate definitions into owned
  runtime data or immutable read models.
- **Flyweight catalogs:** visual clips, UI skins, collision, movement, combat,
  and archetype definitions are shared immutable catalog data. Runtime
  component state is never placed in a flyweight.
- **Direct orchestration:** `SimulationPipeline` calls systems in authoritative
  order. Do not replace this with a global event bus; events become useful
  only for cross-boundary facts such as damage notifications or completed
  construction.
- **Strategy only for real variants:** introduce a strategy interface when
  targeting, AI, or collision policy has multiple runtime-swappable
  implementations. A single implementation stays a normal function/system.

## Reassessment triggers

Reopen the storage decision only after profiling, or when one of these
requirements appears:

- active entity counts reach the thousands;
- component scans or cache misses are a measured frame-time hotspot;
- frequent spawn/despawn makes stable-address aggregate storage costly;
- systems need dense component-only iteration or parallel scheduling;
- streamed chunks require bulk activation/deactivation of entity sets.

If triggered, migrate storage behind the existing contracts in this order:

1. Add generation-checked `EntityId` resolution.
2. Move the hottest component to a dense pool while retaining system APIs.
3. Add explicit queries for proven multi-component joins.
4. Migrate remaining components incrementally; do not rewrite gameplay,
   physics, and rendering together.

## Consequences

- The current branch finishes separation of concerns without an unnecessary
  second rewrite.
- `BaseEntity` remains transitional storage, not a behavior superclass.
- Linear scans are accepted deliberately for the current workload.
- Presentation, physics, and authored-data boundaries are already independent
  of a future storage choice.
