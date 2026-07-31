#include "TerrainBuilders.hpp"

#include "TerrainGeometry.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>

namespace TerrainAlgorithms::Detail
{
class OccluderGroupBuilder
{
public:
    explicit OccluderGroupBuilder(MapRuntime& map)
        : m_map(map)
    {
    }

    [[nodiscard]] std::vector<OccluderGroup> build()
    {
        std::vector<OccluderGroup> groups;
        for (TerrainLevel& level : m_map.levels)
        {
            appendLevelPackages(level, groups);
        }
        return groups;
    }

private:
    void appendLevelPackages(TerrainLevel& level, std::vector<OccluderGroup>& groups)
    {
        if (level.index <= 0)
        {
            return;
        }

        for (const std::vector<GridPos>& wallFace : collectWallFaces(level))
        {
            if (!wallFace.empty())
            {
                groups.push_back(buildPackage(level, wallFace));
            }
        }
    }

    [[nodiscard]] OccluderGroup buildPackage(
        TerrainLevel& level,
        const std::vector<GridPos>& wallFace)
    {
        CellSet packageCells;
        for (const GridPos& cell : collectNonEmptyStackCellsAboveWallGroup(level, wallFace, true))
        {
            packageCells.insert({cell.x, cell.y});
        }

        const auto lowestWall = std::max_element(
            wallFace.begin(),
            wallFace.end(),
            [](const GridPos& lhs, const GridPos& rhs)
            {
                return lhs.y < rhs.y;
            });

        OccluderGroup package;
        package.targetLevel = level.index - 1;
        package.sourceLevel = level.index;
        package.wallCells = wallFace;
        package.visualCells = toGridPositions(packageCells);
        package.sortY = static_cast<float>((lowestWall->y + 1) * level.gridSize);
        package.stableOrder = m_nextStableOrder++;
        appendVisualTilesForCells(level, packageCells, package);
        return package;
    }

    MapRuntime& m_map;
    std::size_t m_nextStableOrder = 0;
};

std::vector<OccluderGroup> buildOccluderGroups(MapRuntime& map)
{
    OccluderGroupBuilder builder(map);
    std::vector<OccluderGroup> groups = builder.build();

    std::cout << "[LDtk] Occluder groups=" << groups.size() << "\n";
    return groups;
}
}
