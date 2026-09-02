# AI Unit Architecture Analysis

> **Date:** 2026-09-02
> **Status:** Reference document — no implementation, no code changes
> **Purpose:** Captures current Pawn-Gather flow, reusable mechanisms, coupling points, and proposed seam for future AI units (attack/defend). To be revisited when AI unit implementation begins.

---

## 1. Goal

Build enemy/friend AI units that reuse the existing navigation, pathfinding, and scheduling infrastructure:

- **Attack target:** find closest reachable enemy, route to attack range, deal damage on impact timing
- **Defend position/unit:** hold position near a building or friendly unit, react to threats
- All pathfinding shared with Pawn-Gather (A*, budget, round-robin, ramp traversal, cached surfaces)

---

## 2. Current Pawn-Gather Flow (verified)

### 2.1 End-to-End Pipeline

```
[Stage 1] Job assignment intent
  PawnJobSystem.cpp:7-39  consumes AssignPawnJobIntent
  → mutates PawnComponent.job, resets order/FSM (preserves nav agent)

[Stage 2] Per-frame worker FSM collection
  PawnWorkSystem::collect (PawnWorkSystem.cpp:9-84)
  → filters entities with Pawn+Worker+Order
  → advances NavigationAgentComponent::update(dt) + route-probe agent
  → computes mayAcquire / mayRetarget eligibility
  → enqueues eligible workers into ResourceAssignmentState

[Stage 3] Dedicated route-qualification Navigation::System
  SimulationPipeline.hpp:55  m_resourceRouteQualification{m_navigationSurfaces}
  → second independent Navigation::System for target-route probing
  → shares NavigationSurfaceCache with live movement

[Stage 4] Budgeted target acquisition (A* reachability probe)
  ResourceOrderAcquirer.cpp:398-425 (acquireNext)
  → resolves start anchor (honoring committed ramps / effective collision level)
  → reuse in-flight PendingResourceRouteValidation probe
  → findNearestCandidates → cost-sorted shortlist (max 2, ResourceTargetQuery.hpp:18)
  → retarget only if meaningfully cheaper (ResourceOrderAcquirer.cpp:250-281)
  → builds approach goals from approachSlots
  → issues projected route request through routeQualification.plan(...)
  → Unreachable → rejectCandidate, Pending → hold
  → success → move qualified probe agent into live agent, reserve

[Stage 5] Per-frame order execution (movement + in-range + interaction timing)
  WorkerOrderExecutor::execute (WorkerOrderExecutor.cpp:170-362)
  → validates strategy, start anchor, order, eligibility
  → computes approachSlots for target
  → checks arrival: arrived() && routeStage == ToDestination
  → if not in range: navigation.plan(...) with goalCells(slots)
  → if in range: attackFacingForOverlap → advanceInteraction → emits ResourceHitIntent

[Stage 6] Authoritative resource hit → damage + deposit + depletion
  ResourceHarvestSystem.cpp:13-146
  → re-validates overlap, applies strategy->damagePerHit
  → emits EntityDamagedEvent, deposits yieldPerHit into stockpile
  → if depleted: emits EntityDefeatedEvent, interrupt workers, deferred removal

[Stage 7] Stockpile deposit
  ResourceHarvestSystem.cpp:82-84 → ResourceStockpile::deposit
```

### 2.2 Data Flow Summary

```
AssignPawnJobIntent
  → PawnComponent.job (PawnJob)
  → GatherResourceOrder { source: EntityId, resource: ResourceKind }
  → NavigationAgentComponent { destination, goalCell, waypoints, pathState }
  → approachSlots (from InteractionArea + AttackRange geometry)
  → Navigation::System::plan (A* / ramp portal chain)
  → arrived() → in range → attackFacingForOverlap
  → ResourceHitIntent { worker, source }
  → EntityDamagedEvent / EntityDefeatedEvent
  → stockpile deposit (if not depleted)
```

---

## 3. Catalog of Reusable Mechanisms

### 3.1 Generic (Pawn-free, reusable as-is)

| Mechanism | Location | Notes |
|-----------|----------|-------|
| **Pure resumable A\*** | `Navigation/AStarPathfinder.hpp` — hidden `State`, injects `TraversabilityQuery` + `TransitionQuery`; no entity references | Drop-in reuse; attack needs different `goals`/obstacle mask |
| **Resumable/budgeted search** | `Navigation/RoutePlanner.cpp:326-382` — per-agent jobs, node budget yields to round-robin | Identical for any behavior |
| **Navigation-surface caching** | `Navigation/NavigationSurface.hpp` — keyed by level + footprint ellipse | Reused verbatim; future non-ellipse footprints need key extension |
| **Dynamic obstacle masks** | `Navigation/RoutePlanner.cpp:16-189` — `AgentObstacleMask` derived from `CollisionWorld` | Already EntityKind-agnostic |
| **Ramp portal traversal** | `NavigationSystem.cpp:183-899` — `plan()` selection + `continueActiveRamp`/`continueRampTransition`/`planRampApproach` | Fully generic; attack units crossing ramps identical to gather |
| **Rejected-destination / retry** | `NavigationAgentComponent.hpp:144-161, 254-292` | Fully reusable; only delay constants (2.0f) are gather-flavored |
| **Interaction/attack-range overlap geometry** | `Gameplay/ResourceTargetQuery.cpp:161-220` — `attackRangeOverlaps`/`attackFacingForOverlap` | Generic geometry; needs combat eligibility filter instead of resource filter |
| **HealthComponent** | `Entity/HealthComponent.hpp:42-47` — `applyDamage()` | Generic |
| **Confirmed-event buffer** | `Gameplay/GameplayEvent.hpp` — `GameplayEvent = std::variant<EntityDamagedEvent, EntityDefeatedEvent, ResourceDroppedEvent>` | Generic |
| **Deferred entity removal** | `Gameplay/AttackResolver.cpp` / `CollisionBodyAdapter::remove` | Generic |
| **AttackResolver** | `Gameplay/AttackResolver.hpp:27-43` | Already the combat-mirror of ResourceHarvestSystem; should be authoritative combat hit engine |

### 3.2 Behavior-owned (per-behavior, not reusable as-is)

| Mechanism | Location | Why behavior-specific |
|-----------|----------|----------------------|
| **Target acquisition (fair/staggered)** | `Gameplay/ResourceOrderAcquirer` + `ResourceAssignmentState` | Decides among `ResourceKind` sources; uses `workersPerSource` caps |
| **Worker FSM (phase state)** | `WorkerComponent` + `WorkerOrderExecutor` | Phase names are labor (`Idle/MovingToTarget/Interacting/Recovering`); fused with `GatherResourceOrder` |
| **Harvest overlap validation** | `Gameplay/ResourceHarvestSystem.cpp:35-49` | Gates on `Pawn+Worker+GatherResourceOrder` |
| **Job selector** | `PawnComponent.hpp:3-10` — `PawnJob` enum + `resourceWorkStrategy(PawnJob)` | Pawn-specific; no combat archetype dimension |

---

## 4. Coupling Points (friction for attack/defend)

### 4.1 Closed `AgentOrder` variant
**`src/Entity/Order.hpp:16`:**
```cpp
using AgentOrder = std::variant<GatherResourceOrder>;
```
Single-element. No `AttackOrder`/`DefendOrder`. Every `.get<GatherResourceOrder>()` site must be extended.

### 4.2 `PawnWorkSystem` filters by Pawn+Worker+Order
**`src/Gameplay/PawnWorkSystem.cpp:27-28`:**
```cpp
const auto* pawn = components.getPawn(entity);
const auto* worker = components.getWorker(entity);
if (!pawn || !worker) continue;
```
Combat units have no `WorkerComponent`. The entitlement + staggering logic is fused with the worker recheck timer.

### 4.3 `WorkerOrderExecutor` gates on GatherResourceOrder
**`src/Gameplay/WorkerOrderExecutor.cpp:195, 203-231`:**
```cpp
const auto* gatherOrder = order->get<GatherResourceOrder>();
// ... target eligibility checks against order->source
```
The `MovingToTarget` ↔ `Interacting` phase decision is hard-wired to resource targets.

### 4.4 `ResourceHarvestSystem` validates worker has specific GatherResourceOrder
**`src/Gameplay/ResourceHarvestSystem.cpp:35-49`:**
```cpp
// re-validates Pawn+Worker+GatherResourceOrder before applying damage
```
A combat hit reuses `HealthComponent` but not this system's order coupling.

### 4.5 Target acquisition is resource-shaped
**`src/Gameplay/ResourceOrderAcquirer.cpp:92-103, 195-200, 217-228`:**
Uses `strategy->targetResource`, `ResourceKind`, `ResourceSourceComponent.available()` throughout. A military unit needs an enemy-eligibility filter (own-faction alive enemy, threat radius).

### 4.6 Reservation system is resource-source-specific
**`src/Gameplay/ResourceAssignmentState.hpp:49, 177-224`:**
`sourceToWorker`, `reserve`, `workersOnSource`, `reservedByOther` keyed by `ResourceKind` sources. A combat "target reservation" (don't swarm the same enemy) needs its own map.

### 4.7 `PawnJob` is the only behavior selector
**`src/Entity/PawnComponent.hpp:3-10` + `resourceWorkStrategy(PawnJob)`.**
New military archetypes need a separate job/archetype dimension or a new capability component.

### 4.8 Constants are gather-flavored
- `unreachableTargetRetryDelay = 2.0f` (`ResourceTargetQuery.hpp:24`)
- `minimumRetargetSaving` / `retargetCostRatio` (`ResourceOrderAcquirer.cpp:16-19`)
- `MAX_TARGET_CANDIDATES_PER_WORKER = 2` (`ResourceTargetQuery.hpp:18`)

### 4.9 Two Navigation::System instances (route qualification vs live)
**`SimulationPipeline.cpp:54-55`** — dedicated `m_resourceRouteQualification`. A combat analogue would want its own qualification system or a shared generalization.

---

## 5. Proposed Reuse Boundary

### 5.1 Stays core (reusable as-is, do not fork)

```
Navigation/AStarPathfinder.hpp        ← pure resumable A*
Navigation/RoutePlanner.hpp/.cpp      ← budgeted jobs, round-robin, obstacle masks
Navigation/NavigationSurface.hpp/.cpp  ← cached static walkability
Navigation/NavigationSystem.hpp/.cpp   ← direct local A* + ramp portal chain
Entity/NavigationAgentComponent.hpp    ← destination, goalCell, waypoints, ramp state
Entity/HealthComponent.hpp             ← applyDamage, generic
Gameplay/GameplayEvent.hpp             ← confirmed-event buffer
Gameplay/AttackResolver.hpp/.cpp       ← authoritative combat hit engine
Gameplay/ResourceTargetQuery.cpp       ← approachSlots / attackFacingForOverlap (geometry)
Gameplay/InteractionAreaQueries.hpp    ← overlap geometry
Physics/CollisionWorld.hpp             ← authoritative geometry queries
```

### 5.2 Becomes behavior-owned (per-behavior kind)

```
Gameplay/AgentOrder variant           ← extend with AttackOrder, DefendOrder
Gameplay/CombatTargetQuery (new)      ← enemy eligibility, threat radius, fair/staggered
Gameplay/CombatWorkSystem (new)       ← combat FSM (Idle/MoveToTarget/AttackCooldown)
Gameplay/CombatAssignmentState (new)  ← target reservation, route validation, probe reuse
```

### 5.3 The seam (where behavior meets core)

```
INPUT to navigation:  RouteRequest { destination, destinationPosition, level, goals }
OUTPUT from navigation: agent->goalCell / agent->waypoints / agent->arrived() / agent->nextWaypoint
```

- All behavior produces a `RouteRequest` with terrain `goals` derived from `approachSlots`/`attackFacingForOverlap`
- All behavior consumes arrival/navigation state — completely Pawn-free
- `NavigationAgentComponent` is the neutral contract; behavior-specific state (attack cooldown, target lock) belongs in a new `CombatComponent`, not in the navigation agent

---

## 6. Future Use Cases (attack/defend)

### 6.1 Attack target

```
[entry] CombatWorkSystem receives AttackOrder { target: EntityId, faction }
  → CombatTargetQuery: filter alive enemies (own-faction excluded), threat radius
  → cost-sorted shortlist (same staggered acquire-one-per-frame pattern)
  → route qualification probe via shared Navigation::System
  → live movement via Navigation::System::plan
  → arrival: attackFacingForOverlap on enemy's InteractionArea
  → AttackResolver::apply (damagePerHit from CombatComponent, not animation)
  → EntityDamagedEvent → VisualFeedbackSystem (reuse existing hit reactions)
  → if enemy depleted: EntityDefeatedEvent, release reservation
```

### 6.2 Defend position/unit

```
[entry] CombatWorkSystem receives DefendOrder { position: sf::Vector2f, protectedUnit: EntityId }
  → hold position: NavigationAgentComponent destination = defend position
  → on arrival: idle state, monitor threat radius
  → if enemy enters threat radius: emit AttackIntent (attack nearest)
  → if protectedUnit moves: re-route to defend new position
```

### 6.3 Shared behaviors (both use)

- A* + budget + round-robin + ramp traversal — identical pipeline
- `approachSlots`/`attackFacingForOverlap` — same geometry, different eligibility
- `rejected-destination / retry` — "target unreachable, hold and retry"
- `HealthComponent` + `EntityDefeatedEvent` — generic death
- `AttackResolver` — authoritative damage application
- `VisualFeedbackSystem` — hit reactions (extend catalog with combat tint)

---

## 7. Implementation Order (when AI unit work begins)

1. **Extend `AgentOrder`** — add `AttackOrder`, `DefendOrder` to the variant; update all `.get<GatherResourceOrder>()` sites to use `std::visit`
2. **Create `CombatComponent`** — attack cooldown, target lock, faction affiliation (parallel to `WorkerComponent`)
3. **Create `CombatTargetQuery`** — enemy eligibility filter (own-faction excluded, alive, threat radius), cost-sorted shortlist, staggered one-per-frame (sibling to `ResourceOrderAcquirer`)
4. **Create `CombatAssignmentState`** — target reservation, route validation probe (reuse `PendingResourceRouteValidation` pattern)
5. **Create `CombatWorkSystem`** — combat FSM (Idle/MoveToTarget/AttackCooldown), driven by `SimulationPipeline`, reuses `Navigation::System::plan` directly
6. **Create `AttackResolver` integration** — map combat intent to `AttackResolver::apply`, emit `EntityDamagedEvent`/`EntityDefeatedEvent`
7. **Extend `HitReactionCatalog`** — add combat hit reaction (tint/flash) for non-resource entities
8. **Wire to `SimulationPipeline`** — add combat stage after resource work, before snapshot

---

## 8. AGENTS Rules That Apply

- **Gameplay owns target selection** — not A*, not rendering, not UI
- **Systems depend on capabilities, not entity names** — `CombatComponent` not "Enemy" kind gate
- **Animation is not authoritative damage timing** — `CombatComponent.cooldown` governs, not sprite frame
- **Confirmed events are immutable facts** — consumers react, never reinterpret as permission
- **`EntityId` only, never raw pointers** — navigation target = `EntityId`, resolve only for duration of operation
- **Ramp rules** — combat uses same ramp traversal; collision level from authored boundary, not inferred from LevelComponent alone

---

## 9. Not Yet Implemented (noted during analysis)

- **PickupSystem / CollectorComponent / ResourceDroppedEvent** — documented in AGENTS.md but absent from source. Harvest deposits directly to stockpile.
- **ResourceWorkStrategy** — not a separate file; lives in `ResourceProfileCatalog.cpp:86-164` (impl) and `ResourceProfileCatalog.hpp:18-32` (decl).

---

## 10. Files to Revisit When AI Unit Work Begins

| File | Role when building AI units |
|------|-----------------------------|
| `src/Entity/Order.hpp` | Extend `AgentOrder` variant with `AttackOrder`, `DefendOrder` |
| `src/Entity/PawnComponent.hpp` | Reference for `CombatComponent` structure |
| `src/Entity/WorkerComponent.hpp` | Reference for combat FSM phases |
| `src/Gameplay/PawnWorkSystem.cpp` | Template for `CombatWorkSystem` (same acquire/execute pattern) |
| `src/Gameplay/ResourceOrderAcquirer.cpp` | Template for `CombatTargetQuery` (staggered acquisition) |
| `src/Gameplay/ResourceAssignmentState.hpp` | Template for `CombatAssignmentState` (probe reuse) |
| `src/Gameplay/WorkerOrderExecutor.cpp` | Template for combat order execution (arrival + in-range branch) |
| `src/Gameplay/ResourceTargetQuery.cpp` | Reuse `approachSlots`/`attackFacingForOverlap` directly |
| `src/Gameplay/AttackResolver.hpp/.cpp` | Authoritative combat hit engine (already exists) |
| `src/Gameplay/ResourceHarvestSystem.cpp` | Reference for event/overlap/depletion pattern |
| `src/Navigation/NavigationSystem.hpp` | Neutral contract — no changes needed |
| `src/Navigation/RoutePlanner.hpp` | Reuse as-is for combat route qualification |
| `src/Entity/NavigationAgentComponent.hpp` | Neutral contract — no changes needed |
| `src/Presentation/HitReactionCatalog.cpp` | Extend with combat hit reactions |
