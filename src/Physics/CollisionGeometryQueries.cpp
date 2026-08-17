#include "CollisionGeometryQueries.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float separationScale =
    1.0f + CollisionGeometryQueries::contactEpsilon;
constexpr float lengthEpsilonSquared = 0.000001f;
}

namespace CollisionGeometryQueries
{
bool ellipseIntersectsRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle)
{
    return pushEllipseOutOfRectangle(center, radii, rectangle)
        .has_value();
}

std::optional<sf::Vector2f> pushEllipseOutOfRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle)
{
    if (radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return std::nullopt;
    }

    const float left = rectangle.position.x;
    const float top = rectangle.position.y;
    const float right = left + rectangle.size.x;
    const float bottom = top + rectangle.size.y;
    const float closestX = std::clamp(
        center.x,
        left,
        right);
    const float closestY = std::clamp(
        center.y,
        top,
        bottom);

    const sf::Vector2f delta{
        center.x - closestX,
        center.y - closestY,
    };
    const float normalizedX = delta.x / radii.x;
    const float normalizedY = delta.y / radii.y;
    const float normalizedLengthSquared =
        normalizedX * normalizedX + normalizedY * normalizedY;
    if (normalizedLengthSquared >= 1.0f - contactEpsilon)
    {
        return std::nullopt;
    }

    if (normalizedLengthSquared > lengthEpsilonSquared)
    {
        const float scale =
            separationScale / std::sqrt(normalizedLengthSquared) - 1.0f;
        return delta * scale;
    }

    // The center is inside the rectangle. Select the nearest expanded face
    // so recovery remains deterministic even after a bad spawn/teleport.
    const std::array<sf::Vector2f, 4> corrections{
        sf::Vector2f{left - radii.x - center.x, 0.0f},
        sf::Vector2f{right + radii.x - center.x, 0.0f},
        sf::Vector2f{0.0f, top - radii.y - center.y},
        sf::Vector2f{0.0f, bottom + radii.y - center.y},
    };
    return *std::min_element(
        corrections.begin(),
        corrections.end(),
        [](sf::Vector2f lhs, sf::Vector2f rhs)
        {
            const float lhsLength = lhs.x * lhs.x + lhs.y * lhs.y;
            const float rhsLength = rhs.x * rhs.x + rhs.y * rhs.y;
            return lhsLength < rhsLength;
        });
}

bool ellipsesOverlap(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii)
{
    return pushEllipseOutOfEllipse(
               firstCenter,
               firstRadii,
               secondCenter,
               secondRadii)
        .has_value();
}

std::optional<sf::Vector2f> pushEllipseOutOfEllipse(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii)
{
    const sf::Vector2f combinedRadii = firstRadii + secondRadii;
    if (combinedRadii.x <= 0.0f || combinedRadii.y <= 0.0f)
    {
        return std::nullopt;
    }

    const sf::Vector2f delta = firstCenter - secondCenter;
    const float normalizedX = delta.x / combinedRadii.x;
    const float normalizedY = delta.y / combinedRadii.y;
    const float normalizedLengthSquared =
        normalizedX * normalizedX + normalizedY * normalizedY;
    if (normalizedLengthSquared >= 1.0f - contactEpsilon)
    {
        return std::nullopt;
    }

    if (normalizedLengthSquared <= lengthEpsilonSquared)
    {
        return sf::Vector2f{
            combinedRadii.x * separationScale,
            0.0f,
        };
    }

    const float scale =
        separationScale / std::sqrt(normalizedLengthSquared) - 1.0f;
    return delta * scale;
}
}
