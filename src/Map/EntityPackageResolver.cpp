#include "EntityPackageResolver.hpp"

#include <algorithm>
#include <cmath>

namespace MapRender
{
namespace
{
bool rectsOverlap(const sf::FloatRect& lhs, const sf::FloatRect& rhs)
{
    return lhs.position.x < rhs.position.x + rhs.size.x &&
           lhs.position.x + lhs.size.x > rhs.position.x &&
           lhs.position.y < rhs.position.y + rhs.size.y &&
           lhs.position.y + lhs.size.y > rhs.position.y;
}

bool packageOverlapsBounds(
    const OccluderGroup& package,
    const sf::FloatRect& bounds,
    int gridSize)
{
    if (bounds.size.x <= 0.0f || bounds.size.y <= 0.0f)
    {
        return false;
    }

    return std::any_of(
        package.visualCells.begin(),
        package.visualCells.end(),
        [&bounds, gridSize](const GridPos& cell)
        {
            const sf::FloatRect cellBounds{
                {
                    static_cast<float>(cell.x * gridSize),
                    static_cast<float>(cell.y * gridSize),
                },
                {
                    static_cast<float>(gridSize),
                    static_cast<float>(gridSize),
                },
            };
            return rectsOverlap(bounds, cellBounds);
        });
}

bool packageDrawsAfter(const OccluderGroup& candidate, const OccluderGroup& current)
{
    if (candidate.sortY != current.sortY)
    {
        return candidate.sortY > current.sortY;
    }
    return candidate.stableOrder > current.stableOrder;
}
}

std::optional<TerrainPackageNodeIndex> EntityPackageResolver::resolve(
    const RenderActor& actor,
    const TerrainPackageLayout& packageLayout,
    int gridSize) const
{
    if (gridSize <= 0)
    {
        return std::nullopt;
    }

    const GridPos standingCell{
        static_cast<int>(std::floor(actor.sortPosition.x / static_cast<float>(gridSize))),
        static_cast<int>(std::floor(actor.sortPosition.y / static_cast<float>(gridSize))),
    };

    std::optional<TerrainPackageNodeIndex> owner;
    for (TerrainPackageNodeIndex index = 0; index < packageLayout.nodes.size(); ++index)
    {
        const TerrainPackageNode& node = packageLayout.nodes[index];
        if (!node.package || node.package->sourceLevel != actor.level)
        {
            continue;
        }

        if (std::find(
                node.package->visualCells.begin(),
                node.package->visualCells.end(),
                standingCell) == node.package->visualCells.end())
        {
            continue;
        }

        if (!owner ||
            node.package->stableOrder < packageLayout.nodes[*owner].package->stableOrder)
        {
            owner = index;
        }
    }

    if (!owner)
    {
        return std::nullopt;
    }

    const std::optional<TerrainPackageNodeIndex> ownerParent = packageLayout.nodes[*owner].parent;
    for (TerrainPackageNodeIndex index = 0; index < packageLayout.nodes.size(); ++index)
    {
        const TerrainPackageNode& candidate = packageLayout.nodes[index];
        const TerrainPackageNode& current = packageLayout.nodes[*owner];
        if (!candidate.package || candidate.package->sourceLevel != actor.level ||
            candidate.parent != ownerParent ||
            !packageOverlapsBounds(*candidate.package, actor.renderBounds, gridSize) ||
            !packageDrawsAfter(*candidate.package, *current.package))
        {
            continue;
        }

        owner = index;
    }

    return owner;
}
}
