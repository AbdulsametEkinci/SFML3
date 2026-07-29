#include "GridCollision.hpp"

#include "../Map/GeometryUtils.hpp"

#include <algorithm>
#include <cmath>

namespace
{
std::size_t cellIndex(const CollisionMask& mask, int x, int y)
{
    return static_cast<std::size_t>(y * mask.width + x);
}

bool rectIntersectsEllipse(const sf::FloatRect& rect, const sf::FloatRect& ellipse)
{
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f || ellipse.size.x <= 0.0f || ellipse.size.y <= 0.0f)
    {
        return false;
    }

    const float radiusX = ellipse.size.x * 0.5f;
    const float radiusY = ellipse.size.y * 0.5f;
    if (radiusX <= 0.0f || radiusY <= 0.0f)
    {
        return false;
    }

    const sf::Vector2f center{
        ellipse.position.x + radiusX,
        ellipse.position.y + radiusY,
    };
    const float closestX = std::clamp(center.x, rect.position.x, rect.position.x + rect.size.x);
    const float closestY = std::clamp(center.y, rect.position.y, rect.position.y + rect.size.y);
    const float dx = (closestX - center.x) / radiusX;
    const float dy = (closestY - center.y) / radiusY;
    return dx * dx + dy * dy <= 1.0f;
}

bool pointInsideCollisionArea(sf::Vector2f point, const sf::FloatRect& rect, CollisionShape shape)
{
    if (shape == CollisionShape::Rectangle)
    {
        return point.x >= rect.position.x && point.x <= rect.position.x + rect.size.x && point.y >= rect.position.y &&
               point.y <= rect.position.y + rect.size.y;
    }

    const float radiusX = rect.size.x * 0.5f;
    const float radiusY = rect.size.y * 0.5f;
    if (radiusX <= 0.0f || radiusY <= 0.0f)
    {
        return false;
    }

    const sf::Vector2f center = GeometryUtils::rectCenter(rect);
    const float dx = (point.x - center.x) / radiusX;
    const float dy = (point.y - center.y) / radiusY;
    return dx * dx + dy * dy <= 1.0f;
}

bool ellipsesOverlap(const sf::FloatRect& lhs, const sf::FloatRect& rhs)
{
    constexpr int sampleCount = 32;
    constexpr float pi = 3.14159265358979323846f;

    const sf::Vector2f lhsCenter = GeometryUtils::rectCenter(lhs);
    const sf::Vector2f rhsCenter = GeometryUtils::rectCenter(rhs);
    const sf::Vector2f lhsRadius{lhs.size.x * 0.5f, lhs.size.y * 0.5f};
    const sf::Vector2f rhsRadius{rhs.size.x * 0.5f, rhs.size.y * 0.5f};

    if (pointInsideCollisionArea(lhsCenter, rhs, CollisionShape::Ellipse) ||
        pointInsideCollisionArea(rhsCenter, lhs, CollisionShape::Ellipse))
    {
        return true;
    }

    for (int i = 0; i < sampleCount; ++i)
    {
        const float angle = static_cast<float>(i) * 2.0f * pi / static_cast<float>(sampleCount);
        const float cosValue = std::cos(angle);
        const float sinValue = std::sin(angle);
        const sf::Vector2f lhsPoint{lhsCenter.x + cosValue * lhsRadius.x, lhsCenter.y + sinValue * lhsRadius.y};
        const sf::Vector2f rhsPoint{rhsCenter.x + cosValue * rhsRadius.x, rhsCenter.y + sinValue * rhsRadius.y};

        if (pointInsideCollisionArea(lhsPoint, rhs, CollisionShape::Ellipse) ||
            pointInsideCollisionArea(rhsPoint, lhs, CollisionShape::Ellipse))
        {
            return true;
        }
    }

    return false;
}

bool collisionAreasOverlap(
    const sf::FloatRect& lhsRect,
    CollisionShape lhsShape,
    const sf::FloatRect& rhsRect,
    CollisionShape rhsShape)
{
    if (!GeometryUtils::rectsOverlap(lhsRect, rhsRect))
    {
        return false;
    }

    if (lhsShape == CollisionShape::Rectangle && rhsShape == CollisionShape::Rectangle)
    {
        return true;
    }

    if (lhsShape == CollisionShape::Ellipse && rhsShape == CollisionShape::Ellipse)
    {
        return ellipsesOverlap(lhsRect, rhsRect);
    }

    if (lhsShape == CollisionShape::Ellipse)
    {
        return rectIntersectsEllipse(rhsRect, lhsRect);
    }

    return rectIntersectsEllipse(lhsRect, rhsRect);
}

bool cellIntersectsCollisionArea(int x, int y, int gridSize, const sf::FloatRect& rect, CollisionShape shape)
{
    if (shape == CollisionShape::Rectangle)
    {
        return true;
    }

    const sf::FloatRect cellRect{
        {static_cast<float>(x * gridSize), static_cast<float>(y * gridSize)},
        {static_cast<float>(gridSize), static_cast<float>(gridSize)},
    };
    return rectIntersectsEllipse(cellRect, rect);
}
}

namespace GridCollision
{
bool canOccupyArea(const sf::FloatRect& rect, CollisionShape shape, const CollisionMask& mask, int gridSize)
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

            if (!cellIntersectsCollisionArea(x, y, gridSize, rect, shape))
            {
                continue;
            }

            if (!mask.walkable[idx] || mask.blocked[idx])
            {
                return false;
            }
        }
    }

    return true;
}

bool areaHitsBlockedCells(
    const sf::FloatRect& rect,
    CollisionShape shape,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<GridPos>& ignoredCells,
    const CollisionMask* walkableOverrideMask)
{
    if (gridSize <= 0 || mask.width <= 0 || mask.height <= 0 || rect.size.x <= 0.0f || rect.size.y <= 0.0f)
    {
        return true;
    }

    const auto isIgnored = [&ignoredCells](int x, int y)
    {
        return std::find_if(
                   ignoredCells.begin(),
                   ignoredCells.end(),
                   [x, y](const GridPos& cell) { return cell.x == x && cell.y == y; }) != ignoredCells.end();
    };

    const auto isWalkableOverride = [walkableOverrideMask](int x, int y)
    {
        if (!walkableOverrideMask || x < 0 || y < 0 || x >= walkableOverrideMask->width || y >= walkableOverrideMask->height)
        {
            return false;
        }

        const std::size_t idx = cellIndex(*walkableOverrideMask, x, y);
        return idx < walkableOverrideMask->walkable.size() &&
               idx < walkableOverrideMask->blocked.size() &&
               walkableOverrideMask->walkable[idx] &&
               !walkableOverrideMask->blocked[idx];
    };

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
                return true;
            }

            const std::size_t idx = cellIndex(mask, x, y);
            if (idx >= mask.walkable.size() || idx >= mask.blocked.size())
            {
                return true;
            }

            if (!cellIntersectsCollisionArea(x, y, gridSize, rect, shape))
            {
                continue;
            }

            if (isIgnored(x, y))
            {
                continue;
            }

            if (!mask.walkable[idx] || mask.blocked[idx])
            {
                if (isWalkableOverride(x, y))
                {
                    continue;
                }
                return true;
            }
        }
    }

    return false;
}

bool canOccupyRect(const sf::FloatRect& rect, const CollisionMask& mask, int gridSize)
{
    return canOccupyArea(rect, CollisionShape::Rectangle, mask, gridSize);
}

bool overlapsEntity(const BaseEntity& lhs, const BaseEntity& rhs)
{
    if (&lhs == &rhs || !rhs.blocksMovement() || lhs.getCurrentLevel() != rhs.getCurrentLevel())
    {
        return false;
    }

    return collisionAreasOverlap(
        lhs.getWorldCollisionRect(),
        lhs.getCollisionShape(),
        rhs.getWorldCollisionRect(),
        rhs.getCollisionShape());
}

bool overlapsSceneEntity(
    const BaseEntity& entity,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker)
{
    if (extraBlocker && overlapsEntity(entity, *extraBlocker))
    {
        return true;
    }

    for (const std::unique_ptr<BaseEntity>& blocker : sceneEntities)
    {
        if (!blocker)
        {
            continue;
        }

        if (overlapsEntity(entity, *blocker))
        {
            return true;
        }
    }

    return false;
}

bool canOccupyWorldArea(
    const BaseEntity& entity,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker)
{
    return canOccupyArea(entity.getWorldCollisionRect(), entity.getCollisionShape(), mask, gridSize) &&
           !overlapsSceneEntity(entity, sceneEntities, extraBlocker);
}

void moveEntityWithCollision(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker)
{
    const sf::Vector2f start = entity.getPosition();

    entity.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyWorldArea(entity, mask, gridSize, sceneEntities, extraBlocker))
    {
        entity.setPosition(start);
    }

    const sf::Vector2f afterX = entity.getPosition();
    entity.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyWorldArea(entity, mask, gridSize, sceneEntities, extraBlocker))
    {
        entity.setPosition(afterX);
    }
}

void moveHeroWithCollision(
    Hero& hero,
    float dt,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities)
{
    moveEntityWithCollision(hero, hero.getVelocity(), dt, mask, gridSize, sceneEntities);
}
}
