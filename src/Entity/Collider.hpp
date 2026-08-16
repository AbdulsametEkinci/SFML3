#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <vector>

struct EllipseCollider
{
    sf::Vector2f size;
    sf::Vector2f localCenter;

    [[nodiscard]] sf::Vector2f centerAt(sf::Vector2f entityPosition) const
    {
        return entityPosition + localCenter;
    }

    [[nodiscard]] sf::FloatRect boundsAt(sf::Vector2f entityPosition) const
    {
        const sf::Vector2f center = centerAt(entityPosition);
        return {
            {center.x - size.x * 0.5f, center.y - size.y * 0.5f},
            size,
        };
    }
};

struct RectangleCollider
{
    sf::Vector2f localPosition;
    sf::Vector2f size;

    [[nodiscard]] sf::FloatRect boundsAt(
        sf::Vector2f entityPosition) const
    {
        return {entityPosition + localPosition, size};
    }
};

struct TileMaskCollider
{
    std::vector<RectangleCollider> cells;
};
