# Rendering Architecture

This document describes the current frame-planning pipeline after LDtk data has been converted into `MapRuntime`.

## Module Boundaries

```mermaid
classDiagram
    class GameManager {
        -buildRenderActors() vector~RenderActor~
        +render(target)
    }

    class MapRenderer {
        +draw(target, map, textures, contextLevel, focusEntity, sceneEntities, renderActors, debugOverlay)
    }

    class RenderScene {
        +map
        +actors
    }

    class RenderTilePartitioner {
        +partition(map) RenderTileLayout
    }

    class RenderPlanner {
        +build(scene) RenderPlan
    }

    class RenderGraph {
        +addNode(node) RenderNodeId
        +addDependency(before, after) bool
        +resolve() vector~DrawCommand~
    }

    class RenderPlan {
        +backgroundTiles()
        +commands()
        +tilesFor(group)
    }

    GameManager --> MapRenderer
    GameManager --> RenderScene : builds RenderActor data
    MapRenderer --> RenderPlanner
    RenderPlanner --> RenderTilePartitioner
    RenderPlanner --> RenderGraph
    RenderPlanner --> RenderPlan
    RenderScene --> MapRuntime
```

## Frame Flow

```mermaid
flowchart TD
    A[GameManager::render] --> B[Build one RenderActor per entity]
    B --> C[MapRenderer::draw]
    C --> D[RenderPlanner::build]
    D --> E[RenderTilePartitioner assigns each tile once]
    E --> F[Detach active ramp portal tiles from their package]
    F --> G[Sort occluder packages by source level and wall offset]
    G --> H[Place every actor in a natural or anchored terrain band]
    H --> I[Add terrain lower bounds and explicit traversal constraints]
    I --> J[Place detached portal tiles between ramp and actor]
    J --> K[Add depth constraints for visually overlapping actors]
    K --> L[Add every non-conflicting terrain upper bound]
    L --> M[RenderGraph topological resolve]
    M --> N[RenderPlan]
    N --> O[Draw background tiles]
    O --> P[Draw ordered occluders, portal tiles, and entities]
```

## Ordering Rules

Terrain packages have a `sourceLevel`, a `targetLevel`, and a wall-bottom `sortY`.
For an actor at render level `L`:

```text
package.sourceLevel <= L
    package is supporting or lower terrain
    package draws before actor

package.sourceLevel == L + 1
    package is a wall rising from the actor's plane
    compare package.sortY with actor.sortY

package.sourceLevel > L + 1
    package is higher terrain
    actor draws before package
```

This rule prevents a neighboring hill-ground tile on the actor's current level from covering the actor while preserving wall-offset occlusion against the next level.

Static and moving entities use the same `RenderActor` path. Visually overlapping entities use global screen-space `sortY`, including entities on different elevation bands. Non-overlapping entities do not create dependencies, so an unrelated tree cannot move a hero across a wall boundary.

Traversal-surface entities are terrain anchored and do not participate in automatic entity-to-entity depth promotion. Their natural wall-offset band remains authoritative; active traversal still supplies an explicit ramp-to-actor constraint.

Terrain lower bounds are hard constraints: supporting terrain must stay behind its actor. The next terrain boundary is an upper bound. If that upper bound conflicts with the visible depth order of overlapping entities, only that actor's upper bound is omitted. Terrain hierarchy and unrelated actors remain unchanged.

## Ramp Rule

Traversal owns movement state and supplies an explicit same-band constraint:

```text
wall A -> ramp anchor -> upper-portal tiles -> traversing actor -> wall B
```

Supplemental LDtk `Tiles` layer visuals that overlap a ramp's upper portal are tagged with that ramp's `RampId`. While traversal is active, only those tagged tiles are detached from their normal occluder package and inserted between the ramp and actor. The rest of the package stays intact. When traversal ends, the tiles return to normal package ownership and the actor returns to its natural terrain band. The planner does not change gameplay, collision, or traversal state.

## Ownership And Lifetime

- `MapRuntime` owns terrain levels, visual tiles, and occluder groups.
- `OccluderGroup::visualTiles` stores non-owning pointers into `MapRuntime::levels`.
- `GameManager` owns all runtime entities.
- `RenderActor`, `RenderScene`, `RenderNode`, and `DrawCommand` contain frame-local non-owning pointers.
- `RenderPlan` is valid for the frame while the map and entities remain alive.

## Validation

`tests/RenderPlannerTests.cpp` verifies:

- terrain package hierarchy
- level 0 actor versus level 1 wall offset
- current-level hill tiles always behind their actor
- level 1 actor versus level 2 wall offset
- global entity depth across levels
- cross-band entity depth only where visual bounds overlap
- ramp actor placement between the ramp's surrounding terrain packages
- upper-portal tile placement behind an actively traversing actor
- terrain-anchored ramps cannot be promoted by nearby upper-level entities

Run all checks with `validate.bat`.
