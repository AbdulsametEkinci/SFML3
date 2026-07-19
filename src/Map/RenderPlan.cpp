#include "RenderPlan.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>

namespace
{
bool comparePackageDrawOrder(const OccluderGroup* lhs, const OccluderGroup* rhs)
{
    if (!lhs || !rhs)
    {
        return lhs < rhs;
    }

    if (lhs->sortY != rhs->sortY)
    {
        return lhs->sortY < rhs->sortY;
    }

    if (lhs->sourceLevel != rhs->sourceLevel)
    {
        return lhs->sourceLevel < rhs->sourceLevel;
    }

    return lhs->stableOrder < rhs->stableOrder;
}

bool comparePackageOwnership(const OccluderGroup* lhs, const OccluderGroup* rhs)
{
    if (!lhs || !rhs)
    {
        return lhs < rhs;
    }

    if (lhs->targetLevel != rhs->targetLevel)
    {
        return lhs->targetLevel < rhs->targetLevel;
    }

    if (lhs->sourceLevel != rhs->sourceLevel)
    {
        return lhs->sourceLevel < rhs->sourceLevel;
    }

    if (lhs->sortY != rhs->sortY)
    {
        return lhs->sortY < rhs->sortY;
    }

    return lhs->stableOrder < rhs->stableOrder;
}

int packageContextPriority(const OccluderGroup& package, int contextLevel)
{
    if (package.targetLevel == contextLevel)
    {
        return 0;
    }

    return package.targetLevel < contextLevel ? 1 : 2;
}

bool packageIsBetterOwner(const OccluderGroup& candidate, const OccluderGroup& current, int contextLevel)
{
    const int candidatePriority = packageContextPriority(candidate, contextLevel);
    const int currentPriority = packageContextPriority(current, contextLevel);
    if (candidatePriority != currentPriority)
    {
        return candidatePriority < currentPriority;
    }

    if (candidatePriority == 1 && candidate.targetLevel != current.targetLevel)
    {
        return candidate.targetLevel > current.targetLevel;
    }

    if (candidatePriority == 2 && candidate.targetLevel != current.targetLevel)
    {
        return candidate.targetLevel < current.targetLevel;
    }

    return comparePackageOwnership(&candidate, &current);
}

int commandKindPriority(MapRender::DrawCommandKind kind)
{
    switch (kind)
    {
    case MapRender::DrawCommandKind::Package:
        return 0;
    case MapRender::DrawCommandKind::StaticEntity:
        return 1;
    case MapRender::DrawCommandKind::DynamicEntity:
        return 2;
    }

    return 0;
}

bool compareDrawCommands(const MapRender::DrawCommand& lhs, const MapRender::DrawCommand& rhs)
{
    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    const int lhsPriority = commandKindPriority(lhs.kind);
    const int rhsPriority = commandKindPriority(rhs.kind);
    if (lhsPriority != rhsPriority)
    {
        return lhsPriority < rhsPriority;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

int packageCommandKindPriority(MapRender::PackageDrawCommandKind kind)
{
    switch (kind)
    {
    case MapRender::PackageDrawCommandKind::Tile:
        return 0;
    case MapRender::PackageDrawCommandKind::StaticEntity:
        return 1;
    }

    return 0;
}

bool comparePackageDrawCommands(
    const MapRender::PackageDrawCommand& lhs,
    const MapRender::PackageDrawCommand& rhs)
{
    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    const int lhsPriority = packageCommandKindPriority(lhs.kind);
    const int rhsPriority = packageCommandKindPriority(rhs.kind);
    if (lhsPriority != rhsPriority)
    {
        return lhsPriority < rhsPriority;
    }

    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

GridPos cellAtPoint(sf::Vector2f point, int gridSize)
{
    if (gridSize <= 0)
    {
        return {};
    }

    return {
        static_cast<int>(point.x) / gridSize,
        static_cast<int>(point.y) / gridSize,
    };
}

sf::Vector2f entityStandingPoint(const StaticEntity& entity)
{
    const sf::FloatRect collision = entity.getWorldCollisionRect();
    return {
        collision.position.x + collision.size.x * 0.5f,
        entity.getSortY(),
    };
}

bool packageContainsEntityAnchor(const OccluderGroup& package, const StaticEntity& entity, int gridSize)
{
    if (entity.getCurrentLevel() <= package.targetLevel)
    {
        return false;
    }

    const GridPos standingCell = cellAtPoint(entityStandingPoint(entity), gridSize);
    for (const VisualTile* tile : package.visualTiles)
    {
        if (!tile)
        {
            continue;
        }

        if (tile->levelIndex == entity.getCurrentLevel() && tile->cell == standingCell)
        {
            return true;
        }
    }

    return false;
}

MapRender::PackageTileOwners collectPackageTileOwners(
    const std::vector<const OccluderGroup*>& packages,
    int contextLevel)
{
    MapRender::PackageTileOwners owners;
    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        for (const VisualTile* tile : package->visualTiles)
        {
            const auto inserted = owners.emplace(tile, package);
            if (!inserted.second && packageIsBetterOwner(*package, *inserted.first->second, contextLevel))
            {
                inserted.first->second = package;
            }
        }
    }

    return owners;
}

MapRender::PackageEntityOwners collectPackageEntityOwners(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    int contextLevel,
    int gridSize)
{
    MapRender::PackageEntityOwners owners;

    for (const std::unique_ptr<StaticEntity>& entity : staticEntities)
    {
        if (!entity || entity->getCurrentLevel() <= contextLevel)
        {
            continue;
        }

        for (const OccluderGroup* package : packages)
        {
            if (!package || !packageContainsEntityAnchor(*package, *entity, gridSize))
            {
                continue;
            }

            const auto inserted = owners.emplace(entity.get(), package);
            if (!inserted.second && packageIsBetterOwner(*package, *inserted.first->second, contextLevel))
            {
                inserted.first->second = package;
            }
        }
    }

    return owners;
}

std::vector<MapRender::DrawCommand> buildDrawCommands(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    const std::vector<MapRender::DynamicDrawActor>& dynamicActors,
    const MapRender::PackageEntityOwners& packageEntityOwners)
{
    std::vector<MapRender::DrawCommand> commands;
    commands.reserve(packages.size() + staticEntities.size() + dynamicActors.size());

    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::Package;
        command.sortY = package->sortY;
        command.level = package->targetLevel;
        command.stableOrder = package->stableOrder;
        command.package = package;
        commands.push_back(command);
    }

    std::size_t staticOrder = 0;
    for (const std::unique_ptr<StaticEntity>& entity : staticEntities)
    {
        if (!entity)
        {
            continue;
        }

        if (packageEntityOwners.find(entity.get()) != packageEntityOwners.end())
        {
            continue;
        }

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::StaticEntity;
        command.sortY = entity->getSortY();
        command.level = entity->getCurrentLevel();
        command.stableOrder = staticOrder++;
        command.staticEntity = entity.get();
        commands.push_back(command);
    }

    for (const MapRender::DynamicDrawActor& actor : dynamicActors)
    {
        if (!actor.entity)
        {
            continue;
        }

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::DynamicEntity;
        command.sortY = actor.sortY;
        command.level = actor.level;
        command.stableOrder = actor.stableOrder;
        command.dynamicEntity = actor.entity;
        commands.push_back(command);
    }

    std::sort(commands.begin(), commands.end(), compareDrawCommands);
    return commands;
}
}

namespace MapRender
{
RenderPlan RenderPlan::build(
    const MapRuntime& map,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    const std::vector<DynamicDrawActor>& dynamicActors,
    int contextLevel)
{
    std::vector<const OccluderGroup*> packages;
    packages.reserve(map.occluderGroups.size());
    for (const OccluderGroup& package : map.occluderGroups)
    {
        packages.push_back(&package);
    }
    std::sort(packages.begin(), packages.end(), comparePackageDrawOrder);

    RenderPlan plan;
    plan.m_tileOwners = collectPackageTileOwners(packages, contextLevel);
    plan.m_entityOwners = collectPackageEntityOwners(packages, staticEntities, contextLevel, map.gridSize);
    plan.m_commands = buildDrawCommands(packages, staticEntities, dynamicActors, plan.m_entityOwners);
    return plan;
}

const std::vector<DrawCommand>& RenderPlan::commands() const
{
    return m_commands;
}

bool RenderPlan::ownsTile(const VisualTile& tile) const
{
    return m_tileOwners.find(&tile) != m_tileOwners.end();
}

bool RenderPlan::packageOwnsTile(const OccluderGroup& package, const VisualTile& tile) const
{
    const auto owner = m_tileOwners.find(&tile);
    return owner != m_tileOwners.end() && owner->second == &package;
}

std::vector<PackageDrawCommand> RenderPlan::packageCommandsFor(
    const OccluderGroup& package,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities) const
{
    std::vector<PackageDrawCommand> commands;
    commands.reserve(package.visualTiles.size() + staticEntities.size());

    for (const VisualTile* tile : package.visualTiles)
    {
        if (!tile || !packageOwnsTile(package, *tile))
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

    for (std::size_t i = 0; i < staticEntities.size(); ++i)
    {
        const std::unique_ptr<StaticEntity>& entity = staticEntities[i];
        if (!entity)
        {
            continue;
        }

        const auto owner = m_entityOwners.find(entity.get());
        if (owner != m_entityOwners.end() && owner->second == &package)
        {
            PackageDrawCommand command;
            command.kind = PackageDrawCommandKind::StaticEntity;
            command.level = entity->getCurrentLevel();
            command.sortY = entity->getSortY();
            command.stableOrder = i;
            command.staticEntity = entity.get();
            commands.push_back(command);
        }
    }

    std::sort(commands.begin(), commands.end(), comparePackageDrawCommands);
    return commands;
}
}
