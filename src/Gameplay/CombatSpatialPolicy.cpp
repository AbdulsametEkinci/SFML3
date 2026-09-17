#include "CombatSpatialPolicy.hpp"

#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace Gameplay
{
namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr std::size_t engagementSampleCount = 16;
constexpr std::size_t maximumEngagementRings = 3;
constexpr float engagementRangeFraction = 0.58f;
constexpr float engagementOuterRangeFraction = 0.76f;
constexpr float attackContactSafetyScale = 0.88f;
constexpr float formationTurnResponsiveness = 3.2f;
constexpr float formationTurnDeadZone = 0.10f;
constexpr float anchorPositionResponsiveness = 9.0f;
constexpr float anchorPositionDeadZone = 12.0f;
constexpr float anchorTeleportDistance = 384.0f;
constexpr float guardSlotResponsiveness = 6.0f;
constexpr float guardSlotDeadZone = 10.0f;
constexpr float escortDetachDistance = 360.0f;
constexpr float escortDetachError = 96.0f;
constexpr float escortRejoinDistance = 240.0f;
constexpr float synchronizedEscortArrivalRadius = 1.5f;
constexpr sf::Vector2f guardSlotArrivalRadii{26.5f, 18.5f};

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float valueLength = std::sqrt(lengthSquared(value));
    return valueLength > 0.001f ? value / valueLength : sf::Vector2f{};
}

bool hostileTo(
    EntityId actor,
    EntityId target,
    const ComponentRegistry& components)
{
    const FactionComponent* actorFaction = components.getFaction(actor);
    const FactionComponent* targetFaction = components.getFaction(target);
    return actorFaction && targetFaction &&
           actorFaction->color != targetFaction->color;
}

sf::Vector2f boundedEscortOffset(sf::Vector2f offset)
{
    constexpr float minimumDistance = 96.0f;
    constexpr float maximumDistance = 340.0f;
    const float offsetLength = std::sqrt(lengthSquared(offset));
    if (offsetLength <= 0.001f)
    {
        return {minimumDistance, 0.0f};
    }
    return offset / offsetLength * std::clamp(
        offsetLength,
        minimumDistance,
        maximumDistance);
}

sf::Vector2f heldFormationSlot(
    EntityKind kind,
    std::size_t memberIndex,
    std::size_t memberCount,
    const CombatAnchorSnapshot& anchor)
{
    constexpr float preferredSpacing = 84.0f;
    constexpr float minimumSpacing = 18.0f;
    constexpr float maximumFormationWidth = 840.0f;
    const float spacing = memberCount > 1
        ? std::clamp(
              maximumFormationWidth /
                  static_cast<float>(memberCount - 1),
              minimumSpacing,
              preferredSpacing)
        : 0.0f;
    const float lateral =
        (static_cast<float>(memberIndex) -
         static_cast<float>(memberCount - 1) * 0.5f) * spacing;

    float forwardDistance = 0.0f;
    switch (kind)
    {
    case EntityKind::Lancer:
        forwardDistance = 264.0f;
        break;
    case EntityKind::Warrior:
        forwardDistance = 180.0f;
        break;
    case EntityKind::Archer:
        forwardDistance = -212.0f;
        break;
    default:
        break;
    }
    const sf::Vector2f forward = normalized(anchor.forward);
    const sf::Vector2f side{-forward.y, forward.x};
    return anchor.position + forward * forwardDistance + side * lateral;
}

sf::Vector2f guardRetryOffset(
    std::uint32_t retryOffset,
    const CombatAnchorSnapshot& anchor)
{
    // Retry positions stay local to the actor's authored slot. This avoids a
    // large shared destination region while still escaping a blocked cell.
    constexpr float step = 42.0f;
    constexpr std::array<sf::Vector2f, 9> localOffsets{
        sf::Vector2f{0.0f, 0.0f},
        sf::Vector2f{0.0f, step},
        sf::Vector2f{0.0f, -step},
        sf::Vector2f{step, 0.0f},
        sf::Vector2f{-step, 0.0f},
        sf::Vector2f{step, step},
        sf::Vector2f{step, -step},
        sf::Vector2f{-step, step},
        sf::Vector2f{-step, -step},
    };
    const sf::Vector2f local =
        localOffsets[retryOffset % localOffsets.size()];
    const sf::Vector2f forward = normalized(anchor.forward);
    const sf::Vector2f side{-forward.y, forward.x};
    return forward * local.x + side * local.y;
}

bool engagementSlotWalkable(
    const Navigation::LevelGrid& grid,
    sf::Vector2f position)
{
    const GridCell cell = grid.worldToCell(position);
    return grid.inside(cell) && grid.isTerrainWalkable(cell);
}
}

void CombatSpatialPolicy::clear()
{
    m_engagementClaims.clear();
    m_formationAnchors.clear();
    m_frame = 0;
}

void CombatSpatialPolicy::beginFrame()
{
    ++m_frame;
    m_engagementClaims.clear();
}

void CombatSpatialPolicy::finishFrame()
{
    m_formationAnchors.erase(
        std::remove_if(
            m_formationAnchors.begin(),
            m_formationAnchors.end(),
            [&](const FormationAnchorRuntime& runtime)
            {
                return m_frame - runtime.updatedFrame > 120U;
            }),
        m_formationAnchors.end());
}

std::optional<CombatAnchorSnapshot> CombatSpatialPolicy::guardAnchor(
    EntityId actor,
    const UnitOrderComponent& order,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld,
    float dt)
{
    if (order.kind != UnitOrderKind::GuardTarget || !order.target ||
        !entities.contains(order.target))
    {
        return std::nullopt;
    }
    const EntityKind anchorKind = entities.kind(order.target);
    if (hostileTo(actor, order.target, components) ||
        (anchorKind != EntityKind::Hero && !isBuildingKind(anchorKind)))
    {
        return std::nullopt;
    }
    const TransformComponent* transform =
        components.getTransform(order.target);
    const HealthComponent* health = components.getHealth(order.target);
    if (!transform || (health && health->depleted()))
    {
        return std::nullopt;
    }

    sf::Vector2f forward{1.0f, 0.0f};
    if (const FacingComponent* facing = components.getFacing(order.target))
    {
        forward = facingDirectionVector(facing->direction());
    }
    const MotionComponent* anchorMotion = components.getMotion(order.target);
    const float travelSpeed = anchorMotion
        ? std::sqrt(lengthSquared(anchorMotion->velocity))
        : 0.0f;
    CombatAnchorSnapshot anchor{
        order.target,
        transform->position,
        forward,
        travelSpeed,
        collisionWorld.collisionLevel(order.target),
        travelSpeed > 4.0f,
    };

    auto runtime = std::find_if(
        m_formationAnchors.begin(),
        m_formationAnchors.end(),
        [&](const FormationAnchorRuntime& value)
        {
            return value.orderId == order.orderId;
        });
    if (runtime == m_formationAnchors.end())
    {
        FormationAnchorRuntime created;
        created.orderId = order.orderId;
        created.forward = normalized(anchor.forward);
        created.desiredForward = created.forward;
        created.committedPosition = anchor.position;
        created.lastPosition = anchor.position;
        created.updatedFrame = m_frame;
        m_formationAnchors.push_back(created);
        runtime = std::prev(m_formationAnchors.end());
    }
    else
    {
        const sf::Vector2f positionDelta =
            anchor.position - runtime->committedPosition;
        const float positionDeltaSquared = lengthSquared(positionDelta);
        if (anchor.moving)
        {
            runtime->committedPosition = anchor.position;
        }
        else if (positionDeltaSquared >=
            anchorTeleportDistance * anchorTeleportDistance)
        {
            runtime->committedPosition = anchor.position;
        }
        else if (positionDeltaSquared >
                 anchorPositionDeadZone * anchorPositionDeadZone)
        {
            const float positionBlend = 1.0f - std::exp(
                -anchorPositionResponsiveness * std::max(dt, 0.0f));
            runtime->committedPosition += positionDelta * positionBlend;
        }

        const sf::Vector2f anchorTravel =
            anchor.position - runtime->lastPosition;
        constexpr float headingTravelThreshold = 8.0f;
        if (lengthSquared(anchorTravel) >=
            headingTravelThreshold * headingTravelThreshold)
        {
            runtime->desiredForward = normalized(anchorTravel);
            runtime->lastPosition = anchor.position;
        }
        const float currentAngle = std::atan2(
            runtime->forward.y,
            runtime->forward.x);
        const float targetAngle = std::atan2(
            runtime->desiredForward.y,
            runtime->desiredForward.x);
        const float angleDelta = std::remainder(
            targetAngle - currentAngle,
            2.0f * pi);
        if (std::abs(angleDelta) > formationTurnDeadZone)
        {
            const float blend = 1.0f - std::exp(
                -formationTurnResponsiveness * std::max(dt, 0.0f));
            const float angle = currentAngle + angleDelta * blend;
            runtime->forward = {std::cos(angle), std::sin(angle)};
        }
        runtime->updatedFrame = m_frame;
    }
    const sf::Vector2f remainingAnchorDelta =
        anchor.position - runtime->committedPosition;
    anchor.moving = anchor.moving ||
        lengthSquared(remainingAnchorDelta) >
            anchorPositionDeadZone * anchorPositionDeadZone;
    anchor.position = runtime->committedPosition;
    anchor.forward = runtime->forward;
    return anchor;
}

sf::Vector2f CombatSpatialPolicy::assignGuardSlot(
    EntityId actor,
    EntityKind actorKind,
    const UnitOrderComponent& order,
    const CombatAnchorSnapshot& anchor,
    int actorLevel,
    float dt,
    ComponentRegistry& components) const
{
    CombatSpatialSlotComponent* spatialSlot =
        components.getCombatSpatialSlot(actor);
    const bool sameGuardLease =
        spatialSlot && spatialSlot->assigned &&
        spatialSlot->ownerOrderId == order.orderId &&
        spatialSlot->kind == CombatSpatialSlotKind::Guard &&
        spatialSlot->target == anchor.entity &&
        spatialSlot->ordinal ==
            static_cast<std::uint32_t>(order.roleSlotIndex);
    if (!spatialSlot)
    {
        spatialSlot = &components.set<CombatSpatialSlotComponent>(
            actor,
            CombatSpatialSlotComponent{});
    }
    if (!sameGuardLease)
    {
        spatialSlot->retryOffset = 0;
    }

    sf::Vector2f requestedSlot;
    if (anchor.moving)
    {
        spatialSlot->retryOffset = 0;
        const TransformComponent* actorTransform =
            components.getTransform(actor);
        const bool sameLevel = actorLevel == anchor.level;
        const sf::Vector2f currentOffset = actorTransform
            ? actorTransform->position - anchor.position
            : sf::Vector2f{};
        const float anchorDistance = actorTransform
            ? std::sqrt(lengthSquared(currentOffset))
            : 0.0f;
        if (!sameGuardLease)
        {
            spatialSlot->escortFollowing = false;
            spatialSlot->escortOffsetAssigned = false;
        }
        if (!spatialSlot->escortOffsetAssigned)
        {
            spatialSlot->escortOffset =
                boundedEscortOffset(currentOffset);
            spatialSlot->escortOffsetAssigned = true;
        }

        if (spatialSlot->escortFollowing)
        {
            if (sameLevel && anchorDistance <= escortRejoinDistance)
            {
                spatialSlot->escortFollowing = false;
                spatialSlot->escortOffset =
                    boundedEscortOffset(currentOffset);
            }
        }
        else
        {
            const sf::Vector2f synchronizedSlot =
                anchor.position + spatialSlot->escortOffset;
            const float formationError = actorTransform
                ? std::sqrt(lengthSquared(
                      actorTransform->position - synchronizedSlot))
                : 0.0f;
            if (!sameLevel ||
                anchorDistance >= escortDetachDistance ||
                formationError >= escortDetachError)
            {
                spatialSlot->escortFollowing = true;
            }
        }
        requestedSlot = spatialSlot->escortFollowing
            ? anchor.position
            : anchor.position + spatialSlot->escortOffset;
    }
    else
    {
        spatialSlot->escortFollowing = false;
        spatialSlot->escortOffsetAssigned = false;
        requestedSlot = heldFormationSlot(
            actorKind,
            order.roleSlotIndex,
            order.roleSlotCount,
            anchor) +
            guardRetryOffset(spatialSlot->retryOffset, anchor);
    }

    sf::Vector2f committedSlot = requestedSlot;
    if (sameGuardLease && !anchor.moving)
    {
        const sf::Vector2f slotDelta =
            requestedSlot - spatialSlot->position;
        committedSlot = spatialSlot->position;
        if (lengthSquared(slotDelta) >
            guardSlotDeadZone * guardSlotDeadZone)
        {
            const float blend = 1.0f - std::exp(
                -guardSlotResponsiveness * std::max(dt, 0.0f));
            committedSlot += slotDelta * blend;
        }
    }
    spatialSlot->ownerOrderId = order.orderId;
    spatialSlot->kind = CombatSpatialSlotKind::Guard;
    spatialSlot->target = anchor.entity;
    spatialSlot->ordinal =
        static_cast<std::uint32_t>(order.roleSlotIndex);
    spatialSlot->position = committedSlot;
    spatialSlot->arrivalRadii = anchor.moving
        ? sf::Vector2f{}
        : guardSlotArrivalRadii;
    spatialSlot->arrivalRadius = anchor.moving
        ? (spatialSlot->escortFollowing
               ? escortRejoinDistance
               : synchronizedEscortArrivalRadius)
        : 0.0f;
    spatialSlot->level = anchor.level;
    spatialSlot->assigned = true;
    return committedSlot;
}

std::optional<sf::Vector2f> CombatSpatialPolicy::assignEngagementSlot(
    EntityId actor,
    std::uint64_t orderId,
    const CombatTargetSnapshot& target,
    const Navigation::LevelGrid& grid,
    ComponentRegistry& components)
{
    CombatSpatialSlotComponent* existing =
        components.getCombatSpatialSlot(actor);
    if (!existing)
    {
        existing = &components.set<CombatSpatialSlotComponent>(
            actor,
            CombatSpatialSlotComponent{});
    }
    CombatSpatialSlotComponent& slot = *existing;
    const bool sameTargetContext =
        slot.ownerOrderId == orderId &&
        slot.kind == CombatSpatialSlotKind::Engagement &&
        slot.target == target.id;
    if (!sameTargetContext)
    {
        slot.retryOffset = 0;
    }
    const bool sameLease =
        slot.assigned && sameTargetContext &&
        !slotClaimed(target.id, slot.ordinal);
    if (sameLease)
    {
        const std::optional<sf::Vector2f> position =
            engagementSlotPosition(actor, target, slot.ordinal, components);
        if (position && engagementSlotWalkable(grid, *position))
        {
            slot.position = *position;
            slot.arrivalRadii = {};
            slot.arrivalRadius = 0.0f;
            slot.escortFollowing = false;
            slot.escortOffsetAssigned = false;
            slot.level = target.level;
            m_engagementClaims.emplace_back(target.id, slot.ordinal);
            return position;
        }
    }

    const TransformComponent* transform = components.getTransform(actor);
    if (!transform)
    {
        slot.assigned = false;
        return std::nullopt;
    }
    const sf::Vector2f fromTarget =
        transform->position - target.hitPosition;
    const float angle = lengthSquared(fromTarget) > 0.001f
        ? std::atan2(fromTarget.y, fromTarget.x)
        : 0.0f;
    int nearestSample = static_cast<int>(std::lround(
        angle / (2.0f * pi) * static_cast<float>(engagementSampleCount)));
    nearestSample %= static_cast<int>(engagementSampleCount);
    if (nearestSample < 0)
    {
        nearestSample += static_cast<int>(engagementSampleCount);
    }
    const std::size_t retryShift =
        static_cast<std::size_t>(slot.retryOffset % engagementSampleCount);
    for (std::size_t ring = 0; ring < maximumEngagementRings; ++ring)
    {
        for (std::size_t offset = 0; offset < engagementSampleCount; ++offset)
        {
            const std::size_t alternating = (offset + 1) / 2;
            const int sign = offset == 0 || offset % 2 == 1 ? 1 : -1;
            int sample = nearestSample +
                sign * static_cast<int>(alternating + retryShift);
            sample %= static_cast<int>(engagementSampleCount);
            if (sample < 0)
            {
                sample += static_cast<int>(engagementSampleCount);
            }
            const std::uint32_t ordinal = static_cast<std::uint32_t>(
                ring * engagementSampleCount +
                static_cast<std::size_t>(sample));
            if (slotClaimed(target.id, ordinal))
            {
                continue;
            }
            const std::optional<sf::Vector2f> position =
                engagementSlotPosition(actor, target, ordinal, components);
            if (!position || !engagementSlotWalkable(grid, *position))
            {
                continue;
            }
            slot.ownerOrderId = orderId;
            slot.kind = CombatSpatialSlotKind::Engagement;
            slot.target = target.id;
            slot.ordinal = ordinal;
            slot.position = *position;
            slot.arrivalRadii = {};
            slot.arrivalRadius = 0.0f;
            slot.escortFollowing = false;
            slot.escortOffsetAssigned = false;
            slot.level = target.level;
            slot.assigned = true;
            m_engagementClaims.emplace_back(target.id, ordinal);
            return position;
        }
    }
    slot.assigned = false;
    return std::nullopt;
}

std::optional<sf::Vector2f> CombatSpatialPolicy::transientEngagementSlot(
    EntityId actor,
    const CombatTargetSnapshot& target,
    const Navigation::LevelGrid& grid,
    const ComponentRegistry& components) const
{
    for (std::size_t offset = 0; offset < engagementSampleCount; ++offset)
    {
        const std::uint32_t ordinal = static_cast<std::uint32_t>(
            (actor.index() + offset) % engagementSampleCount);
        const std::optional<sf::Vector2f> candidate =
            engagementSlotPosition(actor, target, ordinal, components);
        if (candidate && engagementSlotWalkable(grid, *candidate))
        {
            return candidate;
        }
    }
    return std::nullopt;
}

void CombatSpatialPolicy::clearSlot(
    EntityId actor,
    ComponentRegistry& components) const
{
    if (CombatSpatialSlotComponent* slot =
            components.getCombatSpatialSlot(actor))
    {
        *slot = CombatSpatialSlotComponent{};
    }
}

void CombatSpatialPolicy::clearSlotIf(
    EntityId actor,
    CombatSpatialSlotKind kind,
    ComponentRegistry& components) const
{
    const CombatSpatialSlotComponent* slot =
        components.getCombatSpatialSlot(actor);
    if (slot && slot->kind == kind)
    {
        clearSlot(actor, components);
    }
}

bool CombatSpatialPolicy::retryEngagementSlot(
    EntityId actor,
    ComponentRegistry& components) const
{
    CombatSpatialSlotComponent* slot =
        components.getCombatSpatialSlot(actor);
    if (!slot || slot->kind != CombatSpatialSlotKind::Engagement)
    {
        return false;
    }
    slot->assigned = false;
    ++slot->retryOffset;
    return true;
}

bool CombatSpatialPolicy::retryGuardSlot(
    EntityId actor,
    ComponentRegistry& components) const
{
    CombatSpatialSlotComponent* slot =
        components.getCombatSpatialSlot(actor);
    if (!slot || slot->kind != CombatSpatialSlotKind::Guard ||
        !slot->assigned)
    {
        return false;
    }
    ++slot->retryOffset;
    return true;
}

bool CombatSpatialPolicy::slotClaimed(
    EntityId target,
    std::uint32_t ordinal) const
{
    return std::find(
               m_engagementClaims.begin(),
               m_engagementClaims.end(),
               std::pair<EntityId, std::uint32_t>{target, ordinal}) !=
           m_engagementClaims.end();
}

std::optional<sf::Vector2f> CombatSpatialPolicy::engagementSlotPosition(
    EntityId attacker,
    const CombatTargetSnapshot& target,
    std::uint32_t ordinal,
    const ComponentRegistry& components) const
{
    const AttackComponent* attack = components.getAttack(attacker);
    if (!attack || attack->profile.area.radii.x <= 0.0f ||
        attack->profile.area.radii.y <= 0.0f)
    {
        return std::nullopt;
    }
    const std::size_t sample = ordinal % engagementSampleCount;
    const std::size_t ring = ordinal / engagementSampleCount;
    if (ring >= maximumEngagementRings)
    {
        return std::nullopt;
    }
    const float angularSample = static_cast<float>(sample) +
        (ring % 2U == 0U ? 0.0f : 0.5f);
    const float angle = 2.0f * pi * angularSample /
                        static_cast<float>(engagementSampleCount);
    const sf::Vector2f radial{std::cos(angle), std::sin(angle)};
    const sf::Vector2f radii = attack->profile.area.radii;
    const float denominator = std::sqrt(
        radial.x * radial.x / (radii.x * radii.x) +
        radial.y * radial.y / (radii.y * radii.y));
    if (denominator <= 0.0f)
    {
        return std::nullopt;
    }

    const sf::Vector2f targetHalfSize = target.bounds.size * 0.5f;
    const float attackSupport = 1.0f / denominator;
    const float targetSupport =
        std::abs(radial.x) * targetHalfSize.x +
        std::abs(radial.y) * targetHalfSize.y;
    const float maximumReach = attackSupport + targetSupport;
    const float baseDistance = std::max(
        maximumReach * engagementRangeFraction,
        targetSupport + static_cast<float>(Navigation::cellSize));
    const float availableForRings = std::max(
        maximumReach * engagementOuterRangeFraction - baseDistance,
        0.0f);
    const float ringStep = maximumEngagementRings > 1
        ? std::min(
              28.0f,
              availableForRings /
                  static_cast<float>(maximumEngagementRings - 1))
        : 0.0f;
    const float standDistance =
        baseDistance + static_cast<float>(ring) * ringStep;
    const sf::Vector2f position =
        target.hitPosition + radial * standDistance -
        attack->profile.area.localCenter;
    const sf::Vector2f attackDirection = attackDirectionToward(
        attack->profile,
        position,
        target.hitPosition);
    return attackAreaOverlapsTargetAt(
               attack->profile,
               position,
               attackDirection,
               target,
               attackContactSafetyScale)
               ? std::optional<sf::Vector2f>{position}
               : std::nullopt;
}
}
