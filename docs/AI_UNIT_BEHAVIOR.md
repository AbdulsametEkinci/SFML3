# AI Unit Behavior

## Status

This document records both the implemented MVP and the next data-driven
iterations for friendly and enemy combat-unit AI. The current implementation
has per-entity persistent orders, multi-selection through the unit roster,
Attack/Defence targeting cursors, friendly guard anchors, role-relative
formation slots, soft autonomous target-assignment pressure, incremental A*,
direct-attack defence reactions, Lancer guard collision, committed/smoothed
Guard slots, direct route steering, arrival slowdown, and Archer kite
commitment. Friendly unit bodies collide in runtime physics, while tactical
steering does not add a second repulsion controller. Guard slots expose a
53x37 stationary navigation ellipse (the Warrior body plus five pixels per
full axis), and combat A* treats the current friendly bodies as query-time
obstacles so route planning and runtime collision agree. A moving anchor uses
role-independent synchronized cohesion with per-unit detached route recovery;
a stationary anchor returns to the facing-relative combat formation.
Red units receive the same runtime Attack order
through a temporary level bootstrap, with a local 420 px engagement radius so
they do not pursue the Hero from anywhere on the map. Player-issued direct
Attack orders remain unrestricted. Active projectiles expose immutable
threat snapshots, so a Warrior samples one deterministic guard reaction per
incoming Arrow without taking projectile collision authority away from the
projectile system.

Still planned: catalog-owned AI tuning profiles, level-JSON enemy order
composition, and spatially indexed perception.

## Combat contract established before AI

AI must not contain matchup damage. The combat contract is:

- The attacker owns fallback damage, attack geometry, impact timing, delivery,
  and base knockback in `AttackProfile`.
- `duration` owns the action/animation lifecycle; `minimumInterval` owns the
  minimum start-to-start attack cadence.
- The defender's `DamageReceiverComponent` owns the absolute damage it receives
  from each attacker kind. Missing/new attacker kinds use fallback damage.
- While a frontal guard arc is active, `DefenceProfile.damageReduction` is
  subtracted from any accepted matchup damage. Direct/projectile response data
  may still block or preserve knockback for special geometry such as Lancer.
- `DamageResolver` joins matchup data, action stance, guard direction, and
  defence reduction without mutating health.
- `AttackResolver` applies the result. Events carry applied damage, so
  presentation and AI never recalculate the matrix.

Initial tuning is deliberately catalog-owned and easy to revise:

| Unit | Action duration | Minimum interval | Fallback damage |
| --- | ---: | ---: | ---: |
| Hero | 0.40 s | 0.55 s | 10 |
| Warrior | 0.40 s | 0.75 s | 10 |
| Lancer | 0.30 s | 0.90 s | 10 |
| Archer | 0.80 s | 1.25 s | 10 |

Lancer's three 100 ms attack frames determine its 0.30 s action duration. Its
slower 0.90 s cadence is independent, so combat tuning does not retime frames.

Current catalog movement speeds are Hero 220, Lancer 160, Warrior 170, and
Archer 155 pixels/second. A synchronized escort derives an effective multiplier
that matches anchor travel speed without mutating catalog data. A detached unit
uses a bounded 12% recovery margin until it rejoins the group.

Normal unit-versus-unit damage is defender-owned:

| Defender \ Attacker | Hero | Warrior | Lancer | Archer |
| --- | ---: | ---: | ---: | ---: |
| Hero | 10 | 10 | 10 | 10 |
| Warrior | 10 | 8 | 12 | 6 |
| Lancer | 10 | 6 | 8 | 12 |
| Archer | 10 | 12 | 6 | 8 |

Hero, Warrior, and Lancer currently author `damageReduction = 3`. It applies
only while the defender is actively guarding the incoming frontal direction:

| Incoming hit | Defender state | Applied result |
| --- | --- | --- |
| Archer | Lancer normal/rear | 12 |
| Archer | Lancer frontal defence | 9 |
| Archer | Warrior normal/rear | 6 |
| Archer | Warrior frontal defence | 3 |
| Warrior direct | Lancer frontal defence | Blocked |
| Lancer | Lancer frontal defence | 5 plus normal knockback |
| Lancer | Warrior frontal defence | 9 plus normal knockback |

These are an initial balance baseline, not constants embedded in C++. Target
priority is also absent from `AttackProfile`: old visual-test restrictions to
Hero/Lancer were removed, and future AI chooses among all legal hostile targets.

### GRASP ownership iteration

- **Information Expert:** matchup damage is held by the entity receiving it;
  defence capability/reduction and current action stance are also components of
  that same entity.
- **High Cohesion:** `DamageReceiverComponent` stores normal matchup data,
  `DefenceComponent` stores stance policy, and `ActionComponent` stores runtime
  action state. They are not merged into one combat blob.
- **Low Coupling:** components contain no references to one another and call no
  systems. `DamageResolver` joins read-only data through entity ID.
- **Pure Fabrication:** `DamageResolver` owns the calculation because putting it
  in a component would turn data into behavior and putting it in AI would
  duplicate combat authority.
- **Controller:** `AttackResolver` remains the use-case coordinator: validate
  impact, request the pure calculation, mutate health/knockback, emit facts.
- **Protected Variations:** attacker kinds and numeric values are catalog data;
  resolver code is unchanged when values change.

The cost is a content-level `N x N` table as unit kinds grow. For the current
small soft-counter roster this is explicit and desirable. If the roster becomes
large, attacker kinds can later map to data-authored damage classes without
changing the resolver contract.

## Design goals

- The player and level data can issue two persistent unit orders: `AttackTarget`
  and `GuardTarget`.
- An order constrains a unit's purpose; it does not directly select its
  animation or force it to attack/guard every frame.
- Every unit makes small tactical decisions inside its current order and
  emits the same semantic gameplay intents as player-controlled units.
- Friendly and enemy armies use the same runtime behavior systems. Their
  orders, faction, target priorities, and defence anchor differ only by data.
- Combat outcomes remain authoritative in combat systems. AI requests an
  action but never applies damage, knockback, collision, or audio itself.
- Level designers can configure groups without adding a new C++ branch for
  each encounter.
- Decisions are deterministic, bounded in cost, and readable to the player.

## Vocabulary and responsibility

The design deliberately separates four concepts:

| Concept | Example | Owner |
| --- | --- | --- |
| Strategic order | These selected Blue units guard the Hero | UI or level-authored order system |
| Tactical state | This Lancer must return to its formation slot | Combat AI system |
| Intent | Move, attack this entity, hold/release defence | Existing gameplay intent pipeline |
| Outcome | Attack blocked, chip damage, knockback, death | Collision/defence/attack systems |

The intended flow is:

```text
UI command or authored level order
                 |
                 v
     UnitOrderComponent per actor
                 |
                 v
 perception -> tactical decision -> target/slot reservation
                                  |
                                  v
                     ordinary gameplay intents
                    /          |           \
                 move        attack       defend
                    \          |           /
                     authoritative systems
                                  |
                                  v
                   gameplay events -> presentation/audio
```

This is not a second combat implementation inside AI. It is an action-selection
layer above the existing intent and combat pipeline. This follows the useful
separation between action selection, steering, and locomotion described by
Craig Reynolds.

## Data model

Components remain data-only. Exact names may change during implementation, but
the ownership should follow these shapes.

### Persistent selected-unit order

```cpp
enum class UnitOrderKind
{
    AttackTarget,
    GuardTarget
};

struct UnitOrderComponent
{
    std::uint64_t orderId;
    UnitOrderKind kind;
    EntityId target;
    sf::Vector2f lastKnownTargetPosition;
    int lastKnownTargetLevel;
    std::size_t roleSlotIndex;
    std::size_t roleSlotCount;
};
```

The component is data-only and belongs to each commanded actor. Units selected
together share `orderId`; stable per-role slot indices keep formation ownership
deterministic. Tactical target or stance changes never overwrite this strategic
order. Newly spawned units do not inherit an order implicitly: a production or
level-composition policy must deliberately add them to an existing group or
issue a new command.

The input command should be semantic:

```cpp
struct IssueUnitOrderIntent
{
    std::vector<EntityId> actors;
    UnitOrderKind order;
    EntityId target;
};
```

The packet captures selected IDs when the world target is confirmed.
`UnitOrderSystem` validates faction/target legality and writes components; UI
never edits ECS storage. Level data will use stable tags/group IDs that level
composition resolves to concrete IDs before emitting the same intent. Core AI
does not search strings.

### Per-unit tactical state

```cpp
enum class CombatTacticalMode
{
    Idle,
    FollowAnchor,
    ApproachTarget,
    AttackTarget,
    HoldPosition,
    DefendAgainstThreat,
    EvadeThreat,
    KiteRetreat
};

struct CombatAiComponent
{
    EntityId target;
    EntityId threat;
    std::uint64_t observedOrderId = 0;
    CombatTacticalMode mode = CombatTacticalMode::Idle;
    sf::Vector2f committedDestination;
    float destinationLockRemaining = 0.0f;
    float defenceHoldRemaining = 0.0f;
    float evadeRemaining = 0.0f;
    std::uint32_t observedProjectileThreatId = 0;
    bool projectileDefenceAccepted = false;
};
```

This state stores memory, not rules. Rules live in systems and data profiles.
Short commitment windows and score hysteresis stop units from switching target
or stance every frame.

### Data-driven behavior profile

Each combat unit receives an authored `AiBehaviorProfile`, for example:

```text
perception/acquisition radius
combat leash radius
decision interval and deterministic phase offset
preferred/minimum/maximum combat range
anchor follow-start and settle distances
target priority weights by enemy role
current-target stickiness and switch threshold
maximum assignees per target
guard reaction chance, lead time, minimum hold, and cooldown
formation role and spacing
```

These values belong in the catalog next. The MVP keeps its explicit role
switches centralized inside the tactical policy and contains no faction branch;
they must not leak into movement, combat resolution, UI, or level code. Unit
speed, attack speed, damage, and attack geometry already stay in their existing
motion/attack profiles instead of being duplicated by AI.

## Shared tactical update

The combat AI update is a small hierarchical state machine with scored choices,
not one large behavior tree and not unconstrained randomness:

1. Resolve the actor's persistent order and optional guard anchor.
2. Validate the existing target, formation slot, and reservations.
3. Build a local perception snapshot through spatial queries.
4. Run the order-specific decision policy.
5. Emit at most the necessary semantic intent changes.
6. Let movement, action, defence, projectile, and attack systems resolve them.

Forced transitions such as target death, order replacement, invalid anchor, or
being displaced outside the leash happen immediately. Ordinary target scoring
can run at a lower frequency and be staggered by entity ID. Movement and active
attacks continue to update every simulation tick.

The existing `AiIntentSystem` currently follows authored routes. Combat AI
should be a separate system (for example `CombatAiIntentSystem`) or a separate
policy module behind it, so route playback does not grow into a monolithic AI
class.

## Attack order

An attacking group advances and fights, but each unit still preserves its role.
Player-issued direct target orders pursue the selected entity. Authored or AI
orders may additionally provide an engagement radius; those units acquire and
pursue only targets currently inside their local radius and hold position when
none is present.

General loop:

1. For an `Explicit` authored order, keep the commanded entity until it becomes
   invalid; target scoring and assignment pressure cannot redirect the order.
   Player focus-fire uses `FocusThenAutonomous`: kill the clicked entity first,
   then continue through nearby enemies without requiring another click.
2. For an `Autonomous` order, keep or acquire a target using role priority,
   distance, threat, and soft assignment pressure.
3. Move to effective attack range.
4. Face and emit `AttackIntent` when action state/cooldown permits.
5. Recover, maintain spacing, and reassess after the attack commitment ends.

Role rules:

- Lancer priority: enemy Lancer, then enemy Warrior. Other hostile entities are
  fallbacks, not invalid targets.
- Warrior priority: enemy Warrior, then enemy Archer. A nearby Lancer remains a
  legal fallback, but incoming Lancer attacks can trigger Guard/evade behavior.
  A defended Lancer receives
  a large negative suitability score because repeatedly walking into its guard
  line is not useful.
- Archer keeps a preferred range. It approaches when too far, attacks inside
  its range band, and retreats/repositions when an enemy crosses its minimum
  range. The Archer is intentionally slower, so kiting is positional advantage,
  not guaranteed escape.

Priority is a weight, not a hard filter. If the preferred role is unavailable,
full, unreachable, or outside the combat leash, the unit must choose another
valid enemy. This prevents idle units and matchup deadlocks.

## Guard order

Guard requires a living friendly anchor entity. The contextual cursor and
gameplay validator accept only the Hero or a building, so army units and Pawns
cannot accidentally become moving Guard anchors.

### Formation

Guard formation has two spatial phases:

- When movement begins, each unit captures its current role-independent offset
  and translates it with the anchor while cohesion remains valid. This restores
  simultaneous open-field motion without forcing front/side units behind it.
- Level divergence, a 360-pixel anchor gap, or 96 pixels of formation error
  detaches only that unit. It independently routes into the anchor's 240-pixel
  rejoin area, then accepts its current position as the new natural offset.
- When the anchor settles, the original facing-relative formation returns:
  Lancers in front, Warriors behind them, and Archers at the rear.
- Stationary per-role slot ownership remains deterministic.

The formation does not snap toward whichever hostile happens to be nearest on
each frame. Its heading follows the anchor through angular smoothing and a
small dead zone. Every unit also retains a filtered Guard-slot destination;
minor anchor motion therefore does not invalidate locomotion or reverse the
unit's steering every tick.

Each slot has one owner. `CombatSpatialPolicy` assigns and releases slots;
individual units do not all calculate a new destination independently.
Movement uses arrival near the slot, while the steering layer filters only the
chosen path direction and speed. It does not add neighbor repulsion that can
fight the slot owner. Synchronized cohesion uses direct collider-aware steering
when a same-level line is clear. Walls, corridors, friendly bodies, different
levels, and ramps detach the affected unit into A*, whose moving target is
updated in 32-pixel increments. Arrival requires both distance and
collision-level agreement.
Stationary slots use the precise 53x37 ellipse, progressively slow during final
approach, and stop inside a settle/resume hysteresis band. A settled unit
remains Idle unless a concrete threat policy requests defence.

### Following a retreating anchor

Use two distances rather than one:

- Beyond `followStartDistance`, release `HoldDefence` and move toward the unit's
  updated formation slot.
- Inside the smaller `settleDistance`, stop following and resume the local
  defence policy.

The gap between these values is hysteresis. It prevents units from alternating
between follow and defend when the Hero stands near one threshold. If the Hero
retreats, all slots move with the anchor, so the formation withdraws in layers
instead of every unit pathfinding to the Hero's exact pivot.

### Local engagement

A defending unit may engage an enemy inside its defence radius only if doing so
does not violate its anchor leash. After the threat is gone or leaves the local
zone, the unit releases its combat target and returns to its slot. `Defence`
therefore means protect this area/anchor, not hold the defence animation forever.

## Target scoring and assignment

Target selection should use a deterministic scorer:

```text
score = rolePriority
      + threatToAnchor
      + distanceSuitability
      + vulnerableTargetBonus
      + currentTargetStickiness
      - unreachablePenalty
      - defendedMatchupPenalty
      - assignmentPressure
```

Weights come from the behavior profile. A target switch occurs only when the
new score exceeds the current score by `switchMargin`, except when the current
target becomes invalid.

### Explicit focus fire and autonomous distribution

There is no hard attacker-count limit:

- Every unit in an `Explicit` order retains its authored target.
- Every unit in a player `FocusThenAutonomous` order first targets the clicked
  entity, then resumes autonomous proximity-dominant acquisition after it dies.
- `Autonomous` acquisition subtracts a score penalty for each existing
  assignment, spreading units when useful without rejecting a target.
- Assignment bookkeeping is released on death, order change, target change,
  invalid path, or leash violation.
- Physical crowding around one target is solved by stable engagement slots,
  not by silently changing the player's target.

### Smooth movement/combat V2

The implemented pipeline is:

1. **Order resolver (event-driven):** validates a new Attack/Guard packet once
   and creates one persistent group order. Explicit target identity is immutable.
2. **Per-agent navigation:** each member follows one cached A* route to its
   stable slot. Moving goals are coarse-tracked instead of repathed per pixel.
3. **Stable slot assignment:** travel formation slots, Guard slots, and combat
   engagement slots have one owner and a lease. A slot changes only when the
   order/target becomes invalid or a measured threshold is exceeded.
4. **Local steering (every fixed tick):** follows the selected route direction
   directly and ignores only sub-three-degree direction noise.
   Steering cannot choose a target, stance, or new slot.
5. **Physics collision:** the collider policy remains authoritative, including
   collision between friendly unit bodies. No AI-side neighbor push,
   left/right yield, or second collision simulation fights navigation.
6. **Action commitment:** attack wind-up, impact, recovery, Guard intercept, and
   return-to-slot are committed states. Decision code cannot interrupt them
   except for death, a new player order, or an invalid target.

Recommended update rates are: movement integration every fixed tick, local
steering every fixed tick, target perception at 5-8 Hz with ID staggering, and
group-route refresh only after destination-cell/obstruction changes. For the
expected army size, the existing hierarchical A* can remain; a full flow-field
implementation is unnecessary until profiling shows much larger groups.

## Combat balance and deadlock prevention

The intended soft counter cycle is:

```text
Archer -> Lancer -> Warrior -> Archer
```

- Archer projectiles can damage a defending Lancer; the defender-owned matchup
  value receives only that Lancer's flat frontal defence reduction.
- A defending Lancer's frontal guard collider prevents a Warrior's shorter
  melee reach from entering the attack space.
- A Lancer can contest another defending Lancer with chip damage and knockback.
- A defending Warrior takes reduced damage but retains knockback.

Target priorities encourage this cycle; combat geometry and resolver profiles
create it. They are separate. Changing a priority must not silently change
damage rules.

Two Lancers must not both hold defence forever. A Guard order is not identical to
stance. Recommended MVP rule:

- Guard order strongly prefers guarding against a threatening Warrior.
- Against another Lancer in counter range, a defender may enter a committed
  counterattack window after a minimum guard time.
- Guard/counter decisions have minimum durations and cooldowns.
- Small deterministic variation can be derived from entity ID and encounter
  revision so opposing units do not transition on the same tick.
- Lancer-on-Lancer attacks always retain the configured chip damage/knockback
  path, ensuring eventual progress.

Do not roll a new random choice every frame. That produces flicker, makes bugs
hard to reproduce, and increases work without creating better tactics.

## Projectile-aware defence

Every Warrior scanning every Arrow every tick would approach `units x
projectiles` work and would also create perfect, robotic reactions. Projectile
threat detection should be centralized.

Implemented MVP:

1. `ProjectileSystem` exposes a read-only `ProjectileThreatSnapshot` containing
   projectile ID, intended target, current position, and remaining flight time.
2. Combat AI orders these snapshots by intended target and impact time.
3. A Warrior samples one deterministic reaction result for that projectile ID.
4. If accepted and still tactically legal, it schedules/requests
   `SetDefenceIntent` before impact.
5. The decision remains stable until the threat resolves; it is not rerolled.

The projectile remains authoritative. If another unit steps into the Arrow,
collision decides who is hit; the intended defender's reaction does not redirect
or reserve the projectile.

Later, if battles contain many untargeted/interceptable projectiles, one
projectile system can query a spatial index along each trajectory corridor and
publish nearby threat facts. This is still one centralized broad-phase pass,
not independent prediction in every unit brain.

## Lancer defence collider activation

The Lancer guard area becomes a hard frontal movement collider only while the
stance is active. Enabling a collider over units already inside it must not trap
them.

On the transition from inactive to active:

1. Construct the guard shape from current facing.
2. Query overlapping movement bodies.
3. Compute a minimum translation vector that moves each hostile body outside
   the guard shape, biased away from the Lancer/front line.
4. Validate the destination against terrain and static collision.
5. Apply the one-time depenetration/knockback through the movement/collision
   authority, then enable hard blocking.
6. If no valid displacement exists, delay hard blocking for that overlapping
   pair until it separates; never push it through a wall or repeatedly teleport
   it each frame.

After activation, ordinary collision response prevents new penetration. Allies
should use soft avoidance/separation around the guard; the hard denial rule is
for hostiles. This transition logic belongs to defence collision, not animation
code and not the AI decision system.

## Existing defensive outcome rules

Defence is a hold-based stance. Player input and AI decisions request the same
`SetDefenceIntent`, so defence systems do not distinguish their source.

### Lancer defence

While a Lancer holds its defensive position:

- Its defensive/attack area becomes an active blocking collider in front of
  the unit.
- A Warrior's melee range cannot pass this collider and reach the ordinary
  hurtbox, so a frontal Warrior attack causes no damage.
- An Archer can still attack it; matchup damage is reduced only by the
  Lancer's authored flat defence amount.
- Another Lancer applies configured chip damage and knockback.

The Warrior block is primarily a geometry/contact rule. Accepted hits then use
the ordinary defender-owned matchup value and flat defence reduction.

### Warrior defence

While a Warrior holds its defensive position:

- Incoming valid attacks still connect.
- Damage is reduced rather than cancelled.
- Knockback remains active.

This is a mitigation rule and does not create the Lancer reach barrier.

### Outcome matrix

| Defender | Incoming attacker | Frontal outcome |
| --- | --- | --- |
| Lancer | Warrior | Guard collider prevents short melee reach; no damage |
| Lancer | Archer | Matchup damage minus Lancer's flat defence reduction |
| Lancer | Lancer | Small damage and knockback |
| Warrior | Any valid attacker | Reduced damage and normal knockback |

Rear or otherwise unguarded attacks use ordinary attack-resolution rules.

## UI command flow

- The top roster shows one 64x64 avatar button for each living Blue Warrior,
  Lancer, and Archer.
- A click replaces selection; Shift-click toggles one unit; double-click
  selects every living Blue unit of that role. Shift-double-click adds a role.
- Selected buttons and world entities read the same `SelectionState` and use a
  selected tint/marker.
- No command-mode key is required. With at least one army unit selected,
  hovering a living hostile entity changes the mouse to `Icon_05`; clicking it
  emits one immutable Attack packet for the selected IDs.
- Hovering the friendly Hero or a living friendly building changes the mouse to
  `Icon_06`; clicking it emits the Guard packet. Friendly army units and Pawns
  remain ordinary world targets and never show the Guard cursor.
- Empty/invalid world space uses the ordinary cursor and emits no army order.
  Screen UI controls retain their ordinary hover cursor.
- UI only emits selection/order requests. `UnitOrderSystem` performs all live
  entity, faction, target, health, and garrison validation.

## Level-authored enemy behavior

Enemy setup should resolve authored groups into the same `IssueUnitOrderIntent`
used by the player UI. Example level-flow shape:

```json
{
  "unitGroups": [
    {
      "id": "red_front_line",
      "faction": "Red",
      "members": { "entityTag": "red_front_line" },
      "order": "GuardTarget",
      "target": { "entityTag": "red_castle" }
    },
    {
      "id": "red_archers",
      "faction": "Red",
      "members": { "entityTag": "red_archers" },
      "order": "AttackTarget",
      "target": { "entityTag": "blue_hero" }
    }
  ]
}
```

LDtk owns entity placement and stable tags/group membership. Level-flow JSON
owns encounter policy and references those tags. Level composition validates
and resolves references once. Combat AI then sees only per-entity order data
and concrete IDs; it does not know which file supplied them.

This supports the example encounter of three Red Lancers defending a line in
front of a Castle while two Red Archers attack, without a bespoke `Level1AI`
system.

## System boundaries

- `SelectionSystem`: owns the mixed-role selected-ID set; UI sends gestures.
- `UnitOrderSystem`: validates command packets and writes persistent data-only
  `UnitOrderComponent` values.
- `CombatAiIntentSystem`: currently coordinates local perception, soft target
  assignment pressure, stable role slots, tactical state, and ordinary intent
  emission. Perception/assignment can be extracted behind the same boundary
  when battle size justifies a spatial index.
- Steering/pathfinding: turns destinations into legal movement while preserving
  arrival and local separation.
- `DefenceSystem`: owns persistent stance state and facing.
- `DefenceCollisionSystem`: synchronizes active Lancer guard geometry into the
  collision view and owns activation depenetration.
- `DefenceResolver`: classifies impact outcome from data and contact direction.
- `AttackResolver`: applies damage/knockback results and emits events.
- Projectile/threat systems: own Arrow simulation and centralized threat facts.
- Presentation/audio: observe events; they never decide tactical or combat
  truth.

## Performance and determinism

- Use the existing fixed simulation clock for decisions and intent execution.
- Run expensive perception/target scoring at a lower fixed cadence (for example
  5-10 Hz) with entity-ID phase staggering.
- Use spatial queries rather than scanning every entity.
- Immediately invalidate targets/slots from authoritative entity and order
  changes.
- Cache current target and local facts for the short decision interval.
- Seed any allowed reaction variation from stable simulation values. Do not use
  wall-clock randomness.
- Update movement, collision, active projectiles, and committed actions each
  simulation tick.

Full ORCA/RVO crowd avoidance is intentionally not an MVP dependency. Arrival,
slot reservation, cached per-agent routes, existing pathfinding, and the authoritative
physics policy are enough for the expected army size. Reciprocal collision
avoidance remains a later option only if profiling demonstrates dense-crowd
blocking that cannot be solved by formation spacing and authored topology.

## Implementation sequence

Completed in the MVP:

1. Persistent selected-unit order data and semantic command intent.
2. Per-entity roster, Shift selection, role double-click, and command cursors.
3. Explicit target policy, soft autonomous assignment scoring, Attack
   execution, and fallback.
4. Anchor-relative Guard slots, local engagement, follow/settle hysteresis,
   Lancer line holding, and direct-swing defence reaction.
5. Archer minimum-range kite commitment.
6. Coarse moving-target route tracking, bounded incremental A*, direct-path
   validation, direct route steering, and friendly/hostile/static collision.
7. Immutable live-projectile threat snapshots and one deterministic Warrior
   guard decision per incoming Arrow.

Next iterations:

1. Move role ranges, weights, formation offsets, and reaction probabilities to
   catalog-owned `AiBehaviorProfile` data.
2. Replace broad entity scans with a shared spatial perception query when
   measured battle size warrants it.
3. Resolve enemy group orders and anchor tags from level-flow JSON instead of
   the temporary Red-unit bootstrap.
4. Tune values from battle playtests before considering ORCA/RVO.

Each step should reach the same endpoint: AI emits intents; existing gameplay
systems validate and execute them. No phase should add an AI-only damage,
movement, or animation path.

## Acceptance scenarios

- Blue Lancers ordered to Defence form in front of the Hero and follow when the
  Hero retreats beyond the follow threshold.
- Blue Warriors and Archers occupy their own formation bands and do not all
  pathfind to the Hero pivot.
- An Attack-order Lancer prefers enemy Lancers/Warriors but attacks another
  reachable hostile when those candidates are unavailable.
- An Attack-order Warrior prefers an Archer and does not endlessly press into
  a defending Lancer if another valid target exists.
- Every selected unit preserves an explicit clicked target; no attacker-count
  rule silently redirects it.
- Autonomous groups may distribute through soft score pressure without making
  any living target unavailable.
- Lancer-versus-Lancer defence cannot become permanent mutual guarding.
- A Warrior reacts to an incoming Arrow at most once for that projectile; the
  result is reproducible.
- Activating Lancer defence while an enemy overlaps the guard shape pushes or
  releases that enemy safely instead of trapping it.
- The same authored Red group can defend a Castle while Blue groups defend the
  Hero; no faction-specific AI branch is required.

## Research references

- Dave Pottinger, [Coordinated Unit
  Movement](https://www.gamedeveloper.com/programming/coordinated-unit-movement):
  path execution, deterministic collision priority, and retaining avoidance
  decisions across simulation frames.
- Frank Cheng, [Pathing in Age of Empires IV: Flow Fields and Steering
  Behaviors](https://www.gdcvault.com/play/1028036/): hierarchical A*, shared
  flow information, and local steering as separate pathing layers.
- World's Edge, [Age of Empires II: DE Update
  81058](https://www.ageofempires.com/news/age-of-empires-ii-definitive-edition-update-81058/):
  formation straight-line pathing, waypoint smoothing, bump backtracking, and
  collision stutter fixes.
- Craig W. Reynolds, [Steering Behaviors for Autonomous
  Characters](https://www.red3d.com/cwr/steer/gdc99/): action-selection,
  steering, and locomotion layers; arrival, separation, leader following, and
  behavior combination.
- Damian Isla, [Handling Complexity in the Halo 2
  AI](https://www.gamedeveloper.com/programming/gdc-2005-proceeding-handling-complexity-in-the-i-halo-2-i-ai): hierarchical
  behavior organization and designer-authored orders that constrain allowed
  behavior.
- van den Berg, Guy, Lin, and Manocha, [Reciprocal n-body Collision
  Avoidance](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf): scalable
  local multi-agent collision avoidance; retained here as a future option, not
  an MVP requirement.
