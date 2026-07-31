#include "RenderPlannerTests.hpp"

#include "../src/Map/RenderPlanner.hpp"
#include "../src/Map/RenderTilePartitioner.hpp"
#include "../src/Map/TerrainAlgorithms.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct GroupSpec
{
    int sourceLevel = 1;
    float sortY = 0.0f;
};

class TestEntity final : public BaseEntity
{
public:
    TestEntity(
        int level,
        float sortY,
        float sortX = 0.5f,
        sf::Vector2f visualSize = {1.0f, 1.0f})
        : m_sortX(sortX),
          m_sortY(sortY),
          m_visualSize(visualSize)
    {
        setCurrentLevel(level);
    }

    void update(float) override
    {
    }

    void draw(sf::RenderTarget&) const override
    {
    }

    [[nodiscard]] sf::FloatRect getWorldVisualRect() const override
    {
        return {
            {
                m_sortX - m_visualSize.x * 0.5f,
                m_sortY - m_visualSize.y * 0.5f,
            },
            m_visualSize,
        };
    }

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override
    {
        return {{m_sortX - 0.5f, m_sortY - 0.5f}, {1.0f, 1.0f}};
    }

    [[nodiscard]] CollisionShape getCollisionShape() const override
    {
        return CollisionShape::Rectangle;
    }

    [[nodiscard]] float getSortY() const override
    {
        return m_sortY;
    }

    [[nodiscard]] int getCurrentLevel() const override
    {
        return getCollisionLevel();
    }

    void setCurrentLevel(int level) override
    {
        setCollisionLevel(level);
        setRenderLevel(level);
    }

    [[nodiscard]] bool blocksMovement() const override
    {
        return true;
    }

private:
    float m_sortX = 0.5f;
    float m_sortY = 0.0f;
    sf::Vector2f m_visualSize{1.0f, 1.0f};
};

MapRender::RenderActor renderActorFor(
    const TestEntity& entity,
    const BaseEntity* renderAfter = nullptr,
    std::optional<RampId> traversalRampId = std::nullopt)
{
    const sf::FloatRect collision = entity.getWorldCollisionRect();
    return {
        &entity,
        entity.getRenderLevel(),
        {
            collision.position.x + collision.size.x * 0.5f,
            entity.getSortY(),
        },
        renderAfter,
        entity.getWorldVisualRect(),
        traversalRampId,
    };
}

class SyntheticMap
{
public:
    explicit SyntheticMap(const std::vector<GroupSpec>& specs)
    {
        int highestLevel = 0;
        for (const GroupSpec& spec : specs)
        {
            highestLevel = std::max(highestLevel, spec.sourceLevel);
        }

        map.width = static_cast<int>(specs.size()) + 1;
        map.height = 1;
        map.gridSize = 64;
        map.levels.resize(static_cast<std::size_t>(highestLevel + 1));

        std::vector<std::size_t> tileCounts(map.levels.size(), 0);
        for (const GroupSpec& spec : specs)
        {
            ++tileCounts[static_cast<std::size_t>(spec.sourceLevel)];
        }

        for (std::size_t levelIndex = 0; levelIndex < map.levels.size(); ++levelIndex)
        {
            TerrainLevel& level = map.levels[levelIndex];
            level.index = static_cast<int>(levelIndex);
            level.width = map.width;
            level.height = map.height;
            level.gridSize = map.gridSize;
            level.visualTiles.reserve(tileCounts[levelIndex] + specs.size());
        }

        std::vector<std::size_t> tileIndices;
        tileIndices.reserve(specs.size());
        for (std::size_t index = 0; index < specs.size(); ++index)
        {
            const GroupSpec& spec = specs[index];
            TerrainLevel& level = map.levels[static_cast<std::size_t>(spec.sourceLevel)];
            tileIndices.push_back(level.visualTiles.size());

            VisualTile tile;
            tile.levelIndex = spec.sourceLevel;
            tile.position = {static_cast<float>(index * map.gridSize), 0.0f};
            tile.textureRect = {{0, 0}, {map.gridSize, map.gridSize}};
            tile.cell = {static_cast<int>(index), 0};
            tile.stableOrder = index;
            level.visualTiles.push_back(tile);
        }

        map.occluderGroups.reserve(specs.size());
        for (std::size_t index = 0; index < specs.size(); ++index)
        {
            const GroupSpec& spec = specs[index];
            TerrainLevel& level = map.levels[static_cast<std::size_t>(spec.sourceLevel)];

            OccluderGroup group;
            group.sourceLevel = spec.sourceLevel;
            group.targetLevel = spec.sourceLevel - 1;
            group.sortY = spec.sortY;
            group.stableOrder = index;
            group.visualTiles.push_back(&level.visualTiles[tileIndices[index]]);
            group.wallCells.push_back(level.visualTiles[tileIndices[index]].cell);
            group.visualCells.push_back(level.visualTiles[tileIndices[index]].cell);
            map.occluderGroups.push_back(std::move(group));
        }
    }

    MapRuntime map;
};

void initializeLevel(TerrainLevel& level, int index, int width, int height, int gridSize)
{
    level.index = index;
    level.width = width;
    level.height = height;
    level.gridSize = gridSize;
    level.cells.assign(static_cast<std::size_t>(width * height), TerrainCell{});
}

void setCell(TerrainLevel& level, int x, int y, CellRole role, std::size_t stableOrder)
{
    TerrainCell& cell = level.at(x, y);
    cell.rawValue = role == CellRole::Empty ? 0 : 1;
    cell.role = role;

    if (role == CellRole::Empty)
    {
        return;
    }

    VisualTile tile;
    tile.levelIndex = level.index;
    tile.position = {
        static_cast<float>(x * level.gridSize),
        static_cast<float>(y * level.gridSize),
    };
    tile.textureRect = {{0, 0}, {level.gridSize, level.gridSize}};
    tile.cell = {x, y};
    tile.stableOrder = stableOrder;
    level.visualTiles.push_back(tile);
}

bool containsCell(const std::vector<GridPos>& cells, int x, int y)
{
    return std::find(cells.begin(), cells.end(), GridPos{x, y}) != cells.end();
}

const OccluderGroup* findPackage(const MapRuntime& map, int sourceLevel, int wallX, int wallY)
{
    for (const OccluderGroup& package : map.occluderGroups)
    {
        if (package.sourceLevel == sourceLevel && containsCell(package.wallCells, wallX, wallY))
        {
            return &package;
        }
    }
    return nullptr;
}

std::size_t commandIndex(const MapRender::RenderPlan& plan, const BaseEntity* entity)
{
    const std::vector<MapRender::DrawCommand>& commands = plan.commands();
    for (std::size_t index = 0; index < commands.size(); ++index)
    {
        if (commands[index].kind == MapRender::DrawCommandKind::Entity && commands[index].entity == entity)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}

std::size_t commandIndex(const MapRender::RenderPlan& plan, const OccluderGroup* group)
{
    const std::vector<MapRender::DrawCommand>& commands = plan.commands();
    for (std::size_t index = 0; index < commands.size(); ++index)
    {
        if (commands[index].kind == MapRender::DrawCommandKind::Occluder && commands[index].occluder == group)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}

std::size_t commandIndex(const MapRender::RenderPlan& plan, const VisualTile* tile)
{
    const std::vector<MapRender::DrawCommand>& commands = plan.commands();
    for (std::size_t index = 0; index < commands.size(); ++index)
    {
        if (commands[index].kind == MapRender::DrawCommandKind::Tile && commands[index].tile == tile)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}

bool expectBefore(std::size_t before, std::size_t after, const std::string& scenario)
{
    const bool passed = before != std::numeric_limits<std::size_t>::max() &&
                        after != std::numeric_limits<std::size_t>::max() &&
                        before < after;
    if (!passed)
    {
        std::cerr << "[RenderTest] FAILED: " << scenario << "\n";
    }
    return passed;
}

MapRender::RenderPlan buildPlan(
    const MapRuntime& map,
    const std::vector<MapRender::RenderActor>& actors)
{
    return MapRender::RenderPlanner{}.build({map, actors});
}

bool testWallPackageOwnsOnlyItsVerticalStack()
{
    MapRuntime map;
    map.width = 5;
    map.height = 4;
    map.gridSize = 64;
    map.levels.resize(3);
    for (int levelIndex = 0; levelIndex < 3; ++levelIndex)
    {
        initializeLevel(map.levels[static_cast<std::size_t>(levelIndex)], levelIndex, 5, 4, 64);
        map.levels[static_cast<std::size_t>(levelIndex)].visualTiles.reserve(8);
    }

    TerrainLevel& level1 = map.levels[1];
    setCell(level1, 0, 3, CellRole::Wall, 0);
    setCell(level1, 1, 3, CellRole::Wall, 1);
    setCell(level1, 0, 2, CellRole::Walkable, 2);
    setCell(level1, 1, 2, CellRole::Walkable, 3);
    setCell(level1, 0, 1, CellRole::Walkable, 4);
    setCell(level1, 3, 2, CellRole::Wall, 5);
    setCell(level1, 3, 1, CellRole::Walkable, 6);

    TerrainLevel& level2 = map.levels[2];
    setCell(level2, 0, 1, CellRole::Wall, 7);
    setCell(level2, 0, 0, CellRole::Walkable, 8);

    TerrainAlgorithms::buildOccluderGroups(map);

    const OccluderGroup* lowerPackage = findPackage(map, 1, 0, 3);
    const OccluderGroup* separatePackage = findPackage(map, 1, 3, 2);
    const OccluderGroup* upperPackage = findPackage(map, 2, 0, 1);
    const bool packageCountIsCorrect = map.occluderGroups.size() == 3;
    const bool lowerStackIsCorrect = lowerPackage && lowerPackage->visualCells.size() == 5 &&
                                     containsCell(lowerPackage->visualCells, 0, 1) &&
                                     !containsCell(lowerPackage->visualCells, 0, 0) &&
                                     lowerPackage->sortY == 256.0f;
    const bool separateWallIsIndependent = separatePackage && separatePackage->visualCells.size() == 2 &&
                                           separatePackage->sortY == 192.0f;
    const bool levelsDoNotShareTiles = lowerPackage && upperPackage &&
                                      std::all_of(
                                          lowerPackage->visualTiles.begin(),
                                          lowerPackage->visualTiles.end(),
                                          [](const VisualTile* tile)
                                          {
                                              return tile && tile->levelIndex == 1;
                                          }) &&
                                      std::all_of(
                                          upperPackage->visualTiles.begin(),
                                          upperPackage->visualTiles.end(),
                                          [](const VisualTile* tile)
                                          {
                                              return tile && tile->levelIndex == 2;
                                          });

    const bool passed = packageCountIsCorrect && lowerStackIsCorrect &&
                        separateWallIsIndependent && levelsDoNotShareTiles;
    if (!passed)
    {
        std::cerr << "[RenderTest] FAILED: wall packages own one level-local vertical stack\n";
    }
    return passed;
}

bool testTerrainPackagesUseLevelThenOffsetOrder()
{
    SyntheticMap world({{2, 100.0f}, {1, 700.0f}, {1, 500.0f}});
    const MapRender::RenderPlan plan = buildPlan(world.map, {});

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[2]),
               commandIndex(plan, &world.map.occluderGroups[1]),
               "same-level packages use wall offset") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "all level-1 packages render before level-2 packages");
}

bool testTileHasOneStablePackageOwner()
{
    SyntheticMap world({{1, 400.0f}});

    OccluderGroup duplicateOwner;
    duplicateOwner.sourceLevel = 2;
    duplicateOwner.targetLevel = 1;
    duplicateOwner.sortY = 500.0f;
    duplicateOwner.stableOrder = 1;
    duplicateOwner.visualTiles = world.map.occluderGroups[0].visualTiles;
    world.map.occluderGroups.push_back(std::move(duplicateOwner));

    const MapRender::RenderTileLayout layout = MapRender::RenderTilePartitioner{}.partition(world.map);
    const auto nativeTiles = layout.occluderTiles.find(&world.map.occluderGroups[0]);
    const auto duplicateTiles = layout.occluderTiles.find(&world.map.occluderGroups[1]);
    const bool passed = nativeTiles != layout.occluderTiles.end() &&
                        nativeTiles->second.size() == 1 &&
                        duplicateTiles == layout.occluderTiles.end() &&
                        layout.backgroundTiles.empty();
    if (!passed)
    {
        std::cerr << "[RenderTest] FAILED: each tile has one stable package owner\n";
    }
    return passed;
}

bool testLevelZeroUsesEachLevelOneWallOffset()
{
    SyntheticMap world({{2, 100.0f}, {1, 600.0f}, {1, 400.0f}});
    TestEntity behindBothWalls(0, 300.0f);
    TestEntity betweenWalls(0, 500.0f);
    TestEntity inFrontOfBothWalls(0, 700.0f);
    const std::vector<MapRender::RenderActor> actors{
        renderActorFor(behindBothWalls),
        renderActorFor(betweenWalls),
        renderActorFor(inFrontOfBothWalls),
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &behindBothWalls),
               commandIndex(plan, &world.map.occluderGroups[2]),
               "actor above both offsets renders behind both level-1 packages") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[2]),
               commandIndex(plan, &betweenWalls),
               "first level-1 package renders behind middle actor") &&
           expectBefore(
               commandIndex(plan, &betweenWalls),
               commandIndex(plan, &world.map.occluderGroups[1]),
               "second level-1 package renders in front of middle actor") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &inFrontOfBothWalls),
               "actor below both offsets renders in front of both level-1 packages") &&
           expectBefore(
               commandIndex(plan, &inFrontOfBothWalls),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "level-0 actor never compares offset against level 2");
}

bool testLevelOneUsesOnlyLevelTwoWallOffsets()
{
    SyntheticMap world({{3, 100.0f}, {1, 700.0f}, {2, 600.0f}, {1, 300.0f}, {2, 400.0f}});
    TestEntity actor(1, 500.0f);
    const MapRender::RenderPlan plan = buildPlan(
        world.map,
        {renderActorFor(actor)});

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &actor),
               "all current-level packages are supporting terrain") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[4]),
               commandIndex(plan, &actor),
               "passed level-2 offset renders behind level-1 actor") &&
           expectBefore(
               commandIndex(plan, &actor),
               commandIndex(plan, &world.map.occluderGroups[2]),
               "unpassed level-2 offset renders in front of level-1 actor") &&
           expectBefore(
               commandIndex(plan, &actor),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "level-1 actor never compares offset against level 3");
}

bool testEntitiesSortByDepthInsideOnePackagePlane()
{
    SyntheticMap world({{1, 400.0f}});
    TestEntity upperLevelEntity(1, 300.0f);
    TestEntity lowerLevelEntity(0, 700.0f);
    world.map.occluderGroups[0].visualCells = {{0, 4}};
    const MapRender::RenderPlan plan = buildPlan(
        world.map,
        {
            renderActorFor(lowerLevelEntity),
            renderActorFor(upperLevelEntity),
        });

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &upperLevelEntity),
               "shared package plane starts after its package") &&
           expectBefore(
               commandIndex(plan, &upperLevelEntity),
               commandIndex(plan, &lowerLevelEntity),
               "entities in one package plane use global sortY");
}

bool testEntityDepthCannotCrossTerrainPackage()
{
    SyntheticMap world({{1, 400.0f}});
    TestEntity lowerLevelEntity(0, 300.0f);
    TestEntity upperLevelEntity(1, 100.0f);
    world.map.occluderGroups[0].visualCells = {{0, 1}};
    const MapRender::RenderPlan plan = buildPlan(
        world.map,
        {
            renderActorFor(lowerLevelEntity),
            renderActorFor(upperLevelEntity),
        });

    return expectBefore(
               commandIndex(plan, &lowerLevelEntity),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "lower entity keeps its offset band") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &upperLevelEntity),
               "entity depth cannot pull another entity across terrain");
}

bool testNestedPackagesOrderTreesAcrossThreeLevels()
{
    SyntheticMap world({{1, 448.0f}, {1, 512.0f}, {2, 320.0f}});
    OccluderGroup& supportingLevel1 = world.map.occluderGroups[0];
    supportingLevel1.wallCells = {{11, 6}};
    supportingLevel1.visualCells = {{11, 4}, {11, 5}, {11, 6}};

    OccluderGroup& unrelatedLevel1 = world.map.occluderGroups[1];
    unrelatedLevel1.wallCells = {{4, 7}};
    unrelatedLevel1.visualCells = {{4, 7}};

    OccluderGroup& supportingLevel2 = world.map.occluderGroups[2];
    supportingLevel2.wallCells = {{11, 4}};
    supportingLevel2.visualCells = {{11, 3}, {11, 4}};

    TestEntity level2Tree(2, 224.0f, 704.0f);
    TestEntity level1Tree(1, 360.0f, 704.0f);
    TestEntity level0Tree(0, 504.0f, 712.0f);
    const MapRender::RenderPlan plan = buildPlan(
        world.map,
        {
            renderActorFor(level0Tree),
            renderActorFor(level1Tree),
            renderActorFor(level2Tree),
        });

    return expectBefore(
               commandIndex(plan, &supportingLevel1),
               commandIndex(plan, &supportingLevel2),
               "level-2 package is nested under its supporting level-1 package") &&
           expectBefore(
               commandIndex(plan, &supportingLevel2),
               commandIndex(plan, &level2Tree),
               "level-2 tree renders after its own package") &&
           expectBefore(
               commandIndex(plan, &level2Tree),
               commandIndex(plan, &level1Tree),
               "level-1 tree renders in front of level-2 tree") &&
           expectBefore(
               commandIndex(plan, &level1Tree),
               commandIndex(plan, &level0Tree),
               "level-0 tree renders in front after passing the supporting wall offset") &&
           expectBefore(
               commandIndex(plan, &level0Tree),
               commandIndex(plan, &unrelatedLevel1),
               "unrelated deeper package does not split the supporting subtree");
}

bool testVisualFootprintPromotesActorToLaterSiblingPackage()
{
    SyntheticMap world({{1, 100.0f}, {1, 200.0f}});
    OccluderGroup& standingPackage = world.map.occluderGroups[0];
    OccluderGroup& adjacentPackage = world.map.occluderGroups[1];
    standingPackage.visualCells = {{0, 0}};
    adjacentPackage.visualCells = {{1, 0}};

    TestEntity actor(1, 32.0f, 32.0f, {96.0f, 64.0f});
    const MapRender::RenderPlan plan = buildPlan(
        world.map,
        {renderActorFor(actor)});

    return expectBefore(
               commandIndex(plan, &standingPackage),
               commandIndex(plan, &adjacentPackage),
               "standing package keeps its terrain order") &&
           expectBefore(
               commandIndex(plan, &adjacentPackage),
               commandIndex(plan, &actor),
               "visual overlap promotes actor beyond the adjacent sibling package");
}

bool testTraversalUsesUpperPackageWithPortalCellInFront()
{
    constexpr RampId rampId = 42;
    SyntheticMap world({{1, 100.0f}, {1, 200.0f}});
    OccluderGroup& entrancePackage = world.map.occluderGroups[0];
    OccluderGroup& exitSidePackage = world.map.occluderGroups[1];
    entrancePackage.visualCells = {{0, 0}};
    exitSidePackage.visualCells = {{1, 0}};

    TerrainLevel& level = world.map.levels[1];
    VisualTile& portalAutoTile = level.visualTiles[1];
    portalAutoTile.traversalRampId = rampId;

    VisualTile portalManualTile = portalAutoTile;
    portalManualTile.stableOrder = level.visualTiles.size();
    level.visualTiles.push_back(portalManualTile);
    exitSidePackage.visualTiles.push_back(&level.visualTiles.back());

    const VisualTile* portalManualTilePtr = &level.visualTiles[2];

    TestEntity ramp(0, 700.0f);
    TestEntity traversingActor(1, 32.0f, 32.0f, {96.0f, 64.0f});
    const MapRender::RenderPlan activePlan = buildPlan(
        world.map,
        {
            renderActorFor(traversingActor, &ramp, rampId),
            renderActorFor(ramp),
        });
    const MapRender::RenderPlan inactivePlan = buildPlan(
        world.map,
        {renderActorFor(ramp)});

    const std::vector<const VisualTile*>& inactiveExitTiles =
        inactivePlan.tilesFor(exitSidePackage);
    const bool inactivePortalCellStaysMerged =
        commandIndex(inactivePlan, &portalAutoTile) ==
            std::numeric_limits<std::size_t>::max() &&
        commandIndex(inactivePlan, portalManualTilePtr) ==
            std::numeric_limits<std::size_t>::max() &&
        std::find(inactiveExitTiles.begin(), inactiveExitTiles.end(), &portalAutoTile) !=
            inactiveExitTiles.end() &&
        std::find(inactiveExitTiles.begin(), inactiveExitTiles.end(), portalManualTilePtr) !=
            inactiveExitTiles.end();

    const std::size_t autoTileIndex = commandIndex(activePlan, &portalAutoTile);
    const std::size_t manualTileIndex = commandIndex(activePlan, portalManualTilePtr);
    const bool activePortalCellStaysContiguous =
        autoTileIndex != std::numeric_limits<std::size_t>::max() &&
        manualTileIndex == autoTileIndex + 1;

    return inactivePortalCellStaysMerged &&
           activePortalCellStaysContiguous &&
           expectBefore(
               commandIndex(activePlan, &entrancePackage),
               commandIndex(activePlan, &exitSidePackage),
               "fully detached upper-level package retains its structural order") &&
           expectBefore(
               commandIndex(activePlan, &exitSidePackage),
               commandIndex(activePlan, &ramp),
               "ordinary upper-level packages render below the traversal group") &&
           expectBefore(
               commandIndex(activePlan, &ramp),
               commandIndex(activePlan, &traversingActor),
               "relocated ramp renders immediately below its traversing actor") &&
           expectBefore(
               commandIndex(activePlan, &traversingActor),
               autoTileIndex,
               "marked upper-portal IntGrid cell remains in front of the traversing actor");
}

bool testSupplementalTileMergesIntoIntGridPackage()
{
    MapRuntime map;
    map.width = 1;
    map.height = 1;
    map.gridSize = 64;
    map.levels.resize(2);
    initializeLevel(map.levels[0], 0, 1, 1, 64);
    initializeLevel(map.levels[1], 1, 1, 1, 64);

    TerrainLevel& level = map.levels[1];
    level.visualTiles.reserve(2);
    setCell(level, 0, 0, CellRole::Wall, 0);
    VisualTile supplementalTile = level.visualTiles.front();
    supplementalTile.stableOrder = 1;
    level.visualTiles.push_back(supplementalTile);

    TerrainAlgorithms::buildOccluderGroups(map);
    if (map.occluderGroups.size() != 1)
    {
        std::cerr << "[RenderTest] FAILED: supplemental tile creates one IntGrid package\n";
        return false;
    }

    const MapRender::RenderPlan plan = buildPlan(map, {});
    const OccluderGroup& package = map.occluderGroups.front();
    const std::vector<const VisualTile*>& packageTiles = plan.tilesFor(package);
    const std::size_t packageCommandCount = static_cast<std::size_t>(std::count_if(
        plan.commands().begin(),
        plan.commands().end(),
        [&package](const MapRender::DrawCommand& command)
        {
            return command.kind == MapRender::DrawCommandKind::Occluder &&
                   command.occluder == &package;
        }));

    const bool passed = packageTiles.size() == 2 &&
                        packageCommandCount == 1;
    if (!passed)
    {
        std::cerr << "[RenderTest] FAILED: supplemental tile merges into one IntGrid package command\n";
    }
    return passed;
}
}

bool runRenderPlannerTests()
{
    bool passed = true;
    passed = testWallPackageOwnsOnlyItsVerticalStack() && passed;
    passed = testTerrainPackagesUseLevelThenOffsetOrder() && passed;
    passed = testTileHasOneStablePackageOwner() && passed;
    passed = testLevelZeroUsesEachLevelOneWallOffset() && passed;
    passed = testLevelOneUsesOnlyLevelTwoWallOffsets() && passed;
    passed = testEntitiesSortByDepthInsideOnePackagePlane() && passed;
    passed = testEntityDepthCannotCrossTerrainPackage() && passed;
    passed = testNestedPackagesOrderTreesAcrossThreeLevels() && passed;
    passed = testVisualFootprintPromotesActorToLaterSiblingPackage() && passed;
    passed = testTraversalUsesUpperPackageWithPortalCellInFront() && passed;
    passed = testSupplementalTileMergesIntoIntGridPackage() && passed;
    std::cout << "[RenderTest] " << (passed ? "All checks passed" : "Checks failed") << "\n";
    return passed;
}
