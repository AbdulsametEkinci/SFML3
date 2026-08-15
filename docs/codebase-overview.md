# SFML3 Wall-Band Rendering Test

This branch contains a minimal playable rendering test for the new wall-band sorting model.

## Active test path

```text
main
  -> GameManager
      -> LdtkWorldLoader
          -> MapRuntime
      -> LdtkVisualSceneLoader
          -> LdtkVisualScene
      -> EntityFactory
          -> Hero
          -> SceneEntity
      -> WaypointController (Sheep)
      -> RenderActorRegistry
      -> WorldRenderer
          -> FrameRenderPlanner
              -> EntityRenderPartBuilder
              -> RenderPartPlaneResolver
              -> RenderPlanComposer
          -> SfmlDrawExecutor
          -> TextureStore

PreparedRenderWorldBuilder (initialization only)
  -> TerrainSortLayoutBuilder
  -> TerrainTilePartitioner
```

## LDtk boundary

`LdtkWorldLoader` reads the `Level_N` IntGrid layers and entity layers from `Assets/map.ldtk`.

The runtime keeps only gameplay data:

- IntGrid cell value, identifier, and role;
- level dimensions and grid size;
- collision masks;
- entity position, collision body, level, and movement flags;
- ramp traversal geometry and transition metadata.

LDtk entity tile rectangles are read only as temporary authoring metadata for deriving collision and ramp geometry. They are not stored in `MapRuntime`.

## Entity boundary

`BaseEntity` exposes position, collision state, collision geometry, current level, update, and movement blocking behavior.

`Hero` adds input velocity and speed. `SceneEntity` adds an identifier, optional ramp surface, optional RampId, velocity, speed, and blocking behavior. Entity creation does not require asset resources.

## Collision

`CollisionMaskBuilder` produces one mask per IntGrid gameplay level. `GridCollision` checks map cells and blocking scene entities. `EntityMovementResolver` resolves movement independently along X and Y and delegates active ramp movement to `TraversalSystem`.

These systems are retained, but `GameManager` deliberately bypasses them in the current visual test.

The authored collision profiles are also retained in `LdtkWorldLoader`:

- Hero and AI unit: ellipse derived from the 192 x 192 frame margins;
- Sheep: ellipse derived from the 128 x 128 frame margins;
- Tree: ellipse derived from the 192 x 256 frame margins;
- Castle: authored ellipse from center, bottom offset, and radii;
- Ramp and RampOut: full entity rectangle;
- unknown entities: proportional rectangle fallback.

This profile-selection code has not been changed by the rendering refactor. It is a loader responsibility today and is the first extraction boundary for the later collision refactor.

## Debug overlay status

The old F3 overlay implementation (`MapDebugRenderer`) is not present in the current worktree and there is no F3 input binding. The underlying data it visualized is still present: entity rectangle/ellipse collision bodies, IntGrid collision masks, LDtk pivot/standing offsets, and ramp traversal geometry.

The overlay should be restored after the collision core is separated, as a read-only consumer of collision and render diagnostics. Reintroducing the old renderer directly would couple the new renderer back to deleted occluder-package types.

## Ramp traversal

`TraversalSystem` owns ramp entry, constrained movement, exit detection, current-level changes, and active traversal state. Its state is gameplay-only:

```text
LocomotionMode
collisionLevel
activeRampId
TransitionPhase
```

Ramp traversal is not registered or updated by the current visual test.

## Program entry

Running `x64/Debug/SFML3.exe` opens the visual test scene.

```text
WASD / arrow keys  Move Hero without collision
1 / 2 / 3          Set Hero render/gameplay level for testing
Escape             Exit
```

Validation commands:

```text
SFML3.exe --validate-map
SFML3.exe --validate-runtime
SFML3.exe --validate-terrain-sort
SFML3.exe --validate-frame-sort
SFML3.exe --capture-frame
```

`--capture-frame` writes `x64/Debug/render-test.png` for visual inspection.

## Terrain sorting layout

`Rendering::TerrainSortLayoutBuilder` consumes gameplay IntGrid data but has no sprite or `sf::RenderTarget` dependency.

- All non-empty `Level_0` cells form one base terrain batch.
- On each upper level, wall cells with the same bottom-edge Y offset form one atomic `WallBand`, even when their horizontal faces are disconnected.
- Rows are scanned globally from top to bottom. Non-wall IntGrid cells accumulate until a row containing at least one wall is found; that row's disconnected wall cells and the accumulated cells form one band.
- Non-wall cells on a wall row begin the next band's accumulation. This makes the wall row itself the global boundary between two packages.
- Every current upper-level cell is owned exactly once; horizontal continuity is irrelevant.
- Each wall offset is a horizontal boundary spanning the full map width.
- Ordered boundaries split a sorting plane into explicit depth slots.
- A `Level_2` band is nested under the `Level_1` band whose terrain supports it. The complete hill subtree can therefore remain atomic relative to a `Level_0` entity.

Static and per-frame work are deliberately separate:

- `PreparedRenderWorldBuilder` creates the `TerrainSortLayout` and assigns every visual tile to its owning terrain package once during initialization.
- `RenderActorRegistry` owns the stable entity-to-LDtk-visual bindings.
- `EntityRenderPartBuilder` splits every drawable entity at its LDtk pivot. Each clipped part stores its own lowest-point offset and world sort point.
- `RenderPartPlaneResolver` maps each part independently to a `TerrainSortPlane`; it never falls back to the logical entity pivot for offset checks.
- `RenderPlanComposer` recursively produces a backend-independent command list. Inside a plane, wall bands and entity parts use stable Y sorting; equal-Y wall bands precede entity parts. Nested wall-band subtrees stay atomic.
- `SfmlDrawExecutor` is the only component that turns those commands into SFML draw calls.
- `WorldRenderer` is a small facade over preparation, planning, textures, and execution.

`FrameRenderPlanner` is therefore a thin per-frame facade over placement and composition. It does not load assets, partition terrain, or issue SFML calls.

`LdtkVisualSceneLoader` keeps visual LDtk data separate from `MapRuntime`: tile texture rectangles, entity pivots, and tileset paths live in the rendering layer.

For a 96-pixel Hero whose local pivot is `(48, 80)`, the upper source spans `0..80` and sorts at local offset `(48, 80)`; the lower source spans `80..96` and sorts at `(48, 96)`. Both parts independently pass through the same plane and wall-offset resolution pipeline. Gameplay and collision still see one Hero entity.


The test intentionally bypasses collision and ramp traversal. Hero movement directly changes the LDtk pivot position. Sheep follows its exported `MovesTo` points in a loop; these points use the entity layer's 8-pixel grid.

## Architecture boundary

Any future presentation architecture should consume the retained gameplay model without adding asset, draw-order, or view-specific state back into `MapRuntime` or `BaseEntity`.

The next refactoring stage should apply the same rule to collision: extract authored profiles from `LdtkWorldLoader`, keep geometric overlap tests independent from world queries, keep movement resolution independent from debug drawing, and let a future F3 overlay consume read-only snapshots from those systems.
