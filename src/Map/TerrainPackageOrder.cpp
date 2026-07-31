#include "TerrainPackageOrder.hpp"

#include <algorithm>

namespace MapRender
{
std::vector<const OccluderGroup*> TerrainPackageOrder::order(
    const MapRuntime& map,
    const RenderTileLayout& tileLayout) const
{
    std::vector<const OccluderGroup*> packages;
    packages.reserve(map.occluderGroups.size());

    for (const OccluderGroup& package : map.occluderGroups)
    {
        const auto tiles = tileLayout.occluderTiles.find(&package);
        if (tiles != tileLayout.occluderTiles.end() && !tiles->second.empty())
        {
            packages.push_back(&package);
        }
    }

    std::stable_sort(
        packages.begin(),
        packages.end(),
        [](const OccluderGroup* lhs, const OccluderGroup* rhs)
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
        });

    return packages;
}
}
