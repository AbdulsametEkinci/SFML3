#include "AttackResolver.hpp"
#include "InteractionAreaQueries.hpp"

#include "../Entity/AttackComponent.hpp"
#include "../Physics/CollisionGeometryQueries.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float lengthEpsilonSquared = 0.000001f;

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
    const AttackProfile& attack,
    sf::Vector2f attackDirection)
{
    if (!CollisionGeometryQueries::ellipseIntersectsRectangle(
            attackCenter,
            attack.area.radii,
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
                       attack.area.radii) &&
                   centerIsInsideAttackSector(
                       point,
                       attackCenter,
                       attackDirection,
                       attack.area.sweepDegrees);
        });
}

bool interactionAreaIntersectsAttack(
    const InteractionArea& area,
    sf::Vector2f entityPosition,
    HorizontalFacing entityFacing,
    sf::Vector2f attackCenter,
    const AttackProfile& attack,
    sf::Vector2f attackDirection)
{
    return std::any_of(
        area.cells.begin(),
        area.cells.end(),
        [&](const RectangleCollider& cell)
        {
            return cellIntersectsAttack(
                InteractionAreaQueries::cellBoundsAt(
                    area,
                    cell,
                    entityPosition,
                    entityFacing),
                attackCenter,
                attack,
                attackDirection);
        });
}

std::optional<sf::Vector2f> attackSeparation(
    sf::Vector2f targetCenter,
    sf::Vector2f targetRadii,
    sf::Vector2f attackCenter,
    const AttackProfile& attack,
    sf::Vector2f attackDirection)
{
    const sf::Vector2f delta = targetCenter - attackCenter;
    const float lengthSquared =
        delta.x * delta.x + delta.y * delta.y;
    if (lengthSquared <= lengthEpsilonSquared)
    {
        const float targetRadiusDenominator = std::sqrt(
            attackDirection.x * attackDirection.x /
                (targetRadii.x * targetRadii.x) +
            attackDirection.y * attackDirection.y /
                (targetRadii.y * targetRadii.y));
        const float targetRadius =
            targetRadiusDenominator > 0.0f
                ? 1.0f / targetRadiusDenominator
                : 0.0f;
        const float attackRadiusDenominator = std::sqrt(
            attackDirection.x * attackDirection.x /
                (attack.area.radii.x * attack.area.radii.x) +
            attackDirection.y * attackDirection.y /
                (attack.area.radii.y * attack.area.radii.y));
        const float attackRadius =
            attackRadiusDenominator > 0.0f
                ? 1.0f / attackRadiusDenominator
                : 0.0f;
        return attackDirection *
               ((targetRadius + attackRadius) *
                (1.0f + CollisionGeometryQueries::contactEpsilon));
    }

    return CollisionGeometryQueries::pushEllipseOutOfEllipse(
        targetCenter,
        targetRadii,
        attackCenter,
        attack.area.radii);
}
}

AttackResolver::AttackResolver(
    const CollisionWorld& collisionWorld,
    const EntityRegistry& entities)
    : m_collisionWorld(collisionWorld),
      m_entities(entities)
{
}

void AttackResolver::resolve(
    EntityId attackerId,
    BaseEntity& attacker) const
{
    const std::optional<AttackComponent>& attackComponent =
        attacker.attack();
    if (!attackComponent)
    {
        return;
    }
    const AttackProfile& attack = attackComponent->profile;
    if (!attack.target.entityKind ||
        attack.effect.kind != AttackEffectKind::Knockback ||
        attack.effect.duration <= 0.0f)
    {
        return;
    }

    const sf::Vector2f attackCenter =
        attacker.transform().position + attack.area.localCenter;
    const sf::Vector2f attackDirection =
        attackDirectionVector(
            attack,
            attacker.action());
    const int attackerLevel =
        m_collisionWorld.collisionLevel(attackerId);
    for (const EntityRegistry::Record& record : m_entities.records())
    {
        BaseEntity* target = record.entity.get();
        if (!target || target == &attacker ||
            target->identity().kind != *attack.target.entityKind ||
            m_collisionWorld.collisionLevel(record.id) !=
                attackerLevel ||
            !target->interaction())
        {
            continue;
        }

        const InteractionArea& targetArea =
            *target->interaction();
        if (!interactionAreaIntersectsAttack(
                targetArea,
                target->transform().position,
                target->facing().horizontal(),
                attackCenter,
                attack,
                attackDirection))
        {
            continue;
        }

        const std::optional<sf::FloatRect> targetBounds =
            InteractionAreaQueries::boundsAt(
                targetArea,
                target->transform().position,
                target->facing().horizontal());
        if (!targetBounds)
        {
            continue;
        }
        const std::optional<sf::Vector2f> correction = attackSeparation(
                targetBounds->position + targetBounds->size * 0.5f,
                targetBounds->size * 0.5f,
                attackCenter,
                attack,
                attackDirection);
        if (correction)
        {
            constexpr float minimumDistanceSquared = 0.0001f;
            const float distanceSquared =
                correction->x * correction->x +
                correction->y * correction->y;
            if (distanceSquared > minimumDistanceSquared)
            {
                target->knockback().emplace(
                    *correction,
                    attack.effect.duration);
            }
        }
    }
}
