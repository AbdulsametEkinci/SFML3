#include "EntityPackageResolver.hpp"

#include <algorithm>
#include <cmath>

namespace MapRender
{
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

    return owner;
}
}
