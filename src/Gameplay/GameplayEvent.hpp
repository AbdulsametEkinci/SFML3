#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <variant>
#include <vector>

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
// health mutation, no removal is implied. Presentation reacts to it (squash,
// shake, flash) earlier than the authoritative AttackResolvedEvent.
struct AttackImpactEvent
{
    EntityId attacker;
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    // World-space point where the blow strikes.
    sf::Vector2f hitPosition;
    // Attacker-to-target unit vector.
    sf::Vector2f direction;
    // Knockback the blow will eventually apply (informational; actual
    // displacement happens at AttackResolvedEvent time).
    sf::Vector2f knockback;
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
};

// A resource was added to the stockpile (e.g. wood from a felled tree).
// Presentation/UI react to it so they no longer poll the stockpile each frame.
struct ResourceDepositedEvent
{
    ResourceKind kind;
    int amount;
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
}
