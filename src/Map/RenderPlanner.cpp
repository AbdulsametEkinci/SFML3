#include "RenderPlanner.hpp"

#include "OcclusionOwnershipResolver.hpp"
#include "PackageRenderListBuilder.hpp"
#include "RenderCommandBuilder.hpp"
#include "RenderOrderPolicy.hpp"

#include <algorithm>
#include <utility>

namespace
{
std::vector<const OccluderGroup*> collectPackages(
    const MapRuntime& map,
    const MapRender::RenderOrderPolicy& orderPolicy)
{
    std::vector<const OccluderGroup*> packages;
    packages.reserve(map.occluderGroups.size());
    for (const OccluderGroup& package : map.occluderGroups)
    {
        packages.push_back(&package);
    }

    std::sort(
        packages.begin(),
        packages.end(),
        [&orderPolicy](const OccluderGroup* lhs, const OccluderGroup* rhs)
        {
            return orderPolicy.packageDrawsBefore(lhs, rhs);
        });
    return packages;
}

bool tileMatchesOverride(const VisualTile& tile, const std::vector<MapRender::TileRenderOverride>& overrides)
{
    for (const MapRender::TileRenderOverride& renderOverride : overrides)
    {
        if (tile.levelIndex == renderOverride.level && tile.cell == renderOverride.cell)
        {
            return true;
        }
    }

    return false;
}

void removeOverriddenTileOwners(
    MapRender::PackageTileOwners& owners,
    const std::vector<MapRender::TileRenderOverride>& overrides)
{
    for (auto owner = owners.begin(); owner != owners.end();)
    {
        if (owner->first && tileMatchesOverride(*owner->first, overrides))
        {
            owner = owners.erase(owner);
            continue;
        }

        ++owner;
    }
}
}

namespace MapRender
{
RenderPlan RenderPlanner::build(const RenderScene& scene) const
{
    const RenderOrderPolicy orderPolicy;
    const std::vector<const OccluderGroup*> packages = collectPackages(scene.map, orderPolicy);
    const std::vector<const BaseEntity*>& packageableEntities = scene.sceneEntities;

    const OcclusionOwnershipResolver ownershipResolver(orderPolicy);
    PackageOwnership ownership = ownershipResolver.resolve(
        packages,
        packageableEntities,
        scene.contextLevel,
        scene.map.gridSize);
    removeOverriddenTileOwners(ownership.tileOwners, scene.tileOverrides);

    const RenderCommandBuilder commandBuilder(orderPolicy);
    std::vector<DrawCommand> commands =
        commandBuilder.build(packages, scene.sceneEntities, scene.dynamicActors, ownership.entityOwners);

    const PackageRenderListBuilder packageListBuilder(orderPolicy);
    PackageDrawCommandsByPackage packageCommands =
        packageListBuilder.build(packages, packageableEntities, ownership);

    return RenderPlan(std::move(ownership.tileOwners), std::move(commands), std::move(packageCommands));
}
}
