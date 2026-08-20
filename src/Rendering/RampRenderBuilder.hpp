#pragma once

#include "RenderQueue.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace Rendering
{
struct RampRenderDescription
{
    int baseLevel = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<EntityPartCommand> bodyParts;
    const TerrainTileVisual* upperWall = nullptr;
    std::optional<EntityPartCommand> upperWallPart;
};

class RampRenderBuilder
{
public:
    [[nodiscard]] std::optional<RampRenderDescription> build(
        const RenderScene& scene,
        const Presentation::RenderEntityState& actor,
        const EntityVisual& visual) const;
};
}
