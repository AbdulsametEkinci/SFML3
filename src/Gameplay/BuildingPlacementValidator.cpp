#include "BuildingPlacementValidator.hpp"

#include "BuildingPlacementState.hpp"

#include "../Physics/CollisionGeometryQueries.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
constexpr float placementEpsilon = 0.0001f;

bool rectanglesOverlap(
    const sf::FloatRect& first,
    const sf::FloatRect& second)
{
    return first.position.x <
               second.position.x + second.size.x - placementEpsilon &&
           first.position.x + first.size.x >
               second.position.x + placementEpsilon &&
           first.position.y <
               second.position.y + second.size.y - placementEpsilon &&
           first.position.y + first.size.y >
               second.position.y + placementEpsilon;
}

sf::FloatRect translated(
    const sf::FloatRect& localBounds,
    sf::Vector2f position)
{
    return {position + localBounds.position, localBounds.size};
}

bool isOnWalkableTerrain(
    const TerrainCollisionMap& terrain,
    const sf::FloatRect& area,
    int levelIndex)
{
    const TerrainCollisionGrid* level = terrain.findLevel(levelIndex);
    if (!level || level->gridSize <= 0 ||
        area.size.x <= 0.0f || area.size.y <= 0.0f)
    {
        return false;
    }

    const float gridSize = static_cast<float>(level->gridSize);
    const int firstX = static_cast<int>(std::floor(
        area.position.x / gridSize));
    const int firstY = static_cast<int>(std::floor(
        area.position.y / gridSize));
    const int lastX = static_cast<int>(std::floor(
        (area.position.x + area.size.x - placementEpsilon) /
        gridSize));
    const int lastY = static_cast<int>(std::floor(
        (area.position.y + area.size.y - placementEpsilon) /
        gridSize));

    for (int y = firstY; y <= lastY; ++y)
    {
        for (int x = firstX; x <= lastX; ++x)
        {
            if (!level->isWalkable(x, y))
            {
                return false;
            }
        }
    }
    return true;
}

bool isAlignedToPlacementGrid(sf::Vector2f position)
{
    constexpr float gridSize =
        static_cast<float>(Gameplay::buildingPlacementGridSize);
    const sf::Vector2f snapped{
        std::round(position.x / gridSize) * gridSize,
        std::round(position.y / gridSize) * gridSize,
    };
    return std::abs(position.x - snapped.x) <= placementEpsilon &&
           std::abs(position.y - snapped.y) <= placementEpsilon;
}

sf::FloatRect rampBounds(const RampTraversalGeometry& ramp)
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
    return {{left, top}, {right - left, bottom - top}};
}

bool overlapsRamp(
    const MapRuntime& map,
    const sf::FloatRect& footprint,
    int level)
{
    return std::any_of(
        map.ramps.begin(),
        map.ramps.end(),
        [&footprint, level](const RampTraversalGeometry& ramp)
        {
            const bool sharesLevel =
                level == ramp.lowerLevel || level == ramp.lowerLevel + 1;
            return sharesLevel && rectanglesOverlap(footprint, rampBounds(ramp));
        });
}

bool colliderOverlaps(
    const CollisionComponent& collision,
    sf::Vector2f entityPosition,
    const sf::FloatRect& candidate)
{
    if (collision.ellipse)
    {
        const EllipseCollider& ellipse = *collision.ellipse;
        if (CollisionGeometryQueries::ellipseIntersectsRectangle(
                ellipse.centerAt(entityPosition),
                ellipse.size * 0.5f,
                candidate))
        {
            return true;
        }
    }

    if (collision.tileMask)
    {
        for (const RectangleCollider& cell : collision.tileMask->cells)
        {
            if (rectanglesOverlap(
                    candidate,
                    cell.boundsAt(entityPosition)))
            {
                return true;
            }
        }
    }
    return false;
}
}

namespace Gameplay
{
bool BuildingPlacementValidator::isPlacementValid(
    const World::GameWorld& world,
    EntityKind buildingKind,
    sf::Vector2f position,
    int level) const
{
    const EntityAssemblyProfile* profile =
        world.entityProfile(buildingKind);
    if (!profile || !profile->building ||
        !isAlignedToPlacementGrid(position))
    {
        return false;
    }

    const sf::FloatRect placementBounds = translated(
        profile->building->placementBounds,
        position);
    if (!isOnWalkableTerrain(
            world.terrainCollision(),
            placementBounds,
            level) ||
        overlapsRamp(world.map(), placementBounds, level))
    {
        return false;
    }

    const ComponentRegistry& components = world.components();
    bool valid = true;
    components.each<
        TransformComponent,
        LevelComponent,
        CollisionComponent>(
        [&](
            EntityId id,
            const TransformComponent& transform,
            const LevelComponent& entityLevel,
            const CollisionComponent& collision)
        {
        if (!valid || entityLevel.current != level)
        {
            return;
        }
        const BuildingComponent* building = components.getBuilding(id);
        if (building &&
            rectanglesOverlap(
                placementBounds,
                translated(
                    building->placementBounds(),
                    transform.position)))
        {
            valid = false;
            return;
        }
        if (!collision.ellipse && !collision.tileMask)
        {
            return;
        }
        if (colliderOverlaps(
                collision,
                transform.position,
                placementBounds))
        {
            valid = false;
        }
        });
    return valid;
}
}
