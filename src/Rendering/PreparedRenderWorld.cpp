#include "PreparedRenderWorld.hpp"

#include "TerrainTilePartitioner.hpp"

namespace Rendering
{
PreparedRenderWorld PreparedRenderWorldBuilder::build(
    const MapRuntime& map,
    const LdtkVisualScene& scene) const
{
    PreparedRenderWorld world;
    world.terrain = TerrainSortLayoutBuilder{}.build(map);
    world.visuals = TerrainTilePartitioner{}.partition(world.terrain, scene);
    return world;
}
}
