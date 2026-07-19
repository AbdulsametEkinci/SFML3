#include "TerrainAlgorithms.hpp"

#include "TerrainBuilders.hpp"
#include "TerrainGeometry.hpp"

#include <algorithm>
#include <cstddef>

namespace TerrainAlgorithms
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

std::vector<std::vector<GridPos>> collectWallComponents(const TerrainLevel& level)
{
    return Detail::collectWallComponents(level);
}

std::vector<GridPos> collectRoofCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup)
{
    return Detail::collectRoofCellsAboveWallGroup(level, wallGroup);
}

void buildCollisionMasks(MapRuntime& map)
{
    map.collisionMasks = Detail::buildCollisionMasks(map);
}

void buildOccluderGroups(MapRuntime& map)
{
    map.occluderGroups = Detail::buildOccluderGroups(map);
}
}
