#pragma once

#include "../Entity/Collider.hpp"

#include <optional>

namespace CollisionGeometryQueries
{
inline constexpr float contactEpsilon = 0.0001f;

[[nodiscard]] bool ellipseIntersectsRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle);

// Returns the smallest correction that places the ellipse outside the
// rectangle, or no value when they do not overlap.
[[nodiscard]] std::optional<sf::Vector2f> pushEllipseOutOfRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle);

[[nodiscard]] bool ellipsesOverlap(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii);

// Returns a correction for the first ellipse only.
[[nodiscard]] std::optional<sf::Vector2f> pushEllipseOutOfEllipse(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii);
}
