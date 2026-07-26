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
    std::vector<const BaseEntity*> packageableEntities = scene.sceneEntities;
    packageableEntities.reserve(scene.sceneEntities.size() + scene.dynamicActors.size());
    for (const DynamicDrawActor& actor : scene.dynamicActors)
    {
        if (actor.entity && actor.renderConstraint.kind == DynamicRenderConstraintKind::None)
        {
            packageableEntities.push_back(actor.entity);
        }
    }

    const OcclusionOwnershipResolver ownershipResolver(orderPolicy);
    PackageOwnership ownership = ownershipResolver.resolve(
        packages,
        packageableEntities,
        scene.contextLevel,
        scene.map.gridSize);

    const RenderCommandBuilder commandBuilder(orderPolicy);
    std::vector<DrawCommand> commands =
        commandBuilder.build(packages, scene.sceneEntities, scene.dynamicActors, ownership.entityOwners);

    const PackageRenderListBuilder packageListBuilder(orderPolicy);
    PackageDrawCommandsByPackage packageCommands =
        packageListBuilder.build(packages, packageableEntities, ownership);

    return RenderPlan(std::move(ownership.tileOwners), std::move(commands), std::move(packageCommands));
}
}
