#pragma once

#include "EntityRenderPartBuilder.hpp"

#include <optional>
#include <vector>

namespace Rendering
{
struct RenderPartPlanePlacement
{
    EntityRenderPart part;
    std::optional<WallBandId> planeOwner;
};

struct RenderPartPlacementResult
{
    std::vector<RenderPartPlanePlacement> placements;
    std::vector<RenderActor> unresolvedActors;
};

class RenderPartPlaneResolver
{
public:
    [[nodiscard]] RenderPartPlacementResult resolve(
        const TerrainSortLayout& layout,
        const EntityRenderPartSet& parts,
        int gridSize) const;

private:
    [[nodiscard]] std::optional<WallBandId> resolveUpperLevelOwner(
        const TerrainSortLayout& layout,
        const EntityRenderPart& part,
        int gridSize) const;
};
}
