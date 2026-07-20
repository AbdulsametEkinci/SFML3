#pragma once

#include "RenderOrderPolicy.hpp"
#include "RenderPlan.hpp"

#include <memory>
#include <vector>

namespace MapRender
{
class RenderCommandBuilder
{
public:
    explicit RenderCommandBuilder(const RenderOrderPolicy& orderPolicy);

    [[nodiscard]] std::vector<DrawCommand> build(
        const std::vector<const OccluderGroup*>& packages,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        const std::vector<DynamicDrawActor>& dynamicActors,
        const PackageEntityOwners& packageEntityOwners) const;

private:
    const RenderOrderPolicy& m_orderPolicy;
};
}
