#pragma once

#include "RenderPlan.hpp"

#include <memory>
#include <vector>

namespace MapRender
{
struct RenderScene
{
    const MapRuntime& map;
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities;
    const std::vector<DynamicDrawActor>& dynamicActors;
    int contextLevel = 0;
};

class RenderPlanner
{
public:
    [[nodiscard]] RenderPlan build(const RenderScene& scene) const;
};
}
