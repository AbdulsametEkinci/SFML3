#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
class EntityRenderPlanner
{
public:
    [[nodiscard]] RenderPlan build(
        const RenderScene& scene,
        const std::vector<RenderActor>& actors) const;
};
}
