#include "TerrainSortLayoutTests.hpp"

#include "../src/Map/LdtkWorldLoader.hpp"
#include "../src/Rendering/TerrainSortLayout.hpp"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>

namespace
{
using CellKey = std::pair<int, int>;

bool expect(bool condition, const std::string& scenario)
{
    if (!condition)
    {
        std::cerr << "[TerrainSortTest] FAILED: " << scenario << "\n";
    }
    return condition;
}

void initializeLevel(TerrainLevel& level, int index, int width, int height, int gridSize)
{
    level.index = index;
    level.identifier = "Level_" + std::to_string(index);
    level.width = width;
    level.height = height;
    level.gridSize = gridSize;
    level.cells.assign(static_cast<std::size_t>(width * height), TerrainCell{});
}

void setCell(TerrainLevel& level, int x, int y, CellRole role)
{
    TerrainCell& cell = level.at(x, y);
    cell.rawValue = role == CellRole::Empty ? 0 : 1;
    cell.identifier = role == CellRole::Wall ? "wall" : "ground";
    cell.role = role;
}

MapRuntime makeSyntheticMap()
{
    MapRuntime map;
    map.width = 5;
    map.height = 6;
    map.gridSize = 64;
    map.levels.resize(3);

    initializeLevel(map.levels[0], 0, map.width, map.height, map.gridSize);
    initializeLevel(map.levels[1], 1, map.width, map.height, map.gridSize);
    initializeLevel(map.levels[2], 2, map.width, map.height, map.gridSize);

    for (int y = 0; y < map.height; ++y)
    {
        for (int x = 0; x < map.width; ++x)
        {
            setCell(map.levels[0], x, y, CellRole::Walkable);
        }
    }

    // Two disconnected wall faces share row 2 and must become one global band.
    setCell(map.levels[1], 1, 0, CellRole::Walkable);
    setCell(map.levels[1], 1, 1, CellRole::Walkable);
    setCell(map.levels[1], 1, 2, CellRole::Wall);
    setCell(map.levels[1], 3, 1, CellRole::Walkable);
    setCell(map.levels[1], 3, 2, CellRole::Wall);

    // A non-wall cell on a wall row belongs to the next wall band below.
    setCell(map.levels[1], 0, 2, CellRole::Walkable);
    setCell(map.levels[1], 2, 3, CellRole::Walkable);
    setCell(map.levels[1], 2, 4, CellRole::Wall);

    // This upper band stands on the first Level_1 band.
    setCell(map.levels[2], 1, 0, CellRole::Walkable);
    setCell(map.levels[2], 1, 1, CellRole::Wall);
    return map;
}

const Rendering::WallBand* findBand(
    const Rendering::TerrainSortLayout& layout,
    int sourceLevel,
    int wallRow)
{
    const auto found = std::find_if(
        layout.wallBands.begin(),
        layout.wallBands.end(),
        [sourceLevel, wallRow](const Rendering::WallBand& band)
        {
            return band.sourceLevel == sourceLevel && band.wallRow == wallRow;
        });
    return found != layout.wallBands.end() ? &*found : nullptr;
}

bool validateUniqueCellOwnership(
    const MapRuntime& map,
    const Rendering::TerrainSortLayout& layout)
{
    bool passed = true;
    std::map<int, std::map<CellKey, int>> ownershipCounts;

    for (const GridPos& cell : layout.baseCells)
    {
        ++ownershipCounts[layout.baseLevel][{cell.x, cell.y}];
    }
    for (const Rendering::WallBand& band : layout.wallBands)
    {
        for (const GridPos& cell : band.wallCells)
        {
            ++ownershipCounts[band.sourceLevel][{cell.x, cell.y}];
        }
        for (const GridPos& cell : band.intGridCells)
        {
            ++ownershipCounts[band.sourceLevel][{cell.x, cell.y}];
        }
    }

    for (const TerrainLevel& level : map.levels)
    {
        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                if (level.at(x, y).rawValue == 0)
                {
                    continue;
                }
                passed &= expect(
                    ownershipCounts[level.index][{x, y}] == 1,
                    "every non-empty IntGrid cell has exactly one terrain owner");
            }
        }
    }
    return passed;
}

bool runSyntheticLayoutTest()
{
    const MapRuntime map = makeSyntheticMap();
    const Rendering::TerrainSortLayout layout =
        Rendering::TerrainSortLayoutBuilder{}.build(map);

    bool passed = true;
    passed &= expect(layout.baseLevel == 0, "Level_0 is the base terrain batch");
    passed &= expect(layout.baseCells.size() == 30, "base terrain is one atomic batch");
    passed &= expect(layout.wallBands.size() == 3, "one band per unique wall offset");
    passed &= expect(layout.unsupportedCells.empty(), "all upper cells have wall support");
    passed &= expect(layout.unattachedBands.empty(), "all higher bands have a parent");

    const Rendering::WallBand* first = findBand(layout, 1, 2);
    const Rendering::WallBand* second = findBand(layout, 1, 4);
    const Rendering::WallBand* upper = findBand(layout, 2, 1);
    passed &= expect(first && second && upper, "expected bands exist");
    if (!first || !second || !upper)
    {
        return false;
    }

    passed &= expect(first->wallCells.size() == 2, "disconnected faces at one Y share a band");
    passed &= expect(first->intGridCells.size() == 3,
                     "band owns all non-wall IntGrids from rows above it");
    passed &= expect(second->intGridCells.size() == 2,
                     "next band owns IntGrids accumulated from the previous wall row onward");
    passed &= expect(
        std::find(second->intGridCells.begin(), second->intGridCells.end(), GridPos{0, 2}) !=
            second->intGridCells.end(),
        "non-wall cell on a wall row moves to the next lower wall band");
    passed &= expect(first->boundary.leftX == 0.0f, "wall offset starts at map left");
    passed &= expect(first->boundary.rightX == 320.0f, "wall offset reaches map right");
    passed &= expect(first->boundary.y == 192.0f, "wall offset uses wall bottom edge");
    passed &= expect(upper->parent && *upper->parent == first->id, "upper band attaches to support band");
    passed &= expect(first->children.size() == 1 && first->children.front() == upper->id,
                     "parent exposes its upper band");

    const Rendering::TerrainSortPlane* root = layout.findRootPlane();
    passed &= expect(root != nullptr, "root sorting plane exists");
    if (root)
    {
        passed &= expect(root->bands.size() == 2, "root plane contains Level_1 bands");
        passed &= expect(root->bands[0] == first->id && root->bands[1] == second->id,
                         "root bands are ordered by global Y offset");
        passed &= expect(root->depthSlots.size() == 3, "two boundaries create three depth slots");
        passed &= expect(root->depthSlots[0].topY == 0.0f &&
                             root->depthSlots[0].bottomY == 192.0f &&
                             root->depthSlots[0].bandsBefore == 0,
                         "slot behind every root wall is explicit");
        passed &= expect(root->depthSlots[1].topY == 192.0f &&
                             root->depthSlots[1].bottomY == 320.0f &&
                             root->depthSlots[1].bandsBefore == 1,
                         "slot between root walls is explicit");
        passed &= expect(root->depthSlots[2].topY == 320.0f &&
                             root->depthSlots[2].bottomY == 384.0f &&
                             root->depthSlots[2].bandsBefore == 2,
                         "slot in front of every root wall is explicit");
    }

    const Rendering::TerrainSortPlane* upperPlane = layout.findPlaneOwnedBy(first->id);
    passed &= expect(upperPlane && upperPlane->bands.size() == 1 &&
                         upperPlane->bands.front() == upper->id,
                     "Level_1 plane contains its Level_2 band");
    passed &= validateUniqueCellOwnership(map, layout);
    return passed;
}

bool runProjectMapTest()
{
    MapRuntime map;
    HeroSpawn heroSpawn;
    if (!LdtkWorldLoader{}.loadFromFile("Assets/map.ldtk", map, heroSpawn))
    {
        return expect(false, "map.ldtk loads for terrain sorting");
    }

    const Rendering::TerrainSortLayout layout =
        Rendering::TerrainSortLayoutBuilder{}.build(map);
    bool passed = true;
    passed &= expect(layout.findRootPlane() != nullptr, "map has a root sorting plane");
    passed &= expect(layout.unsupportedCells.empty(), "map has no unsupported upper terrain cells");
    passed &= expect(layout.unattachedBands.empty(), "map has no unattached higher wall bands");
    passed &= validateUniqueCellOwnership(map, layout);

    for (const Rendering::WallBand& band : layout.wallBands)
    {
        passed &= expect(band.boundary.leftX == 0.0f, "map wall line starts at map left");
        passed &= expect(
            band.boundary.rightX == static_cast<float>(map.width * map.gridSize),
            "map wall line reaches map right");
        if (band.sourceLevel > layout.baseLevel + 1)
        {
            passed &= expect(band.parent.has_value(), "higher band has a supporting parent");
        }
    }

    std::cout << "[TerrainSortTest] map baseCells=" << layout.baseCells.size()
              << " wallBands=" << layout.wallBands.size()
              << " planes=" << layout.planes.size()
              << " unsupported=" << layout.unsupportedCells.size()
              << " unattached=" << layout.unattachedBands.size() << "\n";
    return passed;
}
}

bool runTerrainSortLayoutTests()
{
    const bool passed = runSyntheticLayoutTest() && runProjectMapTest();
    std::cout << "[TerrainSortTest] " << (passed ? "All checks passed." : "Checks failed.") << "\n";
    return passed;
}
