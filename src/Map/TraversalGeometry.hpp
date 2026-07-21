#pragma once

#include "MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <array>

namespace TraversalGeometry
{
[[nodiscard]] std::array<sf::Vector2f, 4> polygon(const TraversalSurface& surface);
[[nodiscard]] bool overlaps(
    const sf::FloatRect& collisionArea,
    CollisionShape collisionShape,
    const TraversalSurface& surface);
[[nodiscard]] bool overlaps(
    const sf::FloatRect& collisionArea,
    CollisionShape collisionShape,
    const LineSegment& boundary);
[[nodiscard]] float sideOf(const LineSegment& boundary, sf::Vector2f point);
[[nodiscard]] sf::Vector2f midpoint(const LineSegment& boundary);
[[nodiscard]] sf::FloatRect translatedBounds(const TraversalSurface& surface, sf::Vector2f position);
}
