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
    F --> G[Place every actor in an elevation-relative terrain band]
    G --> H[Add explicit entity constraints such as ramp anchor before actor]
    H --> I[RenderGraph topological resolve]
    I --> J[RenderPlan]
    J --> K[Draw background tiles]
    K --> L[Draw ordered occluders and entities]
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

Entities use global screen-space `sortY` when they occupy the same terrain band. Static and moving entities use the same `RenderActor` path.

## Ramp Rule

Traversal owns movement state and supplies only an entity-to-entity render constraint:

```text
ramp anchor -> traversing actor
```

The constraint does not copy the ramp's terrain band, level, or depth into the actor. The actor keeps the terrain band computed from its own `renderLevel` and `sortY`. Upper portal tiles remain normal terrain package tiles; they are not moved into a frame-global background list.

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
- ramp constraints do not replace the traversing actor's terrain band

Run all checks with `validate.bat`.
