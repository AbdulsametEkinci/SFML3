# Rendering Architecture

This document describes the level/offset package hierarchy and the traversal anchor policy layered on top of it.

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

    class TerrainPackageHierarchy {
        +build(map, tileLayout) TerrainPackageLayout
    }

    class EntityPackageResolver {
        +resolve(actor, packageLayout, gridSize) optional~NodeIndex~
    }

    class RenderOrderComposer {
        +compose(packageLayout, actors, gridSize) vector~DrawCommand~
    }

    class RenderPlan {
        +backgroundTiles()
        +commands()
        +tilesFor(package)
    }

    OccluderGroupBuilder --> MapRuntime : creates level-local packages
    GameManager --> MapRenderer
    GameManager --> RenderActor : captures level and sort position
    MapRenderer --> RenderPlanner
    RenderPlanner --> RenderTilePartitioner
    RenderPlanner --> TerrainPackageHierarchy
    RenderPlanner --> RenderOrderComposer
    RenderOrderComposer --> EntityPackageResolver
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

A package owns visual tiles from exactly one terrain level. It never imports visual tiles from another level. Its offset is the bottom edge of its lowest wall cell:

```text
package.sortY = (lowestWallGridY + 1) * gridSize
```

All tiles in a package are drawn by one `Occluder` command.

## Package Hierarchy

Independent packages do not form one global flat list. `TerrainPackageHierarchy` builds their physical support relationships.

An upper package becomes a child of a lower package when:

```text
parent.sourceLevel == child.targetLevel
child.wallCells intersects parent.visualCells
```

The child remains a separate package and keeps its own offset. The relationship only states which lower package supports it.

```text
Level-1 package
    Level-2 child package
        Level-2 entities
    Level-1 entities
```

Packages without a physical parent are roots of the virtual plane identified by their `targetLevel`.

## Entity Ownership

Each frame, `GameManager` captures a `RenderActor` containing:

```text
entity pointer
render level
sort position
optional render-after anchor
render bounds
optional traversal foreground cell
```

The sort position uses the collision center on X and the entity's existing `getSortY()` on Y.

`EntityPackageResolver` converts that point to an IntGrid cell. Its baseline owner is the package whose:

```text
package.sourceLevel == actor.level
package.visualCells contains actor.standingCell
```

After finding that baseline, the resolver checks later sibling packages in the same parent plane. If the actor's render bounds overlap one of those packages, the actor is promoted to the latest overlapping sibling. This prevents a neighboring same-level tile from covering a sprite merely because its standing point has not crossed the next grid column. Promotion never crosses into another terrain subtree.

An entity with no baseline owning package belongs to the virtual plane for its render level. Level-0 ground entities normally use this path. Package ownership is recalculated every frame, so moving entities can cross package boundaries without changing ownership state.

## Recursive Order

`RenderOrderComposer` sorts only siblings that share one plane:

```text
wall package: package.sortY
entity:       actor.sortPosition.y
tie:          package before entity
```

When a package is reached, the composer emits:

```text
package tiles
package child packages and entities, recursively
```

The complete subtree is emitted before returning to the parent plane. Therefore an unrelated sibling wall cannot split a package from the terrain or entities it supports.

For example:

```text
Level-1 package offset 448
    Level-2 package offset 320
        Level-2 tree
    Level-1 tree
Level-0 tree sortY 504
Unrelated Level-1 package offset 512
```

This guarantees that once the level-0 tree passes offset `448`, it renders in front of everything supported by that package. The unrelated offset `512` package still renders later without changing the tree relationship.

## Frame Flow

```mermaid
flowchart TD
    A[GameManager captures RenderActors] --> B[MapRenderer]
    B --> C[RenderPlanner]
    C --> D[RenderTilePartitioner assigns each tile once]
    D --> E[TerrainPackageHierarchy links physical parent and child packages]
    E --> F[EntityPackageResolver assigns ordinary actors]
    F --> G[RenderOrderComposer applies active traversal placement]
    G --> H[RenderPlan]
    H --> I[Draw background tiles]
    I --> J[Draw package and entity commands]
```

There is no general-purpose ordering graph, so level/offset ordering cannot form cycles or silently discard constraints.

## Ramp Boundary

Traversal movement, collision, portals, and exit decisions remain owned by `TraversalSystem`. During active traversal it sets the actor's render level to the ramp's upper level and supplies the ramp entity through `renderAfterAnchor`.

`LdtkWorldLoader` also records the IntGrid cell immediately inside the ramp's lower portal. `GameManager` copies that cell into the frame-local `RenderActor`; it does not identify a package or contain map-specific coordinates.

`RenderOrderComposer` treats the active actor as an orphan on the upper-level virtual plane. Therefore ordinary packages from that upper level render below the actor, while packages from the next level retain their normal offset comparison. The ramp entity is relocated immediately below its traversing actors, so its own `sortY` cannot cross them.

There is one data-driven exception. If an upper-level wall package owns the recorded lower-ramp cell, that complete package is relocated immediately in front of the traversal group:

```text
ordinary upper-level packages
ramp
traversing actors
lower-ramp-cell package
that package's child subtree
```

This handles the vertical `[walkable, wall, walkable, wall]` case without a hardcoded map coordinate. The wall between the two walkable cells splits them into independent packages; only the lower package owns the lower-ramp cell and becomes foreground.

LDtk manual `Tiles` never detach from terrain. A manual tile in a package-owned IntGrid cell is drawn with that package, so another entity cannot be inserted between visual layers of the same cell. If several dynamic entities traverse ramps covered by the same package, the package waits until every dependent traversal group has been emitted.

When traversal ends, both the anchor and traversal foreground cell disappear from the next frame's `RenderActor`. All entities and packages then use the ordinary ownership and offset rules again. The policy is identical for the hero and AI-controlled dynamic entities.

## Ownership And Lifetime

- `MapRuntime` owns terrain levels, visual tiles, and occluder packages.
- `OccluderGroup::visualTiles` stores non-owning pointers into `MapRuntime::levels`.
- `TerrainPackageLayout` owns frame-local hierarchy nodes containing package pointers.
- `GameManager` owns runtime entities.
- `RenderActor` and `DrawCommand` contain frame-local non-owning pointers.
- `RenderPlan` is valid while the map and entities remain alive.

## Validation

`tests/RenderPlannerTests.cpp` verifies:

- wall stacks stop at empty cells and unrelated walls
- an intervening wall splits the exact `[walkable, wall, walkable, wall]` ramp stack
- packages contain tiles from only their source level
- separate wall faces remain separate packages
- sibling packages use their own wall offsets
- every visual tile has one stable owner
- level-0 actors compare level-1 sibling offsets independently
- level-1 actors compare level-2 sibling offsets
- entities in one package plane use `sortY`
- an entity cannot cross an unpassed supporting wall
- nested level-2, level-1, and level-0 trees render in global visual order
- an unrelated sibling package cannot split a supporting subtree
- a same-level actor can move beyond a visually overlapping later sibling without changing standing cells
- an active traversal actor occupies the upper-level virtual plane
- the ramp renders immediately below its active traversal actors
- only the package owning the lower-ramp cell renders in front of traversal
- manual tiles remain atomically owned by that package
- a shared foreground package waits for every traversing dynamic entity

Run all checks with `validate.bat`.
