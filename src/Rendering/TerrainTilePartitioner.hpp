#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
class TerrainTilePartitioner
{
public:
    [[nodiscard]] TerrainVisualPartition partition(
        const TerrainSortLayout& layout,
        const LdtkVisualScene& scene) const;
};
}
