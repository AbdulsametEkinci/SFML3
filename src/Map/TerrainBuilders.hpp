#pragma once

#include "MapRuntime.hpp"

#include <vector>

namespace TerrainAlgorithms::Detail
{
[[nodiscard]] std::vector<CollisionMask> buildCollisionMasks(const MapRuntime& map);
[[nodiscard]] std::vector<OccluderGroup> buildOccluderGroups(MapRuntime& map);
}
