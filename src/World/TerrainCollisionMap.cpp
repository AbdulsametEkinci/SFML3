#include "TerrainCollisionMap.hpp"

#include <algorithm>
#include <utility>

TerrainCollisionMap::TerrainCollisionMap(
    std::vector<TerrainCollisionGrid> levels)
    : m_levels(std::move(levels))
{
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

const std::vector<TerrainCollisionGrid>& TerrainCollisionMap::levels() const
{
    return m_levels;
}
