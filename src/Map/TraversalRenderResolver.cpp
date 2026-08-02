#include "TraversalRenderResolver.hpp"

#include "TerrainAlgorithms.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <string_view>
#include <vector>

namespace
{
constexpr std::string_view hillGroundIdentifier = "hillGround";

const RampSurface* findRamp(const MapRuntime& map, RampId rampId)
{
    const auto ramp = std::find_if(
        map.rampSurfaces.begin(),
        map.rampSurfaces.end(),
        [rampId](const RampSurface& candidate) { return candidate.id == rampId; });
    return ramp != map.rampSurfaces.end() ? &*ramp : nullptr;
}

std::vector<GridPos> lowerBandCells(const RampSurface& ramp, int gridSize)
{
    std::vector<GridPos> cells;
    if (gridSize <= 0 ||
        ramp.broadPhaseBounds.size.x <= 0.0f ||
        ramp.broadPhaseBounds.size.y <= 0.0f)
    {
        return cells;
    }

    const float bandHeight = std::min(
        static_cast<float>(gridSize),
        ramp.broadPhaseBounds.size.y);
    const float left = ramp.broadPhaseBounds.position.x;
    const float top = ramp.broadPhaseBounds.position.y +
                      ramp.broadPhaseBounds.size.y - bandHeight;
    const float right = left + ramp.broadPhaseBounds.size.x - 0.001f;
    const float bottom = top + bandHeight - 0.001f;
    const int leftCell = static_cast<int>(std::floor(left / static_cast<float>(gridSize)));
    const int rightCell = static_cast<int>(std::floor(right / static_cast<float>(gridSize)));
    const int topCell = static_cast<int>(std::floor(top / static_cast<float>(gridSize)));
    const int bottomCell = static_cast<int>(std::floor(bottom / static_cast<float>(gridSize)));

    cells.reserve(static_cast<std::size_t>(
        (rightCell - leftCell + 1) * (bottomCell - topCell + 1)));
    for (int y = topCell; y <= bottomCell; ++y)
    {
        for (int x = leftCell; x <= rightCell; ++x)
        {
            cells.push_back({x, y});
        }
    }
    return cells;
}

std::set<RampId> activeRampIds(const std::vector<MapRender::RenderActor>& actors)
{
    std::set<const BaseEntity*> sceneEntities;
    for (const MapRender::RenderActor& actor : actors)
    {
        if (actor.entity)
        {
            sceneEntities.insert(actor.entity);
        }
    }

    std::set<RampId> rampIds;
    for (const MapRender::RenderActor& actor : actors)
    {
        if (actor.entity && actor.renderAfter && actor.renderAfter != actor.entity &&
            actor.traversalRampId &&
            sceneEntities.find(actor.renderAfter) != sceneEntities.end())
        {
            rampIds.insert(*actor.traversalRampId);
        }
    }
    return rampIds;
}
}

namespace MapRender
{
TraversalForegroundPackages TraversalRenderResolver::resolveForegroundPackages(
    const MapRuntime& map,
    const TerrainPackageLayout& packageLayout,
    const std::vector<RenderActor>& actors) const
{
    TraversalForegroundPackages packages;
    for (const RampId rampId : activeRampIds(actors))
    {
        const RampSurface* ramp = findRamp(map, rampId);
        if (!ramp)
        {
            continue;
        }

        const TerrainLevel* upperLevel = TerrainAlgorithms::findLevel(map, ramp->upperLevel);
        if (!upperLevel)
        {
            continue;
        }

        for (const GridPos& cell : lowerBandCells(*ramp, map.gridSize))
        {
            if (!upperLevel->inside(cell.x, cell.y) ||
                upperLevel->at(cell.x, cell.y).identifier != hillGroundIdentifier)
            {
                continue;
            }

            const std::optional<TerrainPackageNodeIndex> owner =
                packageLayout.packageAt(ramp->upperLevel, cell);
            if (owner)
            {
                packages.emplace(rampId, *owner);
                break;
            }
        }
    }
    return packages;
}
}
