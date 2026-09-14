#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ProjectileKind.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <variant>
#include <vector>
#include <string>
#include <cstdint>
#include <optional>

namespace Gameplay
{
// Events are confirmed simulation facts. Unlike intents, consumers must not
// use them to decide whether an action is legal or mutate gameplay state.
struct EntityDamagedEvent
{
    EntityId source;
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    float damage = 0.0f;
    sf::Vector2f direction;
    // World position of the victim, for distance-attenuated presentation
    // reactions (e.g. the harm thunk's voice allocation).
    sf::Vector2f position;
};

// The attack blow visually connects mid-swing. Pure feedback: no damage, no
// health mutation, no removal is implied by consuming this event. It is
// emitted alongside the authoritative damage/result events at impact.
enum class AttackImpactDelivery
{
    Direct,
    Projectile,
};

struct AttackImpactEvent
{
    EntityId attacker;
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    // World-space point where the blow strikes.
    sf::Vector2f hitPosition;
    // Attacker-to-target unit vector.
    sf::Vector2f direction;
    // Knockback initiated by this impact (informational for presentation).
    sf::Vector2f knockback;
    AttackImpactDelivery delivery = AttackImpactDelivery::Direct;
};

// Authoritative combat outcome: the impact was accepted by the defender's
// active guard arc, so no damage or knockback was applied.
struct AttackBlockedEvent
{
    EntityId attacker;
    EntityId defender;
    EntityKind defenderKind = EntityKind::Unknown;
    sf::Vector2f hitPosition;
    sf::Vector2f direction;
    AttackImpactDelivery delivery = AttackImpactDelivery::Direct;
};

// A resolved attack that dealt damage. Carries the authoritative outcome so
// listeners (knockback, UI feedback, audio, death) react to one fact instead
// of re-deriving it from health.
struct AttackResolvedEvent
{
    EntityId attacker;
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    float damage = 0.0f;
    // World-space point where the attack struck (attack centre).
    sf::Vector2f hitPosition;
    // Direction from attacker to target (unit vector).
    sf::Vector2f direction;
    // Knockback pushes the target this far (0.0f = no knockback).
    sf::Vector2f knockback;
    // Presentation can select feedback appropriate to a direct weapon or a
    // projectile without looking the attacker up in mutable world state.
    AttackImpactDelivery delivery = AttackImpactDelivery::Direct;
    bool targetKilled = false;
};

// An entity's health reached zero and it is being defeated (felled / killed /
// removed). Presentation and other read-model consumers may react to it.
struct EntityDefeatedEvent
{
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    std::optional<PlayerColor> factionColor;
};

// Construction reached completion. Presentation may play completion feedback.
struct BuildingCompletedEvent
{
    EntityId building;
    sf::Vector2f position;
};

// Cargo was transferred from a worker into the global stockpile at a Castle.
// Presentation/UI react only to this confirmed delivery fact.
struct ResourceDepositedEvent
{
    EntityId worker;
    EntityId castle;
    ResourceKind kind;
    int amount;
    sf::Vector2f position;
};

// A level/quest rule granted resources without pretending that a worker
// deposited cargo. UI can refresh from this authoritative stockpile fact.
struct ResourceGrantedEvent
{
    ResourceKind kind = ResourceKind::Wood;
    int amount = 0;
    std::string sourceRuleId;
};

enum class DialoguePresentationKind
{
    Speech,
    Question,
    Response,
};

// One modal conversation session was successfully opened. Presentation may
// react once (for example with the paper-unroll sound); page changes continue
// to use DialoguePresentedEvent and must not retrigger opening feedback.
struct DialogueOpenedEvent
{
    EntityId actor;
    EntityId speaker;
};

struct DialoguePresentedEvent
{
    EntityId actor;
    EntityId speaker;
    DialoguePresentationKind kind = DialoguePresentationKind::Speech;
    std::string text;
    std::vector<std::string> choices;
    bool canAdvance = true;
    bool canClose = false;
};

// Stable branch fact for future quest/reward systems. The dialogue renderer
// never decides whether a selected branch is correct or grants rewards.
struct DialogueChoiceCommittedEvent
{
    EntityId actor;
    EntityId speaker;
    std::size_t stepIndex = 0;
    std::size_t choiceIndex = 0;
    bool correct = false;
};

struct DialogueCompletedEvent
{
    EntityId actor;
    EntityId speaker;
};

// A presentation session ended. Unlike DialogueCompletedEvent, this can be
// emitted again when replayable speech reaches its end.
struct DialogueClosedEvent
{
    EntityId actor;
    EntityId speaker;
};

// A resource source ran out of HP and was depleted. The entity may remain in
// the world (RemainInWorld → stump) or be removed (RemoveEntity). This fact
// is independent of EntityDefeatedEvent: a felled tree is both depleted and
// defeated but the two facts carry different payloads for different consumers.
struct ResourceDepletedEvent
{
    EntityId source;
    EntityKind sourceKind = EntityKind::Unknown;
    ResourceKind resourceKind = ResourceKind::Wood;
    sf::Vector2f position;
    int level = 0;
};

// A gameplay-owned projectile was created at an authored weapon-release
// marker. Presentation may create a matching visual but does not own travel
// time, target validation, or damage.
struct ProjectileLaunchedEvent
{
    std::uint32_t projectileId = 0;
    ProjectileKind kind = ProjectileKind::Arrow;
    EntityId source;
    EntityId target;
    sf::Vector2f sourcePosition;
    sf::Vector2f targetPosition;
    float arcHeight = 0.0f;
    float flightDuration = 0.0f;
    // Domain depth facts captured at release. Presentation decides how these
    // map onto render layers; gameplay never carries a render-depth policy.
    int sourceLevel = 0;
    int sourceDepth = 0;
    int targetDepth = 0;
};

enum class ProjectileImpactSurface
{
    Entity,
    Ground,
};

// The authoritative projectile lifecycle ended. `target` is the body that
// was actually intersected and is empty for a ground impact. It may differ
// from ProjectileLaunchedEvent::target when another legal body crosses the
// fixed flight path.
struct ProjectileImpactedEvent
{
    std::uint32_t projectileId = 0;
    ProjectileKind kind = ProjectileKind::Arrow;
    EntityId source;
    EntityId target;
    sf::Vector2f position;
    sf::Vector2f direction;
    float flightProgress = 1.0f;
    ProjectileImpactSurface surface = ProjectileImpactSurface::Ground;
};

// ---- Animation / presentation cues -----------------------------------------
//
// Cues are suggestions, not gameplay-authoritative facts: an entity started
// an attack swing, a gatherer struck a resource, a walker's foot hit the
// ground. They travel on the same frame-owned transport and are routed to
// presentation subscribers (AudioSystem plays them only if the voice manager
// admits the request). Consumers must not use a cue to decide legality or to
// mutate gameplay state.

// "The attack swing just began" - emitted the frame ActionComponent flips to
// Attacking. The weapon clip set is picked from the attacker kind, and the
// same variant the animation samples keeps the clip paired to the swing.
struct SwingCue
{
    EntityId attacker;
    EntityKind attackerKind = EntityKind::Unknown;
    int variant = 0;
    sf::Vector2f position;
};

// "A gatherer's strike contacted a resource" - emitted at the moment the
// resource actually takes damage (the interim work-impact marker). The job
// selects the impact clip family (Lumberjack -> Chop, Miner -> Mine).
struct WorkImpactCue
{
    EntityId worker;
    PawnJob job = PawnJob::Unassigned;
    sf::Vector2f position;
};

// "A walker's foot struck the ground" - produced by the walk-animation clock
// owner (Animation::Playback), so audio never re-derives cadence from raw
// motion timers.
struct FootstepCue
{
    EntityId walker;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
};

using GameplayEvent = std::variant<
    BuildingCompletedEvent,
    EntityDamagedEvent,
    AttackImpactEvent,
    AttackBlockedEvent,
    AttackResolvedEvent,
    EntityDefeatedEvent,
    ResourceDepositedEvent,
    ResourceGrantedEvent,
    DialogueOpenedEvent,
    DialoguePresentedEvent,
    DialogueChoiceCommittedEvent,
    DialogueCompletedEvent,
    DialogueClosedEvent,
    ResourceDepletedEvent,
    ProjectileLaunchedEvent,
    ProjectileImpactedEvent,
    SwingCue,
    WorkImpactCue,
    FootstepCue>;
using GameplayEventBuffer = std::vector<GameplayEvent>;
}
