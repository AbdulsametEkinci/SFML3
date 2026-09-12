#pragma once

#include "../Gameplay/GameplayEvent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

class CollisionWorld;

namespace Gameplay
{
// Normalized damage/knockback direction from `source` toward `target`, falling
// back to the source's facing when they coincide. Shared by combat and
// resource-harvest damage so both paths apply the same null-safe rule.
[[nodiscard]] sf::Vector2f damageDirection(
    const ComponentRegistry& components,
    EntityId source,
    EntityId target);
}

// Owns authoritative combat resolution. Given one attacking entity it finds
// every valid target hit by the attack geometry, applies damage and knockback,
// and emits confirmed GameplayEvents. It does not remove defeated targets:
// that is a confirmed-fact reaction performed later by the gameplay
// DefeatedSystem (event-driven removal). It mirrors ResourceHarvestSystem so
// both combat paths share the same intent -> fact contract.
class AttackResolver
{
public:
    AttackResolver(
        CollisionWorld& collisionWorld,
        EntityRegistry& entities,
        ComponentRegistry& components);

    // One geometry sweep at impact applies knockback and damage and emits
    // feedback/result events. DefeatedSystem handles subsequent removal.
    void resolve(
        EntityId attackerId,
        Gameplay::GameplayEventBuffer& outEvents);

    // Resolves one target selected by a gameplay projectile. Geometry and
    // travel timing have already been validated by ProjectileSystem.
    [[nodiscard]] bool resolveProjectileHit(
        EntityId attackerId,
        EntityId targetId,
        sf::Vector2f hitPosition,
        sf::Vector2f direction,
        const AttackEffectProfile& effect,
        Gameplay::GameplayEventBuffer& outEvents);

private:
    [[nodiscard]] bool resolveHit(
        EntityId attackerId,
        EntityId targetId,
        EntityKind targetKind,
        sf::Vector2f impactPosition,
        sf::Vector2f targetCenter,
        sf::Vector2f direction,
        sf::Vector2f knockback,
        const AttackEffectProfile& effect,
        Gameplay::AttackImpactDelivery delivery,
        Gameplay::GameplayEventBuffer& outEvents);

    CollisionWorld& m_collisionWorld;
    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
};
