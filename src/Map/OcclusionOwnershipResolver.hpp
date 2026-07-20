#pragma once

#include "RenderOrderPolicy.hpp"
#include "RenderPlan.hpp"

#include <memory>
#include <vector>

namespace MapRender
{
struct PackageOwnership
{
    PackageTileOwners tileOwners;
    PackageEntityOwners entityOwners;
};

class OcclusionOwnershipResolver
{
public:
    explicit OcclusionOwnershipResolver(const RenderOrderPolicy& orderPolicy);

    [[nodiscard]] PackageOwnership resolve(
        const std::vector<const OccluderGroup*>& packages,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        int contextLevel,
        int gridSize) const;

private:
    [[nodiscard]] PackageTileOwners collectTileOwners(
        const std::vector<const OccluderGroup*>& packages,
        int contextLevel) const;
    [[nodiscard]] PackageEntityOwners collectEntityOwners(
        const std::vector<const OccluderGroup*>& packages,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        int contextLevel,
        int gridSize) const;

    const RenderOrderPolicy& m_orderPolicy;
};
}
