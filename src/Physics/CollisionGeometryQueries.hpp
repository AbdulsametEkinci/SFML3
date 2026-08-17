#pragma once

#include "../Entity/Collider.hpp"

namespace CollisionGeometryQueries
{
inline constexpr float contactEpsilon = 0.0001f;

[[nodiscard]] bool ellipseIntersectsRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle);

[[nodiscard]] bool ellipsesOverlap(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii);
}
