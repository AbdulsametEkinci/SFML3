#include "BuildingPlacementValidator.hpp"

#include "../Physics/CollisionGeometryQueries.hpp"
#include "../World/EntityArchetypeCatalog.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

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
    const sf::FloatRect& local,
    sf::Vector2f position)
{
    return {local.position + position, local.size};
}

sf::FloatRect translated(
    const EntityAreaCell& cell,
    sf::Vector2f position)
{
    return {position + cell.localPosition, cell.size};
}

bool isOnWalkableTerrain(
    const TerrainCollisionMap& terrain,
    const sf::FloatRect& footprint,
    int levelIndex)
{
    const TerrainCollisionGrid* level = terrain.findLevel(levelIndex);
    if (!level || level->gridSize <= 0 ||
        footprint.size.x <= 0.0f || footprint.size.y <= 0.0f)
    {
        return false;
    }

    const float gridSize = static_cast<float>(level->gridSize);
    const int firstX = static_cast<int>(std::floor(
        footprint.position.x / gridSize));
    const int firstY = static_cast<int>(std::floor(
        footprint.position.y / gridSize));
    const int lastX = static_cast<int>(std::floor(
        (footprint.position.x + footprint.size.x - placementEpsilon) /
        gridSize));
    const int lastY = static_cast<int>(std::floor(
        (footprint.position.y + footprint.size.y - placementEpsilon) /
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
    const World::EntityArchetypeDefinition& archetype =
        World::entityArchetype(buildingKind);
    const EntityPrefabGeometry* geometry =
        world.prefabGeometry(buildingKind);
    if (!archetype.building || !geometry ||
        geometry->collisionCells.empty() ||
        geometry->interactionCells.empty())
    {
        return false;
    }

    const sf::FloatRect footprint = translated(
        archetype.building->footprint,
        position);
    if (!isOnWalkableTerrain(
            world.terrainCollision(),
            footprint,
            level) ||
        overlapsRamp(world.map(), footprint, level))
    {
        return false;
    }

    std::vector<sf::FloatRect> occupiedAreas;
    occupiedAreas.reserve(geometry->collisionCells.size() + 1);
    occupiedAreas.push_back(footprint);
    for (const EntityAreaCell& cell : geometry->collisionCells)
    {
        occupiedAreas.push_back(translated(cell, position));
    }

    for (const EntityRegistry::Record& record : world.entities().records())
    {
        if (!record.entity || record.entity->level().current != level)
        {
            continue;
        }
        if (record.entity->building() &&
            rectanglesOverlap(
                footprint,
                translated(
                    record.entity->building()->footprint(),
                    record.entity->transform().position)))
        {
            return false;
        }
        const CollisionComponent& collision = record.entity->collision();
        if (!collision.ellipse && !collision.tileMask)
        {
            continue;
        }
        for (const sf::FloatRect& occupied : occupiedAreas)
        {
            if (colliderOverlaps(
                    collision,
                    record.entity->transform().position,
                    occupied))
            {
                return false;
            }
        }
    }
    return true;
}
}
