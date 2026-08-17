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
        return entity.getCurrentLevel();
    }

    return collisionLevelForPosition(entity.getPosition(), *activeRamp);
}

bool RampCollisionPolicy::allowsPosition(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    if (!entity.getCollider())
    {
        return true;
    }

    const sf::Vector2f center =
        entity.getCollider()->centerAt(position);
    const sf::Vector2f radii = entity.getCollider()->size * 0.5f;
    return !RampGeometryQueries::segmentIntersectsEllipse(
               ramp.upperSide,
               center,
               radii) &&
           !RampGeometryQueries::segmentIntersectsEllipse(
               ramp.lowerSide,
               center,
               radii);
}

bool RampCollisionPolicy::isInsideObstacleOverrideArea(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    if (!entity.getCollider())
    {
        return false;
    }

    const sf::Vector2f center =
        entity.getCollider()->centerAt(position);
    return RampGeometryQueries::containsOverridePoint(ramp, center);
}

bool RampCollisionPolicy::hitsGroundBarrier(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    if (!entity.getCollider() || entity.getActiveRampId())
    {
        return false;
    }

    const sf::Vector2f center =
        entity.getCollider()->centerAt(position);
    const sf::Vector2f radii = entity.getCollider()->size * 0.5f;
    for (const RampGeometry& ramp : m_ramps)
    {
        if (entity.getCurrentLevel() != ramp.lowerLevel)
        {
            continue;
        }
        if (RampGeometryQueries::segmentIntersectsEllipse(
                ramp.backBarrier,
                center,
                radii) ||
            RampGeometryQueries::segmentIntersectsEllipse(
                ramp.frontBarrier,
                center,
                radii))
        {
            return true;
        }
    }
    return false;
}
