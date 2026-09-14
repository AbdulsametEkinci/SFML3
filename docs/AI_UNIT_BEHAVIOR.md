# AI Unit Behavior

## Status

This document is the target design for friendly and enemy combat-unit AI.
The hold-based stance, defender-owned response profiles, independent attack
cadence, and Lancer guard collision/depenetration exist today. The army orders,
formation behavior, target assignment, and tactical decision systems described
below are planned work.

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

- The player and level data can issue two army doctrines: `Attack` and
  `Defence`.
- A doctrine constrains a unit's purpose; it does not directly select its
  animation or force it to attack/guard every frame.
- Every unit makes small tactical decisions inside its current doctrine and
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
| Doctrine/order | All Blue Lancers defend the Hero | UI or level-authored order system |
| Tactical state | This Lancer must return to its formation slot | Combat AI system |
| Intent | Move, attack this entity, hold/release defence | Existing gameplay intent pipeline |
| Outcome | Attack blocked, chip damage, knockback, death | Collision/defence/attack systems |

The intended flow is:

```text
UI command or authored level order
                 |
                 v
        Group doctrine state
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

### Group doctrine

```cpp
enum class UnitDoctrine
{
    Attack,
    Defence
};

struct ArmyGroupKey
{
    PlayerColor faction;
    EntityKind unitKind;
    // A future authored group/tag can be added without changing the command.
};

struct ArmyDoctrine
{
    UnitDoctrine doctrine = UnitDoctrine::Defence;
    std::optional<EntityId> anchor;
    std::uint64_t revision = 0;
};
```

`ArmyDoctrineState` is shared army-level state keyed by `ArmyGroupKey`; it is
not copied into UI widgets. A command updates the state, and currently alive
units observe its revision. Newly spawned units inherit their group's current
doctrine automatically.

The input command should be semantic:

```cpp
struct AssignUnitDoctrineIntent
{
    PlayerColor faction;
    EntityKind unitKind;
    UnitDoctrine doctrine;
    std::optional<EntityRef> defenceAnchor;
};
```

`EntityRef` is an authoring/runtime boundary. UI can already provide a concrete
entity. Level data can provide a stable entity tag or group ID, which level
composition resolves to an `EntityId`. Core AI should not search for strings.

### Per-unit tactical state

```cpp
enum class TacticalMode
{
    AcquireTarget,
    ApproachTarget,
    MaintainRange,
    AttackTarget,
    HoldDefence,
    FollowAnchor,
    MoveToFormationSlot,
    Recover
};

struct AiTacticalState
{
    TacticalMode mode = TacticalMode::AcquireTarget;
    std::optional<EntityId> target;
    std::optional<FormationSlotId> slot;
    float decisionCooldown = 0.0f;
    float commitmentRemaining = 0.0f;
    std::uint64_t observedDoctrineRevision = 0;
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

These values belong in the catalog later. They must not become `if Lancer` or
`if Red` branches inside AI systems. Unit speed, attack speed, damage, and
attack geometry stay in their existing motion/attack profiles; AI reads them
instead of duplicating them.

## Shared tactical update

The combat AI update is a small hierarchical state machine with scored choices,
not one large behavior tree and not unconstrained randomness:

1. Resolve the current group doctrine and anchor.
2. Validate the existing target, formation slot, and reservations.
3. Build a local perception snapshot through spatial queries.
4. Run the doctrine-specific decision policy.
5. Emit at most the necessary semantic intent changes.
6. Let movement, action, defence, projectile, and attack systems resolve them.

Forced transitions such as target death, doctrine revision, invalid anchor, or
being displaced outside the leash happen immediately. Ordinary target scoring
can run at a lower frequency and be staggered by entity ID. Movement and active
attacks continue to update every simulation tick.

The existing `AiIntentSystem` currently follows authored routes. Combat AI
should be a separate system (for example `CombatAiIntentSystem`) or a separate
policy module behind it, so route playback does not grow into a monolithic AI
class.

## Attack doctrine

An attacking group advances and fights, but each unit still preserves its role.

General loop:

1. Keep the current target while it remains valid and is not substantially
   worse than a new candidate.
2. Otherwise acquire a target using role priority, distance, threat, and target
   assignment capacity.
3. Move to effective attack range.
4. Face and emit `AttackIntent` when action state/cooldown permits.
5. Recover, maintain spacing, and reassess after the attack commitment ends.

Role rules:

- Lancer priority: enemy Lancer, then enemy Warrior. Other hostile entities are
  fallbacks, not invalid targets.
- Warrior priority: enemy Archer, then enemy Warrior. A defended Lancer receives
  a large negative suitability score because repeatedly walking into its guard
  line is not useful.
- Archer keeps a preferred range. It approaches when too far, attacks inside
  its range band, and retreats/repositions when an enemy crosses its minimum
  range. The Archer is intentionally slower, so kiting is positional advantage,
  not guaranteed escape.

Priority is a weight, not a hard filter. If the preferred role is unavailable,
full, unreachable, or outside the combat leash, the unit must choose another
valid enemy. This prevents idle units and matchup deadlocks.

## Defence doctrine

Defence requires an anchor entity. The friendly default is the Hero, but this
default is resolved when the command is composed, not hard-coded in AI. An
enemy group can defend a Castle, Tower, commander, point entity, or another
authored anchor using the same data and systems.

### Formation

Formation slots are generated relative to the anchor's position and facing:

- Lancers occupy the front line.
- Warriors occupy the second line and fill front-line gaps when necessary.
- Archers occupy rear/side slots near the anchor.

Each slot has one owner. `FormationAssignmentSystem` assigns and releases slots;
individual units do not all calculate the same destination independently.
Movement uses arrival near the slot and local separation from neighbors. This
keeps the formation coherent without forcing units onto rails.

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

### Preventing the whole army from attacking one entity

`CombatTargetAssignmentSystem` owns reservations, similar in purpose to pawn
work reservations:

- A target normally accepts at most two assigned attackers.
- A reservation is refreshed while the attacker remains committed.
- It is released on death, doctrine change, target change, invalid path, or
  leash violation.
- Capacity is configurable by target/role; large buildings can accept more.
- Capacity creates a score penalty or ordinary rejection while alternatives
  exist.
- If no other reachable hostile target exists, overflow is permitted rather
  than leaving units idle forever.

The last rule is essential for `Lancer vs Lancer` and final-target scenarios.
Reservations coordinate choices; they must never make a living target
permanently untargetable.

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

Two Lancers must not both hold defence forever. Doctrine is not identical to
stance. Recommended MVP rule:

- Defence doctrine strongly prefers guarding against a threatening Warrior.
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

Recommended MVP:

1. Projectile launch registers an `IncomingThreat` containing projectile ID,
   intended target, estimated impact time, and attack direction.
2. `AiThreatSystem` evaluates that threat once for the intended defender.
3. A defence-capable unit samples one deterministic reaction result for this
   threat using profile values such as awareness, reaction chance, lead time,
   and cooldown.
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

There is no individual-unit selection in the first version.

- The top HUD shows Warrior, Lancer, and Archer icons.
- The count below each icon is a read model of alive, player-owned units.
- Selecting an available unit type reveals `Attack` and `Defence` actions.
- Choosing an action emits one `AssignUnitDoctrineIntent` for the faction and
  unit kind.
- The UI never loops over entities or edits AI components directly.
- A group with zero alive units can be hidden or disabled.

The current doctrine should remain visible on the icon. Because doctrine state
belongs to the army/session rather than existing units, newly spawned units of
that type can join the selected behavior without another click.

## Level-authored enemy behavior

Enemy setup should enter through the same group-doctrine command/state used by
the player UI. Example catalog shape:

```json
{
  "unitGroups": [
    {
      "id": "red_front_line",
      "faction": "Red",
      "unitKind": "Lancer",
      "doctrine": "Defence",
      "anchor": { "entityTag": "red_castle" }
    },
    {
      "id": "red_archers",
      "faction": "Red",
      "unitKind": "Archer",
      "doctrine": "Attack"
    }
  ]
}
```

LDtk owns entity placement and stable tags/group membership. Level-flow JSON
owns encounter policy and references those tags. Level composition validates
and resolves references once. Combat AI then sees faction, group doctrine, and
an optional concrete anchor; it does not know which file supplied them.

This supports the example encounter of three Red Lancers defending a line in
front of a Castle while two Red Archers attack, without a bespoke `Level1AI`
system.

## System boundaries

- `ArmyDoctrineSystem`: accepts group doctrine intents and owns current
  faction/kind/group orders.
- `CombatPerceptionSystem`: produces local hostile/threat facts using spatial
  queries.
- `CombatTargetAssignmentSystem`: owns attacker reservations and target
  capacity.
- `FormationAssignmentSystem`: generates and reserves slots around an anchor.
- `CombatAiIntentSystem`: chooses tactical state and emits ordinary intents.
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
- Immediately invalidate targets/slots from authoritative entity and doctrine
  changes.
- Cache current target and local facts for the short decision interval.
- Seed any allowed reaction variation from stable simulation values. Do not use
  wall-clock randomness.
- Update movement, collision, active projectiles, and committed actions each
  simulation tick.

Full ORCA/RVO crowd avoidance is intentionally not an MVP dependency. Arrival,
slot reservation, local separation, existing pathfinding, and one-time
depenetration are enough for the expected army size. Reciprocal collision
avoidance remains a later option if dense crowds expose unsolved oscillation or
blocking.

## Recommended implementation order

1. Add doctrine/profile/tactical-state data and the group doctrine intent.
2. Add target scoring and expiring target reservations.
3. Implement Attack doctrine for Lancer and Warrior through existing intents.
4. Add Archer preferred-range behavior using the same target assignment.
5. Add anchor-relative formation slots and Defence follow/settle hysteresis.
6. Add local defence engagement and guaranteed return-to-slot behavior.
7. Implement Lancer guard collider activation/depenetration and tuned combat
   outcomes.
8. Add centralized projectile threats and one-decision-per-threat reactions.
9. Add the unit-type HUD command panel.
10. Load enemy group orders and anchors from level data, then tune profile
    values from real battles.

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
- No ordinary target has more than two assigned attackers while alternative
  targets are available.
- The final remaining target can receive overflow attackers, so combat ends.
- Lancer-versus-Lancer defence cannot become permanent mutual guarding.
- A Warrior reacts to an incoming Arrow at most once for that projectile; the
  result is reproducible.
- Activating Lancer defence while an enemy overlaps the guard shape pushes or
  releases that enemy safely instead of trapping it.
- The same authored Red group can defend a Castle while Blue groups defend the
  Hero; no faction-specific AI branch is required.

## Research references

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
