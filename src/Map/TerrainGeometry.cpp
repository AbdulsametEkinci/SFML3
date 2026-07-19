#include "TerrainGeometry.hpp"

#include "TerrainAlgorithms.hpp"

#include <algorithm>
#include <queue>

namespace TerrainAlgorithms::Detail
{
std::size_t cellIndex(const CollisionMask& mask, int x, int y)
{
    return static_cast<std::size_t>(y * mask.width + x);
}

std::size_t cellIndex(const TerrainLevel& level, int x, int y)
{
    return static_cast<std::size_t>(y * level.width + x);
}

std::vector<GridPos> toGridPositions(const CellSet& cells)
{
    std::vector<GridPos> out;
    out.reserve(cells.size());
    for (const auto& cell : cells)
    {
        out.push_back({cell.first, cell.second});
    }
    return out;
}

std::vector<std::vector<GridPos>> collectWallComponents(const TerrainLevel& level)
{
    std::vector<std::vector<GridPos>> components;
    std::vector<bool> visited(static_cast<std::size_t>(level.width * level.height), false);

    const int directions[4][2] = {
        {1, 0},
        {-1, 0},
        {0, 1},
        {0, -1},
    };

    for (int y = 0; y < level.height; ++y)
    {
        for (int x = 0; x < level.width; ++x)
        {
            const std::size_t startIndex = cellIndex(level, x, y);
            if (visited[startIndex] || !TerrainAlgorithms::isWall(level.at(x, y)))
            {
                continue;
            }

            std::vector<GridPos> component;
            std::queue<GridPos> frontier;
            frontier.push({x, y});
            visited[startIndex] = true;

            while (!frontier.empty())
            {
                const GridPos current = frontier.front();
                frontier.pop();
                component.push_back(current);

                for (const auto& direction : directions)
                {
                    const int nx = current.x + direction[0];
                    const int ny = current.y + direction[1];
                    if (!level.inside(nx, ny))
                    {
                        continue;
                    }

                    const std::size_t nextIndex = cellIndex(level, nx, ny);
                    if (visited[nextIndex] || !TerrainAlgorithms::isWall(level.at(nx, ny)))
                    {
                        continue;
                    }

                    visited[nextIndex] = true;
                    frontier.push({nx, ny});
                }
            }

            components.push_back(std::move(component));
        }
    }

    return components;
}

std::vector<std::vector<GridPos>> collectWallFaces(const TerrainLevel& level)
{
    std::vector<std::vector<GridPos>> faces;

    for (int y = 0; y < level.height; ++y)
    {
        int x = 0;
        while (x < level.width)
        {
            if (!TerrainAlgorithms::isWall(level.at(x, y)))
            {
                ++x;
                continue;
            }

            std::vector<GridPos> face;
            while (x < level.width && TerrainAlgorithms::isWall(level.at(x, y)))
            {
                face.push_back({x, y});
                ++x;
            }
            faces.push_back(std::move(face));
        }
    }

    return faces;
}

std::vector<GridPos> collectRoofCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup)
{
    CellSet roofCells;

    for (const GridPos& wall : wallGroup)
    {
        for (int y = wall.y - 1; y >= 0; --y)
        {
            if (!level.inside(wall.x, y) || !TerrainAlgorithms::isWalkable(level.at(wall.x, y)))
            {
                break;
            }
            roofCells.insert({wall.x, y});
        }
    }

    return toGridPositions(roofCells);
}

std::vector<GridPos> collectNonEmptyStackCellsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup,
    bool includeWallRow)
{
    CellSet stackCells;
    CellSet wallCells;
    for (const GridPos& wall : wallGroup)
    {
        wallCells.insert({wall.x, wall.y});
    }

    for (const GridPos& wall : wallGroup)
    {
        const int startY = includeWallRow ? wall.y : wall.y - 1;
        for (int y = startY; y >= 0; --y)
        {
            if (!level.inside(wall.x, y))
            {
                break;
            }

            const TerrainCell& cell = level.at(wall.x, y);
            if (cell.rawValue <= 0)
            {
                break;
            }

            if (TerrainAlgorithms::isWall(cell) && wallCells.find({wall.x, y}) == wallCells.end())
            {
                break;
            }

            stackCells.insert({wall.x, y});
        }
    }

    return toGridPositions(stackCells);
}

std::vector<std::vector<GridPos>> collectNonEmptyComponents(const TerrainLevel& level)
{
    std::vector<std::vector<GridPos>> components;
    std::vector<bool> visited(static_cast<std::size_t>(level.width * level.height), false);

    const int directions[4][2] = {
        {1, 0},
        {-1, 0},
        {0, 1},
        {0, -1},
    };

    for (int y = 0; y < level.height; ++y)
    {
        for (int x = 0; x < level.width; ++x)
        {
            const std::size_t startIndex = cellIndex(level, x, y);
            if (visited[startIndex] || level.at(x, y).rawValue <= 0)
            {
                continue;
            }

            std::vector<GridPos> component;
            std::queue<GridPos> frontier;
            frontier.push({x, y});
            visited[startIndex] = true;

            while (!frontier.empty())
            {
                const GridPos current = frontier.front();
                frontier.pop();
                component.push_back(current);

                for (const auto& direction : directions)
                {
                    const int nx = current.x + direction[0];
                    const int ny = current.y + direction[1];
                    if (!level.inside(nx, ny))
                    {
                        continue;
                    }

                    const std::size_t nextIndex = cellIndex(level, nx, ny);
                    if (visited[nextIndex] || level.at(nx, ny).rawValue <= 0)
                    {
                        continue;
                    }

                    visited[nextIndex] = true;
                    frontier.push({nx, ny});
                }
            }

            components.push_back(std::move(component));
        }
    }

    return components;
}

bool componentTouchesAnyCell(const std::vector<GridPos>& component, const CellSet& cells)
{
    return std::any_of(
        component.begin(),
        component.end(),
        [&cells](const GridPos& cell)
        {
            return cells.find({cell.x, cell.y}) != cells.end();
        });
}

StackBoundsByColumn buildStackBoundsAboveWallGroup(
    const TerrainLevel& level,
    const std::vector<GridPos>& wallGroup)
{
    CellSet wallCells;
    for (const GridPos& wall : wallGroup)
    {
        wallCells.insert({wall.x, wall.y});
    }

    StackBoundsByColumn bounds;
    for (const GridPos& wall : wallGroup)
    {
        StackColumnBounds& column = bounds[wall.x];
        column.bottomY = std::max(column.bottomY, wall.y);

        for (int y = wall.y - 1; y >= 0; --y)
        {
            if (!level.inside(wall.x, y))
            {
                break;
            }

            if (TerrainAlgorithms::isWall(level.at(wall.x, y)) && wallCells.find({wall.x, y}) == wallCells.end())
            {
                column.blockingWallY = std::max(column.blockingWallY, y);
                break;
            }
        }
    }

    return bounds;
}

bool componentTouchesStackBounds(const std::vector<GridPos>& component, const StackBoundsByColumn& bounds)
{
    for (const GridPos& cell : component)
    {
        const auto column = bounds.find(cell.x);
        if (column == bounds.end())
        {
            continue;
        }

        if (cell.y > column->second.bottomY)
        {
            continue;
        }

        if (column->second.blockingWallY >= 0 && cell.y <= column->second.blockingWallY)
        {
            continue;
        }

        return true;
    }

    return false;
}

void extendStackBounds(StackBoundsByColumn& bounds, const CellSet& cells)
{
    for (const auto& cell : cells)
    {
        StackColumnBounds& column = bounds[cell.first];
        column.bottomY = std::max(column.bottomY, cell.second);
    }
}

void appendVisualTilesForCells(TerrainLevel& level, const CellSet& cells, OccluderGroup& group)
{
    for (VisualTile& tile : level.visualTiles)
    {
        if (cells.find({tile.cell.x, tile.cell.y}) != cells.end())
        {
            group.visualTiles.push_back(&tile);
        }
    }
}
}
