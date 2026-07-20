#include "OcclusionOwnershipResolver.hpp"

#include <SFML/Graphics/Rect.hpp>

namespace
{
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
}

namespace MapRender
{
OcclusionOwnershipResolver::OcclusionOwnershipResolver(const RenderOrderPolicy& orderPolicy)
    : m_orderPolicy(orderPolicy)
{
}

PackageOwnership OcclusionOwnershipResolver::resolve(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    int contextLevel,
    int gridSize) const
{
    return {
        collectTileOwners(packages, contextLevel),
        collectEntityOwners(packages, staticEntities, contextLevel, gridSize),
    };
}

PackageTileOwners OcclusionOwnershipResolver::collectTileOwners(
    const std::vector<const OccluderGroup*>& packages,
    int contextLevel) const
{
    PackageTileOwners owners;
    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        for (const VisualTile* tile : package->visualTiles)
        {
            const auto inserted = owners.emplace(tile, package);
            if (!inserted.second && m_orderPolicy.packageIsBetterOwner(*package, *inserted.first->second, contextLevel))
            {
                inserted.first->second = package;
            }
        }
    }

    return owners;
}

PackageEntityOwners OcclusionOwnershipResolver::collectEntityOwners(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    int contextLevel,
    int gridSize) const
{
    PackageEntityOwners owners;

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
            if (!inserted.second && m_orderPolicy.packageIsBetterOwner(*package, *inserted.first->second, contextLevel))
            {
                inserted.first->second = package;
            }
        }
    }

    return owners;
}
}
