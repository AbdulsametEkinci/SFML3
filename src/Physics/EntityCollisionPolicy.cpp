#include "EntityCollisionPolicy.hpp"

#include "CollisionGeometryQueries.hpp"

EntityCollisionPolicy::EntityCollisionPolicy(
    const EntityRegistry& entities,
    const RampTraversalSystem& rampTraversal)
    : m_entities(entities),
      m_rampTraversal(rampTraversal)
{
}

bool EntityCollisionPolicy::overlapsAtLevel(
    const BaseEntity& entity,
    sf::Vector2f position,
    int level,
    bool rampOverridesObstacles,
    const RampGeometry* movementRamp) const
{
    return pushOutAtLevel(
        entity,
        level,
        rampOverridesObstacles,
        movementRamp,
        position);
}

bool EntityCollisionPolicy::pushOutAtLevel(
    const BaseEntity& entity,
    int level,
    bool rampOverridesObstacles,
    const RampGeometry* movementRamp,
    sf::Vector2f& position) const
{
    const std::optional<EllipseCollider>& collider = entity.getCollider();
    if (!collider)
    {
        return false;
    }

    bool corrected = false;
    sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (const EntityRegistry::Record& record : m_entities.records())
    {
        const BaseEntity* candidate = record.entity.get();
        if (!candidate || candidate == &entity ||
            (!candidate->getCollider() &&
             !candidate->getTileMaskCollider()))
        {
            continue;
        }

        const bool sharesMovementRamp =
            movementRamp &&
            entity.isMovingUnit() &&
            candidate->isMovingUnit() &&
            candidate->getActiveRampId() &&
            *candidate->getActiveRampId() == movementRamp->instanceId;

        if (rampOverridesObstacles && movementRamp)
        {
            const bool candidateInsideOverride =
                m_rampTraversal.isInsideObstacleOverrideArea(
                    *candidate,
                    candidate->getPosition(),
                    *movementRamp);
            if (!sharesMovementRamp && candidateInsideOverride)
            {
                continue;
            }
        }

        const RampGeometry* candidateRamp =
            m_rampTraversal.activeRampForEntity(*candidate);
        if (!sharesMovementRamp && candidateRamp &&
            m_rampTraversal.isInsideObstacleOverrideArea(
                entity,
                position,
                *candidateRamp))
        {
            continue;
        }

        if (!sharesMovementRamp &&
            m_rampTraversal.collisionLevelForEntity(*candidate) != level)
        {
            continue;
        }

        if (candidate->getCollider())
        {
            const EllipseCollider& other = *candidate->getCollider();
            if (const std::optional<sf::Vector2f> correction =
                    CollisionGeometryQueries::pushEllipseOutOfEllipse(
                        center,
                        radii,
                        other.centerAt(candidate->getPosition()),
                        other.size * 0.5f))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }

        if (candidate->getTileMaskCollider())
        {
            for (const RectangleCollider& cell :
                 candidate->getTileMaskCollider()->cells)
            {
                if (const std::optional<sf::Vector2f> correction =
                        CollisionGeometryQueries::
                            pushEllipseOutOfRectangle(
                                center,
                                radii,
                                cell.boundsAt(candidate->getPosition())))
                {
                    position += *correction;
                    center += *correction;
                    corrected = true;
                }
            }
        }
    }
    return corrected;
}
