#include "TerrainCollisionPolicy.hpp"

#include "CollisionGeometryQueries.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
bool isRampCell(
    const RampGeometry& ramp,
    int cellX,
    int cellY,
    int gridSize)
{
    const std::array<sf::Vector2f, 4> points{
        ramp.upperSide.start,
        ramp.upperSide.end,
        ramp.lowerSide.start,
        ramp.lowerSide.end,
    };
    float left = std::numeric_limits<float>::max();
    float top = std::numeric_limits<float>::max();
    float right = std::numeric_limits<float>::lowest();
    float bottom = std::numeric_limits<float>::lowest();
    for (const sf::Vector2f point : points)
    {
        left = std::min(left, point.x);
        top = std::min(top, point.y);
        right = std::max(right, point.x);
        bottom = std::max(bottom, point.y);
    }

    const int firstX = static_cast<int>(std::floor(left / gridSize));
    const int firstY = static_cast<int>(std::floor(top / gridSize));
    const int lastX = static_cast<int>(std::floor(
        (right - CollisionGeometryQueries::contactEpsilon) / gridSize));
    const int lastY = static_cast<int>(std::floor(
        (bottom - CollisionGeometryQueries::contactEpsilon) / gridSize));
    return cellX >= firstX && cellX <= lastX &&
           cellY >= firstY && cellY <= lastY;
}
}

TerrainCollisionPolicy::TerrainCollisionPolicy(
    const TerrainCollisionMap& terrain)
    : m_terrain(terrain)
{
}

bool TerrainCollisionPolicy::allowsAtLevel(
    const BaseEntity& entity,
    sf::Vector2f position,
    int levelIndex,
    const RampGeometry* rampOverride) const
{
    const TerrainCollisionGrid* level = m_terrain.findLevel(levelIndex);
    const std::optional<EllipseCollider>& collider = entity.getCollider();
    if (!level || !collider || level->gridSize <= 0)
    {
        return false;
    }

    const sf::FloatRect bounds = collider->boundsAt(position);
    const float mapWidth =
        static_cast<float>(level->width * level->gridSize);
    const float mapHeight =
        static_cast<float>(level->height * level->gridSize);
    if (bounds.position.x < 0.0f || bounds.position.y < 0.0f ||
        bounds.position.x + bounds.size.x > mapWidth ||
        bounds.position.y + bounds.size.y > mapHeight)
    {
        return false;
    }

    const int firstX = static_cast<int>(std::floor(
        bounds.position.x / level->gridSize));
    const int firstY = static_cast<int>(std::floor(
        bounds.position.y / level->gridSize));
    const int lastX = static_cast<int>(std::floor(
        (bounds.position.x + bounds.size.x -
         CollisionGeometryQueries::contactEpsilon) /
        level->gridSize));
    const int lastY = static_cast<int>(std::floor(
        (bounds.position.y + bounds.size.y -
         CollisionGeometryQueries::contactEpsilon) /
        level->gridSize));

    const sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (int cellY = firstY; cellY <= lastY; ++cellY)
    {
        for (int cellX = firstX; cellX <= lastX; ++cellX)
        {
            if (level->isWalkable(cellX, cellY) ||
                (rampOverride &&
                 isRampCell(
                     *rampOverride,
                     cellX,
                     cellY,
                     level->gridSize)))
            {
                continue;
            }

            const sf::FloatRect cellBounds{
                {
                    static_cast<float>(cellX * level->gridSize),
                    static_cast<float>(cellY * level->gridSize),
                },
                {
                    static_cast<float>(level->gridSize),
                    static_cast<float>(level->gridSize),
                },
            };
            if (CollisionGeometryQueries::ellipseIntersectsRectangle(
                    center,
                    radii,
                    cellBounds))
            {
                return false;
            }
        }
    }
    return true;
}
