#include "EntityCollisionPolicy.hpp"

#include "CollisionGeometryQueries.hpp"

EntityCollisionPolicy::EntityCollisionPolicy(
    const std::vector<const BaseEntity*>& entities,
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
    const std::optional<EllipseCollider>& collider = entity.getCollider();
    if (!collider)
    {
        return false;
    }

    const sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (const BaseEntity* candidate : m_entities)
    {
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
            if (CollisionGeometryQueries::ellipsesOverlap(
                    center,
                    radii,
                    other.centerAt(candidate->getPosition()),
                    other.size * 0.5f))
            {
                return true;
            }
        }

        if (candidate->getTileMaskCollider())
        {
            for (const RectangleCollider& cell :
                 candidate->getTileMaskCollider()->cells)
            {
                if (CollisionGeometryQueries::ellipseIntersectsRectangle(
                        center,
                        radii,
                        cell.boundsAt(candidate->getPosition())))
                {
                    return true;
                }
            }
        }
    }
    return false;
}
