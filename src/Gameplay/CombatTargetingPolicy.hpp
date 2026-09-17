#pragma once

#include "CombatTargetQuery.hpp"
#include "../Entity/CombatAiComponent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

class CollisionWorld;

namespace Gameplay
{
struct CombatTargetSearchContext
{
    sf::Vector2f origin;
    float radius = 0.0f;
    // A Guard order supplies its persistent anchor here. Candidates actively
    // attacking it receive threat priority without replacing the order target.
    EntityId protectedTarget;
    sf::Vector2f protectedOrigin;
    float protectedRadius = 0.0f;
    // Excludes this unit's own target lease from assignment-pressure scoring.
    EntityId currentTarget;
};

// Owns tactical target eligibility, scoring and the per-frame assignment
// ledger. It does not choose tactical states or issue gameplay intents.
class CombatTargetingPolicy
{
public:
    void clear();
    void beginFrame();

    [[nodiscard]] bool activeArmyUnit(
        EntityId entity,
        const EntityRegistry& entities,
        const ComponentRegistry& components) const;

    [[nodiscard]] std::optional<CombatTargetSnapshot> snapshot(
        EntityId actor,
        EntityId target,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        const CollisionWorld& collisionWorld) const;

    [[nodiscard]] std::optional<CombatTargetSnapshot> inAttackRange(
        EntityId attacker,
        EntityId target,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        const CollisionWorld& collisionWorld,
        float radiusScale = 1.0f) const;

    // Retains and registers an existing lease when it is still legal.
    // Invalid leases are cleared from the component.
    [[nodiscard]] bool retain(
        EntityId actor,
        CombatAiComponent& ai,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        const CollisionWorld& collisionWorld);

    [[nodiscard]] EntityId acquire(
        EntityId actor,
        EntityKind actorKind,
        const CombatTargetSearchContext& context,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        const CollisionWorld& collisionWorld) const;

    [[nodiscard]] bool prefersChallenger(
        EntityId actor,
        EntityKind actorKind,
        EntityId current,
        EntityId challenger,
        const CombatTargetSearchContext& context,
        const EntityRegistry& entities,
        const ComponentRegistry& components) const;

    void assign(CombatAiComponent& ai, EntityId target);
    void release(CombatAiComponent& ai);

private:
    [[nodiscard]] std::optional<float> threatScore(
        EntityId actor,
        EntityKind actorKind,
        EntityId candidate,
        const CombatTargetSearchContext& context,
        const EntityRegistry& entities,
        const ComponentRegistry& components) const;
    [[nodiscard]] std::size_t assignmentCount(EntityId target) const;
    void incrementAssignment(EntityId target);
    void decrementAssignment(EntityId target);

    std::vector<std::pair<EntityId, std::size_t>> m_assignments;
};
}
