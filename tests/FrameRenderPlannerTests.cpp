#include "FrameRenderPlannerTests.hpp"

#include "../src/Rendering/FrameRenderPlanner.hpp"
#include "../src/Rendering/TerrainTilePartitioner.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace
{
class TestEntity final : public BaseEntity
{
public:
    TestEntity(int level, sf::Vector2f position)
    {
        m_position = position;
        setCollisionLevel(level);
    }

    void update(float) override {}
    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override
    {
        return {m_position, {1.0f, 1.0f}};
    }
    [[nodiscard]] CollisionShape getCollisionShape() const override
    {
        return CollisionShape::Rectangle;
    }
    [[nodiscard]] int getCurrentLevel() const override
    {
        return getCollisionLevel();
    }
    void setCurrentLevel(int level) override
    {
        setCollisionLevel(level);
    }
    [[nodiscard]] bool blocksMovement() const override
    {
        return false;
    }
};

bool expect(bool condition, const std::string& scenario)
{
    if (!condition)
    {
        std::cerr << "[FrameSortTest] FAILED: " << scenario << "\n";
    }
    return condition;
}

void initializeLevel(TerrainLevel& level, int index)
{
    level.index = index;
    level.identifier = "Level_" + std::to_string(index);
    level.width = 4;
    level.height = 5;
    level.gridSize = 64;
    level.cells.assign(20, TerrainCell{});
}

void setCell(TerrainLevel& level, int x, int y, CellRole role)
{
    TerrainCell& cell = level.at(x, y);
    cell.rawValue = 1;
    cell.role = role;
}

MapRuntime makeMap()
{
    MapRuntime map;
    map.width = 4;
    map.height = 5;
    map.gridSize = 64;
    map.levels.resize(3);
    initializeLevel(map.levels[0], 0);
    initializeLevel(map.levels[1], 1);
    initializeLevel(map.levels[2], 2);

    setCell(map.levels[0], 0, 0, CellRole::Walkable);
    setCell(map.levels[1], 1, 0, CellRole::Walkable);
    setCell(map.levels[1], 1, 1, CellRole::Wall);
    setCell(map.levels[1], 1, 2, CellRole::Walkable);
    setCell(map.levels[1], 2, 2, CellRole::Walkable);
    setCell(map.levels[1], 2, 3, CellRole::Wall);
    setCell(map.levels[2], 1, 0, CellRole::Wall);
    return map;
}

Rendering::LdtkVisualScene makeVisualScene()
{
    Rendering::LdtkVisualScene scene;
    const auto tile = [](int level, int x, int y, std::size_t order)
    {
        Rendering::VisualTile result;
        result.level = level;
        result.cell = {x, y};
        result.position = {
            static_cast<float>(x * 64),
            static_cast<float>(y * 64),
        };
        result.stableOrder = order;
        return result;
    };
    scene.tiles.push_back(tile(0, 0, 0, 0));
    scene.tiles.push_back(tile(1, 1, 1, 1));
    scene.tiles.push_back(tile(1, 2, 3, 2));
    scene.tiles.push_back(tile(2, 1, 0, 3));
    return scene;
}

std::size_t commandIndex(
    const Rendering::FrameRenderPlan& plan,
    const BaseEntity* entity)
{
    for (std::size_t index = 0; index < plan.commands.size(); ++index)
    {
        if (plan.commands[index].kind == Rendering::DrawCommandKind::Entity &&
            plan.commands[index].entityPart.actor.entity == entity)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}

const Rendering::DrawCommand* findEntityPart(
    const Rendering::FrameRenderPlan& plan,
    const BaseEntity* entity,
    Rendering::EntityRenderPartKind kind)
{
    const auto found = std::find_if(
        plan.commands.begin(),
        plan.commands.end(),
        [entity, kind](const Rendering::DrawCommand& command)
        {
            return command.kind == Rendering::DrawCommandKind::Entity &&
                   command.entityPart.actor.entity == entity &&
                   command.entityPart.kind == kind;
        });
    return found != plan.commands.end() ? &*found : nullptr;
}

std::size_t commandIndex(
    const Rendering::FrameRenderPlan& plan,
    const BaseEntity* entity,
    Rendering::EntityRenderPartKind kind)
{
    for (std::size_t index = 0; index < plan.commands.size(); ++index)
    {
        const Rendering::DrawCommand& command = plan.commands[index];
        if (command.kind == Rendering::DrawCommandKind::Entity &&
            command.entityPart.actor.entity == entity &&
            command.entityPart.kind == kind)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}

std::size_t commandIndex(
    const Rendering::FrameRenderPlan& plan,
    const Rendering::VisualTile* tile)
{
    for (std::size_t index = 0; index < plan.commands.size(); ++index)
    {
        if (plan.commands[index].tile == tile)
        {
            return index;
        }
    }
    return std::numeric_limits<std::size_t>::max();
}
}

bool runFrameRenderPlannerTests()
{
    const MapRuntime map = makeMap();
    const Rendering::TerrainSortLayout layout =
        Rendering::TerrainSortLayoutBuilder{}.build(map);
    const Rendering::LdtkVisualScene scene = makeVisualScene();
    const Rendering::FrameRenderPlanner planner;
    const Rendering::TerrainVisualPartition partition =
        Rendering::TerrainTilePartitioner{}.partition(layout, scene);

    Rendering::EntityVisual visual;
    visual.textureRect = {{0, 0}, {1, 1}};
    visual.displaySize = {1.0f, 1.0f};
    visual.pivot = {0.5f, 1.0f};
    TestEntity hillEntity(1, {96.0f, 80.0f});
    TestEntity hero(0, {32.0f, 200.0f});
    TestEntity frontEntity(0, {32.0f, 300.0f});
    const std::vector<Rendering::RenderActor> actors{
        {&hillEntity, &visual, 0},
        {&hero, &visual, 1},
        {&frontEntity, &visual, 2},
    };

    const Rendering::FrameRenderPlan plan =
        planner.build(layout, partition, actors, map.gridSize);

    const std::size_t base = commandIndex(plan, &scene.tiles[0]);
    const std::size_t firstWall = commandIndex(plan, &scene.tiles[1]);
    const std::size_t secondWall = commandIndex(plan, &scene.tiles[2]);
    const std::size_t upperWall = commandIndex(plan, &scene.tiles[3]);
    const std::size_t hillActor = commandIndex(plan, &hillEntity);
    const std::size_t heroActor = commandIndex(plan, &hero);
    const std::size_t frontActor = commandIndex(plan, &frontEntity);

    bool passed = true;
    passed &= expect(partition.unassignedTiles.empty(), "every tile has a terrain owner");
    passed &= expect(plan.unresolvedActors.empty(), "every entity resolves to a sorting plane");
    passed &= expect(base < firstWall, "base terrain draws before wall bands");
    passed &= expect(firstWall < upperWall, "parent terrain draws before child terrain");
    passed &= expect(upperWall < hillActor, "hill entity Y-sorts after its upper wall");
    passed &= expect(hillActor < heroActor, "whole first hill group draws before root hero");
    passed &= expect(heroActor < secondWall, "hero between wall offsets draws between wall bands");
    passed &= expect(secondWall < frontActor, "front entity draws after every wall group");

    Rendering::EntityVisual splitVisual;
    splitVisual.textureRect = {{0, 0}, {96, 96}};
    splitVisual.displaySize = {96.0f, 96.0f};
    splitVisual.pivot = {0.5f, 80.0f / 96.0f};
    TestEntity splitEntity(1, {96.0f, 120.0f});
    const std::vector<Rendering::RenderActor> splitActors{
        {&splitEntity, &splitVisual, 0},
    };
    const Rendering::FrameRenderPlan splitPlan =
        planner.build(layout, partition, splitActors, map.gridSize);

    const Rendering::DrawCommand* upper = findEntityPart(
        splitPlan,
        &splitEntity,
        Rendering::EntityRenderPartKind::Upper);
    const Rendering::DrawCommand* lower = findEntityPart(
        splitPlan,
        &splitEntity,
        Rendering::EntityRenderPartKind::Lower);
    const std::size_t upperIndex = commandIndex(
        splitPlan,
        &splitEntity,
        Rendering::EntityRenderPartKind::Upper);
    const std::size_t lowerIndex = commandIndex(
        splitPlan,
        &splitEntity,
        Rendering::EntityRenderPartKind::Lower);
    const std::size_t splitFirstWall = commandIndex(splitPlan, &scene.tiles[1]);
    const std::size_t splitSecondWall = commandIndex(splitPlan, &scene.tiles[2]);

    passed &= expect(splitPlan.unresolvedActors.empty(), "both entity parts resolve independently");
    passed &= expect(upper != nullptr && lower != nullptr, "pivot produces upper and lower parts");
    if (upper && lower)
    {
        passed &= expect(
            std::abs(upper->entityPart.localSortOffset.y - 80.0f) < 0.001f,
            "upper part uses pivot 80 as its bottom offset");
        passed &= expect(
            std::abs(lower->entityPart.localSortOffset.y - 96.0f) < 0.001f,
            "lower part uses sprite bottom 96 as its offset");
        passed &= expect(
            upper->entityPart.sourceRect.size.y == 80 &&
                lower->entityPart.sourceRect.size.y == 16,
            "96px sprite is clipped into 0..80 and 80..96");
    }
    passed &= expect(
        splitFirstWall < upperIndex && upperIndex < splitSecondWall,
        "upper part is placed by its own 80px offset");
    passed &= expect(
        splitSecondWall < lowerIndex,
        "lower part enters the next wall group using its 96px offset");

    std::cout << "[FrameSortTest] "
              << (passed ? "All checks passed." : "Checks failed.") << "\n";
    return passed;
}
