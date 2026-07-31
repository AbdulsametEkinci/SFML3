#include "RenderTilePartitioner.hpp"

#include <algorithm>
#include <map>

namespace
{
bool betterOwner(
    const OccluderGroup& candidate,
    const OccluderGroup& current,
    const VisualTile& tile)
{
    const bool candidateIsNative = candidate.sourceLevel == tile.levelIndex;
    const bool currentIsNative = current.sourceLevel == tile.levelIndex;
    if (candidateIsNative != currentIsNative)
    {
        return candidateIsNative;
    }

    return candidate.stableOrder < current.stableOrder;
}
}

namespace MapRender
{
RenderTileLayout RenderTilePartitioner::partition(
    const MapRuntime& map) const
{
    std::map<const VisualTile*, const OccluderGroup*> owners;
    for (const OccluderGroup& group : map.occluderGroups)
    {
        for (const VisualTile* tile : group.visualTiles)
        {
            if (!tile)
            {
                continue;
            }

            const auto inserted = owners.emplace(tile, &group);
            if (!inserted.second && betterOwner(group, *inserted.first->second, *tile))
            {
                inserted.first->second = &group;
            }
        }
    }

    RenderTileLayout layout;
    for (const TerrainLevel& level : map.levels)
    {
        for (const VisualTile& tile : level.visualTiles)
        {
            const auto owner = owners.find(&tile);
            if (owner == owners.end())
            {
                layout.backgroundTiles.push_back(&tile);
                continue;
            }

            layout.occluderTiles[owner->second].push_back(&tile);
        }
    }

    for (auto& entry : layout.occluderTiles)
    {
        std::vector<const VisualTile*>& tiles = entry.second;
        std::stable_sort(
            tiles.begin(),
            tiles.end(),
            [](const VisualTile* lhs, const VisualTile* rhs)
            {
                if (lhs->levelIndex != rhs->levelIndex)
                {
                    return lhs->levelIndex < rhs->levelIndex;
                }
                return lhs->stableOrder < rhs->stableOrder;
            });
    }

    return layout;
}
}
