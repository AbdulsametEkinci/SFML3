#include "CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
constexpr float contactEpsilon = 0.0001f;

bool ellipseIntersectsRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle)
{
    const float closestX = std::clamp(
        center.x,
        rectangle.position.x,
        rectangle.position.x + rectangle.size.x);
    const float closestY = std::clamp(
        center.y,
        rectangle.position.y,
        rectangle.position.y + rectangle.size.y);

    const float normalizedX = (center.x - closestX) / radii.x;
    const float normalizedY = (center.y - closestY) / radii.y;
    return normalizedX * normalizedX + normalizedY * normalizedY <
           1.0f - contactEpsilon;
}

bool ellipsesOverlap(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii)
{
    const sf::Vector2f combinedRadii = firstRadii + secondRadii;
    const sf::Vector2f delta = firstCenter - secondCenter;
    const float normalizedX = delta.x / combinedRadii.x;
    const float normalizedY = delta.y / combinedRadii.y;
    return normalizedX * normalizedX + normalizedY * normalizedY <
           1.0f - contactEpsilon;
}

bool isRampCell(
    const RampGeometry& ramp,
    int cellX,
    int cellY,
    int gridSize)
{
    if (std::find(
            ramp.protectedUpperCells.begin(),
            ramp.protectedUpperCells.end(),
            GridCell{cellX, cellY}) != ramp.protectedUpperCells.end())
    {
        return true;
    }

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
        (right - contactEpsilon) / gridSize));
    const int lastY = static_cast<int>(std::floor(
        (bottom - contactEpsilon) / gridSize));
    return cellX >= firstX && cellX <= lastX &&
           cellY >= firstY && cellY <= lastY;
}

bool pointIsInProtectedUpperCell(
    const RampGeometry& ramp,
    sf::Vector2f point,
    int gridSize)
{
    if (gridSize <= 0)
    {
        return false;
    }
    const GridCell cell{
        static_cast<int>(std::floor(point.x / gridSize)),
        static_cast<int>(std::floor(point.y / gridSize)),
    };
    return std::find(
               ramp.protectedUpperCells.begin(),
               ramp.protectedUpperCells.end(),
               cell) != ramp.protectedUpperCells.end();
}
}

CollisionWorld::CollisionWorld(
    const TerrainCollisionMap& terrain,
    const std::vector<RampGeometry>& ramps,
    const std::vector<std::unique_ptr<BaseEntity>>& entities)
    : m_terrain(terrain),
      m_rampTraversal(ramps),
      m_entities(entities)
{
}

bool CollisionWorld::canOccupy(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    if (!entity.getCollider())
    {
        return true;
    }

    if (const RampGeometry* ramp =
            m_rampTraversal.rampForMove(entity, position))
    {
        const int collisionLevel =
            m_rampTraversal.collisionLevelForPosition(position, *ramp);
        return m_rampTraversal.allowsPosition(entity, position, *ramp) &&
               isInsideRampTerrain(
                   entity,
                   position,
                   *ramp,
                   collisionLevel) &&
               !overlapsEntity(entity, position, collisionLevel, ramp);
    }

    return isInsideWalkableArea(entity, position) &&
           !m_rampTraversal.hitsGroundBarrier(entity, position) &&
           !overlapsEntity(entity, position, entity.getCurrentLevel());
}

void CollisionWorld::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    m_rampTraversal.positionAccepted(entity, previousPosition);
}

bool CollisionWorld::isInsideWalkableArea(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    const TerrainCollisionGrid* level =
        m_terrain.findLevel(entity.getCurrentLevel());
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

    const int firstX =
        static_cast<int>(std::floor(bounds.position.x / level->gridSize));
    const int firstY =
        static_cast<int>(std::floor(bounds.position.y / level->gridSize));
    const int lastX = static_cast<int>(std::floor(
        (bounds.position.x + bounds.size.x - contactEpsilon) /
        level->gridSize));
    const int lastY = static_cast<int>(std::floor(
        (bounds.position.y + bounds.size.y - contactEpsilon) /
        level->gridSize));

    const sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (int cellY = firstY; cellY <= lastY; ++cellY)
    {
        for (int cellX = firstX; cellX <= lastX; ++cellX)
        {
            if (level->isWalkable(cellX, cellY))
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
            if (ellipseIntersectsRectangle(center, radii, cellBounds))
            {
                return false;
            }
        }
    }
    return true;
}

bool CollisionWorld::isInsideRampTerrain(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp,
    int collisionLevel) const
{
    const std::optional<EllipseCollider>& collider = entity.getCollider();
    const TerrainCollisionGrid* level =
        m_terrain.findLevel(collisionLevel);
    if (!collider || !level || level->gridSize <= 0)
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
        (bounds.position.x + bounds.size.x - contactEpsilon) /
        level->gridSize));
    const int lastY = static_cast<int>(std::floor(
        (bounds.position.y + bounds.size.y - contactEpsilon) /
        level->gridSize));

    const sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (int cellY = firstY; cellY <= lastY; ++cellY)
    {
        for (int cellX = firstX; cellX <= lastX; ++cellX)
        {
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
            if (!ellipseIntersectsRectangle(center, radii, cellBounds))
            {
                continue;
            }
            if (isRampCell(ramp, cellX, cellY, level->gridSize))
            {
                continue;
            }
            if (!level->isWalkable(cellX, cellY))
            {
                return false;
            }
        }
    }
    return true;
}

bool CollisionWorld::overlapsEntity(
    const BaseEntity& entity,
    sf::Vector2f position,
    int level,
    const RampGeometry* ramp) const
{
    const std::optional<EllipseCollider>& collider = entity.getCollider();
    if (!collider)
    {
        return false;
    }

    const sf::Vector2f center = collider->centerAt(position);
    const sf::Vector2f radii = collider->size * 0.5f;
    const TerrainCollisionGrid* collisionLevel =
        m_terrain.findLevel(level);
    for (const std::unique_ptr<BaseEntity>& candidate : m_entities)
    {
        if (!candidate || candidate.get() == &entity ||
            candidate->getCurrentLevel() != level ||
            (!candidate->getCollider() &&
             !candidate->getTileMaskCollider()))
        {
            continue;
        }

        if (ramp && level == ramp->lowerLevel + 1 && collisionLevel &&
            pointIsInProtectedUpperCell(
                *ramp,
                candidate->getPosition(),
                collisionLevel->gridSize))
        {
            continue;
        }

        if (candidate->getCollider())
        {
            const EllipseCollider& other = *candidate->getCollider();
            if (ellipsesOverlap(
                    center,
                    radii,
                    other.centerAt(candidate->getPosition()),
                    other.size * 0.5f))
            {
                return true;
            }
        }

        if (candidate->getTileMaskCollider())
        {
            for (const RectangleCollider& cell :
                 candidate->getTileMaskCollider()->cells)
            {
                if (ellipseIntersectsRectangle(
                        center,
                        radii,
                        cell.boundsAt(candidate->getPosition())))
                {
                    return true;
                }
            }
        }
    }
    return false;
}
