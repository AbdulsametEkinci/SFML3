#pragma once

#include "RenderPlan.hpp"
#include "RenderScene.hpp"

#include <vector>

namespace MapRender
{
class RenderOrderComposer
{
public:
    [[nodiscard]] std::vector<DrawCommand> compose(
        const std::vector<const OccluderGroup*>& orderedPackages,
        const std::vector<RenderActor>& actors) const;
};
}
