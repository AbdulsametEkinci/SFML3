#include "TerrainSortLayout.hpp"

#include "../Map/TerrainAlgorithms.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace
{
using CellKey = std::pair<int, int>;

std::vector<GridPos> nonEmptyCells(const TerrainLevel& level)
{
    std::vector<GridPos> cells;
    for (int y = 0; y < level.height; ++y)
    {
        for (int x = 0; x < level.width; ++x)
        {
            if (level.at(x, y).rawValue != 0)
            {
                cells.push_back({x, y});
            }
        }
    }
    return cells;
}

struct TerrainRow
{
    std::vector<GridPos> walls;
    std::vector<GridPos> intGrids;
};

TerrainRow readTerrainRow(const TerrainLevel& level, int y)
{
    TerrainRow row;
    for (int x = 0; x < level.width; ++x)
    {
        const TerrainCell& cell = level.at(x, y);
        if (cell.rawValue == 0)
        {
            continue;
        }

        if (TerrainAlgorithms::isWall(cell))
        {
            row.walls.push_back({x, y});
        }
        else
        {
            row.intGrids.push_back({x, y});
        }
    }
    return row;
}

bool bandDrawsBefore(
    const Rendering::WallBand& lhs,
    const Rendering::WallBand& rhs)
{
    if (lhs.boundary.y != rhs.boundary.y)
    {
        return lhs.boundary.y < rhs.boundary.y;
    }
    return lhs.id < rhs.id;
}

void sortBandIds(
    std::vector<Rendering::WallBandId>& ids,
    const std::vector<Rendering::WallBand>& bands)
{
    std::stable_sort(
        ids.begin(),
        ids.end(),
        [&bands](Rendering::WallBandId lhs, Rendering::WallBandId rhs)
        {
            return bandDrawsBefore(bands[lhs], bands[rhs]);
        });
}

void buildDepthSlots(
    Rendering::TerrainSortPlane& plane,
    const std::vector<Rendering::WallBand>& bands,
    float mapBottomY)
{
    plane.depthSlots.clear();
    plane.depthSlots.reserve(plane.bands.size() + 1);

    float topY = 0.0f;
    for (std::size_t index = 0; index < plane.bands.size(); ++index)
    {
        const float boundaryY = bands[plane.bands[index]].boundary.y;
        plane.depthSlots.push_back({topY, boundaryY, index});
        topY = boundaryY;
    }
    plane.depthSlots.push_back({topY, mapBottomY, plane.bands.size()});
}
}

namespace Rendering
{
const WallBand* TerrainSortLayout::findBand(WallBandId id) const
{
    return id < wallBands.size() ? &wallBands[id] : nullptr;
}

const TerrainSortPlane* TerrainSortLayout::findRootPlane() const
{
    const auto found = std::find_if(
        planes.begin(),
        planes.end(),
        [this](const TerrainSortPlane& plane)
        {
            return plane.level == baseLevel && !plane.owner;
        });
    return found != planes.end() ? &*found : nullptr;
}

const TerrainSortPlane* TerrainSortLayout::findPlaneOwnedBy(WallBandId owner) const
{
    const auto found = std::find_if(
        planes.begin(),
        planes.end(),
        [owner](const TerrainSortPlane& plane)
        {
            return plane.owner && *plane.owner == owner;
        });
    return found != planes.end() ? &*found : nullptr;
}

TerrainSortLayout TerrainSortLayoutBuilder::build(const MapRuntime& map) const
{
    TerrainSortLayout layout;
    if (map.levels.empty())
    {
        return layout;
    }

    const auto base = std::min_element(
        map.levels.begin(),
        map.levels.end(),
        [](const TerrainLevel& lhs, const TerrainLevel& rhs)
        {
            return lhs.index < rhs.index;
        });
    layout.baseLevel = base->index;
    layout.baseCells = nonEmptyCells(*base);

    const float mapRightX = static_cast<float>(map.width * map.gridSize);
    const float mapBottomY = static_cast<float>(map.height * map.gridSize);
    std::map<int, std::map<CellKey, WallBandId>> cellOwnersByLevel;

    for (const TerrainLevel& level : map.levels)
    {
        if (level.index == layout.baseLevel)
        {
            continue;
        }

        std::vector<GridPos> pendingIntGrids;
        for (int y = 0; y < level.height; ++y)
        {
            TerrainRow row = readTerrainRow(level, y);
            if (!row.walls.empty())
            {
                WallBand band;
                band.id = layout.wallBands.size();
                band.sourceLevel = level.index;
                band.targetLevel = level.index - 1;
                band.wallRow = y;
                band.boundary = {
                    0.0f,
                    mapRightX,
                    static_cast<float>((y + 1) * level.gridSize),
                };
                band.wallCells = std::move(row.walls);
                band.intGridCells = std::move(pendingIntGrids);
                pendingIntGrids.clear();

                for (const GridPos& cell : band.wallCells)
                {
                    cellOwnersByLevel[level.index].emplace(
                        CellKey{cell.x, cell.y},
                        band.id);
                }
                for (const GridPos& cell : band.intGridCells)
                {
                    cellOwnersByLevel[level.index].emplace(
                        CellKey{cell.x, cell.y},
                        band.id);
                }
                layout.wallBands.push_back(std::move(band));
            }

            // The non-wall cells on a wall row sit below that row's group in
            // the flat scan. They therefore wait for the next wall row.
            pendingIntGrids.insert(
                pendingIntGrids.end(),
                row.intGrids.begin(),
                row.intGrids.end());
        }

        for (const GridPos& cell : pendingIntGrids)
        {
            layout.unsupportedCells.push_back({level.index, cell});
        }
    }

    for (WallBand& child : layout.wallBands)
    {
        std::map<WallBandId, std::size_t> overlapByParent;
        const auto ownerLevel = cellOwnersByLevel.find(child.targetLevel);
        if (ownerLevel != cellOwnersByLevel.end())
        {
            for (const GridPos& wallCell : child.wallCells)
            {
                const auto owner = ownerLevel->second.find({wallCell.x, wallCell.y});
                if (owner != ownerLevel->second.end())
                {
                    ++overlapByParent[owner->second];
                }
            }
        }

        std::size_t bestOverlap = 0;
        for (const auto& [candidate, overlap] : overlapByParent)
        {
            if (overlap > bestOverlap)
            {
                child.parent = candidate;
                bestOverlap = overlap;
            }
        }
    }

    for (WallBand& child : layout.wallBands)
    {
        if (child.parent)
        {
            layout.wallBands[*child.parent].children.push_back(child.id);
        }
        else if (child.targetLevel != layout.baseLevel)
        {
            layout.unattachedBands.push_back(child.id);
        }
    }
    for (WallBand& band : layout.wallBands)
    {
        sortBandIds(band.children, layout.wallBands);
    }

    TerrainSortPlane rootPlane;
    rootPlane.level = layout.baseLevel;
    for (const WallBand& band : layout.wallBands)
    {
        if (!band.parent && band.targetLevel == layout.baseLevel)
        {
            rootPlane.bands.push_back(band.id);
        }
    }
    sortBandIds(rootPlane.bands, layout.wallBands);
    buildDepthSlots(rootPlane, layout.wallBands, mapBottomY);
    layout.planes.push_back(std::move(rootPlane));

    for (const WallBand& owner : layout.wallBands)
    {
        TerrainSortPlane plane;
        plane.level = owner.sourceLevel;
        plane.owner = owner.id;
        plane.bands = owner.children;
        buildDepthSlots(plane, layout.wallBands, mapBottomY);
        layout.planes.push_back(std::move(plane));
    }

    return layout;
}
}
