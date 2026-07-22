#pragma once

#include "MapRuntime.hpp"

namespace TerrainQueries
{
[[nodiscard]] bool isWall(const TerrainCell& cell);
[[nodiscard]] bool isWalkable(const TerrainCell& cell);

[[nodiscard]] const TerrainLevel* findLevel(const MapRuntime& map, int levelIndex);
[[nodiscard]] TerrainLevel* findLevel(MapRuntime& map, int levelIndex);
[[nodiscard]] const CollisionMask* findCollisionMask(const MapRuntime& map, int levelIndex);
}
