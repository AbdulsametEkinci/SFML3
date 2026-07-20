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
}

namespace MapRender
{
RenderPlan RenderPlanner::build(const RenderScene& scene) const
{
    const RenderOrderPolicy orderPolicy;
    const std::vector<const OccluderGroup*> packages = collectPackages(scene.map, orderPolicy);

    const OcclusionOwnershipResolver ownershipResolver(orderPolicy);
    PackageOwnership ownership = ownershipResolver.resolve(
        packages,
        scene.staticEntities,
        scene.contextLevel,
        scene.map.gridSize);

    const RenderCommandBuilder commandBuilder(orderPolicy);
    std::vector<DrawCommand> commands =
        commandBuilder.build(packages, scene.staticEntities, scene.dynamicActors, ownership.entityOwners);

    const PackageRenderListBuilder packageListBuilder(orderPolicy);
    PackageDrawCommandsByPackage packageCommands =
        packageListBuilder.build(packages, scene.staticEntities, ownership);

    return RenderPlan(std::move(ownership.tileOwners), std::move(commands), std::move(packageCommands));
}
}
