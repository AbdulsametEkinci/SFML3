#pragma once

#include "NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <cstdint>
#include <vector>

namespace Navigation
{
// Static, footprint- and level-specific navigation cache. It bakes the
// terrain/bounds walkability and ramp/ground-barrier exclusion of every cell
// into bitmasks so A* answers cell/edge traversability with array lookups
// instead of running collision projection per node. Dynamic entities are NOT
// baked here; they remain in the per-search AgentObstacleMask so movement and
// generation keep resolving them in CollisionWorld/AgentObstacleMask.
//
// A surface is built once per (level, footprint) and reused across searches.
class NavigationSurface
{
public:
    void build(
        const LevelGrid& grid,
        const CollisionBodyView& agent,
        const CollisionWorld& collisionWorld);

    // True when the footprint may statically occupy this cell (terrain and
    // world bounds only; entities are layered externally).
    [[nodiscard]] bool cellWalkable(GridCell cell) const;

    // True when a straight same-level move between two cell centers is
    // statically valid. Both endpoints must be walkable, outside all ramp
    // corridors, and free of ground barriers. Ramp portals are traversed only
    // by NavigationSystem's high-level route stages.
    [[nodiscard]] bool edgeValid(
        GridCell from,
        GridCell to) const;

private:
    [[nodiscard]] std::size_t insideIndex(GridCell cell) const;

    int m_width = 0;
    int m_height = 0;
    std::vector<std::uint8_t> m_walkable;
    // Same index space as m_walkable; 1 when the cell is free of ground
    // barriers and level-changing ramp engagement (static transition ok).
    std::vector<std::uint8_t> m_transitionOk;
};
}
