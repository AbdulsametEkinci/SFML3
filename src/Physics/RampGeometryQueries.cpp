#include "RampGeometryQueries.hpp"

#include <algorithm>
#include <array>

namespace
{
constexpr float geometryEpsilon = 0.0001f;
constexpr float portalTolerance = 0.5f;

float cross(sf::Vector2f start, sf::Vector2f end, sf::Vector2f point)
{
    return (end.x - start.x) * (point.y - start.y) -
           (end.y - start.y) * (point.x - start.x);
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
}

namespace RampGeometryQueries
{
sf::Vector2f midpoint(const LineSegment& segment)
{
    return (segment.start + segment.end) * 0.5f;
}

bool containsCorridorPoint(
    const RampGeometry& ramp,
    sf::Vector2f point)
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

bool containsOverridePoint(
    const RampGeometry& ramp,
    sf::Vector2f point)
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

bool crossesInto(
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

bool movesToward(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f from,
    sf::Vector2f to)
{
    return signedDepthTowardInterior(portal, interiorPoint, to) >
           signedDepthTowardInterior(portal, interiorPoint, from) +
               geometryEpsilon;
}

bool isOutsideThrough(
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
