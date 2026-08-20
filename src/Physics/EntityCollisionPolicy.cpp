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
    const std::optional<EllipseCollider>& collider =
        entity.collision().ellipse;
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
            (!candidate->collision().ellipse &&
             !candidate->collision().tileMask))
        {
            continue;
        }

        const bool sharesMovementRamp =
            movementRamp &&
            entity.motion() && entity.motion()->speed > 0.0f &&
            candidate->motion() && candidate->motion()->speed > 0.0f &&
            candidate->rampTraversal().activeRampId &&
            *candidate->rampTraversal().activeRampId ==
                movementRamp->instanceId;

        if (rampOverridesObstacles && movementRamp)
        {
            const bool candidateInsideOverride =
                m_rampTraversal.isInsideObstacleOverrideArea(
                    *candidate,
                    candidate->transform().position,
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

        if (candidate->collision().ellipse)
        {
            const EllipseCollider& other =
                *candidate->collision().ellipse;
            if (const std::optional<sf::Vector2f> correction =
                    CollisionGeometryQueries::pushEllipseOutOfEllipse(
                        center,
                        radii,
                        other.centerAt(candidate->transform().position),
                        other.size * 0.5f))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }

        if (candidate->collision().tileMask)
        {
            for (const RectangleCollider& cell :
                 candidate->collision().tileMask->cells)
            {
                if (const std::optional<sf::Vector2f> correction =
                        CollisionGeometryQueries::
                            pushEllipseOutOfRectangle(
                                center,
                                radii,
                                cell.boundsAt(
                                    candidate->transform().position)))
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
