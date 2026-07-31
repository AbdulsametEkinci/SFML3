# SFML3 Codebase Overview

> Architecture overview. Detailed rendering invariants and diagrams are in `docs/rendering-oop.md`.

This document summarizes the current architecture of the SFML3 custom 2.5D/isometric engine. It is written as context for discussing ramp, collision, traversal, and render sorting behavior with another model or engineer.

## Current State

Collision presets are selected directly from entity identifiers. Rendering uses the package hierarchy described below; active traversal relocates the ramp and marked upper-portal cell visuals around an otherwise ordinary upper-level actor.

## High-Level Architecture

```text
main
  -> GameManager
      -> LdtkWorldLoader
          -> MapRuntime
              -> TerrainLevels
              -> VisualTiles
              -> EntitySpawns
              -> CollisionMasks
              -> OccluderGroups
      -> TextureManager
      -> EntityFactory
          -> Hero
          -> SceneEntity
      -> TraversalSystem
      -> EntityMovementResolver
      -> MapRenderer
          -> RenderPlanner
              -> RenderTilePartitioner
              -> TerrainPackageHierarchy
              -> RenderOrderComposer
                  -> EntityPackageResolver
```

## Runtime Boot Flow

`GameManager::initialize()` is the main boot path.

1. Calls `LdtkWorldLoader::loadFromFile("Assets/map.ldtk", m_map, heroSpawn)`.
2. The loader reads LDtk JSON and fills `MapRuntime`.
3. `GameManager` gathers required tileset IDs from:
   - hero spawn
   - visual tiles
   - entity spawns
4. `TextureManager` loads all required textures.
5. Hero animation textures and scene entity animation textures are loaded.
6. `EntityFactory` creates the `Hero`.
7. `EntityFactory` creates each `SceneEntity`.
8. Entities with traversal surfaces are registered into `TraversalSystem`.

## LDtk Loading

Main file:

```text
src/Map/LdtkWorldLoader.cpp
```

The loader performs these responsibilities:

1. Resolves the LDtk path and project root using `LdtkPathResolver`.
2. Reads LDtk tileset definitions.
3. Reads `IntGrid` layer definitions named `Level_N`.
4. Converts LDtk raw IntGrid values into runtime `TerrainCell` roles.
5. Reads terrain layer instances into runtime `TerrainLevel` objects.
6. Reads auto-layer tiles into `VisualTile` objects.
7. Reads entity instances into `HeroSpawn` and `EntitySpawn`.
8. Creates ramp traversal geometry for `Ramp` entities.
9. Builds collision masks.
10. Builds occluder groups.

### Cell Classification

LDtk raw cell values are classified by identifier/group:

```text
raw value 0       -> Empty
group "Walls"    -> Wall
identifier wall* -> Wall
identifier ground contains "ground" -> Walkable
otherwise        -> Empty
```

### Entity Layer Level Inference

`parseEntitySpawns()` determines an entity layer's gameplay level by looking at LDtk layer stack order.

The function:

```text
inferEntityLayerLevelFromStack()
```

finds the first `Level_N` layer behind the entity layer in the exported LDtk stack.

### Collision Presets

LDtk enum tag collision parsing has been removed.

Current collision is selected directly by entity identifier in:

```text
collisionAreaForEntity()
```

Current presets:

```text
Hero / AI_Unit:
  shape: ellipse
  frame: 192 x 192
  margins: left 72, right 72, top 112, bottom 48
  current logged local rect: (24, 64, 48, 32)

Sheep:
  shape: ellipse
  frame: 128 x 128
  margins: left 44, right 44, top 64, bottom 44
  current logged local rect: (12, 32, 40, 20)

Tree:
  shape: ellipse
  frame: 192 x 256
  margins: left 64, right 64, top 208, bottom 16
  current logged local rect: (32, 176, 64, 32)

Ramp:
  shape: rectangle
  local rect: full entity tile rect

RampOut:
  shape: rectangle
  local rect: full entity tile rect
  blocksMovement: false

Unknown entity:
  shape: rectangle
  fallback rect based on tile size
```

### Ramp Traversal Surface

Only `Ramp` creates a `TraversalSurface`.

`makeTraversalSurface()` builds:

```text
sideA
sideB
entrance
exit
offset
ground
bounds
```

`RampOut` does not create a traversal surface.

## MapRuntime

Main data file:

```text
src/Map/MapRuntime.hpp
```

Important runtime structures:

```text
TerrainLevel
  index
  identifier
  width / height / gridSize
  cells: TerrainCell[]
  visualTiles: VisualTile[]

TerrainCell
  rawValue
  identifier
  role: Empty / Walkable / Wall

VisualTile
  levelIndex
  tilesetUid
  position
  textureRect
  cell
  stableOrder

CollisionMask
  width / height
  walkable[]
  blocked[]

EntitySpawn / HeroSpawn
  position
  standingPoint
  currentLevel
  tilesetUid
  textureRect
  scale
  collisionShape
  collisionLocalRect
  traversalSurface optional
  blocksMovement

OccluderGroup
  targetLevel
  sourceLevel
  wallCells
  visualCells
  visualTiles
  sortY
  stableOrder
```

## Entity System

Main classes:

```text
BaseEntity
Hero
SceneEntity
EntityFactory
CollisionBody
SpriteRenderer
Animation::Player
WanderController
```

`BaseEntity` defines the shared runtime API:

```text
update()
draw()
getWorldCollisionRect()
getCollisionShape()
getSortY()
getCurrentLevel()
setCurrentLevel()
blocksMovement()
```

### Hero

`Hero` owns:

```text
SpriteRenderer
CollisionBody
Animation::Player
currentLevel
velocity
speed
animation set
```

Hero sort Y is calculated from collision rect center:

```text
sortY = collisionRect.y + collisionRect.height * 0.5
```

Hero collision currently uses scale `{1, 1}`.

### SceneEntity

`SceneEntity` owns:

```text
identifier
currentLevel
SpriteRenderer
CollisionBody
scale
standingLocalOffset
optional TraversalSurface
Animation::Player
velocity
speed
blocksMovement
```

Scene entity sort Y:

```text
sortY = position.y + standingLocalOffset.y
```

For ramps, `standingPoint` is adjusted to the traversal offset midpoint.

### EntityFactory

`EntityFactory` creates:

```text
Hero
SceneEntity
```

Special entity configuration:

```text
Sheep:
  speed 70
  idle + move animation

AI_Unit:
  speed 115
  warrior idle + run animation

Tree:
  idle animation

Generic:
  no special config
```

## Update Flow

Main file:

```text
src/Core/GameManager.cpp
```

Per frame:

```text
GameManager::update(dt)
  read keyboard input
  normalize movement vector
  set hero velocity
  EntityMovementResolver.moveDynamicEntity(hero)
  hero.update(dt)

  for each wandering entity:
    WanderController.update()
    EntityMovementResolver.moveDynamicEntity(wanderer, extraBlocker=hero)

  update all scene entities
```

## Movement and Collision Flow

Main files:

```text
src/Physics/EntityMovementResolver.cpp
src/Physics/GridCollision.cpp
src/Physics/TraversalSystem.cpp
```

Movement order:

```text
EntityMovementResolver::moveDynamicEntity()
  1. if TraversalSystem::moveIfActive() succeeds:
       movement handled on active ramp
       return

  2. if TraversalSystem::tryEnter() succeeds:
       entity enters ramp traversal
       return

  3. else:
       normal map collision on current level
```

Normal map collision:

```text
moveEntityWithMapCollision()
  try X movement
    if cannot occupy -> rollback X
  try Y movement
    if cannot occupy -> rollback Y
```

`canOccupyMapCollision()` checks:

```text
GridCollision::canOccupyWorldArea()
AND
not TraversalSystem::hitsGroundBarrier()
```

## GridCollision

Main file:

```text
src/Physics/GridCollision.cpp
```

Responsibilities:

1. Convert entity collision rect into grid cell range.
2. Check map walkability/blocking.
3. Check rectangle/ellipse collision against cells.
4. Check collision against blocking scene entities.
5. Support axis-separated movement helpers.

Supported collision shapes:

```text
Rectangle
Ellipse
```

For ellipse collision, the system uses:

- ellipse vs cell rectangle test
- ellipse vs rectangle test
- ellipse vs ellipse sampled overlap test

Map occupancy fails when:

```text
outside collision mask
invalid mask index
intersecting cell is not walkable
intersecting cell is blocked
overlaps same-level blocking scene entity
overlaps optional extra blocker
```

## Collision Mask Generation

Main file:

```text
src/Map/CollisionMaskBuilder.cpp
```

Each `TerrainLevel` gets one `CollisionMask`.

Generation:

```text
buildLevelMask(level)
  fillBaseTerrain(level, mask)
  blockUpperLevelTerrain(level, mask)
```

Base terrain:

```text
walkable[idx] = TerrainCell is walkable
blocked[idx]  = TerrainCell is wall
```

Upper-level blocking:

```text
for current level:
  find upper level = current level + 1
  collect upper wall faces
  block wall face cells in current level mask
  block some roof cells behind wall
```

This means lower-level collision is affected by the wall/roof geometry of the level above it.

## Traversal / Ramp System

Main file:

```text
src/Physics/TraversalSystem.cpp
```

The traversal system stores:

```text
m_surfaces: SceneEntity* ramps
m_active: map<BaseEntity*, ActiveTraversal>
```

Only entities with `TraversalSurface` are registered as ramp surfaces.

### Try Enter

`TraversalSystem::tryEnter()`:

```text
if no velocity:
  no entry

candidateCollision = current collision translated by velocity * dt
candidateCenter = center of candidate collision

for each ramp surface:
  require candidate collision overlaps ramp bounds
  require candidate collision overlaps ramp polygon

  if entity level == lowerLevel:
    candidate must be below offset
    candidate must touch/cross entrance
    movement must go toward ramp interior

  else if entity level == lowerLevel + 1:
    candidate must be above offset
    candidate must touch/cross exit
    movement must go toward ramp interior
```

The upper-level entry offset check is:

```text
pointIsAboveOffset(surface, candidateCenter)
```

This is important for the ramp bug where a hero on the upper level should not enter the ramp walkable area unless they are on the correct side of the offset.

### Active Ramp Movement

When traversal is active:

```text
moveIfActive()
  get active ramp anchor
  get world traversal surface
  moveOnSurface()
  updateExit()
```

`moveOnSurface()`:

```text
try X movement
  reject if collision hits side wall
try Y movement
  reject if collision hits side wall
```

Current active ramp movement checks ramp side walls only. It does not currently use map collision overrides or RampOut-specific transition logic.

### Exit Logic

`updateExit()`:

```text
set entity currentLevel to lowerLevel

if entity still overlaps ramp polygon:
  stay active

if outside through exit:
  set level to upperLevel
  end traversal

if outside through entrance:
  set level to lowerLevel
  end traversal

otherwise:
  restore entryLevel
  end traversal
```

### Traversal Render Policy

When traversal is active:

```text
TraversalSystem::renderAfterAnchor(entity)
```

returns the active ramp entity while the dynamic entity is traversing.

`GameManager::buildRenderActors()` stores that non-owning pointer in `RenderActor::renderAfter`. The actor retains ordinary upper-level package ownership; `RenderOrderComposer` relocates the ramp immediately before the actor.

## Rendering Overview

Main file:

```text
src/Map/MapRenderer.cpp
```

Render flow:

```text
GameManager::render()
  buildRenderActors()
  MapRenderer::draw()
    RenderPlanner::build()
    draw all visual tiles not owned by package
    draw sorted render commands
    optional debug overlay
```

Render actors include:

```text
entity
level
sort position
optional render-after anchor
render bounds
optional traversal RampId
```

For every dynamic entity:

```text
renderAfter = TraversalSystem::renderAfterAnchor(entity)
```

When traversal is inactive, `renderAfter` and the active RampId are null and ordinary package ownership applies.

## Occluder Package Algorithm

This is the largest algorithm in the project.

Main files:

```text
src/Map/TerrainGeometry.cpp
src/Map/OccluderGroupBuilder.cpp
src/Map/RenderTilePartitioner.cpp
src/Map/TerrainPackageHierarchy.cpp
src/Map/EntityPackageResolver.cpp
src/Map/RenderOrderComposer.cpp
```

Purpose:

```text
Group wall/roof/stack tiles into packages so they can render as one occluding unit.
Then place packages, scene entities, and dynamic entities into one sorted draw command list.
```

### Terrain Geometry Helpers

`TerrainGeometry.cpp` provides:

```text
collectWallComponents()
collectWallFaces()
collectRoofCellsAboveWallGroup()
collectNonEmptyStackCellsAboveWallGroup()
collectNonEmptyComponents()
buildStackBoundsAboveWallGroup()
componentTouchesAnyCell()
componentTouchesStackBounds()
appendVisualTilesForCells()
```

Important distinction:

```text
collectWallComponents()
  collects connected wall components using BFS

collectWallFaces()
  collects horizontal wall runs row-by-row
```

The occluder builder currently uses horizontal wall faces, not full connected wall components.

### OccluderGroupBuilder

For each level above 0:

```text
for each horizontal wall face:
  create OccluderGroup
```

Each group:

```text
targetLevel = level.index - 1
sourceLevel = level.index
wallCells = wall face cells
sortY = (maxWallY + 1) * gridSize
stableOrder = increasing counter
```

Visual cells include:

```text
wall face cells
consecutive non-empty cells directly above each wall cell
```

Collection stops at an empty cell or at a different wall face. The package stores pointers to visual tiles from its own source level only.

### RenderPlanner

`RenderPlanner::build()`:

```text
partition every visual tile between background and one package
build the physical package hierarchy
assign every render actor to a package or virtual level plane
recursively compose package and entity commands
return RenderPlan
```

### RenderTilePartitioner

Every `VisualTile` receives exactly one frame-local owner. Unclaimed tiles become background tiles. Claimed tiles are grouped under one `OccluderGroup`; a native source-level claim wins over a cross-package claim, followed by stable package order.

Manual LDtk `Tiles` are part of `TerrainLevel::visualTiles`. A tile beside an upper portal marks every generated and manual visual in that IntGrid cell with the same RampId. The complete cell stack remains package-owned while inactive and moves as one contiguous traversal exception while active.

### TerrainPackageHierarchy

Packages remain independent nodes. A source-level `N + 1` package becomes the child of a source-level `N` package when its wall cells overlap that lower package's visual cells. The strongest overlap wins, then stable package order breaks ties.

Packages without a physical parent become roots in the virtual plane identified by `targetLevel`.

If active traversal temporarily detaches every visual from a package, its empty frame-local entry remains in the hierarchy so actor depth ownership is not lost.

### EntityPackageResolver

An actor's standing point is the collision center on X and `getSortY()` on Y. The baseline owner is a package whose source level matches the actor's render level and whose visual cells contain that standing cell.

Normal actors may be promoted to a later sibling package in the same parent plane when their render bounds overlap it.

### RenderOrderComposer

The composer recursively sorts only content sharing one plane:

```text
package: package.sortY
actor:   actor.sortPosition.y
tie:     package before actor
```

Emitting a package first emits its single `Occluder` command, then recursively emits its child packages and owned actors. A complete supported subtree therefore stays together. For an active actor, the composer emits its relocated ramp immediately before it and the marked upper-portal cell visuals immediately after it.

## Current Ramp Sorting Model

Current ramp rendering preserves ordinary upper-level actor ownership and uses the ramp entity as an explicit relation:

```text
if entity is actively traversing a ramp:
  renderLevel is the ramp's upperLevel
  resolve ordinary upper-level package ownership
  relocate the ramp immediately before the entity
  emit marked upper-portal cell visuals immediately after the entity
else:
  use normal package ownership and visual-overlap promotion
```

For a ramp between two upper-level wall packages, the intended active order is:

```text
ordinary upper-level package content
ramp
traversing entity
marked upper-portal L1HG cell visuals
```

Traversal end removes the anchor and active RampId on the same frame. The next frame restores ordinary ramp and portal-cell ownership.

## Ramp Design Question

Physics and rendering remain separate concerns: `TraversalSystem` owns movement and level transitions and exposes the active ramp entity and RampId to rendering. The current model adds no RampOut entity or exit-zone state.

## Debug Overlay

F3 toggles debug overlay.

`MapDebugRenderer` can visualize:

```text
collision masks
entity collision shapes
traversal surfaces
active traversal overlap
```

For ramp debugging, F3 is important because it shows the green walkable area/collision/traversal lines.

## Key Files

```text
src/Core/GameManager.cpp
  boot, update loop, render call, dynamic actor creation

src/Map/LdtkWorldLoader.cpp
  LDtk JSON -> MapRuntime/HeroSpawn/EntitySpawn

src/Map/MapRuntime.hpp
  runtime data model

src/Map/CollisionMaskBuilder.cpp
  TerrainLevel -> CollisionMask

src/Map/OccluderGroupBuilder.cpp
  terrain wall/roof stacks -> OccluderGroup packages

src/Map/RenderPlanner.cpp
  high-level render plan assembly

src/Map/RenderTilePartitioner.cpp
  assigns every visual tile to background or one occluder package

src/Map/TerrainPackageHierarchy.cpp
  links physically supported packages into independent subtrees

src/Map/EntityPackageResolver.cpp
  resolves actor baseline ownership and optional footprint promotion

src/Map/RenderOrderComposer.cpp
  recursively composes package and entity commands

src/Physics/TraversalSystem.cpp
  ramp entry, ramp active movement, ramp exit

src/Physics/EntityMovementResolver.cpp
  movement pipeline

src/Physics/GridCollision.cpp
  map collision + entity collision

src/Entity/EntityFactory.cpp
  runtime entity creation and animation setup

src/Entity/Hero.cpp
  hero entity behavior

src/Entity/SceneEntity.cpp
  scene entity behavior
```

## Concise Problem Statement for Ramp Discussion

The engine currently has one major rendering algorithm:

```text
collect wall/roof/stack occluder packages
partition visual tiles
build physical package hierarchy
resolve actor ownership
recursively order each virtual level plane by offset
```

Ramp traversal changes movement through `TraversalSystem`; rendering receives the active ramp entity and RampId as traversal metadata.

The engine already distinguishes the following entity depth states:

```text
collision/current level
render level
active traversal state
```

During ordinary movement, collision and render levels agree. During traversal, `TraversalSystem` keeps movement in its transition state and assigns the upper render level. Rendering keeps that ordinary upper-level actor position, then places the ramp below and the marked portal cell above it.

The portal visual override is frame-local. Runtime terrain/package ownership is not mutated.
