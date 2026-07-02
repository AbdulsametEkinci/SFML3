#include "GridCollision.hpp"

#include <algorithm>
#include <cmath>

namespace
{
std::size_t cellIndex(const CollisionMask& mask, int x, int y)
{
    return static_cast<std::size_t>(y * mask.width + x);
}
}

namespace GridCollision
{
bool canOccupyRect(const sf::FloatRect& rect, const CollisionMask& mask, int gridSize)
{
    if (gridSize <= 0 || mask.width <= 0 || mask.height <= 0 || rect.size.x <= 0.0f || rect.size.y <= 0.0f)
    {
        return false;
    }

    const float right = rect.position.x + rect.size.x - 0.001f;
    const float bottom = rect.position.y + rect.size.y - 0.001f;
    const int leftCell = static_cast<int>(std::floor(rect.position.x / static_cast<float>(gridSize)));
    const int rightCell = static_cast<int>(std::floor(right / static_cast<float>(gridSize)));
    const int topCell = static_cast<int>(std::floor(rect.position.y / static_cast<float>(gridSize)));
    const int bottomCell = static_cast<int>(std::floor(bottom / static_cast<float>(gridSize)));

    for (int y = topCell; y <= bottomCell; ++y)
    {
        for (int x = leftCell; x <= rightCell; ++x)
        {
            if (x < 0 || y < 0 || x >= mask.width || y >= mask.height)
            {
                return false;
            }

            const std::size_t idx = cellIndex(mask, x, y);
            if (idx >= mask.walkable.size() || idx >= mask.blocked.size())
            {
                return false;
            }

            if (!mask.walkable[idx] || mask.blocked[idx])
            {
                return false;
            }
        }
    }

    return true;
}

void moveHeroWithCollision(Hero& hero, float dt, const CollisionMask& mask, int gridSize)
{
    const sf::Vector2f start = hero.getPosition();
    const sf::Vector2f velocity = hero.getVelocity();

    hero.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyRect(hero.getWorldCollisionRect(), mask, gridSize))
    {
        hero.setPosition(start);
    }

    const sf::Vector2f afterX = hero.getPosition();
    hero.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyRect(hero.getWorldCollisionRect(), mask, gridSize))
    {
        hero.setPosition(afterX);
    }
}
}
