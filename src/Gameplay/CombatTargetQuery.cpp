#include "CombatTargetQuery.hpp"

#include "InteractionAreaQueries.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <limits>

namespace
{
const InteractionArea* incomingCombatArea(
    EntityId target,
    EntityKind kind,
    const ComponentRegistry& components)
{
    if (!isBuildingKind(kind))
    {
        return components.getInteraction(target);
    }
    const DamageAreaComponent* damageArea =
        components.getDamageArea(target);
    return damageArea ? &damageArea->area : nullptr;
}

float distanceSquared(sf::Vector2f first, sf::Vector2f second)
{
    const sf::Vector2f delta = first - second;
    return delta.x * delta.x + delta.y * delta.y;
}
}

namespace Gameplay
{
bool areHostile(
    EntityId first,
    EntityId second,
    const ComponentRegistry& components)
{
    const FactionComponent* firstFaction =
        components.getFaction(first);
    const FactionComponent* secondFaction =
        components.getFaction(second);
    return !firstFaction || !secondFaction ||
           firstFaction->color != secondFaction->color;
}

bool attackDepthMatches(
    int attackerDepth,
    int targetDepth,
    const AttackTargetProfile& profile)
{
    if (attackerDepth < 0 || targetDepth < 0)
    {
        return false;
    }
    const int reach = std::max(profile.maximumDepthDelta, 0);
    const int delta = targetDepth - attackerDepth;
    return delta >= -reach && delta <= reach;
}

std::optional<CombatTargetSnapshot> combatTargetSnapshot(
    EntityId target,
    const AttackTargetProfile& profile,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld)
{
    if (!target || !entities.contains(target))
    {
        return std::nullopt;
    }

    const EntityKind kind = entities.kind(target);
    const HealthComponent* health = components.getHealth(target);
    if (!health || health->depleted() ||
        components.getResourceSource(target) ||
        (profile.entityKind && *profile.entityKind != kind))
    {
        return std::nullopt;
    }

    const TransformComponent* transform = components.getTransform(target);
    const FacingComponent* facing = components.getFacing(target);
    const InteractionArea* area = incomingCombatArea(
        target,
        kind,
        components);
    if (!transform || !facing || !area)
    {
        return std::nullopt;
    }

    const std::optional<sf::FloatRect> bounds =
        InteractionAreaQueries::boundsAt(
            *area,
            transform->position,
            facing->horizontal());
    if (!bounds)
    {
        return std::nullopt;
    }

    return CombatTargetSnapshot{
        target,
        kind,
        transform->position,
        bounds->position + bounds->size * 0.5f,
        *bounds,
        collisionWorld.collisionLevel(target),
        area,
        facing->horizontal(),
    };
}

std::optional<CombatTargetSnapshot> acquireAttackTarget(
    EntityId attacker,
    std::optional<EntityId> preferredTarget,
    const AttackProfile& attack,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld)
{
    const TransformComponent* attackerTransform =
        components.getTransform(attacker);
    if (!attackerTransform ||
        attack.area.shape != AttackAreaShape::Ellipse ||
        attack.area.radii.x <= 0.0f ||
        attack.area.radii.y <= 0.0f)
    {
        return std::nullopt;
    }

    const int attackerLevel = collisionWorld.collisionLevel(attacker);
    const EllipseCollider range{
        attack.area.radii * 2.0f,
        attack.area.localCenter,
    };
    const auto legalTarget =
        [&](EntityId candidate)
            -> std::optional<CombatTargetSnapshot>
    {
        if (candidate == attacker)
        {
            return std::nullopt;
        }
        if (!areHostile(attacker, candidate, components))
        {
            return std::nullopt;
        }
        std::optional<CombatTargetSnapshot> target = combatTargetSnapshot(
            candidate,
            attack.target,
            entities,
            components,
            collisionWorld);
        if (!target ||
            !attackDepthMatches(
                attackerLevel,
                target->level,
                attack.target) ||
            !InteractionAreaQueries::overlap(
                range,
                attackerTransform->position,
                *target->area,
                target->entityPosition,
                target->facing))
        {
            return std::nullopt;
        }
        return target;
    };

    if (preferredTarget)
    {
        return legalTarget(*preferredTarget);
    }

    std::optional<CombatTargetSnapshot> nearest;
    float nearestDistance = std::numeric_limits<float>::max();
    components.each<HealthComponent>(
        [&](EntityId candidate, const HealthComponent&)
        {
        std::optional<CombatTargetSnapshot> target = legalTarget(candidate);
        if (!target)
        {
            return;
        }
        const float candidateDistance = distanceSquared(
            attackerTransform->position,
            target->hitPosition);
        if (candidateDistance < nearestDistance)
        {
            nearestDistance = candidateDistance;
            nearest = *target;
        }
        });
    return nearest;
}
}
