#include "PackageRenderListBuilder.hpp"

#include <algorithm>

namespace MapRender
{
PackageRenderListBuilder::PackageRenderListBuilder(const RenderOrderPolicy& orderPolicy)
    : m_orderPolicy(orderPolicy)
{
}

PackageDrawCommandsByPackage PackageRenderListBuilder::build(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const PackageOwnership& ownership) const
{
    PackageDrawCommandsByPackage commandsByPackage;
    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        commandsByPackage.emplace(package, buildPackageCommands(*package, sceneEntities, ownership));
    }

    return commandsByPackage;
}

std::vector<PackageDrawCommand> PackageRenderListBuilder::buildPackageCommands(
    const OccluderGroup& package,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const PackageOwnership& ownership) const
{
    std::vector<PackageDrawCommand> commands;
    commands.reserve(package.visualTiles.size() + sceneEntities.size());

    for (const VisualTile* tile : package.visualTiles)
    {
        if (!tile || !packageOwnsTile(ownership.tileOwners, package, *tile))
        {
            continue;
        }

        PackageDrawCommand command;
        command.kind = PackageDrawCommandKind::Tile;
        command.level = tile->levelIndex;
        command.stableOrder = tile->stableOrder;
        command.tile = tile;
        commands.push_back(command);
    }

    for (std::size_t i = 0; i < sceneEntities.size(); ++i)
    {
        const std::unique_ptr<BaseEntity>& entity = sceneEntities[i];
        if (!entity)
        {
            continue;
        }

        const auto owner = ownership.entityOwners.find(entity.get());
        if (owner != ownership.entityOwners.end() && owner->second == &package)
        {
            PackageDrawCommand command;
            command.kind = PackageDrawCommandKind::SceneEntity;
            command.level = entity->getCurrentLevel();
            command.sortY = entity->getSortY();
            command.stableOrder = i;
            command.sceneEntity = entity.get();
            commands.push_back(command);
        }
    }

    std::sort(
        commands.begin(),
        commands.end(),
        [this](const PackageDrawCommand& lhs, const PackageDrawCommand& rhs)
        {
            return m_orderPolicy.packageCommandDrawsBefore(lhs, rhs);
        });
    return commands;
}

bool PackageRenderListBuilder::packageOwnsTile(
    const PackageTileOwners& tileOwners,
    const OccluderGroup& package,
    const VisualTile& tile) const
{
    const auto owner = tileOwners.find(&tile);
    return owner != tileOwners.end() && owner->second == &package;
}
}
