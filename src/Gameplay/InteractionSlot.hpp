#pragma once

#include "../Entity/FacingComponent.hpp"
#include "../World/WorldGeometry.hpp"

#include <vector>

namespace Gameplay
{
// One authored interaction-compatible standing cell. Pathfinding chooses the
// cell; gameplay uses requiredFacing before validating the exact contact masks.
struct InteractionSlot
{
    GridCell cell;
    HorizontalFacing requiredFacing = HorizontalFacing::Right;
};

// The set of cells a pawn may stand on while interacting with the slots.
[[nodiscard]] inline std::vector<GridCell> goalCells(
    const std::vector<InteractionSlot>& slots)
{
    std::vector<GridCell> result;
    result.reserve(slots.size());
    for (const InteractionSlot& slot : slots)
    {
        result.push_back(slot.cell);
    }
    return result;
}
}
