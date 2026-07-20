#pragma once

#include "OcclusionOwnershipResolver.hpp"
#include "RenderOrderPolicy.hpp"
#include "RenderPlan.hpp"

#include <memory>
#include <vector>

namespace MapRender
{
class PackageRenderListBuilder
{
public:
    explicit PackageRenderListBuilder(const RenderOrderPolicy& orderPolicy);

    [[nodiscard]] PackageDrawCommandsByPackage build(
        const std::vector<const OccluderGroup*>& packages,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        const PackageOwnership& ownership) const;

private:
    [[nodiscard]] std::vector<PackageDrawCommand> buildPackageCommands(
        const OccluderGroup& package,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        const PackageOwnership& ownership) const;
    [[nodiscard]] bool packageOwnsTile(
        const PackageTileOwners& tileOwners,
        const OccluderGroup& package,
        const VisualTile& tile) const;

    const RenderOrderPolicy& m_orderPolicy;
};
}
