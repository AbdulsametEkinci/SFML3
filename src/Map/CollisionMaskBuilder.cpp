#include "TerrainBuilders.hpp"

#include "TerrainAlgorithms.hpp"
#include "TerrainGeometry.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>

namespace TerrainAlgorithms::Detail
{
class CollisionMaskBuilder
{
public:
    explicit CollisionMaskBuilder(const MapRuntime& map)
        : m_map(map)
    {
    }

    [[nodiscard]] std::vector<CollisionMask> build() const
    {
        std::vector<CollisionMask> masks;
        masks.reserve(m_map.levels.size());

        for (const TerrainLevel& level : m_map.levels)
        {
            CollisionMask mask = buildLevelMask(level);
            const std::size_t blockedCount = std::count(mask.blocked.begin(), mask.blocked.end(), true);
            std::cout << "[LDtk] Collision Level_" << level.index << ": blocked=" << blockedCount << "\n";
            masks.push_back(std::move(mask));
        }

        return masks;
    }

private:
    [[nodiscard]] CollisionMask buildLevelMask(const TerrainLevel& level) const
    {
        CollisionMask mask;
        mask.width = level.width;
        mask.height = level.height;
        mask.walkable.assign(static_cast<std::size_t>(level.width * level.height), false);
        mask.blocked.assign(static_cast<std::size_t>(level.width * level.height), false);

        fillBaseTerrain(level, mask);
        blockUpperLevelTerrain(level, mask);
        return mask;
    }

    void fillBaseTerrain(const TerrainLevel& level, CollisionMask& mask) const
    {
        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                const std::size_t idx = cellIndex(mask, x, y);
                const TerrainCell& cell = level.at(x, y);
                mask.walkable[idx] = TerrainAlgorithms::isWalkable(cell);
                mask.blocked[idx] = TerrainAlgorithms::isWall(cell);
            }
        }
    }

    void blockUpperLevelTerrain(const TerrainLevel& level, CollisionMask& mask) const
    {
        const TerrainLevel* upper = TerrainAlgorithms::findLevel(m_map, level.index + 1);
        if (!upper)
        {
            return;
        }

        const auto wallGroups = collectWallFaces(*upper);
        for (const auto& group : wallGroups)
        {
            blockWallFace(group, mask);
            blockRoofCellsBehindWall(*upper, group, mask);
        }
    }

    void blockWallFace(const std::vector<GridPos>& wallGroup, CollisionMask& mask) const
    {
        for (const GridPos& wall : wallGroup)
        {
            if (wall.x >= 0 && wall.y >= 0 && wall.x < mask.width && wall.y < mask.height)
            {
                mask.blocked[cellIndex(mask, wall.x, wall.y)] = true;
            }
        }
    }

    void blockRoofCellsBehindWall(
        const TerrainLevel& upper,
        const std::vector<GridPos>& wallGroup,
        CollisionMask& mask) const
    {
        const std::vector<GridPos> roofCells = collectRoofCellsAboveWallGroup(upper, wallGroup);
        if (roofCells.empty())
        {
            return;
        }

        std::vector<int> topYByColumn(static_cast<std::size_t>(mask.width), -1);
        for (const GridPos& roof : roofCells)
        {
            if (roof.x < 0 || roof.x >= mask.width)
            {
                continue;
            }

            int& topY = topYByColumn[static_cast<std::size_t>(roof.x)];
            if (topY < 0 || roof.y < topY)
            {
                topY = roof.y;
            }
        }

        for (const GridPos& roof : roofCells)
        {
            if (roof.x >= 0 && roof.y >= 0 && roof.x < mask.width && roof.y < mask.height)
            {
                if (roof.y == topYByColumn[static_cast<std::size_t>(roof.x)])
                {
                    continue;
                }

                mask.blocked[cellIndex(mask, roof.x, roof.y)] = true;
            }
        }
    }

    const MapRuntime& m_map;
};

std::vector<CollisionMask> buildCollisionMasks(const MapRuntime& map)
{
    CollisionMaskBuilder builder(map);
    return builder.build();
}
}
