#pragma once

#include "RenderScene.hpp"
#include "TerrainPackageHierarchy.hpp"

#include <optional>

namespace MapRender
{
class EntityPackageResolver
{
public:
    [[nodiscard]] std::optional<TerrainPackageNodeIndex> resolve(
        const RenderActor& actor,
        const TerrainPackageLayout& packageLayout,
        int gridSize) const;
};
}
