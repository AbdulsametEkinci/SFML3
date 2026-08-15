#include "RenderPartPlaneResolver.hpp"

#include <algorithm>
#include <cmath>

namespace
{
void appendUnresolved(
    std::vector<Rendering::RenderActor>& actors,
    const Rendering::RenderActor& candidate)
{
    const auto found = std::find_if(
        actors.begin(),
        actors.end(),
        [&candidate](const Rendering::RenderActor& current)
        {
            return current.entity == candidate.entity &&
                   current.visual == candidate.visual;
        });
    if (found == actors.end())
    {
        actors.push_back(candidate);
    }
}
}

namespace Rendering
{
RenderPartPlacementResult RenderPartPlaneResolver::resolve(
    const TerrainSortLayout& layout,
    const EntityRenderPartSet& parts,
    int gridSize) const
{
    RenderPartPlacementResult result;
    result.placements.reserve(parts.parts.size());
    result.unresolvedActors = parts.unresolvedActors;

    for (const EntityRenderPart& part : parts.parts)
    {
        if (!part.actor.entity || !part.actor.visual)
        {
            appendUnresolved(result.unresolvedActors, part.actor);
            continue;
        }

        if (part.actor.entity->getCurrentLevel() == layout.baseLevel)
        {
            result.placements.push_back({part, std::nullopt});
            continue;
        }

        const std::optional<WallBandId> owner =
            resolveUpperLevelOwner(layout, part, gridSize);
        if (owner && layout.findPlaneOwnedBy(*owner))
        {
            result.placements.push_back({part, owner});
            continue;
        }

        // Keep invalid authoring/runtime state visible while reporting the
        // logical actor only once, even when both parts are unresolved.
        result.placements.push_back({part, std::nullopt});
        appendUnresolved(result.unresolvedActors, part.actor);
    }
    return result;
}

std::optional<WallBandId> RenderPartPlaneResolver::resolveUpperLevelOwner(
    const TerrainSortLayout& layout,
    const EntityRenderPart& part,
    int gridSize) const
{
    if (!part.actor.entity || gridSize <= 0)
    {
        return std::nullopt;
    }

    const GridPos offsetCell{
        static_cast<int>(std::floor(
            part.sortPoint.x / static_cast<float>(gridSize))),
        static_cast<int>(std::floor(
            part.sortPoint.y / static_cast<float>(gridSize))),
    };

    for (const WallBand& band : layout.wallBands)
    {
        if (band.sourceLevel != part.actor.entity->getCurrentLevel())
        {
            continue;
        }

        const bool onWall =
            std::find(band.wallCells.begin(), band.wallCells.end(), offsetCell) !=
            band.wallCells.end();
        const bool onIntGrid =
            std::find(band.intGridCells.begin(), band.intGridCells.end(), offsetCell) !=
            band.intGridCells.end();
        if (onWall || onIntGrid)
        {
            return band.id;
        }
    }
    return std::nullopt;
}
}
