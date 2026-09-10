# Gameplay Event and UI Communication

This document maps every communication path between gameplay logic and
the presentation/UI layers. It covers the typed Signal system, all event
producers and consumers, the pawn-resource interaction flow, the resource
stockpile polling path, and the WorldSnapshot pipeline that feeds the UI.

## Architecture overview

Two intentionally one-way channels:

```text
INPUT CHANNEL (UI -> logic)
  SFML event
    -> ScreenUi / WorldUiInteraction           (screen-space first)
    -> WorldUiAction / ScreenUiEventResult
    -> WorldInteractionController::enqueue()
    -> GameSession::enqueue(Intent)
    -> SimulationPipeline systems

OUTPUT CHANNEL (logic -> presentation / UI)
  SimulationPipeline systems mutate components
    -> GameplayEventBuffer  (frame-owned, cleared every update)
    -> GameplayEventPublisher::publish()  (std::visit -> per-type Signal<T>)
    -> Presentation subscribers (read-model, never re-authorize)
    -> WorldSnapshot (immutable render data)
    -> WorldRenderer + WorldUiRenderer + ScreenUi
```

Hard boundaries:
- UI never calls entity methods, stockpile, navigation, or collision.
- Presentation subscribers are read-models; they react, never re-authorize.
- No global event bus. The frame-owned typed buffer is the transport.
- Event consumption stays in the presentation layer; gameplay never
  references UI.

---

## The Signal system

### Events::Signal<T>

File: `src/Event/Signal.hpp`

A minimal typed pub/sub channel. No connection handle is returned;
subscriptions are fire-and-forget for the publisher's lifetime.

```cpp
template <typename T>
class Signal {
    void subscribe(Handler handler);    // appends to m_handlers
    void publish(const T& event) const; // calls all handlers
};
```

### GameplayEventPublisher

File: `src/Presentation/GameplayEventPublisher.hpp`

Owns one typed signal per event (and per presentation cue). The `publish()`
method iterates the `GameplayEventBuffer` and uses `std::visit` to route each
variant alternative to its matching signal.

| Signal member | Type | Subscribe method |
|---|---|---|
| `m_damaged` | `Signal<EntityDamagedEvent>` | `subscribeDamaged()` |
| `m_impact` | `Signal<AttackImpactEvent>` | `subscribeImpact()` |
| `m_resolved` | `Signal<AttackResolvedEvent>` | `subscribeResolved()` |
| `m_defeated` | `Signal<EntityDefeatedEvent>` | `subscribeDefeated()` |
| `m_deposited` | `Signal<ResourceDepositedEvent>` | `subscribeDeposited()` |
| `m_depleted` | `Signal<ResourceDepletedEvent>` | `subscribeDepleted()` |
| `m_swing` | `Signal<SwingCue>` | `subscribeSwing()` |
| `m_workImpact` | `Signal<WorkImpactCue>` | `subscribeWorkImpact()` |
| `m_footstep` | `Signal<FootstepCue>` | `subscribeFootstep()` |

### Wiring (in GamePresenter::reset())

```cpp
m_attackerFeedback.connect(m_publisher);      // subscribes to m_impact
m_targetDamageFeedback.connect(m_publisher);   // subscribes to m_damaged
m_audio.connect(m_publisher);                  // m_damaged + m_swing + m_workImpact + m_footstep
m_particles.connect(m_publisher);              // subscribes to m_defeated
```

The presentation cue signals (`m_swing`, `m_workImpact`, `m_footstep`) carry
audio *suggestions* produced by the animation/gameplay owners (see
`docs/design_refactor.md`): the swing cue is emitted when an attack starts,
the work-impact cue when a resource hit lands, the footstep cue when the walk
clock reaches a foot-strike. `AudioSystem` submits them to its `VoiceManager`
and only plays the winners. No subscriber currently listens to `m_resolved`
(AttackResolvedEvent); the channel exists for future consumers.

---

## Event vocabulary

File: `src/Gameplay/GameplayEvent.hpp`

```cpp
using GameplayEvent = std::variant<
    EntityDamagedEvent,
    AttackImpactEvent,
    AttackResolvedEvent,
    EntityDefeatedEvent,
    ResourceDepositedEvent,
    ResourceDepletedEvent,
    SwingCue,
    WorkImpactCue,
    FootstepCue>;
using GameplayEventBuffer = std::vector<GameplayEvent>;
```

### EntityDamagedEvent

```cpp
struct EntityDamagedEvent {
    EntityId source;        // who dealt the damage
    EntityId target;        // who took it
    EntityKind targetKind;  // for style selection
    float damage;           // confirmed amount
    sf::Vector2f direction; // push direction for visual
};
```

Emitted by both combat (attack finished) and resource harvesting (hit
accepted). This is the single "health went down" fact.

### AttackImpactEvent

```cpp
struct AttackImpactEvent {
    EntityId attacker;
    EntityId target;
    EntityKind targetKind;
    sf::Vector2f hitPosition;
    sf::Vector2f direction;
    sf::Vector2f knockback;  // applied immediately at impact
};
```

Mid-swing visual-only event. No damage value, no health mutation.
Carries the knockback vector that is applied to the target at impact
time (not at animation end).

### AttackResolvedEvent

```cpp
struct AttackResolvedEvent {
    EntityId attacker;
    EntityId target;
    EntityKind targetKind;
    float damage;
    sf::Vector2f hitPosition;
    sf::Vector2f direction;
    sf::Vector2f knockback;
    bool targetKilled;
};
```

The authoritative outcome of a combat attack. Emitted alongside
EntityDamagedEvent when `applyDamage=true`. Reserved for future
consumers (audio, kill feed, etc.).

### EntityDefeatedEvent

```cpp
struct EntityDefeatedEvent {
    EntityId target;
    EntityKind targetKind;
    sf::Vector2f position;
    int level;
};
```

Entity health reached zero. Consumed by `DefeatedSystem` (gameplay
removal) and `ParticleEffectSystem` (death effects). Emitted by both
combat kills and resource depletion.

---

## Event producers

### AttackResolver (combat)

File: `src/Gameplay/AttackResolver.cpp`

Called via `ActionSystem` in two phases:

**Phase 1: `resolve(applyDamage=false)` (mid-swing impact)**
- Performs geometry sweep (ellipse + sector intersection)
- Sets `KnockbackComponent` on target immediately
- Emits `AttackImpactEvent`

**Phase 2: `resolve(applyDamage=true)` (animation finished)**
- Performs geometry sweep
- Calls `targetHealth->applyDamage(damage)` -- actual health mutation
- Emits `EntityDamagedEvent` (when damage > 0)
- Emits `AttackResolvedEvent` (always when damage was applied)
- Emits `EntityDefeatedEvent` (only when `health->depleted()`)

### ResourceHarvestSystem (resource gathering)

File: `src/Gameplay/ResourceHarvestSystem.cpp`

Processes `ResourceHitIntent` intents. For each accepted hit:
- Validates worker, source, strategy, range
- Applies `strategy->damagePerHit` to source health
- Deposits `source.yieldPerHit()` into stockpile
- Emits `EntityDamagedEvent` (when damage > 0)
- Emits `EntityDefeatedEvent` (when source depleted)

Does NOT emit `AttackImpactEvent` or `AttackResolvedEvent`.

---

## Event consumers

### DefeatedSystem (gameplay)

File: `src/Gameplay/DefeatedSystem.cpp`

Reads `EntityDefeatedEvent` directly from the raw buffer (not via Signal).
Calls `CollisionBodyAdapter::remove(target)` to erase the entity from
both `EntityRegistry` and `CollisionWorld`. Idempotent -- guards against
already-removed entities.

### AttackerFeedback (presentation)

File: `src/Presentation/AttackerFeedback.cpp`

Subscribes to `AttackImpactEvent`. Reads `event.attacker`. Adds
`HitReactionStyle::AttackAction` to the attacker's `HitReactionBuffer`.
Shake only, no red tint.

### TargetDamageFeedback (presentation)

File: `src/Presentation/TargetDamageFeedback.cpp`

Subscribes to `EntityDamagedEvent`. Reads `event.target`. Style selection:
- Unit kinds -> `HitReactionStyle::CombatHit` (shake + red tint)
- `Tree1-4` -> `TreeSway` (rotational sway)
- `Sheep` -> `SheepBounce` (squash-stretch + red flash)
- `Gold1-6` -> `GoldImpact` (squash + gold flash)

### ParticleEffectSystem (presentation)

File: `src/Presentation/ParticleEffectSystem.cpp`

Subscribes to `EntityDefeatedEvent`. Filters to unit kinds only
(`Hero`, `Warrior`, `Lancer`, `Sheep`, `Pawn`). Spawns two effects:

| Effect | Duration | Visual |
|---|---|---|
| `Dust` | 0.8s | 8-frame sprite puff at entity feet |
| `DyingUnit` | 0.5s | Quick opacity fade of the unit sprite |

Resource depletion does NOT spawn particles.

---

## Simulation pipeline order

File: `src/Gameplay/SimulationPipeline.cpp`

This order is gameplay policy. Keep it visible here.

```
 0. Collect intents (player + AI)
 1. SelectionSystem           -> SelectEntityIntent
 2. PawnJobSystem             -> AssignPawnJobIntent
 3. BuildingPlacementSystem   -> building intents
 4. CollisionWorld rebuild
 5. Navigation::beginFrame
 6. PawnWorkSystem            -> ResourceHitIntent (workers)
 7. ResourceHarvestSystem     -> EntityDamagedEvent, EntityDefeatedEvent
 8. Cancel stale worker routes
 9. ActionSystem
    9a. applyLevelOverrides
    9b. startAttacks          -> starts ActionComponent timer
10. BuildingSystem            -> BuildIntent (construction)
11. MovementSystem            -> position updates (blocked by knockback)
12. ExternalMotionSystem      -> knockback displacement (easeOutCubic)
13. EntityStateSystem         -> advances animation + ActionComponent timer
14. ActionSystem              -> resolveAttackImpacts
                                  AttackImpactEvent + KnockbackComponent set
15. ActionSystem              -> resolveFinishedAttacks
                                  EntityDamagedEvent + AttackResolvedEvent
                                  + EntityDefeatedEvent (if killed)
16. DefeatedSystem            -> removes dead entities
```

---

## Two-stage attack mechanism

Damage is NOT applied at attack start. The system uses a timer-based
latch mechanism:

```
ActionComponent::startAttack(duration, impactFraction)
  -> m_state = Attacking
  -> m_elapsed = 0
  -> m_impactTime = duration * impactFraction  (e.g. 0.5 = halfway)

EntityStateSystem (step 13) calls ActionComponent::update(dt):
  -> IF elapsed >= impactTime:  m_attackImpacted = true   (latch)
  -> IF elapsed >= duration:    m_attackFinished = true   (latch)

ActionSystem reads latches:
  Step 14: consumeAttackImpact()   -> AttackResolver::resolve(false)
  Step 15: consumeAttackFinished() -> AttackResolver::resolve(true)
```

Result: visual feedback (shake, knockback) happens mid-swing. Actual
health mutation happens at animation end. Gameplay timing is
authoritative; animation never drives damage.

---

## Combat flow: full event diagram

```
Player presses attack
  |
  v
1. IntentBuffer -> AttackIntent
  |
  v
2. ActionSystem::startAttacks (step 9b)
   - Sets ActionComponent state to Attacking
   - Checks collisions for a living target
   - Stores deferred damage in ActionComponent
  |
  v
3. EntityStateSystem (step 13)
   - Advances ActionComponent timer
   - At impactFraction: sets m_attackImpacted latch
   - At duration: sets m_attackFinished latch, state -> None
  |
  v
4. ActionSystem::resolveAttackImpacts (step 14)
   - AttackResolver::resolve(applyDamage=false)
   - Geometry sweep validates hit
   - Sets KnockbackComponent on target (immediate push)
   - Emits: AttackImpactEvent{attacker, target, hitPosition, knockback}
  |
  v
5. ActionSystem::resolveFinishedAttacks (step 15)
   - AttackResolver::resolve(applyDamage=true)
   - Calls targetHealth->applyDamage(damage)
   - Emits: EntityDamagedEvent{source, target, damage, direction}
   - Emits: AttackResolvedEvent{attacker, target, damage, targetKilled}
   - If killed: Emits: EntityDefeatedEvent{target, position, level}
  |
  v
6. DefeatedSystem (step 16)
   - Reads EntityDefeatedEvent from raw buffer
   - Calls CollisionBodyAdapter::remove(target)
  |
  v
7. GameplayEventBuffer passed to GamePresenter
  |
  v
8. GameplayEventPublisher::publish()
   - std::visit routes each event to its Signal<T>
  |
  +---> Signal<AttackImpactEvent>
  |       AttackerFeedback::handleImpact()
  |         -> HitReactionStyle::AttackAction (shake, no tint)
  |
  +---> Signal<EntityDamagedEvent>
  |       TargetDamageFeedback::handleDamaged()
  |         -> HitReactionStyle::CombatHit (shake + red tint)
  |
  +---> Signal<EntityDefeatedEvent>
  |       ParticleEffectSystem::handleDefeated()
  |         -> Dust + DyingUnit particles
  |
  +---> Signal<AttackResolvedEvent>
          (no subscribers yet -- reserved for audio/kill feed)
```

---

## Pawn-resource interaction flow

Resource harvesting does NOT use the combat event path. It uses a
separate worker FSM that produces `ResourceHitIntent` intents, which
`ResourceHarvestSystem` processes.

### Job assignment

```
Player clicks tool palette on a Pawn
  -> WorldUiAction{AssignPawnJob, entity, pawnJob}
  -> AssignPawnJobIntent
  -> PawnJobSystem::apply()
     sets pawn->job = Lumberjack | Butcher | Miner
```

### Target acquisition

```
PawnWorkSystem::collect()
  -> ResourceOrderAcquirer::acquireNext()
     finds nearest available resource source matching job
     reserves source, assigns GatherResourceOrder to worker
```

### Worker FSM (per tick)

```
WorkerOrderExecutor::execute()
  -> Looks up resourceWorkStrategy(pawn->job)
  -> If not in attack range:
       phase = MovingToTarget, plans A* route, emits MoveIntent
  -> If attack facing found:
       Calls strategy->advanceInteraction(worker, dt)
       FSM cycles: Interacting <-> Recovering
       Returns impact count (0 or 1)
       For each impact: emits ResourceHitIntent{worker, sourceId}
```

Worker phases: `Idle -> MovingToTarget -> Interacting <-> Recovering`

### Harvest resolution

```
ResourceHarvestSystem::apply()
  For each ResourceHitIntent:
    1. Validates worker, source, strategy, range
    2. sourceHealth->applyDamage(strategy->damagePerHit)
    3. stockpile.deposit(source.kind, source.yieldPerHit())
    4. Emits: EntityDamagedEvent{worker, source, kind, damage, direction}
    5. If depleted:
         Emits: EntityDefeatedEvent{source, kind, position, level}
         Resets all workers on this source
         If RemoveEntity policy: removes entity + collider
         If RemainInWorld policy: downgrades collider shape
```

### What the player sees (tree example)

```
Pawn assigned as Lumberjack
  -> Walks to tree (MovingToTarget)
  -> Begins chopping (Interacting)
  -> Tree sways (TargetDamageFeedback -> TreeSway, 0.28s)
  -> Resource count increases (stockpile polled each frame)
  -> Tree depletes (EntityDefeatedEvent -> removed or downgraded)
  -> No particles (ParticleEffectSystem filters to unit kinds only)
```

---

## Resource stockpile flow (event-driven, replaced polling)

Resource counts flow through the event/signal system. They are no longer
polled each frame.

### Event-driven path (B1.1 — current)

```text
ResourceHarvestSystem::deposit()
  -> GameplayEventBuffer.emplace_back(ResourceDepositedEvent{kind, amount})
     -> GameplayEventPublisher::publish() routes to Signal<ResourceDepositedEvent>
        -> GameApplication handler reads resourceStockpileDirect()
           -> m_screenUi.setResourceModel({wood, meat, gold})
              -> ResourceHud::draw() renders icons + text
```

The handler is subscribed once during `GameApplication::initialize()`.
It reads `GameManager::resourceStockpileDirect()` (authoritative, not the
one-frame-behind snapshot) to avoid stale values — `publishEvents()` fires
before `rebuild()` in `GamePresenter::update()`.

### Deprecated path (snapshot polling — removed in B1.1)

Previously the HUD was updated every frame:

```text
GamePresenter::rebuild()
  -> Copies { wood, meat, gold } into WorldSnapshot.resources
     -> GameManager::resourceStockpile() exposes snapshot.resources
        -> GameApplication::update() reads it
           -> m_screenUi.setResourceModel({ wood, meat, gold })
              -> ResourceHud::draw() renders icons + text
```

This was wasteful: the stockpile only changes on deposit events, yet the
UI re-read the same values every frame. Worse, `rebuild()` runs after
`publishEvents()`, so the snapshot was always one frame behind the actual
deposit.

---

## WorldSnapshot and UI data flow

### WorldSnapshot structure

File: `src/Presentation/WorldSnapshot.hpp`

```cpp
struct WorldSnapshot {
    RenderSnapshot render;              // entities + effects
    WorldUiViewModel worldUi;           // world-space UI data
    WorldDebugSnapshot debug;           // debug overlays
    CameraTarget camera;                // camera position
    ResourceStockpileState resources;   // { wood, meat, gold }
};
```

### RenderSnapshot

```cpp
struct RenderSnapshot {
    std::vector<RenderEntityState> entities;
    std::vector<EffectParticleState> effects;  // Dust, DyingUnit
};
```

### RenderEntityState (per entity)

```cpp
struct RenderEntityState {
    EntityId id;
    EntityKind kind;
    sf::Vector2f position;
    int level;
    std::optional<RampId> activeRampId;
    RenderAnimationState animation;   // motion, facing, action, pawn job, worker phase
    std::optional<ResourceSourceState> resourceState;
    float opacity;                    // 1.0 normally; 0.3 for building preview
    sf::Color tint;                   // White normally; red flash from HitReactionBuffer
    VisualTransform visualTransform;  // offset, scale, rotation from HitReactionBuffer
};
```

### WorldUiViewModel (world-space UI)

```cpp
struct WorldUiViewModel {
    std::vector<WorldUiEntityState> entities;
    std::optional<BuildingPlacementPreviewState> buildingPlacement;
};

struct WorldUiEntityState {
    EntityId id;
    EntityKind kind;
    sf::Vector2f position;
    std::optional<float> normalizedHealth;     // 0.0-1.0
    std::optional<WorldUiBuildingState> building;
    std::optional<PawnJob> pawnJob;
    std::optional<ResourceSourceState> resourceState;
    bool selected;
    bool showPawnTools;       // tool palette (Builder/Lumberjack/Butcher/Miner)
    bool showBuildingMenu;    // building choices (House/Castle/Barrack)
};
```

### How the snapshot is built

File: `src/Presentation/WorldSnapshotBuilder.cpp`

Single pass over all entities. For each entity:
1. Reads TransformComponent, LevelComponent, Animation::Playback, etc.
2. Builds RenderEntityState (sprite data + tint + transform)
3. Builds WorldUiEntityState (health bar, tools, selection flags)
4. If building placement active: appends ghost entity at 0.3 opacity

After build, `GamePresenter::rebuild()` applies:
1. `m_attackerFeedback.apply(snapshot.render)` -- attack-action transforms
2. `m_targetDamageFeedback.apply(snapshot.render)` -- damage tints + transforms
3. `m_particles.apply(snapshot.render)` -- injects effects vector
4. Copies resource stockpile -> `snapshot.resources`

### Two UI layers

| Layer | Owner | Data source | Rendering |
|---|---|---|---|
| **ScreenUi** (HUD) | GameApplication | `setResourceModel()` push | Screen-space (1280x720) |
| **WorldUiRenderer** (world) | GamePresenter | Immutable `WorldUiViewModel` | World-space (camera view) |

Neither UI layer holds a pointer to GameManager, GameSession, or
EntityRegistry. All data flows one way.

### WorldUiRenderer draws

- Health bars (from `normalizedHealth`)
- Pawn tool palette (from `showPawnTools`)
- Building choice menu (from `showBuildingMenu`)
- Building placement preview ghost (from `buildingPlacement`)
- Three-slice decorative frames

### Snapshot polling analysis (WorldUiRenderer)

`WorldUiRenderer::draw()` reads `WorldUiViewModel` every frame. This is
**polling**: the UI pulls state unconditionally regardless of whether any
entity's health, selection, or tool visibility changed.

#### What the snapshot is

`WorldUiViewModel` is a `std::vector<WorldUiEntityState>`, one entry per
live entity. It is built from scratch each frame by
`WorldSnapshotBuilder::build()`:

```text
GamePresenter::rebuild()
  -> WorldSnapshotBuilder::build(world, request)
     -> for every EntityId in registry:
          read TransformComponent, LevelComponent, HealthComponent,
          BuildingComponent, PawnComponent, ResourceSourceComponent
          -> push WorldUiEntityState{ ... }
  -> result.worldUi  (immutable after this point)
     -> WorldUiRenderer::draw(target, snapshot.worldUi)
```

#### What polling degrades

| Issue | Description |
|---|---|
| **Redundant O(n) iteration** | Every entity is visited even if only 2-3 have health bars. For 200 entities this is negligible today but becomes a scaling wall. |
| **No change notification** | Health bars cannot animate smoothly on hit because the UI doesn't know *which* entity changed — it only sees the new snapshot. |
| **Stale on construction** | An entity spawned mid-frame appears next frame, not on the frame it was added. Low-impact for gameplay but visible for buildings. |
| **Snapshot built after events** | `publishEvents()` runs before `rebuild()` (GamePresenter.cpp:43-47), so the snapshot seen by `WorldUiRenderer` is always one frame behind the latest gameplay state. |

#### What polling does NOT degrade

- **Health bar correctness is fine**: the bar reflects current HP accurately
  (one frame behind is imperceptible at 60 FPS).
- **Tool palette / building menu**: these are user-triggered, so polling
  their state is essentially free — they only change on click.
- **Building placement ghost**: also user-driven, polling is acceptable.

#### Migration path (not yet implemented)

WorldUiRenderer still needs polling today because the per-entity UI state
is a composite of multiple components (health + selection + building +
resourceSource). Splitting this into per-event subscriptions would require:

1. **SelectionChangedEvent** — notify when entity selection changes, so the
   tool palette and building menu can toggle without re-scanning all entities.
2. **EntitySpawnedEvent / EntityDespawnedEvent** — notify when an entity is
   created or removed, so the WorldUiViewModel vector can be updated
   incrementally instead of rebuilt from scratch.
3. **HealthChangedEvent** — notify on HP changes so health bars can animate
   (e.g. flash on damage). Currently this is handled by `TargetDamageFeedback`
   on the render side but not on the UI side.

For now, WorldUiRenderer retains snapshot polling. The resource HUD has
already migrated to event-driven (B1.1). Other UI elements will follow
when the events above are added.

### ScreenUi draws

- Resource HUD (wood/meat/gold text)
- Main menu (Play/Quit)
- Close button (return to menu)
- Mouse cursor (default vs interactive skin)

---

## Presentation effects catalog

### HitReactionBuffer (shared by AttackerFeedback + TargetDamageFeedback)

File: `src/Presentation/HitReactionBuffer.cpp`

| Style | Duration | Transform | Tint |
|---|---|---|---|
| `AttackAction` | 0.16s | Rotation shake: `sin(t*pi) * 2.5deg * dir` | None |
| `CombatHit` | 0.16s | Rotation shake: `sin(t*pi) * 2.5deg * dir` | Red flash (green/blue -180) |
| `TreeSway` | 0.28s | Damped wave: `sin(t*pi*3) * (1-t)^2 * 3.5deg` | None |
| `SheepBounce` | 0.24s | Squash-stretch: `(1-0.24*b, 1+0.18*b)` | Red flash (green/blue -100) |
| `GoldImpact` | 0.10s | Squash: `(1+0.0225*s, 1-0.0625*s)` | Gold flash (green/blue -38) |

### ParticleEffectSystem

| Effect | Duration | Visual |
|---|---|---|
| `Dust` | 0.8s | 8-frame sprite animation at entity feet |
| `DyingUnit` | 0.5s | Opacity fade of the unit sprite |

---

## Dependency direction

```text
Simulation systems -> GameplayEventBuffer
  -> GameplayEventPublisher (std::visit -> per-type Signal<T>)
     -> AttackerFeedback       (read-model, shake only)
     -> TargetDamageFeedback   (read-model, tint + shake)
     -> ParticleEffectSystem   (read-model, death effects)
     -> GameApplication        (event-driven: ResourceDepositedEvent -> HUD)
     -> (future: audio, screen FX)

  -> DefeatedSystem            (gameplay consumer, removes entities)

  -> WorldSnapshotBuilder      (immutable render data)
     -> WorldRenderer          (sprites + effects)
     -> WorldUiRenderer        (health bars, tools, menus — snapshot polling)
     -> ScreenUi               (resource HUD, cursor)

  -> ResourceStockpile         (authoritative; read via resourceStockpileDirect()
                                 by event handlers, never polled per-frame)
```
