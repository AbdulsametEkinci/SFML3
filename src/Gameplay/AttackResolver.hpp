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

    // Resolve one attack. When applyDamage is true this applies knockback,
    // health damage, and (on depletion) emits EntityDefeatedEvent; removal is
    // left to DefeatedSystem. When false it performs the same geometry sweep
    // and emits AttackImpactEvent for visual feedback only (no damage).
    void resolve(
        EntityId attackerId,
        Gameplay::GameplayEventBuffer& outEvents,
        bool applyDamage);

private:
    CollisionWorld& m_collisionWorld;
    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
};
