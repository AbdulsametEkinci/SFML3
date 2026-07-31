#pragma once

#include "MapRuntime.hpp"
#include "RenderTilePartitioner.hpp"

#include <vector>

namespace MapRender
{
class TerrainPackageOrder
{
public:
    [[nodiscard]] std::vector<const OccluderGroup*> order(
        const MapRuntime& map,
        const RenderTileLayout& tileLayout) const;
};
}
