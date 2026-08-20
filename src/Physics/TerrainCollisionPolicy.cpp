#include "TerrainCollisionPolicy.hpp"

#include "CollisionGeometryQueries.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
bool isRampCell(
    const RampTraversalGeometry& ramp,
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
    const CollisionBodyView& body,
    sf::Vector2f position,
    int levelIndex,
    const RampTraversalGeometry* rampOverride) const
{
    return !pushOutAtLevel(
        body,
        levelIndex,
        rampOverride,
        position);
}

bool TerrainCollisionPolicy::pushOutAtLevel(
    const CollisionBodyView& body,
    int levelIndex,
    const RampTraversalGeometry* rampOverride,
    sf::Vector2f& position) const
{
    const TerrainCollisionGrid* level = m_terrain.findLevel(levelIndex);
    const EllipseCollider* collider =
        body.collision && body.collision->ellipse
            ? &*body.collision->ellipse
            : nullptr;
    if (!level || !collider || level->gridSize <= 0)
    {
        return true;
    }

    bool corrected = false;
    sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    const float mapWidth =
        static_cast<float>(level->width * level->gridSize);
    const float mapHeight =
        static_cast<float>(level->height * level->gridSize);

    const sf::Vector2f clampedCenter{
        std::clamp(center.x, radii.x, mapWidth - radii.x),
        std::clamp(center.y, radii.y, mapHeight - radii.y),
    };
    const sf::Vector2f boundsCorrection = clampedCenter - center;
    if (boundsCorrection.x != 0.0f || boundsCorrection.y != 0.0f)
    {
        position += boundsCorrection;
        center = clampedCenter;
        corrected = true;
    }

    const sf::FloatRect bounds = collider->boundsAt(position);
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
            if (const std::optional<sf::Vector2f> correction =
                    CollisionGeometryQueries::
                        pushEllipseOutOfRectangle(
                            center,
                            radii,
                            cellBounds))
            {
                position += *correction;
                center += *correction;
                corrected = true;
            }
        }
    }
    return corrected;
}
