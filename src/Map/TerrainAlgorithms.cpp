#include "TerrainAlgorithms.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>
#include <set>

namespace
{
using CellSet = std::set<std::pair<int, int>>;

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

sf::FloatRect scaledEntityCollisionRect(const EntitySpawn& spawn)
{
    return {
        {
            spawn.position.x + spawn.collisionLocalRect.position.x * spawn.scale.x,
            spawn.position.y + spawn.collisionLocalRect.position.y * spawn.scale.y,
        },
        {
            spawn.collisionLocalRect.size.x * spawn.scale.x,
            spawn.collisionLocalRect.size.y * spawn.scale.y,
        },
    };
}

void blockCollisionRect(CollisionMask& mask, const sf::FloatRect& rect, int gridSize)
{
    if (gridSize <= 0 || rect.size.x <= 0.0f || rect.size.y <= 0.0f)
    {
        return;
    }

    const float right = rect.position.x + rect.size.x - 0.001f;
    const float bottom = rect.position.y + rect.size.y - 0.001f;
    const int leftCell = std::max(0, static_cast<int>(std::floor(rect.position.x / static_cast<float>(gridSize))));
    const int rightCell = std::min(mask.width - 1, static_cast<int>(std::floor(right / static_cast<float>(gridSize))));
    const int topCell = std::max(0, static_cast<int>(std::floor(rect.position.y / static_cast<float>(gridSize))));
    const int bottomCell = std::min(mask.height - 1, static_cast<int>(std::floor(bottom / static_cast<float>(gridSize))));

    if (leftCell > rightCell || topCell > bottomCell)
    {
        return;
    }

    for (int y = topCell; y <= bottomCell; ++y)
    {
        for (int x = leftCell; x <= rightCell; ++x)
        {
            mask.blocked[cellIndex(mask, x, y)] = true;
        }
    }
}
}

namespace TerrainAlgorithms
{
bool isWall(const TerrainCell& cell)
{
    return cell.role == CellRole::Wall;
}

bool isWalkable(const TerrainCell& cell)
{
    return cell.role == CellRole::Walkable;
}

const TerrainLevel* findLevel(const MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

TerrainLevel* findLevel(MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

const CollisionMask* findCollisionMask(const MapRuntime& map, int levelIndex)
{
    for (std::size_t i = 0; i < map.levels.size() && i < map.collisionMasks.size(); ++i)
    {
        if (map.levels[i].index == levelIndex)
        {
            return &map.collisionMasks[i];
        }
    }
    return nullptr;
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
            if (visited[startIndex] || !isWall(level.at(x, y)))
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
                    if (visited[nextIndex] || !isWall(level.at(nx, ny)))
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
            if (!isWall(level.at(x, y)))
            {
                ++x;
                continue;
            }

            std::vector<GridPos> face;
            while (x < level.width && isWall(level.at(x, y)))
            {
                face.push_back({x, y});
                ++x;
            }
            faces.push_back(std::move(face));
        }
    }

    return faces;
}

std::vector<GridPos> collectRoofCellsAboveWallGroup(const TerrainLevel& level, const std::vector<GridPos>& wallGroup)
{
    CellSet roofCells;

    for (const GridPos& wall : wallGroup)
    {
        for (int y = wall.y - 1; y >= 0; --y)
        {
            if (!level.inside(wall.x, y) || !isWalkable(level.at(wall.x, y)))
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

            if (isWall(cell) && wallCells.find({wall.x, y}) == wallCells.end())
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

void buildCollisionMasks(MapRuntime& map)
{
    map.collisionMasks.clear();
    map.collisionMasks.reserve(map.levels.size());

    for (const TerrainLevel& level : map.levels)
    {
        CollisionMask mask;
        mask.width = level.width;
        mask.height = level.height;
        mask.walkable.assign(static_cast<std::size_t>(level.width * level.height), false);
        mask.blocked.assign(static_cast<std::size_t>(level.width * level.height), false);

        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                const std::size_t idx = cellIndex(mask, x, y);
                const TerrainCell& cell = level.at(x, y);
                mask.walkable[idx] = isWalkable(cell);
                mask.blocked[idx] = isWall(cell);
            }
        }

        if (const TerrainLevel* upper = findLevel(map, level.index + 1))
        {
            const auto wallGroups = collectWallFaces(*upper);
            for (const auto& group : wallGroups)
            {
                for (const GridPos& wall : group)
                {
                    if (wall.x >= 0 && wall.y >= 0 && wall.x < mask.width && wall.y < mask.height)
                    {
                        mask.blocked[cellIndex(mask, wall.x, wall.y)] = true;
                    }
                }

                const std::vector<GridPos> roofCells = collectRoofCellsAboveWallGroup(*upper, group);
                if (roofCells.empty())
                {
                    continue;
                }

                const auto top = std::min_element(
                    roofCells.begin(),
                    roofCells.end(),
                    [](const GridPos& lhs, const GridPos& rhs) { return lhs.y < rhs.y; });
                const int topY = top->y;

                for (const GridPos& roof : roofCells)
                {
                    if (roof.y == topY)
                    {
                        continue;
                    }
                    if (roof.x >= 0 && roof.y >= 0 && roof.x < mask.width && roof.y < mask.height)
                    {
                        mask.blocked[cellIndex(mask, roof.x, roof.y)] = true;
                    }
                }
            }
        }

        for (const EntitySpawn& spawn : map.entitySpawns)
        {
            if (spawn.currentLevel == level.index)
            {
                blockCollisionRect(mask, scaledEntityCollisionRect(spawn), level.gridSize);
            }
        }

        const std::size_t blockedCount = std::count(mask.blocked.begin(), mask.blocked.end(), true);
        std::cout << "[LDtk] Collision Level_" << level.index << ": blocked=" << blockedCount << "\n";
        map.collisionMasks.push_back(std::move(mask));
    }
}

void buildOccluderGroups(MapRuntime& map)
{
    map.occluderGroups.clear();

    std::size_t groupOrder = 0;
    for (TerrainLevel& level : map.levels)
    {
        if (level.index <= 0)
        {
            continue;
        }

        const auto wallGroups = collectWallFaces(level);
        for (const auto& wallGroup : wallGroups)
        {
            if (wallGroup.empty())
            {
                continue;
            }

            CellSet visualCellSet;
            int maxWallY = wallGroup.front().y;
            for (const GridPos& wall : wallGroup)
            {
                visualCellSet.insert({wall.x, wall.y});
                maxWallY = std::max(maxWallY, wall.y);
            }

            const std::vector<GridPos> roofCells = collectRoofCellsAboveWallGroup(level, wallGroup);
            for (const GridPos& roof : roofCells)
            {
                visualCellSet.insert({roof.x, roof.y});
            }

            OccluderGroup group;
            group.targetLevel = level.index - 1;
            group.sourceLevel = level.index;
            group.wallCells = wallGroup;
            group.sortY = static_cast<float>((maxWallY + 1) * level.gridSize);
            group.stableOrder = groupOrder++;

            CellSet packageAnchorCells;
            for (const GridPos& cell : collectNonEmptyStackCellsAboveWallGroup(level, wallGroup, true))
            {
                packageAnchorCells.insert({cell.x, cell.y});
                visualCellSet.insert({cell.x, cell.y});
            }
            appendVisualTilesForCells(level, packageAnchorCells, group);

            for (TerrainLevel& sourceLevel : map.levels)
            {
                if (sourceLevel.index <= level.index)
                {
                    continue;
                }

                CellSet upperCells;
                for (const std::vector<GridPos>& component : collectNonEmptyComponents(sourceLevel))
                {
                    if (!componentTouchesAnyCell(component, packageAnchorCells))
                    {
                        continue;
                    }

                    for (const GridPos& cell : component)
                    {
                        upperCells.insert({cell.x, cell.y});
                    }
                }

                for (const auto& cell : upperCells)
                {
                    packageAnchorCells.insert(cell);
                    visualCellSet.insert(cell);
                }
                appendVisualTilesForCells(sourceLevel, upperCells, group);
            }

            group.visualCells = toGridPositions(visualCellSet);
            map.occluderGroups.push_back(std::move(group));
        }
    }

    std::cout << "[LDtk] Occluder groups=" << map.occluderGroups.size() << "\n";
}
}
