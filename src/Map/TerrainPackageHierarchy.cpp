#include "TerrainPackageHierarchy.hpp"

#include <algorithm>

namespace
{
std::size_t sharedCellCount(
    const std::vector<GridPos>& childWallCells,
    const std::vector<GridPos>& parentVisualCells)
{
    return static_cast<std::size_t>(std::count_if(
        childWallCells.begin(),
        childWallCells.end(),
        [&parentVisualCells](const GridPos& childCell)
        {
            return std::find(parentVisualCells.begin(), parentVisualCells.end(), childCell) !=
                   parentVisualCells.end();
        }));
}

bool packageDrawsBefore(const OccluderGroup* lhs, const OccluderGroup* rhs)
{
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
}

namespace MapRender
{
TerrainPackageLayout TerrainPackageHierarchy::build(
    const MapRuntime& map,
    const RenderTileLayout& tileLayout) const
{
    std::vector<const OccluderGroup*> visiblePackages;
    visiblePackages.reserve(map.occluderGroups.size());
    for (const OccluderGroup& package : map.occluderGroups)
    {
        const auto tiles = tileLayout.occluderTiles.find(&package);
        // Active traversal can detach a package's complete visual stack for this frame.
        // The empty package still carries the actor's structural depth relationship.
        if (tiles != tileLayout.occluderTiles.end())
        {
            visiblePackages.push_back(&package);
        }
    }
    std::stable_sort(visiblePackages.begin(), visiblePackages.end(), packageDrawsBefore);

    TerrainPackageLayout layout;
    layout.nodes.reserve(visiblePackages.size());
    for (const OccluderGroup* package : visiblePackages)
    {
        layout.nodes.push_back({package, std::nullopt, {}});
    }

    for (TerrainPackageNodeIndex childIndex = 0; childIndex < layout.nodes.size(); ++childIndex)
    {
        TerrainPackageNode& child = layout.nodes[childIndex];
        std::optional<TerrainPackageNodeIndex> bestParent;
        std::size_t bestOverlap = 0;

        for (TerrainPackageNodeIndex parentIndex = 0; parentIndex < layout.nodes.size(); ++parentIndex)
        {
            if (parentIndex == childIndex)
            {
                continue;
            }

            const TerrainPackageNode& candidate = layout.nodes[parentIndex];
            if (candidate.package->sourceLevel != child.package->targetLevel)
            {
                continue;
            }

            const std::size_t overlap = sharedCellCount(
                child.package->wallCells,
                candidate.package->visualCells);
            if (overlap == 0)
            {
                continue;
            }

            if (!bestParent || overlap > bestOverlap ||
                (overlap == bestOverlap &&
                 candidate.package->stableOrder < layout.nodes[*bestParent].package->stableOrder))
            {
                bestParent = parentIndex;
                bestOverlap = overlap;
            }
        }

        child.parent = bestParent;
        if (bestParent)
        {
            layout.nodes[*bestParent].children.push_back(childIndex);
        }
        else
        {
            layout.rootsByTargetLevel[child.package->targetLevel].push_back(childIndex);
        }
    }

    return layout;
}
}
