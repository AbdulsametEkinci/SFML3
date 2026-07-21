#include "TraversalGeometry.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float epsilon = 0.0001f;

float cross(sf::Vector2f a, sf::Vector2f b, sf::Vector2f point)
{
    return (b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x);
}

bool pointInsideConvexPolygon(sf::Vector2f point, const std::array<sf::Vector2f, 4>& polygon)
{
    bool hasPositive = false;
    bool hasNegative = false;

    for (std::size_t i = 0; i < polygon.size(); ++i)
    {
        const float side = cross(polygon[i], polygon[(i + 1) % polygon.size()], point);
        hasPositive = hasPositive || side > epsilon;
        hasNegative = hasNegative || side < -epsilon;
        if (hasPositive && hasNegative)
        {
            return false;
        }
    }

    return true;
}

bool pointInsideRect(sf::Vector2f point, const sf::FloatRect& rect)
{
    return point.x >= rect.position.x && point.x <= rect.position.x + rect.size.x &&
           point.y >= rect.position.y && point.y <= rect.position.y + rect.size.y;
}

bool pointInsideEllipse(sf::Vector2f point, const sf::FloatRect& ellipse)
{
    const float radiusX = ellipse.size.x * 0.5f;
    const float radiusY = ellipse.size.y * 0.5f;
    if (radiusX <= 0.0f || radiusY <= 0.0f)
    {
        return false;
    }

    const sf::Vector2f center{
        ellipse.position.x + radiusX,
        ellipse.position.y + radiusY,
    };
    const float dx = (point.x - center.x) / radiusX;
    const float dy = (point.y - center.y) / radiusY;
    return dx * dx + dy * dy <= 1.0f;
}

bool segmentIntersectsEllipse(sf::Vector2f start, sf::Vector2f end, const sf::FloatRect& ellipse)
{
    const float radiusX = ellipse.size.x * 0.5f;
    const float radiusY = ellipse.size.y * 0.5f;
    if (radiusX <= 0.0f || radiusY <= 0.0f)
    {
        return false;
    }

    const sf::Vector2f center{
        ellipse.position.x + radiusX,
        ellipse.position.y + radiusY,
    };
    const sf::Vector2f normalizedStart{
        (start.x - center.x) / radiusX,
        (start.y - center.y) / radiusY,
    };
    const sf::Vector2f normalizedEnd{
        (end.x - center.x) / radiusX,
        (end.y - center.y) / radiusY,
    };
    const sf::Vector2f direction = normalizedEnd - normalizedStart;
    const float lengthSquared = direction.x * direction.x + direction.y * direction.y;
    if (lengthSquared <= epsilon)
    {
        return normalizedStart.x * normalizedStart.x + normalizedStart.y * normalizedStart.y <= 1.0f;
    }

    const float projection =
        -(normalizedStart.x * direction.x + normalizedStart.y * direction.y) / lengthSquared;
    const float t = std::clamp(projection, 0.0f, 1.0f);
    const sf::Vector2f closest = normalizedStart + direction * t;
    return closest.x * closest.x + closest.y * closest.y <= 1.0f;
}

int orientation(sf::Vector2f a, sf::Vector2f b, sf::Vector2f point)
{
    const float value = cross(a, b, point);
    if (std::abs(value) <= epsilon)
    {
        return 0;
    }
    return value > 0.0f ? 1 : -1;
}

bool pointOnSegment(sf::Vector2f point, sf::Vector2f start, sf::Vector2f end)
{
    return point.x >= std::min(start.x, end.x) - epsilon &&
           point.x <= std::max(start.x, end.x) + epsilon &&
           point.y >= std::min(start.y, end.y) - epsilon &&
           point.y <= std::max(start.y, end.y) + epsilon;
}

bool segmentsIntersect(sf::Vector2f aStart, sf::Vector2f aEnd, sf::Vector2f bStart, sf::Vector2f bEnd)
{
    const int a = orientation(aStart, aEnd, bStart);
    const int b = orientation(aStart, aEnd, bEnd);
    const int c = orientation(bStart, bEnd, aStart);
    const int d = orientation(bStart, bEnd, aEnd);

    if (a != b && c != d)
    {
        return true;
    }

    return (a == 0 && pointOnSegment(bStart, aStart, aEnd)) ||
           (b == 0 && pointOnSegment(bEnd, aStart, aEnd)) ||
           (c == 0 && pointOnSegment(aStart, bStart, bEnd)) ||
           (d == 0 && pointOnSegment(aEnd, bStart, bEnd));
}

bool rectangleOverlapsPolygon(const sf::FloatRect& rect, const std::array<sf::Vector2f, 4>& polygon)
{
    const std::array<sf::Vector2f, 4> rectangle{
        rect.position,
        sf::Vector2f{rect.position.x + rect.size.x, rect.position.y},
        sf::Vector2f{rect.position.x + rect.size.x, rect.position.y + rect.size.y},
        sf::Vector2f{rect.position.x, rect.position.y + rect.size.y},
    };

    for (const sf::Vector2f point : rectangle)
    {
        if (pointInsideConvexPolygon(point, polygon))
        {
            return true;
        }
    }

    for (const sf::Vector2f point : polygon)
    {
        if (pointInsideRect(point, rect))
        {
            return true;
        }
    }

    for (std::size_t polygonIndex = 0; polygonIndex < polygon.size(); ++polygonIndex)
    {
        for (std::size_t rectangleIndex = 0; rectangleIndex < rectangle.size(); ++rectangleIndex)
        {
            if (segmentsIntersect(
                    polygon[polygonIndex],
                    polygon[(polygonIndex + 1) % polygon.size()],
                    rectangle[rectangleIndex],
                    rectangle[(rectangleIndex + 1) % rectangle.size()]))
            {
                return true;
            }
        }
    }

    return false;
}

bool segmentIntersectsRectangle(sf::Vector2f start, sf::Vector2f end, const sf::FloatRect& rect)
{
    if (pointInsideRect(start, rect) || pointInsideRect(end, rect))
    {
        return true;
    }

    const std::array<sf::Vector2f, 4> rectangle{
        rect.position,
        sf::Vector2f{rect.position.x + rect.size.x, rect.position.y},
        sf::Vector2f{rect.position.x + rect.size.x, rect.position.y + rect.size.y},
        sf::Vector2f{rect.position.x, rect.position.y + rect.size.y},
    };
    for (std::size_t i = 0; i < rectangle.size(); ++i)
    {
        if (segmentsIntersect(start, end, rectangle[i], rectangle[(i + 1) % rectangle.size()]))
        {
            return true;
        }
    }

    return false;
}

bool ellipseOverlapsPolygon(const sf::FloatRect& ellipse, const std::array<sf::Vector2f, 4>& polygon)
{
    const sf::Vector2f center{
        ellipse.position.x + ellipse.size.x * 0.5f,
        ellipse.position.y + ellipse.size.y * 0.5f,
    };
    if (pointInsideConvexPolygon(center, polygon))
    {
        return true;
    }

    for (const sf::Vector2f point : polygon)
    {
        if (pointInsideEllipse(point, ellipse))
        {
            return true;
        }
    }

    for (std::size_t i = 0; i < polygon.size(); ++i)
    {
        if (segmentIntersectsEllipse(polygon[i], polygon[(i + 1) % polygon.size()], ellipse))
        {
            return true;
        }
    }

    return false;
}
}

namespace TraversalGeometry
{
std::array<sf::Vector2f, 4> polygon(const TraversalSurface& surface)
{
    return {
        surface.sideA.start,
        surface.sideA.end,
        surface.sideB.end,
        surface.sideB.start,
    };
}

bool overlaps(
    const sf::FloatRect& collisionArea,
    CollisionShape collisionShape,
    const TraversalSurface& surface)
{
    if (collisionArea.size.x <= 0.0f || collisionArea.size.y <= 0.0f)
    {
        return false;
    }

    const auto surfacePolygon = polygon(surface);
    if (collisionShape == CollisionShape::Ellipse)
    {
        return ellipseOverlapsPolygon(collisionArea, surfacePolygon);
    }

    return rectangleOverlapsPolygon(collisionArea, surfacePolygon);
}

bool overlaps(
    const sf::FloatRect& collisionArea,
    CollisionShape collisionShape,
    const LineSegment& boundary)
{
    if (collisionArea.size.x <= 0.0f || collisionArea.size.y <= 0.0f)
    {
        return false;
    }

    if (collisionShape == CollisionShape::Ellipse)
    {
        return segmentIntersectsEllipse(boundary.start, boundary.end, collisionArea);
    }

    return segmentIntersectsRectangle(boundary.start, boundary.end, collisionArea);
}

float sideOf(const LineSegment& boundary, sf::Vector2f point)
{
    return cross(boundary.start, boundary.end, point);
}

sf::Vector2f midpoint(const LineSegment& boundary)
{
    return {
        (boundary.start.x + boundary.end.x) * 0.5f,
        (boundary.start.y + boundary.end.y) * 0.5f,
    };
}

sf::FloatRect translatedBounds(const TraversalSurface& surface, sf::Vector2f position)
{
    return {
        surface.bounds.position + position,
        surface.bounds.size,
    };
}
}
