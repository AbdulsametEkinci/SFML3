#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
class RampRenderPlanner
{
public:
    void apply(
        const RenderScene& scene,
        RenderPlan& plan) const;
};
}
