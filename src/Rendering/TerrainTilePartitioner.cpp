#include "TerrainTilePartitioner.hpp"

#include <map>
#include <tuple>

namespace
{
using CellKey = std::tuple<int, int, int>;
}

namespace Rendering
{
TerrainVisualPartition TerrainTilePartitioner::partition(
    const TerrainSortLayout& layout,
    const LdtkVisualScene& scene) const
{
    std::map<CellKey, WallBandId> wallOwners;
    std::map<CellKey, WallBandId> intGridOwners;
    for (const WallBand& band : layout.wallBands)
    {
        for (const GridPos& cell : band.wallCells)
        {
            wallOwners[{band.sourceLevel, cell.x, cell.y}] = band.id;
        }
        for (const GridPos& cell : band.intGridCells)
        {
            intGridOwners[{band.sourceLevel, cell.x, cell.y}] = band.id;
        }
    }

    TerrainVisualPartition result;
    for (const VisualTile& tile : scene.tiles)
    {
        if (tile.level == layout.baseLevel)
        {
            result.baseTiles.push_back(&tile);
            continue;
        }

        const CellKey key{tile.level, tile.cell.x, tile.cell.y};
        const auto wallOwner = wallOwners.find(key);
        if (wallOwner != wallOwners.end())
        {
            result.tilesByBand[wallOwner->second].wallTiles.push_back(&tile);
            continue;
        }

        const auto intGridOwner = intGridOwners.find(key);
        if (intGridOwner != intGridOwners.end())
        {
            result.tilesByBand[intGridOwner->second].intGridTiles.push_back(&tile);
        }
        else
        {
            result.unassignedTiles.push_back(&tile);
        }
    }
    return result;
}
}
