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
    E --> F[Sort occluder packages by source level and wall offset]
    F --> G[Place every actor in a natural or anchored terrain band]
    G --> H[Add terrain lower bounds and explicit traversal constraints]
    H --> I[Add depth constraints for visually overlapping actors]
    I --> J[Add every non-conflicting terrain upper bound]
    J --> K[RenderGraph topological resolve]
    K --> L[RenderPlan]
    L --> M[Draw background tiles]
    M --> N[Draw ordered occluders and entities]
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

Terrain lower bounds are hard constraints: supporting terrain must stay behind its actor. The next terrain boundary is an upper bound. If that upper bound conflicts with the visible depth order of overlapping entities, only that actor's upper bound is omitted. Terrain hierarchy and unrelated actors remain unchanged.

## Ramp Rule

Traversal owns movement state and supplies an explicit same-band constraint:

```text
wall A -> ramp anchor -> traversing actor -> wall B
```

While traversal is active, the actor uses the ramp anchor's terrain band and renders immediately in front of the ramp anchor. The actor's gameplay, collision, and render levels are not changed by the planner. When traversal ends, the constraint disappears and the actor returns to its natural terrain band. Upper portal tiles remain ordinary terrain package tiles.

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

Run all checks with `validate.bat`.
