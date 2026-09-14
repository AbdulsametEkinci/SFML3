#include "AttackResolver.hpp"
#include "CombatTargetQuery.hpp"
#include "DamageResolver.hpp"
#include "InteractionAreaQueries.hpp"

#include "../Entity/AttackComponent.hpp"
#include "../Physics/CollisionGeometryQueries.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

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

// A combat target is a unit that can take damage, is not a harvestable source
// (trees/sheep/gold are chopped by workers, never attacked), and matches the
// profile's explicit target kind when one is authored.
bool isCombatTarget(
    const ComponentRegistry& components,
    EntityId target,
    EntityKind targetKind,
    const AttackProfile& attack)
{
    if (!components.getHealth(target) || components.getHealth(target)->depleted())
    {
        return false;
    }
    if (components.getResourceSource(target))
    {
        return false;
    }
    return !attack.target.entityKind ||
           *attack.target.entityKind == targetKind;
}
}

namespace Gameplay
{
sf::Vector2f damageDirection(
    const ComponentRegistry& components,
    EntityId source,
    EntityId target)
{
    const TransformComponent* sourceTransform =
        components.getTransform(source);
    const TransformComponent* targetTransform =
        components.getTransform(target);
    const sf::Vector2f delta =
        targetTransform && sourceTransform
            ? targetTransform->position - sourceTransform->position
            : sf::Vector2f{};
    const float length = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    if (length > 0.001f)
    {
        return delta / length;
    }
    const FacingComponent* sourceFacing = components.getFacing(source);
    return sourceFacing &&
                   sourceFacing->horizontal() == HorizontalFacing::Left
               ? sf::Vector2f{-1.0f, 0.0f}
               : sf::Vector2f{1.0f, 0.0f};
}
}

AttackResolver::AttackResolver(
    CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    ComponentRegistry& components)
    : m_collisionWorld(collisionWorld),
      m_entities(entities),
      m_components(components)
{
}

void AttackResolver::resolve(
    EntityId attackerId,
    Gameplay::GameplayEventBuffer& outEvents)
{
    const AttackComponent* attackComponent =
        m_components.getAttack(attackerId);
    if (!attackComponent)
    {
        return;
    }
    const AttackProfile& attack = attackComponent->profile;
    if (attack.effect.damage <= 0.0f)
    {
        return;
    }

    const TransformComponent* attackerTransform =
        m_components.getTransform(attackerId);
    const ActionComponent* attackerAction =
        m_components.getAction(attackerId);
    if (!attackerTransform || !attackerAction)
    {
        return;
    }

    const sf::Vector2f attackCenter =
        attackerTransform->position + attack.area.localCenter;
    const sf::Vector2f attackDirection =
        attackDirectionVector(attack, *attackerAction);
    const int attackerLevel =
        m_collisionWorld.collisionLevel(attackerId);

    m_components.each<
        HealthComponent,
        TransformComponent,
        FacingComponent>(
        [&](
            EntityId targetId,
            HealthComponent&,
            TransformComponent& targetTransform,
            FacingComponent& targetFacing)
        {
        if (targetId == attackerId ||
            !m_entities.contains(targetId))
        {
            return;
        }
        const EntityKind targetKind = m_entities.kind(targetId);
        if (!Gameplay::areHostile(
                attackerId,
                targetId,
                m_components) ||
            !isCombatTarget(
                m_components, targetId, targetKind, attack) ||
            m_collisionWorld.collisionLevel(targetId) !=
                attackerLevel)
        {
            return;
        }

        // Units expose their ordinary Interaction_Range as the incoming
        // combat body. Buildings keep the explicit Attackable_Range so a
        // large work/deposit interaction mask cannot enlarge their hurtbox.
        const DamageAreaComponent* buildingDamageArea =
            isBuildingKind(targetKind)
                ? m_components.getDamageArea(targetId)
                : nullptr;
        const InteractionArea* targetArea =
            isBuildingKind(targetKind)
                ? (buildingDamageArea
                       ? &buildingDamageArea->area
                       : nullptr)
                : m_components.getInteraction(targetId);
        if (!targetArea)
        {
            return;
        }

        if (!interactionAreaIntersectsAttack(
                *targetArea,
                targetTransform.position,
                targetFacing.horizontal(),
                attackCenter,
                attack,
                attackDirection))
        {
            return;
        }

        const std::optional<sf::FloatRect> targetBounds =
            InteractionAreaQueries::boundsAt(
                *targetArea,
                targetTransform.position,
                targetFacing.horizontal());
        if (!targetBounds)
        {
            return;
        }

        const sf::Vector2f targetCenter =
            targetBounds->position + targetBounds->size * 0.5f;
        const sf::Vector2f direction =
            Gameplay::damageDirection(m_components, attackerId, targetId);
        sf::Vector2f knockback{};
        const bool canKnockback =
            attack.effect.kind == AttackEffectKind::Knockback &&
            !isBuildingKind(targetKind);
        if (canKnockback)
        {
            const std::optional<sf::Vector2f> correction = attackSeparation(
                targetCenter,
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
                    knockback = *correction;
                }
            }
        }

        (void)resolveHit(
            attackerId,
            targetId,
            targetKind,
            attackCenter,
            targetCenter,
            direction,
            knockback,
            attack.effect,
            Gameplay::AttackImpactDelivery::Direct,
            outEvents);
        });
}

bool AttackResolver::resolveProjectileHit(
    EntityId attackerId,
    EntityId targetId,
    sf::Vector2f hitPosition,
    const AttackEffectProfile& effect,
    Gameplay::GameplayEventBuffer& outEvents)
{
    if (!m_entities.contains(targetId) ||
        !Gameplay::areHostile(attackerId, targetId, m_components) ||
        m_components.getResourceSource(targetId))
    {
        return false;
    }
    HealthComponent* health = m_components.getHealth(targetId);
    if (!health || health->depleted())
    {
        return false;
    }
    return resolveHit(
        attackerId,
        targetId,
        m_entities.kind(targetId),
        hitPosition,
        hitPosition,
        Gameplay::damageDirection(
            m_components, attackerId, targetId),
        {},
        effect,
        Gameplay::AttackImpactDelivery::Projectile,
        outEvents);
}

bool AttackResolver::resolveHit(
    EntityId attackerId,
    EntityId targetId,
    EntityKind targetKind,
    sf::Vector2f impactPosition,
    sf::Vector2f targetCenter,
    sf::Vector2f direction,
    sf::Vector2f knockback,
    const AttackEffectProfile& effect,
    Gameplay::AttackImpactDelivery delivery,
    Gameplay::GameplayEventBuffer& outEvents)
{
    const Gameplay::DamageResolution damage =
        Gameplay::DamageResolver{}.resolve(
            m_entities.kind(attackerId),
            targetId,
            direction,
            delivery,
            effect.damage,
            m_components);
    if (damage.defence.blocked)
    {
        outEvents.emplace_back(
            Gameplay::AttackBlockedEvent{
                attackerId,
                targetId,
                targetKind,
                impactPosition,
                direction,
                delivery,
            });
        return false;
    }

    knockback *= damage.defence.knockbackMultiplier;
    if (knockback.x * knockback.x + knockback.y * knockback.y > 0.0f)
    {
        m_components.setKnockback(
            targetId,
            KnockbackComponent{knockback, effect.duration});
    }

    outEvents.emplace_back(
        Gameplay::AttackImpactEvent{
            attackerId,
            targetId,
            targetKind,
            impactPosition,
            direction,
            knockback,
            delivery,
        });

    HealthComponent* targetHealth = m_components.getHealth(targetId);
    if (!targetHealth)
    {
        return false;
    }
    const float appliedDamage =
        targetHealth->applyDamage(damage.resolvedDamage);
    if (appliedDamage <= 0.0f)
    {
        return false;
    }

    outEvents.emplace_back(
        Gameplay::EntityDamagedEvent{
            attackerId,
            targetId,
            targetKind,
            appliedDamage,
            direction,
            targetCenter,
        });
    const bool killed = targetHealth->depleted();
    outEvents.emplace_back(
        Gameplay::AttackResolvedEvent{
            attackerId,
            targetId,
            targetKind,
            appliedDamage,
            impactPosition,
            direction,
            knockback,
            delivery,
            killed,
        });
    if (killed)
    {
        const TransformComponent* targetTransform =
            m_components.getTransform(targetId);
        const LevelComponent* targetLevel = m_components.getLevel(targetId);
        const FactionComponent* targetFaction =
            m_components.getFaction(targetId);
        outEvents.emplace_back(
            Gameplay::EntityDefeatedEvent{
                targetId,
                targetKind,
                targetTransform ? targetTransform->position : targetCenter,
                targetLevel ? targetLevel->current : 0,
                targetFaction
                    ? std::optional<PlayerColor>{targetFaction->color}
                    : std::nullopt,
            });
    }
    return true;
}
