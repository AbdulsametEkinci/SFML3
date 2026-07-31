# Rendering Architecture

This document describes the level/offset render-order foundation. Ramp-specific render placement is intentionally outside this layer and will be added as a separate policy.

## Module Boundaries

```mermaid
classDiagram
    class GameManager {
        -buildRenderActors() vector~RenderActor~
        +render(target)
    }

    class OccluderGroupBuilder {
        +build() vector~OccluderGroup~
    }

    class MapRenderer {
        +draw(...)
    }

    class RenderPlanner {
        +build(scene) RenderPlan
    }

    class RenderTilePartitioner {
        +partition(map) RenderTileLayout
    }

    class TerrainPackageOrder {
        +order(map, layout) vector~OccluderGroup*~
    }

    class EntityRenderBandResolver {
        +resolve(actor, packages) size_t
    }

    class RenderOrderComposer {
        +compose(packages, actors) vector~DrawCommand~
    }

    class RenderPlan {
        +backgroundTiles()
        +commands()
        +tilesFor(package)
    }

    OccluderGroupBuilder --> MapRuntime : creates level-local packages
    GameManager --> MapRenderer
    GameManager --> RenderActor : captures level and sortY
    MapRenderer --> RenderPlanner
    RenderPlanner --> RenderTilePartitioner
    RenderPlanner --> TerrainPackageOrder
    RenderPlanner --> RenderOrderComposer
    RenderOrderComposer --> EntityRenderBandResolver
    RenderPlanner --> RenderPlan
```

## Wall Packages

`OccluderGroupBuilder` creates one package for each horizontal wall face on an LDtk terrain level.

For every wall cell in that face, the builder walks upward in the same grid column. It includes consecutive non-empty IntGrid cells and stops at the first empty cell or at another wall that is not part of the original face.

```text
walkable  <- included
walkable  <- included
wall      <- package anchor
```

A package owns visual tiles from exactly one terrain level. It never imports a connected component from another level. Its offset is the bottom edge of its lowest wall cell:

```text
package.sortY = (lowestWallGridY + 1) * gridSize
```

All tiles in a package are drawn by one `Occluder` command, so no entity can split the package internally.

## Terrain Order

`TerrainPackageOrder` produces one deterministic package sequence:

```text
sourceLevel -> wall offset -> stable order
```

Therefore every level-1 package is ordered before every level-2 package, regardless of screen Y. Packages on the same level use their own wall offsets and remain independent.

## Entity Bands

Each `RenderActor` is frame-local input containing only:

```text
entity pointer
render level
sortY
```

`EntityRenderBandResolver` inserts an actor into exactly one gap between the ordered terrain packages. For an actor on level `L`:

```text
package.sourceLevel <= L
    package is supporting or lower terrain
    package renders before actor

package.sourceLevel == L + 1
    compare package.sortY with actor.sortY
    package.sortY <= actor.sortY means package renders before actor

package.sourceLevel > L + 1
    actor renders before package
```

Only the first level above the actor participates in wall-offset comparison. Lower/supporting levels are always behind the actor; levels above `L + 1` are always in front.

## Entity Order

`RenderOrderComposer` groups actors by their resolved terrain band. Actors in the same band use `sortY`, then level, then stable input order. Actors in different bands do not receive a direct entity-to-entity rule.

This makes terrain placement authoritative: entity depth can order two actors that already share a terrain gap, but it cannot pull either actor across a wall package.

## Frame Flow

```mermaid
flowchart TD
    A[GameManager captures RenderActors] --> B[MapRenderer]
    B --> C[RenderPlanner]
    C --> D[RenderTilePartitioner assigns each tile once]
    D --> E[TerrainPackageOrder sorts level then offset]
    E --> F[EntityRenderBandResolver selects one band per actor]
    F --> G[RenderOrderComposer sorts actors inside each band]
    G --> H[RenderPlan]
    H --> I[Draw background tiles]
    I --> J[Draw interleaved package and entity commands]
```

There is no dependency graph in this foundation, so base level/offset ordering cannot form cycles or silently discard constraints.

## Ramp Boundary

Traversal movement, collision levels, render-level state, portals, and ramp geometry remain unchanged. This foundation does not add ramp anchor or RampOut tile exceptions. Those rules belong in a later traversal render policy that must consume the stable terrain bands without changing their calculation.

## Ownership And Lifetime

- `MapRuntime` owns terrain levels, visual tiles, and occluder packages.
- `OccluderGroup::visualTiles` stores non-owning pointers into `MapRuntime::levels`.
- `GameManager` owns runtime entities.
- `RenderActor` and `DrawCommand` contain frame-local non-owning pointers.
- `RenderPlan` is valid while the map and entities remain alive.

## Validation

`tests/RenderPlannerTests.cpp` verifies:

- wall stacks stop at empty cells and unrelated walls
- packages contain tiles from only their source level
- separate wall faces remain separate packages
- package order is level first, then wall offset
- every visual tile has one stable owner
- level-0 actors compare every level-1 package independently
- level-1 actors compare only level-2 wall offsets
- same-band entities use `sortY`
- entity depth cannot cross a terrain package

Run all checks with `validate.bat`.
