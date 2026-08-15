#include "FrameRenderPlanner.hpp"

#include "EntityRenderPartBuilder.hpp"
#include "RenderPartPlaneResolver.hpp"
#include "RenderPlanComposer.hpp"

namespace Rendering
{
FrameRenderPlan FrameRenderPlanner::build(
    const TerrainSortLayout& layout,
    const TerrainVisualPartition& partition,
    const std::vector<RenderActor>& actors,
    int gridSize) const
{
    const EntityRenderPartSet parts =
        EntityRenderPartBuilder{}.build(actors);
    const RenderPartPlacementResult placements =
        RenderPartPlaneResolver{}.resolve(layout, parts, gridSize);
    return RenderPlanComposer{}.compose(
        layout,
        partition,
        placements);
}
}
