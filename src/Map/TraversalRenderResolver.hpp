#pragma once

#include "RenderScene.hpp"
#include "TerrainPackageHierarchy.hpp"

#include <map>

namespace MapRender
{
using TraversalForegroundPackages = std::map<RampId, TerrainPackageNodeIndex>;

class TraversalRenderResolver
{
public:
    [[nodiscard]] TraversalForegroundPackages resolveForegroundPackages(
        const MapRuntime& map,
        const TerrainPackageLayout& packageLayout,
        const std::vector<RenderActor>& actors) const;
};
}
