# Combat Movement V2

## Outcome

Combat movement must be responsive without making a new tactical decision on
every simulation tick. A unit receives one strategic order, owns one committed
task, follows one stable spatial slot, and receives exactly one resolved motion
request per tick.

This plan covers `AttackTarget`, `GuardTarget`, and the implemented
`MoveToPosition` extension. Attack-Move, Patrol, and stance commands can reuse
the same layers later but are not part of this iteration.

## Current fault

`CombatAiIntentSystem` currently performs perception, target selection,
formation generation, approach-point selection, route planning, avoidance
policy, and action selection in one pass. Near a target or formation threshold,
individually valid calculations can alternate:

```text
nearest approach A -> ally separation pushes right
nearest approach B -> ally separation pushes left
repeat
```

The facing delay hides the final mirror change but cannot stabilize the source
destination. It also makes correct turns look late. V2 removes the unstable
inputs first and then reduces the visual filter.

## Non-negotiable contracts

1. `Explicit` Attack never changes the entity chosen by the player.
2. `Autonomous` Attack may score nearby targets, but assignment count is only a
   soft preference; no target has a hard attacker limit.
3. Guard anchors are only a friendly Hero or a living friendly building.
4. A unit has at most one navigation goal and one motion producer at a time.
5. Target, slot, route, and action decisions persist across frames.
6. A* handles static/global topology and adds current dynamic unit bodies to
   each route query. They never mutate the shared terrain grid; runtime
   collision remains the final movement authority.
7. `ActionSystem`, `DefenceSystem`, projectile collision, and damage resolution
   remain authoritative. AI only requests their semantic intents.

## Runtime pipeline

```text
IssueUnitOrderIntent / level-authored order
                    |
                    v
             UnitOrderSystem
        persistent strategic purpose
                    |
                    v
         CombatAiIntentSystem (FSM)
       /                           \
CombatTargetingPolicy       CombatSpatialPolicy
 explicit/autonomous lease   guard/engagement slot lease
       \                           /
        one NavigationGoal or action intent
                    |
                    v
       CombatNavigationSystem
          cached per-agent route
                    |
                    v
        CombatSteeringSystem
      path direction + 3-degree dead zone
                    |
                    v
        exactly one MoveIntent per unit
                    |
                    v
 MovementSystem -> collision -> Facing -> presentation
```

No upper layer calls `MovementSystem` or starts an animation. No lower layer
selects a target or changes an order.

## Data-only state

### UnitOrderComponent

Keep the strategic request:

```text
orderId
kind: AttackTarget | GuardTarget
target
targetPolicy: Explicit | Autonomous
engagementRadius (optional)
roleSlotIndex / roleSlotCount
```

It changes only when a new player/level command is accepted.

### CombatAiComponent

Keep the per-entity tactical memory as data-only state:

```text
state
target
stateRevision
stateElapsed
targetLeaseRemaining
```

Rules remain in systems; this component only records committed runtime state.

### SpatialSlotComponent

```text
kind: None | Travel | Guard | Engagement
owner: order/anchor/target id
slotIndex
worldPosition
arrivalRadii
revision
leaseRemaining
```

The slot is translated with a moving owner, but it is not reselected because a
neighbor moved by a few pixels. A new slot requires invalidation, expiry, or a
measured improvement beyond a switch threshold. Guard `arrivalRadii` describes
an imaginary navigation/reservation region, not a physics body.

### NavigationGoalComponent

```text
ownerRevision
position
level
arrivalRadius
arrivalRadii
repathDistance
status
```

Navigation replans only when the goal revision changes, its cell changes beyond
the configured threshold, topology changes, or progress monitoring reports a
real blockage.

### SteeringStateComponent

```text
stableDirection
hasStableDirection
```

This accepts real route turns immediately and retains the previous direction
only for sub-three-degree noise. It cannot create curved/orbiting movement and
does not duplicate collider policy.

## AttackTarget state machine

```text
AcquireTarget
    |
    v
TravelGroup ------ target invalid ------> Complete/Hold
    |
    v
ApproachEngagementSlot
    |
    +------ slot invalid/unreachable ----> ReassignSlot
    |
    v
ReadyInRange
    |
    v
AttackCommitted -> RecoveryCommitted
    |                    |
    +---- target moved --+--> ApproachEngagementSlot
    +---- still valid ------> ReadyInRange
    +---- target dead -------> Complete/Hold
```

### Explicit Attack

- Every selected actor retains the clicked target.
- Role scores and assignment pressure are bypassed.
- Path failure may choose another engagement slot or retry a route; it may not
  silently choose another enemy.
- Target death completes the order. A later Attack-Move command may define
  different completion behavior without changing this contract.

### Autonomous Attack

- Perception runs at a staggered 5-8 Hz rather than every tick.
- A chosen target receives a short lease. It changes immediately only on death,
  leash violation, invalid depth/range policy, or sustained unreachability.
- A challenger must beat the current target score by a switch margin.
- Assignment count remains a score penalty, not a capacity gate.

### Engagement slots

- Melee slots form one or more rings outside the target collision body and
  inside the attackable region.
- Archer slots form an outer range band and preserve minimum kite distance.
- Slot ownership is stable and deterministic. Overflow creates another ring;
  it never redirects an Explicit order.
- A moving target translates the current slot continuously. The route is
  recomputed only after the slot crosses a cell/distance threshold.
- When attack range is entered, navigation and separation stop. Use a slightly
  larger exit range so the unit does not alternate between Attack and Approach.
- Wind-up, impact, and recovery are committed. Only death, a new explicit
  command, or an invalid target can interrupt them.

## GuardTarget state machine

```text
FollowAnchor -> HoldGuardSlot -> InterceptThreat -> CombatCommitment
     ^               |                |                   |
     |               +-- no threat ---+                   |
     +---------------- ReturnToSlot <---------------------+
```

- The anchor is validated as Hero or building at both cursor hit-test and
  gameplay command boundaries.
- A moving anchor uses synchronized role-independent offsets while cohesion is
  valid. A 360-pixel anchor gap, 96-pixel offset error, level divergence, or a
  blocked route detaches only the affected unit into A*. It rejoins within 240
  pixels and captures a new local offset. Moving A* destinations are tracked
  in coarse cells.
- A stationary anchor restores the facing-relative combat formation: Lancer
  front, Warrior middle, Archer rear.
- `FollowAnchor` uses a loose arrival ellipse; stationary Guard settles inside
  its assigned 53x37 ellipse.
  `HoldGuardSlot` uses an expanded ellipse as hysteresis before following
  again.
- Holding a slot is Idle. Defence is entered only for a concrete direct or
  projectile threat and is released when that commitment ends.
- Threat acquisition is bounded around the anchor/slot, not around the entire
  map.
- An interceptor owns its threat for a lease and may not exceed its intercept
  leash. When the threat ends or leaves, it returns to its original slot.
- Active attack/recovery completes before return. If the anchor moves beyond a
  hard leash, returning to formation has priority after the committed action.
- Lancer/Warrior defence reactions are Guard policy decisions. In Attack mode,
  a Warrior may additionally guard/evade an incoming Lancer attack, then resume
  the unchanged strategic order.

## Group navigation

For the expected unit count, retain the current hierarchical A*. Do not add a
flow-field dependency yet.

- Every unit owns one cached route to its stable slot.
- Moving destinations are tracked in coarse cells, preventing per-pixel A*
  rebuilds.
- Static terrain, buildings, and authored ramp transitions remain in A*.
- Moving friendly bodies are sampled into the agent-local obstacle mask for
  each route search; they are not baked into the shared terrain grid.
- Route requests are budgeted and staggered. A unit continues its previous valid
  route while a replacement is pending. If runtime movement makes no progress,
  the route is cancelled and rebuilt against current body positions.

Runtime physics still collides friendly unit bodies. This keeps route planning
simple while ensuring units cannot pass through one another.

## Local steering and collision

Local steering receives a path tangent and slot; it cannot change either.

```text
desired = path/slot arrival velocity
resolved = keepPreviousOnlyWhenAngleChangeIsTiny(desired)
```

- Sub-three-degree direction changes are ignored; every real turn is applied
  immediately.
- Goal clear, attack commitment, defence, and arrival still brake immediately.
- Friendly, hostile, building, ramp, and guard colliders remain physical.
- Facing follows the stabilized physical displacement with a small angular
  hysteresis rather than a long visual delay.

## Update cadence

| Work | Cadence |
| --- | --- |
| Movement integration, collision, active action | Every fixed tick |
| Local steering and slot arrival | Every fixed tick |
| Guard/Attack FSM transition checks | Every fixed tick, transitions committed |
| Perception and autonomous target scoring | 5-8 Hz, staggered by entity ID |
| Group route refresh | Event/threshold driven |
| Full path retry | Budgeted after blockage/progress timeout |

## Migration sequence

### Phase 0 - command contracts

- [x] Separate `Explicit` and `Autonomous` target policy.
- [x] Remove the hard two-attacker cap.
- [x] Restrict Guard anchors to Hero/buildings in UI and gameplay validation.

### Phase 1 - one destination authority

- [x] Add `NavigationGoalComponent` and a resolver that owns route requests.
- [x] Stop `CombatAiIntentSystem` from calling navigation or emitting movement.
- [x] Make combat policy publish task/goal changes rather than routes.
- [x] Preserve the existing Action, Defence, projectile, and damage authorities.

This is the architectural seam; behavior should remain functionally equivalent.

### Phase 2 - stable Attack

- [x] Add `CombatSpatialSlotComponent` and engagement-slot ownership.
- [x] Replace per-tick `buildApproachGoals + nearest` selection.
- [x] Preserve explicit targets and stagger autonomous acquisition.
- [x] Add short enter/exit range hysteresis.
- [x] Retry alternate slots without retargeting Explicit orders.
- [x] Remove the redundant temporal facing-delay workaround.

### Phase 3 - stable Guard

- [x] Generate persistent role-relative Guard slots.
- [x] Add stable group heading and anchor-motion thresholds.
- [x] Preserve the Guard slot while a bounded local engagement is active.
- [x] Return to that slot after the engagement/defence commitment ends.

### Phase 4 - stable local steering

- [x] Remove the competing neighbor-repulsion/yield controller.
- [x] Enable runtime collision between friendly unit bodies.
- [x] Apply navigation turns directly instead of interpolating movement angle.
- [x] Keep only a three-degree direction-noise dead zone.
- [x] Brake immediately for committed actions and arrivals.

### Phase 4.5 - policy ownership cleanup

- [x] Move target validity, scoring, leases, and assignment pressure into
  `CombatTargetingPolicy`.
- [x] Move Guard heading, Guard slots, engagement rings, and slot retries into
  `CombatSpatialPolicy`.
- [x] Leave `CombatAiIntentSystem` responsible for tactical state transitions
  and semantic intent/goal publication only.

### Phase 5 - deliberately omitted

The shared-corridor experiment was removed. At the current army size, stable
per-agent routes are simpler and preserve body-specific collision/ramp behavior.
Flow fields or shared corridors should return only after profiling proves they
are necessary.

Each phase must compile and leave one authoritative execution path. Old
branches are removed when their replacement owns the same responsibility; V2
must not become a second AI running beside the current one.

## Acceptance behavior

- Ten selected units explicitly ordered onto one enemy retain that enemy.
- Melee units occupy stable positions around it rather than its exact pivot.
- Units do not switch approach side because another unit moved by one frame.
- A blocked explicit attacker retries/changes slot but never attacks a different
  enemy without a new command.
- Guard cursor appears only on the friendly Hero and friendly buildings.
- Guard units follow a moving Hero only after its leash opens, navigate ramps
  and corridors independently, and rebuild role bands when the Hero stops.
- Units do not alternate Move/Idle, Attack/Approach, or left/right facing at a
  threshold.
- Player, friendly AI, and enemy AI use the same task/navigation/action path;
  only order data and target policy differ.

## Evidence boundary

Public Age of Empires material supports a layered distinction between global
pathfinding, path execution, formations, dynamic obstruction handling, and
state retained across frames. It does not expose every internal AoE2 algorithm.
V2 adopts those verified architectural lessons, not an unverifiable line-for-line
AoE2 reconstruction.

References:

- Dave Pottinger, [Coordinated Unit Movement](https://www.gamedeveloper.com/programming/coordinated-unit-movement)
- Frank Cheng, [Pathing in Age of Empires IV: Flow Fields and Steering Behaviors](https://www.gdcvault.com/play/1028036/)
- World's Edge, [Age of Empires II: DE Update 81058](https://www.ageofempires.com/news/age-of-empires-ii-definitive-edition-update-81058/)
- World's Edge, [Age of Empires II: DE Update 99311](https://www.ageofempires.com/news/age-of-empires-ii-definitive-edition-update-99311/)
