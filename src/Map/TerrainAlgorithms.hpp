#pragma once

#include "MapRuntime.hpp"

#include <vector>

namespace TerrainAlgorithms
{
[[nodiscard]] bool isWall(const TerrainCell& cell);
[[nodiscard]] bool isWalkable(const TerrainCell& cell);

[[nodiscard]] const TerrainLevel* findLevel(const MapRuntime& map, int levelIndex);
[[nodiscard]] TerrainLevel* findLevel(MapRuntime& map, int levelIndex);
[[nodiscard]] const CollisionMask* findCollisionMask(const MapRuntime& map, int levelIndex);

[[nodiscard]] std::vector<std::vector<GridPos>> collectWallComponents(const TerrainLevel& level);
[[nodiscard]] std::vector<GridPos> collectRoofCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup);

void buildCollisionMasks(MapRuntime& map);
void buildOccluderGroups(MapRuntime& map);
}
