#pragma once

#include "RenderPlan.hpp"

#include <memory>
#include <vector>

namespace MapRender
{
struct RenderScene
{
    const MapRuntime& map;
    const std::vector<const BaseEntity*>& sceneEntities;
    const std::vector<DynamicDrawActor>& dynamicActors;
    const std::vector<TileRenderOverride>& tileOverrides;
    int contextLevel = 0;
};

class RenderPlanner
{
public:
    [[nodiscard]] RenderPlan build(const RenderScene& scene) const;
};
}
