#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
// Thin per-frame facade. Static terrain preparation is handled separately by
// PreparedRenderWorldBuilder.
class FrameRenderPlanner
{
public:
    [[nodiscard]] FrameRenderPlan build(
        const TerrainSortLayout& layout,
        const TerrainVisualPartition& partition,
        const std::vector<RenderActor>& actors,
        int gridSize) const;
};
}
