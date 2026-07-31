#include "RenderPlan.hpp"

#include <utility>

namespace MapRender
{
RenderPlan::RenderPlan(
    std::vector<const VisualTile*> backgroundTiles,
    std::vector<DrawCommand> commands,
    OccluderTilesByGroup occluderTiles)
    : m_backgroundTiles(std::move(backgroundTiles)),
      m_commands(std::move(commands)),
      m_occluderTiles(std::move(occluderTiles))
{
}

const std::vector<const VisualTile*>& RenderPlan::backgroundTiles() const
{
    return m_backgroundTiles;
}

const std::vector<DrawCommand>& RenderPlan::commands() const
{
    return m_commands;
}

const std::vector<const VisualTile*>& RenderPlan::tilesFor(const OccluderGroup& group) const
{
    static const std::vector<const VisualTile*> emptyTiles;

    const auto found = m_occluderTiles.find(&group);
    return found != m_occluderTiles.end() ? found->second : emptyTiles;
}
}
