#pragma once

#include "RenderPlan.hpp"

#include <vector>

namespace MapRender
{
struct RenderTileLayout
{
    std::vector<const VisualTile*> backgroundTiles;
    OccluderTilesByGroup occluderTiles;
};

class RenderTilePartitioner
{
public:
    [[nodiscard]] RenderTileLayout partition(const MapRuntime& map) const;
};
}
