#pragma once

#include "RenderPlan.hpp"
#include "RenderScene.hpp"

namespace MapRender
{
class RenderPlanner
{
public:
    [[nodiscard]] RenderPlan build(const RenderScene& scene) const;
};
}
