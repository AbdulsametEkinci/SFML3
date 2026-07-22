#include "TerrainQueries.hpp"

#include <algorithm>
#include <cstddef>

namespace TerrainQueries
{
bool isWall(const TerrainCell& cell)
{
    return cell.role == CellRole::Wall;
}

bool isWalkable(const TerrainCell& cell)
{
    return cell.role == CellRole::Walkable;
}

const TerrainLevel* findLevel(const MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

TerrainLevel* findLevel(MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

const CollisionMask* findCollisionMask(const MapRuntime& map, int levelIndex)
{
    for (std::size_t i = 0; i < map.levels.size() && i < map.collisionMasks.size(); ++i)
    {
        if (map.levels[i].index == levelIndex)
        {
            return &map.collisionMasks[i];
        }
    }
    return nullptr;
}
}
