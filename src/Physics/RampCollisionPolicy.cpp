#include "RampCollisionPolicy.hpp"

#include "RampGeometryQueries.hpp"

RampCollisionPolicy::RampCollisionPolicy(
    const std::vector<RampGeometry>& ramps)
    : m_ramps(ramps)
{
}

int RampCollisionPolicy::collisionLevelForPosition(
    sf::Vector2f entityPivot,
    const RampGeometry& ramp) const
{
    const float boundaryX =
        RampGeometryQueries::midpoint(ramp.collisionLevelBoundary).x;
    const bool upperSide =
        ramp.direction == RampDirection::Right
            ? entityPivot.x >= boundaryX
            : entityPivot.x <= boundaryX;
    return ramp.lowerLevel + (upperSide ? 1 : 0);
}

int RampCollisionPolicy::collisionLevelForEntity(
    const BaseEntity& entity,
    const RampGeometry* activeRamp) const
{
    if (!activeRamp)
    {
        return entity.level().current;
    }

    return collisionLevelForPosition(
        entity.transform().position,
        *activeRamp);
}

bool RampCollisionPolicy::allowsPosition(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    return !pushOutOfSides(entity, ramp, position);
}

bool RampCollisionPolicy::pushOutOfSides(
    const BaseEntity& entity,
    const RampGeometry& ramp,
    sf::Vector2f& position) const
{
    if (!entity.collision().ellipse)
    {
        return false;
    }

    bool corrected = false;
    sf::Vector2f center = entity.collision().ellipse->centerAt(position);
    const sf::Vector2f radii =
        entity.collision().ellipse->size * 0.5f;
    const sf::Vector2f corridorCenter =
        (RampGeometryQueries::midpoint(ramp.upperSide) +
         RampGeometryQueries::midpoint(ramp.lowerSide)) *
        0.5f;
    for (const LineSegment* side : {&ramp.upperSide, &ramp.lowerSide})
    {
        if (const std::optional<sf::Vector2f> correction =
                RampGeometryQueries::pushEllipseOutOfSegment(
                    *side,
                    center,
                    radii,
                    corridorCenter))
        {
            position += *correction;
            center += *correction;
            corrected = true;
        }
    }
    return corrected;
}

bool RampCollisionPolicy::isInsideObstacleOverrideArea(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    if (!entity.collision().ellipse)
    {
        return false;
    }

    const sf::Vector2f center =
        entity.collision().ellipse->centerAt(position);
    return RampGeometryQueries::containsOverridePoint(ramp, center);
}

bool RampCollisionPolicy::hitsGroundBarrier(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    return pushOutOfGroundBarriers(entity, position);
}

bool RampCollisionPolicy::pushOutOfGroundBarriers(
    const BaseEntity& entity,
    sf::Vector2f& position) const
{
    if (!entity.collision().ellipse ||
        entity.rampTraversal().activeRampId)
    {
        return false;
    }

    bool corrected = false;
    sf::Vector2f center =
        entity.collision().ellipse->centerAt(position);
    const sf::Vector2f previousCenter =
        entity.collision().ellipse->centerAt(
            entity.transform().position);
    const sf::Vector2f radii =
        entity.collision().ellipse->size * 0.5f;
    for (const RampGeometry& ramp : m_ramps)
    {
        if (entity.level().current != ramp.lowerLevel)
        {
            continue;
        }
        for (const LineSegment* barrier :
             {&ramp.backBarrier, &ramp.frontBarrier})
        {
            if (const std::optional<sf::Vector2f> correction =
                    RampGeometryQueries::pushEllipseOutOfSegment(
                        *barrier,
                        center,
                        radii,
                        previousCenter))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }
    }
    return corrected;
}
