#pragma once

#include "MapRuntime.hpp"

#include <cstddef>
#include <set>
#include <vector>

namespace TerrainAlgorithms::Detail
{
using CellSet = std::set<std::pair<int, int>>;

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
void appendVisualTilesForCells(TerrainLevel& level, const CellSet& cells, OccluderGroup& group);
}
