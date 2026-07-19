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
            appendGroupsForLevel(level, groups);
        }

        return groups;
    }

private:
    void appendGroupsForLevel(TerrainLevel& level, std::vector<OccluderGroup>& groups)
    {
        if (level.index <= 0)
        {
            return;
        }

        const auto wallGroups = collectWallFaces(level);
        for (const auto& wallGroup : wallGroups)
        {
            if (!wallGroup.empty())
            {
                groups.push_back(buildGroupForWallFace(level, wallGroup));
            }
        }
    }

    [[nodiscard]] OccluderGroup buildGroupForWallFace(
        TerrainLevel& level,
        const std::vector<GridPos>& wallGroup)
    {
        CellSet visualCellSet;
        const int maxWallY = addWallCellsToVisualSet(wallGroup, visualCellSet);
        addRoofCellsToVisualSet(level, wallGroup, visualCellSet);

        OccluderGroup group;
        group.targetLevel = level.index - 1;
        group.sourceLevel = level.index;
        group.wallCells = wallGroup;
        group.sortY = static_cast<float>((maxWallY + 1) * level.gridSize);
        group.stableOrder = m_nextStableOrder++;

        CellSet packageAnchorCells;
        StackBoundsByColumn stackBounds = buildStackBoundsAboveWallGroup(level, wallGroup);
        appendBaseStack(level, wallGroup, packageAnchorCells, visualCellSet, stackBounds, group);
        appendUpperLevelStacks(level.index, packageAnchorCells, visualCellSet, stackBounds, group);

        group.visualCells = toGridPositions(visualCellSet);
        return group;
    }

    [[nodiscard]] int addWallCellsToVisualSet(const std::vector<GridPos>& wallGroup, CellSet& visualCellSet) const
    {
        int maxWallY = wallGroup.front().y;
        for (const GridPos& wall : wallGroup)
        {
            visualCellSet.insert({wall.x, wall.y});
            maxWallY = std::max(maxWallY, wall.y);
        }

        return maxWallY;
    }

    void addRoofCellsToVisualSet(
        const TerrainLevel& level,
        const std::vector<GridPos>& wallGroup,
        CellSet& visualCellSet) const
    {
        const std::vector<GridPos> roofCells = collectRoofCellsAboveWallGroup(level, wallGroup);
        for (const GridPos& roof : roofCells)
        {
            visualCellSet.insert({roof.x, roof.y});
        }
    }

    void appendBaseStack(
        TerrainLevel& level,
        const std::vector<GridPos>& wallGroup,
        CellSet& packageAnchorCells,
        CellSet& visualCellSet,
        StackBoundsByColumn& stackBounds,
        OccluderGroup& group) const
    {
        for (const GridPos& cell : collectNonEmptyStackCellsAboveWallGroup(level, wallGroup, true))
        {
            packageAnchorCells.insert({cell.x, cell.y});
            visualCellSet.insert({cell.x, cell.y});
        }

        extendStackBounds(stackBounds, packageAnchorCells);
        appendVisualTilesForCells(level, packageAnchorCells, group);
    }

    void appendUpperLevelStacks(
        int baseLevelIndex,
        CellSet& packageAnchorCells,
        CellSet& visualCellSet,
        StackBoundsByColumn& stackBounds,
        OccluderGroup& group)
    {
        for (TerrainLevel& sourceLevel : m_map.levels)
        {
            if (sourceLevel.index <= baseLevelIndex)
            {
                continue;
            }

            CellSet upperCells = collectUpperStackCells(sourceLevel, packageAnchorCells, stackBounds);
            for (const auto& cell : upperCells)
            {
                packageAnchorCells.insert(cell);
                visualCellSet.insert(cell);
            }

            extendStackBounds(stackBounds, upperCells);
            appendVisualTilesForCells(sourceLevel, upperCells, group);
        }
    }

    [[nodiscard]] CellSet collectUpperStackCells(
        const TerrainLevel& sourceLevel,
        const CellSet& packageAnchorCells,
        const StackBoundsByColumn& stackBounds) const
    {
        CellSet upperCells;
        for (const std::vector<GridPos>& component : collectNonEmptyComponents(sourceLevel))
        {
            if (!componentTouchesAnyCell(component, packageAnchorCells)
                && !componentTouchesStackBounds(component, stackBounds))
            {
                continue;
            }

            for (const GridPos& cell : component)
            {
                upperCells.insert({cell.x, cell.y});
            }
        }

        return upperCells;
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
