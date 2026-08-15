#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
struct PreparedRenderWorld
{
    TerrainSortLayout terrain;
    TerrainVisualPartition visuals;

    [[nodiscard]] bool isValid() const
    {
        return terrain.unsupportedCells.empty() &&
               terrain.unattachedBands.empty() &&
               visuals.unassignedTiles.empty();
    }
};

class PreparedRenderWorldBuilder
{
public:
    [[nodiscard]] PreparedRenderWorld build(
        const MapRuntime& map,
        const LdtkVisualScene& scene) const;
};
}
