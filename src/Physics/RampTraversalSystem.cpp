#include "RampTraversalSystem.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float geometryEpsilon = 0.0001f;
constexpr float portalTolerance = 0.5f;

float cross(sf::Vector2f start, sf::Vector2f end, sf::Vector2f point)
{
    return (end.x - start.x) * (point.y - start.y) -
           (end.y - start.y) * (point.x - start.x);
}

sf::Vector2f midpoint(const LineSegment& segment)
{
    return (segment.start + segment.end) * 0.5f;
}

sf::Vector2f colliderCenter(
    const BaseEntity& entity,
    sf::Vector2f position)
{
    return entity.getCollider()
               ? entity.getCollider()->centerAt(position)
               : position;
}

std::array<sf::Vector2f, 4> rampPolygon(const RampGeometry& ramp)
{
    return {
        ramp.upperSide.start,
        ramp.upperSide.end,
        ramp.lowerSide.end,
        ramp.lowerSide.start,
    };
}

bool pointInsideRamp(sf::Vector2f point, const RampGeometry& ramp)
{
    const std::array<sf::Vector2f, 4> polygon = rampPolygon(ramp);
    bool hasPositive = false;
    bool hasNegative = false;
    for (std::size_t index = 0; index < polygon.size(); ++index)
    {
        const float side = cross(
            polygon[index],
            polygon[(index + 1) % polygon.size()],
            point);
        hasPositive = hasPositive || side > geometryEpsilon;
        hasNegative = hasNegative || side < -geometryEpsilon;
        if (hasPositive && hasNegative)
        {
            return false;
        }
    }
    return true;
}

bool pointInsideRampBounds(sf::Vector2f point, const RampGeometry& ramp)
{
    const std::array<sf::Vector2f, 4> points{
        ramp.upperSide.start,
        ramp.upperSide.end,
        ramp.lowerSide.start,
        ramp.lowerSide.end,
    };
    float left = points.front().x;
    float right = points.front().x;
    float top = points.front().y;
    float bottom = points.front().y;
    for (const sf::Vector2f corner : points)
    {
        left = std::min(left, corner.x);
        right = std::max(right, corner.x);
        top = std::min(top, corner.y);
        bottom = std::max(bottom, corner.y);
    }
    return point.x >= left - geometryEpsilon &&
           point.x <= right + geometryEpsilon &&
           point.y >= top - geometryEpsilon &&
           point.y <= bottom + geometryEpsilon;
}

float signedDepthTowardInterior(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f point)
{
    const float direction =
        cross(portal.start, portal.end, interiorPoint) >= 0.0f
            ? 1.0f
            : -1.0f;
    return cross(portal.start, portal.end, point) * direction;
}

bool crossesIntoRamp(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f from,
    sf::Vector2f to)
{
    const float fromDepth =
        signedDepthTowardInterior(portal, interiorPoint, from);
    const float toDepth =
        signedDepthTowardInterior(portal, interiorPoint, to);
    return fromDepth <= portalTolerance &&
           toDepth > portalTolerance &&
           toDepth > fromDepth + geometryEpsilon;
}

bool movesTowardRamp(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f from,
    sf::Vector2f to)
{
    return signedDepthTowardInterior(portal, interiorPoint, to) >
           signedDepthTowardInterior(portal, interiorPoint, from) +
               geometryEpsilon;
}

bool outsideThrough(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f point)
{
    return signedDepthTowardInterior(portal, interiorPoint, point) <
           -portalTolerance;
}

bool segmentIntersectsEllipse(
    const LineSegment& segment,
    sf::Vector2f center,
    sf::Vector2f radii)
{
    if (radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return false;
    }

    const sf::Vector2f start{
        (segment.start.x - center.x) / radii.x,
        (segment.start.y - center.y) / radii.y,
    };
    const sf::Vector2f end{
        (segment.end.x - center.x) / radii.x,
        (segment.end.y - center.y) / radii.y,
    };
    const sf::Vector2f direction = end - start;
    const float lengthSquared =
        direction.x * direction.x + direction.y * direction.y;
    if (lengthSquared <= geometryEpsilon)
    {
        return start.x * start.x + start.y * start.y <
               1.0f - geometryEpsilon;
    }

    const float projection = std::clamp(
        -(start.x * direction.x + start.y * direction.y) /
            lengthSquared,
        0.0f,
        1.0f);
    const sf::Vector2f closest = start + direction * projection;
    return closest.x * closest.x + closest.y * closest.y <
           1.0f - geometryEpsilon;
}
}

RampTraversalSystem::RampTraversalSystem(
    const std::vector<RampGeometry>& ramps)
    : m_ramps(ramps)
{
}

const RampGeometry* RampTraversalSystem::rampForMove(
    const BaseEntity& entity,
    sf::Vector2f candidatePosition) const
{
    if (const RampGeometry* active = findActiveRamp(entity))
    {
        return active;
    }
    return findEntryRamp(
        entity,
        entity.getPosition(),
        candidatePosition);
}

int RampTraversalSystem::collisionLevelForPosition(
    sf::Vector2f entityPivot,
    const RampGeometry& ramp) const
{
    const float boundaryX = midpoint(ramp.collisionLevelBoundary).x;
    const bool upperSide =
        ramp.direction == RampDirection::Right
            ? entityPivot.x >= boundaryX
            : entityPivot.x <= boundaryX;
    return ramp.lowerLevel + (upperSide ? 1 : 0);
}

int RampTraversalSystem::collisionLevelForEntity(
    const BaseEntity& entity) const
{
    const RampGeometry* ramp = findActiveRamp(entity);
    if (!ramp)
    {
        return entity.getCurrentLevel();
    }

    return collisionLevelForPosition(entity.getPosition(), *ramp);
}

const RampGeometry* RampTraversalSystem::activeRampForEntity(
    const BaseEntity& entity) const
{
    return findActiveRamp(entity);
}

bool RampTraversalSystem::allowsPosition(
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
    return !segmentIntersectsEllipse(ramp.upperSide, center, radii) &&
           !segmentIntersectsEllipse(ramp.lowerSide, center, radii);
}

bool RampTraversalSystem::isInsideObstacleOverrideArea(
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
    return pointInsideRampBounds(center, ramp);
}

bool RampTraversalSystem::hitsGroundBarrier(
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
        if (segmentIntersectsEllipse(ramp.backBarrier, center, radii) ||
            segmentIntersectsEllipse(ramp.frontBarrier, center, radii))
        {
            return true;
        }
    }
    return false;
}

void RampTraversalSystem::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    const RampGeometry* ramp = findActiveRamp(entity);
    if (!ramp)
    {
        ramp = findEntryRamp(
            entity,
            previousPosition,
            entity.getPosition());
        if (!ramp)
        {
            return;
        }

        entity.setActiveRampId(ramp->instanceId);
        entity.setCurrentLevel(ramp->lowerLevel + 1);
        return;
    }

    const sf::Vector2f center =
        colliderCenter(entity, entity.getPosition());
    if (pointInsideRamp(center, *ramp))
    {
        entity.setCurrentLevel(ramp->lowerLevel + 1);
        return;
    }

    if (entity.getCollider())
    {
        const sf::Vector2f radii = entity.getCollider()->size * 0.5f;
        if (segmentIntersectsEllipse(
                ramp->lowerPortal,
                center,
                radii) ||
            segmentIntersectsEllipse(
                ramp->upperPortal,
                center,
                radii))
        {
            entity.setCurrentLevel(ramp->lowerLevel + 1);
            return;
        }
    }

    const sf::Vector2f lowerInterior = midpoint(ramp->upperPortal);
    const sf::Vector2f upperInterior = midpoint(ramp->lowerPortal);
    if (outsideThrough(ramp->lowerPortal, lowerInterior, center))
    {
        entity.setCurrentLevel(ramp->lowerLevel);
        entity.setActiveRampId(std::nullopt);
    }
    else if (outsideThrough(ramp->upperPortal, upperInterior, center))
    {
        entity.setCurrentLevel(ramp->lowerLevel + 1);
        entity.setActiveRampId(std::nullopt);
    }
}

const RampGeometry* RampTraversalSystem::findActiveRamp(
    const BaseEntity& entity) const
{
    if (!entity.getActiveRampId())
    {
        return nullptr;
    }

    const auto found = std::find_if(
        m_ramps.begin(),
        m_ramps.end(),
        [&entity](const RampGeometry& ramp)
        {
            return ramp.instanceId == *entity.getActiveRampId();
        });
    return found != m_ramps.end() ? &*found : nullptr;
}

const RampGeometry* RampTraversalSystem::findEntryRamp(
    const BaseEntity& entity,
    sf::Vector2f fromPosition,
    sf::Vector2f toPosition) const
{
    if (!entity.getCollider())
    {
        return nullptr;
    }

    const sf::Vector2f from = colliderCenter(entity, fromPosition);
    const sf::Vector2f to = colliderCenter(entity, toPosition);
    const sf::Vector2f radii = entity.getCollider()->size * 0.5f;
    for (const RampGeometry& ramp : m_ramps)
    {
        const sf::Vector2f lowerInterior = midpoint(ramp.upperPortal);
        const sf::Vector2f upperInterior = midpoint(ramp.lowerPortal);
        const bool touchesLower = segmentIntersectsEllipse(
            ramp.lowerPortal,
            to,
            radii);
        const bool touchesUpper = segmentIntersectsEllipse(
            ramp.upperPortal,
            to,
            radii);
        const bool entersFromLower =
            entity.getCurrentLevel() == ramp.lowerLevel &&
            movesTowardRamp(
                ramp.lowerPortal,
                lowerInterior,
                from,
                to) &&
            (touchesLower ||
             crossesIntoRamp(
                 ramp.lowerPortal,
                 lowerInterior,
                 from,
                 to));
        const bool entersFromUpper =
            entity.getCurrentLevel() == ramp.lowerLevel + 1 &&
            movesTowardRamp(
                ramp.upperPortal,
                upperInterior,
                from,
                to) &&
            (touchesUpper ||
             crossesIntoRamp(
                 ramp.upperPortal,
                 upperInterior,
                 from,
                 to));
        if ((entersFromLower || entersFromUpper) &&
            (pointInsideRamp(to, ramp) || touchesLower || touchesUpper))
        {
            return &ramp;
        }
    }
    return nullptr;
}
