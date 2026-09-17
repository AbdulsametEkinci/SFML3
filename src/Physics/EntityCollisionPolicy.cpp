#include "EntityCollisionPolicy.hpp"

#include "CollisionGeometryQueries.hpp"

EntityCollisionPolicy::EntityCollisionPolicy(
    const std::vector<CollisionBodyView>& bodies,
    const RampTraversalSystem& rampTraversal)
    : m_bodies(bodies),
      m_rampTraversal(rampTraversal)
{
}

bool EntityCollisionPolicy::overlapsAtLevel(
    const CollisionBodyView& body,
    sf::Vector2f position,
    int level,
    bool rampOverridesObstacles,
    const RampTraversalGeometry* movementRamp) const
{
    return pushOutAtLevel(
        body,
        level,
        rampOverridesObstacles,
        movementRamp,
        position);
}

bool EntityCollisionPolicy::pushOutAtLevel(
    const CollisionBodyView& body,
    int level,
    bool rampOverridesObstacles,
    const RampTraversalGeometry* movementRamp,
    sf::Vector2f& position) const
{
    if (!body.collision || !body.collision->ellipse)
    {
        return false;
    }
    const EllipseCollider& collider = *body.collision->ellipse;

    bool corrected = false;
    sf::Vector2f center = collider.centerAt(position);
    const sf::Vector2f authoredRadii = collider.size * 0.5f;
    for (const CollisionBodyView& candidate : m_bodies)
    {
        if (candidate.id == body.id ||
            (!candidate.collision && !candidate.hostileGuard) ||
            (candidate.collision &&
             !candidate.collision->ellipse &&
             !candidate.collision->tileMask &&
             !candidate.hostileGuard))
        {
            continue;
        }

        const bool sharesMovementRamp =
            movementRamp &&
            body.canShareRampCorridor &&
            candidate.canShareRampCorridor &&
            candidate.activeRampId &&
            *candidate.activeRampId ==
                movementRamp->id;

        if (rampOverridesObstacles && movementRamp)
        {
            const bool candidateInsideOverride =
                m_rampTraversal.isInsideObstacleOverrideArea(
                    candidate,
                    candidate.position,
                    *movementRamp);
            if (!sharesMovementRamp && candidateInsideOverride)
            {
                continue;
            }
        }

        const RampTraversalGeometry* candidateRamp =
            m_rampTraversal.activeRampForBody(candidate);
        if (!sharesMovementRamp && candidateRamp &&
            m_rampTraversal.isInsideObstacleOverrideArea(
                body,
                position,
                *candidateRamp))
        {
            continue;
        }

        if (!sharesMovementRamp &&
            m_rampTraversal.collisionLevelForBody(candidate) != level)
        {
            continue;
        }

        if (candidate.collision && candidate.collision->ellipse)
        {
            const EllipseCollider& other =
                *candidate.collision->ellipse;
            if (const std::optional<sf::Vector2f> correction =
                    CollisionGeometryQueries::pushEllipseOutOfEllipse(
                        center,
                        ellipseRadiiAgainst(body, candidate),
                        other.centerAt(candidate.position),
                        ellipseRadiiAgainst(candidate, body)))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }

        if (candidate.collision && candidate.collision->tileMask)
        {
            for (const RectangleCollider& cell :
                 candidate.collision->tileMask->cells)
            {
                if (const std::optional<sf::Vector2f> correction =
                        CollisionGeometryQueries::
                            pushEllipseOutOfRectangle(
                                center,
                                authoredRadii,
                                cell.boundsAt(
                                    candidate.position)))
                {
                    position += *correction;
                    center += *correction;
                    corrected = true;
                }
            }
        }

        const bool hostileGuardApplies =
            candidate.hostileGuard &&
            body.team &&
            candidate.team &&
            *body.team != *candidate.team;
        if (hostileGuardApplies)
        {
            const EllipseCollider& guard = *candidate.hostileGuard;
            if (const std::optional<sf::Vector2f> correction =
                    CollisionGeometryQueries::pushEllipseOutOfEllipse(
                        center,
                        authoredRadii,
                        guard.centerAt(candidate.position),
                        guard.size * 0.5f))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }
    }
    return corrected;
}
