#include "RenderPlanner.hpp"

#include "RenderOrderComposer.hpp"
#include "RenderTilePartitioner.hpp"
#include "TerrainPackageHierarchy.hpp"

#include <algorithm>
#include <cassert>
#include <set>
#include <utility>

namespace
{
std::set<const BaseEntity*> sceneEntities(const std::vector<MapRender::RenderActor>& actors)
{
    std::set<const BaseEntity*> entities;
    for (const MapRender::RenderActor& actor : actors)
    {
        if (actor.entity)
        {
            entities.insert(actor.entity);
        }
    }
    return entities;
}

MapRender::TraversalTilesByRamp detachActiveTraversalTiles(
    MapRender::RenderTileLayout& layout,
    const std::vector<MapRender::RenderActor>& actors)
{
    const std::set<const BaseEntity*> entities = sceneEntities(actors);
    std::set<RampId> activeRampIds;
    for (const MapRender::RenderActor& actor : actors)
    {
        if (actor.renderAfter && actor.traversalRampId &&
            entities.find(actor.renderAfter) != entities.end())
        {
            activeRampIds.insert(*actor.traversalRampId);
        }
    }

    MapRender::TraversalTilesByRamp detachedTiles;
    const auto detachFrom = [&activeRampIds, &detachedTiles](std::vector<const VisualTile*>& tiles)
    {
        tiles.erase(
            std::remove_if(
                tiles.begin(),
                tiles.end(),
                [&activeRampIds, &detachedTiles](const VisualTile* tile)
                {
                    if (!tile || !tile->traversalRampId ||
                        activeRampIds.find(*tile->traversalRampId) == activeRampIds.end())
                    {
                        return false;
                    }

                    detachedTiles[*tile->traversalRampId].push_back(tile);
                    return true;
                }),
            tiles.end());
    };

    detachFrom(layout.backgroundTiles);
    for (auto& entry : layout.occluderTiles)
    {
        detachFrom(entry.second);
    }

    for (auto& entry : detachedTiles)
    {
        std::stable_sort(
            entry.second.begin(),
            entry.second.end(),
            [](const VisualTile* lhs, const VisualTile* rhs)
            {
                return lhs->stableOrder < rhs->stableOrder;
            });
    }
    return detachedTiles;
}

void assertCompleteTilePartition(
    const MapRuntime& map,
    const MapRender::RenderTileLayout& layout)
{
#ifndef NDEBUG
    std::set<const VisualTile*> partitionedTiles;
    for (const VisualTile* tile : layout.backgroundTiles)
    {
        assert(tile && partitionedTiles.insert(tile).second);
    }

    for (const auto& entry : layout.occluderTiles)
    {
        assert(entry.first);
        for (const VisualTile* tile : entry.second)
        {
            assert(tile && partitionedTiles.insert(tile).second);
        }
    }

    std::size_t expectedTileCount = 0;
    for (const TerrainLevel& level : map.levels)
    {
        expectedTileCount += level.visualTiles.size();
    }
    assert(partitionedTiles.size() == expectedTileCount);
#else
    (void)map;
    (void)layout;
#endif
}
}

namespace MapRender
{
RenderPlan RenderPlanner::build(const RenderScene& scene) const
{
    const RenderTilePartitioner tilePartitioner;
    RenderTileLayout tileLayout = tilePartitioner.partition(scene.map);
    assertCompleteTilePartition(scene.map, tileLayout);
    TraversalTilesByRamp traversalTiles = detachActiveTraversalTiles(tileLayout, scene.actors);

    const TerrainPackageHierarchy packageHierarchy;
    const TerrainPackageLayout packageLayout =
        packageHierarchy.build(scene.map, tileLayout);

    const RenderOrderComposer composer;
    std::vector<DrawCommand> commands =
        composer.compose(packageLayout, scene.actors, scene.map.gridSize, traversalTiles);

    return RenderPlan(
        std::move(tileLayout.backgroundTiles),
        std::move(commands),
        std::move(tileLayout.occluderTiles));
}
}
