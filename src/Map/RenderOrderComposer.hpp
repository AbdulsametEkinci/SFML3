#pragma once

#include "RenderPlan.hpp"
#include "RenderScene.hpp"
#include "TerrainPackageHierarchy.hpp"
#include "TraversalRenderResolver.hpp"

#include <vector>

namespace MapRender
{
class RenderOrderComposer
{
public:
    [[nodiscard]] std::vector<DrawCommand> compose(
        const TerrainPackageLayout& packageLayout,
        const std::vector<RenderActor>& actors,
        int gridSize,
        const TraversalForegroundPackages& foregroundPackages) const;
};
}
