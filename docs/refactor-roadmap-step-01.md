# Refactor Roadmap Step 01: Architecture Invariants

> Historical baseline: this snapshot predates the unified `RenderActor`/`RenderGraph` pipeline. See `docs/rendering-oop.md` for the current rendering architecture.

This document is the first refactor step. It records the current architecture and the behavior boundaries that later refactors must preserve.

No source code, project file, asset, gameplay rule, rendering rule, collision rule, or traversal rule is changed by this step.

## Goal

Create a stable reference for incremental refactoring.

Future changes should be judged against these invariants before they are implemented and after they compile.

## Modified Subsystem

Documentation only.

Runtime subsystems are unchanged:

- `Core`
- `Map`
- `Entity`
- `Physics`
- `Utility`
- rendering planner classes
- LDtk asset loading
- collision masks
- traversal surfaces
- occluder generation

## Safety Rationale

This step is safe because it only adds a Markdown document.

It does not:

- alter public APIs
- rename files
- change build configuration
- change entity behavior
- change LDtk parsing
- change collision
- change traversal
- change render ordering
- change texture loading
- change animation playback

## Current Architecture Snapshot

```text
main.cpp
  -> GameManager
      -> LdtkWorldLoader
          -> SimpleJson
          -> MapRuntime
          -> TerrainAlgorithms
              -> CollisionMaskBuilder
              -> OccluderGroupBuilder
      -> TextureManager
      -> EntityFactory
          -> Hero
          -> SceneEntity
      -> TraversalSystem
      -> GridCollision
      -> MapRenderer
          -> RenderPlanner
              -> OcclusionOwnershipResolver
              -> RenderCommandBuilder
              -> PackageRenderListBuilder
              -> RenderOrderPolicy
```

## Runtime Invariants

### Boot

- `main.cpp` owns the SFML window and main loop.
- `GameManager::initialize()` is the runtime composition root.
- `LdtkWorldLoader::loadFromFile()` produces `MapRuntime` and `HeroSpawn`.
- `EntityFactory` creates the runtime hero and scene entities.
- `GameManager` owns the hero and all scene entities.
- `TraversalSystem` stores non-owning pointers to traversal-capable `SceneEntity` instances owned by `GameManager`.

### LDtk Loading

- LDtk IntGrid layers named `Level_N` become `TerrainLevel` entries.
- IntGrid values classified as ground become walkable.
- IntGrid values classified as walls become walls.
- LDtk entity layers are assigned to gameplay levels by exported layer stack order.
- There must be exactly one `Hero`.
- `Ramp` entities generate traversal surfaces.
- Tileset enum tags containing collision metadata generate entity collision areas.

### Collision

- Movement is resolved separately along X and Y.
- Entity movement uses the collision mask for the entity's current level.
- Out-of-bounds cells are non-walkable.
- Non-walkable or blocked cells reject movement.
- Blocking scene entities reject movement when on the same current level.
- Traversal ground barriers are checked in addition to grid collision.

### Traversal

- Traversal is entered through registered ramp surfaces.
- Active traversal overrides normal map collision movement for that frame.
- Traversal may change an entity's current level when exiting the surface.
- Traversal contributes render anchoring through `renderAfterAnchor`.

### Rendering

- Base visual tiles are drawn first unless owned by an occluder package.
- Occluder packages own selected visual tiles and sometimes entities.
- Render commands are sorted by level, sort Y, band, group, within-group order, and stable order.
- `RenderOrderPolicy` is the source of truth for render ordering.
- Debug rendering is optional and must not affect gameplay state.

### Animation

- Entity animation updates are driven by current velocity.
- `Animation::Player` owns playback state but not texture lifetime.
- Texture lifetime is held by `TextureManager` through shared texture handles.

## Before Dependency Diagram

This is the dependency state before Step 01.

```text
docs/rendering-oop.md

Source code dependencies:

Core -> Map
Core -> Entity
Core -> Physics
Map -> Utility
Map -> Entity
Entity -> Map
Physics -> Entity
Physics -> Map
```

## After Dependency Diagram

This is the dependency state after Step 01.

```text
docs/rendering-oop.md
docs/refactor-roadmap-step-01.md

Source code dependencies:

Core -> Map
Core -> Entity
Core -> Physics
Map -> Utility
Map -> Entity
Entity -> Map
Physics -> Entity
Physics -> Map
```

No source dependency changed.

## Approval Gate

Stop after this step.

Next recommended step, after approval: add validation or characterization checks around the existing `--validate-map` and `--validate-runtime` paths before moving behavior-sensitive code.
