#include "TerrainCollisionMap.hpp"

#include <algorithm>

namespace
{
std::size_t cellIndex(const TerrainCollisionGrid& grid, int x, int y)
{
    return static_cast<std::size_t>(y * grid.width + x);
}

const TerrainLevel* findTerrainLevel(const MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level)
        {
            return level.index == levelIndex;
        });
    return found != map.levels.end() ? &*found : nullptr;
}

void blockUpperTerrain(
    const TerrainLevel& upper,
    TerrainCollisionGrid& current)
{
    const int sharedWidth = std::min(current.width, upper.width);
    const int sharedHeight = std::min(current.height, upper.height);

    for (int x = 0; x < sharedWidth; ++x)
    {
        for (int wallY = 0; wallY < sharedHeight; ++wallY)
        {
            if (upper.at(x, wallY).role != CellRole::Wall)
            {
                continue;
            }

            current.walkable[cellIndex(current, x, wallY)] = false;

            std::vector<int> roofRows;
            for (int roofY = wallY - 1; roofY >= 0; --roofY)
            {
                if (upper.at(x, roofY).role != CellRole::Walkable)
                {
                    break;
                }
                roofRows.push_back(roofY);
            }

            // The furthest/top cell remains available. It is the boundary
            // cell on the far side of the raised terrain; every cell between
            // it and the wall belongs to the upper-level footprint.
            for (std::size_t index = 0;
                 index + 1 < roofRows.size();
                 ++index)
            {
                current.walkable[
                    cellIndex(current, x, roofRows[index])] = false;
            }
        }
    }
}
}

bool TerrainCollisionGrid::inside(int x, int y) const
{
    return x >= 0 && y >= 0 && x < width && y < height;
}

bool TerrainCollisionGrid::isWalkable(int x, int y) const
{
    if (!inside(x, y))
    {
        return false;
    }
    const std::size_t index = static_cast<std::size_t>(y * width + x);
    return index < walkable.size() && walkable[index];
}

void TerrainCollisionMap::build(const MapRuntime& map)
{
    m_levels.clear();
    m_levels.reserve(map.levels.size());

    for (const TerrainLevel& level : map.levels)
    {
        TerrainCollisionGrid grid;
        grid.level = level.index;
        grid.width = level.width;
        grid.height = level.height;
        grid.gridSize = level.gridSize;
        grid.walkable.resize(
            static_cast<std::size_t>(grid.width * grid.height),
            false);

        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                grid.walkable[cellIndex(grid, x, y)] =
                    level.at(x, y).role == CellRole::Walkable;
            }
        }

        if (const TerrainLevel* upper =
                findTerrainLevel(map, level.index + 1))
        {
            blockUpperTerrain(*upper, grid);
        }

        m_levels.push_back(std::move(grid));
    }
}

const TerrainCollisionGrid* TerrainCollisionMap::findLevel(int level) const
{
    const auto found = std::find_if(
        m_levels.begin(),
        m_levels.end(),
        [level](const TerrainCollisionGrid& grid)
        {
            return grid.level == level;
        });
    return found != m_levels.end() ? &*found : nullptr;
}
