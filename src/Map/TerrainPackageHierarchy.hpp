#pragma once

#include "MapRuntime.hpp"
#include "RenderTilePartitioner.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace MapRender
{
using TerrainPackageNodeIndex = std::size_t;

struct TerrainPackageNode
{
    const OccluderGroup* package = nullptr;
    std::optional<TerrainPackageNodeIndex> parent;
    std::vector<TerrainPackageNodeIndex> children;
};

struct TerrainPackageLayout
{
    std::vector<TerrainPackageNode> nodes;
    std::map<int, std::vector<TerrainPackageNodeIndex>> rootsByTargetLevel;
};

class TerrainPackageHierarchy
{
public:
    [[nodiscard]] TerrainPackageLayout build(
        const MapRuntime& map,
        const RenderTileLayout& tileLayout) const;
};
}
