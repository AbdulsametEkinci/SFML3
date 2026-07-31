#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"

#include <cstddef>
#include <map>
#include <vector>

namespace MapRender
{
enum class DrawCommandKind
{
    Occluder,
    Tile,
    Entity
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::Occluder;
    const OccluderGroup* occluder = nullptr;
    const VisualTile* tile = nullptr;
    const BaseEntity* entity = nullptr;
};

using OccluderTilesByGroup = std::map<const OccluderGroup*, std::vector<const VisualTile*>>;
using TraversalTilesByRamp = std::map<RampId, std::vector<const VisualTile*>>;

class RenderPlan
{
public:
    RenderPlan() = default;
    RenderPlan(
        std::vector<const VisualTile*> backgroundTiles,
        std::vector<DrawCommand> commands,
        OccluderTilesByGroup occluderTiles);

    [[nodiscard]] const std::vector<const VisualTile*>& backgroundTiles() const;
    [[nodiscard]] const std::vector<DrawCommand>& commands() const;
    [[nodiscard]] const std::vector<const VisualTile*>& tilesFor(const OccluderGroup& group) const;

private:
    std::vector<const VisualTile*> m_backgroundTiles;
    std::vector<DrawCommand> m_commands;
    OccluderTilesByGroup m_occluderTiles;
};
}
