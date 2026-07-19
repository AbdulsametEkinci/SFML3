#pragma once

#include "MapRuntime.hpp"

#include <cstddef>
#include <map>
#include <set>
#include <vector>

namespace TerrainAlgorithms::Detail
{
using CellSet = std::set<std::pair<int, int>>;

struct StackColumnBounds
{
    int bottomY = -1;
    int blockingWallY = -1;
};

using StackBoundsByColumn = std::map<int, StackColumnBounds>;

[[nodiscard]] std::size_t cellIndex(const CollisionMask& mask, int x, int y);
[[nodiscard]] std::size_t cellIndex(const TerrainLevel& level, int x, int y);
[[nodiscard]] std::vector<GridPos> toGridPositions(const CellSet& cells);

[[nodiscard]] std::vector<std::vector<GridPos>> collectWallComponents(const TerrainLevel& level);
[[nodiscard]] std::vector<std::vector<GridPos>> collectWallFaces(const TerrainLevel& level);
[[nodiscard]] std::vector<GridPos> collectRoofCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup);
[[nodiscard]] std::vector<GridPos> collectNonEmptyStackCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup,
    bool includeWallRow);
[[nodiscard]] std::vector<std::vector<GridPos>> collectNonEmptyComponents(const TerrainLevel& level);

[[nodiscard]] bool componentTouchesAnyCell(const std::vector<GridPos>& component, const CellSet& cells);
[[nodiscard]] StackBoundsByColumn buildStackBoundsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup);
[[nodiscard]] bool componentTouchesStackBounds(
    const std::vector<GridPos>& component,
    const StackBoundsByColumn& bounds);

void extendStackBounds(StackBoundsByColumn& bounds, const CellSet& cells);
void appendVisualTilesForCells(TerrainLevel& level, const CellSet& cells, OccluderGroup& group);
}
