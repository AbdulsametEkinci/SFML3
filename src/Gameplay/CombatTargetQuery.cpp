#include "CombatTargetQuery.hpp"

#include "InteractionAreaQueries.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../Physics/CollisionGeometryQueries.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float lengthEpsilonSquared = 0.000001f;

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

bool centerIsInsideAttackSector(
    sf::Vector2f targetCenter,
    sf::Vector2f attackCenter,
    sf::Vector2f attackDirection,
    float sweepDegrees)
{
    if (sweepDegrees >= 360.0f)
    {
        return true;
    }
    const sf::Vector2f delta = targetCenter - attackCenter;
    const float lengthSquared =
        delta.x * delta.x + delta.y * delta.y;
    if (lengthSquared <= lengthEpsilonSquared)
    {
        return true;
    }
    const float inverseLength = 1.0f / std::sqrt(lengthSquared);
    const float directionDot =
        delta.x * inverseLength * attackDirection.x +
        delta.y * inverseLength * attackDirection.y;
    const float halfSectorAngle =
        std::max(sweepDegrees, 0.0f) * pi / 360.0f;
    return directionDot >= std::cos(halfSectorAngle);
}

bool pointIsInsideAttackEllipse(
    sf::Vector2f point,
    sf::Vector2f attackCenter,
    sf::Vector2f attackRadii)
{
    if (attackRadii.x <= 0.0f || attackRadii.y <= 0.0f)
    {
        return false;
    }
    const sf::Vector2f delta = point - attackCenter;
    const float normalizedX = delta.x / attackRadii.x;
    const float normalizedY = delta.y / attackRadii.y;
    return normalizedX * normalizedX + normalizedY * normalizedY <= 1.0f;
}

bool cellIntersectsAttack(
    const sf::FloatRect& cell,
    sf::Vector2f attackCenter,
    sf::Vector2f attackRadii,
    sf::Vector2f attackDirection,
    float sweepDegrees)
{
    if (!CollisionGeometryQueries::ellipseIntersectsRectangle(
            attackCenter,
            attackRadii,
            cell))
    {
        return false;
    }

    const float left = cell.position.x;
    const float top = cell.position.y;
    const float right = left + cell.size.x;
    const float bottom = top + cell.size.y;
    const sf::Vector2f center = cell.position + cell.size * 0.5f;
    const sf::Vector2f closest{
        std::clamp(attackCenter.x, left, right),
        std::clamp(attackCenter.y, top, bottom),
    };
    const std::array<sf::Vector2f, 10> samples{
        center,
        closest,
        sf::Vector2f{left, top},
        sf::Vector2f{right, top},
        sf::Vector2f{right, bottom},
        sf::Vector2f{left, bottom},
        sf::Vector2f{center.x, top},
        sf::Vector2f{right, center.y},
        sf::Vector2f{center.x, bottom},
        sf::Vector2f{left, center.y},
    };
    return std::any_of(
        samples.begin(),
        samples.end(),
        [&](sf::Vector2f point)
        {
            return pointIsInsideAttackEllipse(
                       point,
                       attackCenter,
                       attackRadii) &&
                   centerIsInsideAttackSector(
                       point,
                       attackCenter,
                       attackDirection,
                       sweepDegrees);
        });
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

sf::Vector2f attackDirectionToward(
    const AttackProfile& attack,
    sf::Vector2f actorPosition,
    sf::Vector2f targetPosition)
{
    const sf::Vector2f toward = targetPosition - actorPosition;
    if (attack.area.orientation == AreaOrientationPolicy::HorizontalTwoWay)
    {
        return toward.x < 0.0f
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f};
    }
    if (attack.area.orientation == AreaOrientationPolicy::EightWay)
    {
        return facingDirectionVector(facingDirectionFromVector(toward));
    }
    return {1.0f, 0.0f};
}

bool attackAreaOverlapsTargetAt(
    const AttackProfile& attack,
    sf::Vector2f actorPosition,
    sf::Vector2f attackDirection,
    const CombatTargetSnapshot& target,
    float radiusScale)
{
    const sf::Vector2f radii =
        attack.area.radii * std::max(radiusScale, 0.0f);
    if (!target.area || radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return false;
    }
    const sf::Vector2f attackCenter =
        actorPosition + attack.area.localCenter;
    return std::any_of(
        target.area->cells.begin(),
        target.area->cells.end(),
        [&](const RectangleCollider& cell)
        {
            return cellIntersectsAttack(
                InteractionAreaQueries::cellBoundsAt(
                    *target.area,
                    cell,
                    target.entityPosition,
                    target.facing),
                attackCenter,
                radii,
                attackDirection,
                attack.area.sweepDegrees);
        });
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
        attack.area.radii.x <= 0.0f ||
        attack.area.radii.y <= 0.0f)
    {
        return std::nullopt;
    }

    const int attackerLevel = collisionWorld.collisionLevel(attacker);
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
            !attackAreaOverlapsTargetAt(
                attack,
                attackerTransform->position,
                attackDirectionToward(
                    attack,
                    attackerTransform->position,
                    target->hitPosition),
                *target))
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
