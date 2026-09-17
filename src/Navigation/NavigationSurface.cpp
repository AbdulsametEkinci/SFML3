#include "NavigationSurface.hpp"

#include <algorithm>

namespace Navigation
{
void NavigationSurface::build(
    const LevelGrid& grid,
    const CollisionBodyView& agent,
    const CollisionWorld& collisionWorld)
{
    m_width = grid.width;
    m_height = grid.height;
    const std::size_t cells =
        static_cast<std::size_t>(grid.width * grid.height);
    m_walkable.assign(cells, 0);
    m_transitionOk.assign(cells, 0);

    CollisionBodyView probe = agent;
    probe.level = grid.level;
    probe.activeRampId.reset();
    probe.rampDirection.reset();
    for (int y = 0; y < grid.height; ++y)
    {
        for (int x = 0; x < grid.width; ++x)
        {
            const GridCell cell{x, y};
            if (!grid.isTerrainWalkable(cell))
            {
                continue;
            }

            const std::size_t index = grid.index(cell);
            probe.position = grid.cellCenter(cell);
            if (collisionWorld.allowsTerrainPosition(
                    probe,
                    probe.position,
                    grid.level))
            {
                m_walkable[index] = 1;
            }
            if (collisionWorld.allowsNavigationTransition(
                    probe,
                    probe.position,
                    grid.level))
            {
                m_transitionOk[index] = 1;
            }
        }
    }
}

std::size_t NavigationSurface::insideIndex(GridCell cell) const
{
    if (cell.x < 0 || cell.y < 0 ||
        cell.x >= m_width || cell.y >= m_height)
    {
        return m_walkable.size();
    }
    return static_cast<std::size_t>(cell.y * m_width + cell.x);
}

bool NavigationSurface::cellWalkable(GridCell cell) const
{
    const std::size_t index = insideIndex(cell);
    return index < m_walkable.size() && m_walkable[index] != 0;
}

bool NavigationSurface::edgeValid(
    GridCell from,
    GridCell to) const
{
    const std::size_t fromIndex = insideIndex(from);
    const std::size_t toIndex = insideIndex(to);
    if (fromIndex >= m_walkable.size() ||
        toIndex >= m_walkable.size())
    {
        return false;
    }
    return m_walkable[fromIndex] != 0 &&
           m_walkable[toIndex] != 0 &&
           m_transitionOk[fromIndex] != 0 &&
           m_transitionOk[toIndex] != 0;
}
}
