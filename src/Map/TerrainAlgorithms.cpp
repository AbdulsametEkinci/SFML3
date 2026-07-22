#include "TerrainAlgorithms.hpp"

#include "TerrainBuilders.hpp"
#include "TerrainGeometry.hpp"
#include "TerrainQueries.hpp"

namespace TerrainAlgorithms
{
bool isWall(const TerrainCell& cell)
{
    return TerrainQueries::isWall(cell);
}

bool isWalkable(const TerrainCell& cell)
{
    return TerrainQueries::isWalkable(cell);
}

const TerrainLevel* findLevel(const MapRuntime& map, int levelIndex)
{
    return TerrainQueries::findLevel(map, levelIndex);
}

TerrainLevel* findLevel(MapRuntime& map, int levelIndex)
{
    return TerrainQueries::findLevel(map, levelIndex);
}

const CollisionMask* findCollisionMask(const MapRuntime& map, int levelIndex)
{
    return TerrainQueries::findCollisionMask(map, levelIndex);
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
