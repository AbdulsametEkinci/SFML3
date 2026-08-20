#pragma once

#include "RenderPlan.hpp"
#include "../Presentation/WorldSnapshot.hpp"

namespace Rendering
{
class EntityRenderPlanner
{
public:
    [[nodiscard]] RenderPlan build(
        const RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot) const;
};
}
