#include "RampCollisionPolicy.hpp"

#include "RampGeometryQueries.hpp"

RampCollisionPolicy::RampCollisionPolicy(
    const std::vector<RampTraversalGeometry>& ramps)
    : m_ramps(ramps)
{
}

int RampCollisionPolicy::collisionLevelForPosition(
    sf::Vector2f entityPivot,
    const RampTraversalGeometry& ramp) const
{
    const float boundaryX =
        RampGeometryQueries::midpoint(ramp.collisionLevelBoundary).x;
    const bool upperSide =
        ramp.direction == RampDirection::Right
            ? entityPivot.x >= boundaryX
            : entityPivot.x <= boundaryX;
    return ramp.lowerLevel + (upperSide ? 1 : 0);
}

int RampCollisionPolicy::collisionLevelForBody(
    const CollisionBodyView& body,
    const RampTraversalGeometry* activeRamp) const
{
    if (!activeRamp)
    {
        return body.level;
    }

    return collisionLevelForPosition(
        body.position,
        *activeRamp);
}

bool RampCollisionPolicy::allowsPosition(
    const CollisionBodyView& body,
    sf::Vector2f position,
    const RampTraversalGeometry& ramp) const
{
    return !pushOutOfSides(body, ramp, position);
}

bool RampCollisionPolicy::pushOutOfSides(
    const CollisionBodyView& body,
    const RampTraversalGeometry& ramp,
    sf::Vector2f& position) const
{
    if (!body.collision || !body.collision->ellipse)
    {
        return false;
    }

    bool corrected = false;
    sf::Vector2f center = body.collision->ellipse->centerAt(position);
    const sf::Vector2f radii =
        body.collision->ellipse->size * 0.5f;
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
    const CollisionBodyView& body,
    sf::Vector2f position,
    const RampTraversalGeometry& ramp) const
{
    if (!body.collision || !body.collision->ellipse)
    {
        return false;
    }

    const sf::Vector2f center =
        body.collision->ellipse->centerAt(position);
    return RampGeometryQueries::containsOverridePoint(ramp, center);
}

bool RampCollisionPolicy::hitsGroundBarrier(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    return pushOutOfGroundBarriers(body, position);
}

bool RampCollisionPolicy::pushOutOfGroundBarriers(
    const CollisionBodyView& body,
    sf::Vector2f& position) const
{
    if (!body.collision || !body.collision->ellipse ||
        body.activeRampId)
    {
        return false;
    }

    bool corrected = false;
    sf::Vector2f center =
        body.collision->ellipse->centerAt(position);
    const sf::Vector2f previousCenter =
        body.collision->ellipse->centerAt(body.position);
    const sf::Vector2f radii =
        body.collision->ellipse->size * 0.5f;
    for (const RampTraversalGeometry& ramp : m_ramps)
    {
        if (body.level != ramp.lowerLevel)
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
