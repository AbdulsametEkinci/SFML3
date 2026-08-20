#include "RampGeometryQueries.hpp"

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

std::array<sf::Vector2f, 4> rampPolygon(
    const RampTraversalGeometry& ramp)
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
    const RampTraversalGeometry& ramp,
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
    const RampTraversalGeometry& ramp,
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
    return pushEllipseOutOfSegment(segment, center, radii, center)
        .has_value();
}

std::optional<sf::Vector2f> pushEllipseOutOfSegment(
    const LineSegment& segment,
    sf::Vector2f center,
    sf::Vector2f radii,
    sf::Vector2f preferredSidePoint)
{
    if (radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return std::nullopt;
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
        return std::nullopt;
    }

    const float projection = std::clamp(
        -(start.x * direction.x + start.y * direction.y) /
            lengthSquared,
        0.0f,
        1.0f);
    const sf::Vector2f closest = start + direction * projection;
    const float normalizedDistanceSquared =
        closest.x * closest.x + closest.y * closest.y;
    if (normalizedDistanceSquared >= 1.0f - geometryEpsilon)
    {
        return std::nullopt;
    }

    const sf::Vector2f closestWorld =
        segment.start + (segment.end - segment.start) * projection;
    const sf::Vector2f delta = center - closestWorld;
    if (normalizedDistanceSquared > geometryEpsilon)
    {
        const float scale =
            (1.0f + geometryEpsilon) /
                std::sqrt(normalizedDistanceSquared) -
            1.0f;
        return delta * scale;
    }

    sf::Vector2f normal{
        -(segment.end.y - segment.start.y),
        segment.end.x - segment.start.x,
    };
    const float normalLength =
        std::sqrt(normal.x * normal.x + normal.y * normal.y);
    if (normalLength <= geometryEpsilon)
    {
        return std::nullopt;
    }
    normal /= normalLength;
    if ((preferredSidePoint.x - closestWorld.x) * normal.x +
            (preferredSidePoint.y - closestWorld.y) * normal.y <
        0.0f)
    {
        normal = -normal;
    }

    const float supportDistance = std::sqrt(
        radii.x * radii.x * normal.x * normal.x +
        radii.y * radii.y * normal.y * normal.y);
    return normal * supportDistance * (1.0f + geometryEpsilon);
}
}
