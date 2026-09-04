#pragma once

#include "../Entity/EntityKind.hpp"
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

using GameplayEvent = std::variant<
    EntityDamagedEvent,
    AttackImpactEvent,
    AttackResolvedEvent,
    EntityDefeatedEvent,
    ResourceDepositedEvent,
    ResourceDepletedEvent>;
using GameplayEventBuffer = std::vector<GameplayEvent>;
}
