#include "RenderPlanner.hpp"

#include "RenderOrderComposer.hpp"
#include "RenderTilePartitioner.hpp"
#include "TerrainPackageHierarchy.hpp"
#include "TraversalRenderResolver.hpp"

#include <cassert>
#include <set>
#include <utility>

namespace
{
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

    const TerrainPackageHierarchy packageHierarchy;
    const TerrainPackageLayout packageLayout =
        packageHierarchy.build(scene.map, tileLayout);

    const TraversalRenderResolver traversalResolver;
    const TraversalForegroundPackages foregroundPackages =
        traversalResolver.resolveForegroundPackages(scene.map, packageLayout, scene.actors);

    const RenderOrderComposer composer;
    std::vector<DrawCommand> commands =
        composer.compose(packageLayout, scene.actors, scene.map.gridSize, foregroundPackages);

    return RenderPlan(
        std::move(tileLayout.backgroundTiles),
        std::move(commands),
        std::move(tileLayout.occluderTiles));
}
}
