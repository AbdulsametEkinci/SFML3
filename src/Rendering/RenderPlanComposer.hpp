#pragma once

#include "RenderPartPlaneResolver.hpp"

namespace Rendering
{
class RenderPlanComposer
{
public:
    [[nodiscard]] FrameRenderPlan compose(
        const TerrainSortLayout& layout,
        const TerrainVisualPartition& partition,
        const RenderPartPlacementResult& parts) const;
};
}
