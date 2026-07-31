#pragma once

#include "RenderScene.hpp"

#include <cstddef>
#include <vector>

namespace MapRender
{
class EntityRenderBandResolver
{
public:
    [[nodiscard]] std::size_t resolve(
        const RenderActor& actor,
        const std::vector<const OccluderGroup*>& orderedPackages) const;
};
}
