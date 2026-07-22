#pragma once

#include <SFML/Graphics/Rect.hpp>

namespace GeometryUtils
{
[[nodiscard]] inline sf::Vector2f rectCenter(const sf::FloatRect& rect)
{
    return {
        rect.position.x + rect.size.x * 0.5f,
        rect.position.y + rect.size.y * 0.5f,
    };
}

[[nodiscard]] inline bool pointInsideRect(sf::Vector2f point, const sf::FloatRect& rect)
{
    return point.x >= rect.position.x && point.x <= rect.position.x + rect.size.x &&
           point.y >= rect.position.y && point.y <= rect.position.y + rect.size.y;
}

[[nodiscard]] inline bool rectsOverlap(const sf::FloatRect& lhs, const sf::FloatRect& rhs)
{
    return lhs.position.x < rhs.position.x + rhs.size.x && lhs.position.x + lhs.size.x > rhs.position.x &&
           lhs.position.y < rhs.position.y + rhs.size.y && lhs.position.y + lhs.size.y > rhs.position.y;
}
}
