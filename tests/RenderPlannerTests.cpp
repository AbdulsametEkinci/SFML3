#include "RenderPlannerTests.hpp"

#include "../src/Map/RenderPlanner.hpp"
#include "../src/Map/RenderTilePartitioner.hpp"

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
    TestEntity(int level, float sortY)
        : m_sortY(sortY)
    {
        setCurrentLevel(level);
    }

    void update(float) override
    {
    }

    void draw(sf::RenderTarget&) const override
    {
    }

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override
    {
        return {{0.0f, m_sortY - 1.0f}, {1.0f, 1.0f}};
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
    float m_sortY = 0.0f;
};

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
            level.visualTiles.reserve(tileCounts[levelIndex]);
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
            map.occluderGroups.push_back(std::move(group));
        }
    }

    MapRuntime map;
};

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

bool expectBefore(
    std::size_t before,
    std::size_t after,
    const std::string& scenario)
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
    const MapRender::RenderScene scene{map, actors};
    return MapRender::RenderPlanner{}.build(scene);
}

bool testTerrainHierarchy()
{
    SyntheticMap world({{1, 500.0f}, {1, 700.0f}, {2, 100.0f}});
    const MapRender::RenderPlan plan = buildPlan(world.map, {});

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &world.map.occluderGroups[1]),
               "same-level terrain follows wall depth") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &world.map.occluderGroups[2]),
               "lower terrain level precedes higher terrain level");
}

bool testTileHasOneStableOwner()
{
    SyntheticMap world({{1, 400.0f}});

    OccluderGroup inheritedOwner;
    inheritedOwner.sourceLevel = 2;
    inheritedOwner.targetLevel = 1;
    inheritedOwner.sortY = 500.0f;
    inheritedOwner.stableOrder = 1;
    inheritedOwner.visualTiles = world.map.occluderGroups[0].visualTiles;
    world.map.occluderGroups.push_back(std::move(inheritedOwner));

    const MapRender::RenderTileLayout layout = MapRender::RenderTilePartitioner{}.partition(world.map);
    const auto nativeTiles = layout.occluderTiles.find(&world.map.occluderGroups[0]);
    const auto inheritedTiles = layout.occluderTiles.find(&world.map.occluderGroups[1]);
    const bool passed = nativeTiles != layout.occluderTiles.end() &&
                        nativeTiles->second.size() == 1 &&
                        inheritedTiles == layout.occluderTiles.end() &&
                        layout.backgroundTiles.empty();
    if (!passed)
    {
        std::cerr << "[RenderTest] FAILED: visual tile has one native package owner\n";
    }
    return passed;
}

bool testWallOffsetAtLevelZero()
{
    SyntheticMap world({{1, 400.0f}});
    TestEntity behindWall(0, 300.0f);
    TestEntity inFrontOfWall(0, 500.0f);
    const std::vector<MapRender::RenderActor> actors{
        {&behindWall, 0, behindWall.getSortY(), {}},
        {&inFrontOfWall, 0, inFrontOfWall.getSortY(), {}},
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &behindWall),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "level-0 actor above wall offset renders behind wall") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &inFrontOfWall),
               "level-0 actor below wall offset renders in front of wall");
}

bool testCurrentLevelFloorNeverOccludesActor()
{
    SyntheticMap world({{1, 300.0f}, {1, 700.0f}, {2, 600.0f}});
    TestEntity actor(1, 500.0f);
    const std::vector<MapRender::RenderActor> actors{{&actor, 1, actor.getSortY(), {}}};
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &actor),
               "adjacent current-level hill tile stays behind actor") &&
           expectBefore(
               commandIndex(plan, &actor),
               commandIndex(plan, &world.map.occluderGroups[2]),
               "next-level wall still occludes actor above its offset");
}

bool testNextLevelWallOffset()
{
    SyntheticMap world({{1, 200.0f}, {2, 500.0f}});
    TestEntity behindWall(1, 400.0f);
    TestEntity inFrontOfWall(1, 600.0f);
    const std::vector<MapRender::RenderActor> actors{
        {&behindWall, 1, behindWall.getSortY(), {}},
        {&inFrontOfWall, 1, inFrontOfWall.getSortY(), {}},
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &behindWall),
               commandIndex(plan, &world.map.occluderGroups[1]),
               "level-1 actor above level-2 wall offset renders behind wall") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &inFrontOfWall),
               "level-1 actor below level-2 wall offset renders in front of wall");
}

bool testEntityDepthIsGlobal()
{
    SyntheticMap world({});
    TestEntity lowerLevelEntity(0, 600.0f);
    TestEntity upperLevelEntity(2, 300.0f);
    const std::vector<MapRender::RenderActor> actors{
        {&lowerLevelEntity, 0, lowerLevelEntity.getSortY(), {}},
        {&upperLevelEntity, 2, upperLevelEntity.getSortY(), {}},
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
        commandIndex(plan, &upperLevelEntity),
        commandIndex(plan, &lowerLevelEntity),
        "entities use global screen-space depth across levels");
}

bool testRampConstraintDoesNotReplaceTerrainBand()
{
    SyntheticMap world({{1, 400.0f}, {2, 600.0f}});
    TestEntity rampAnchor(0, 300.0f);
    TestEntity traversingActor(0, 500.0f);
    traversingActor.setRenderLevel(1);

    const std::vector<MapRender::RenderActor> actors{
        {&rampAnchor, 0, rampAnchor.getSortY(), {}},
        {
            &traversingActor,
            traversingActor.getRenderLevel(),
            traversingActor.getSortY(),
            MapRender::EntityRenderConstraint::after(&rampAnchor),
        },
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &rampAnchor),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "ramp anchor keeps its own lower terrain band") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &traversingActor),
               "traversing actor keeps upper-floor terrain band") &&
           expectBefore(
               commandIndex(plan, &traversingActor),
               commandIndex(plan, &world.map.occluderGroups[1]),
               "traversing actor remains behind the next-level wall");
}
}

bool runRenderPlannerTests()
{
    bool passed = true;
    passed = testTerrainHierarchy() && passed;
    passed = testTileHasOneStableOwner() && passed;
    passed = testWallOffsetAtLevelZero() && passed;
    passed = testCurrentLevelFloorNeverOccludesActor() && passed;
    passed = testNextLevelWallOffset() && passed;
    passed = testEntityDepthIsGlobal() && passed;
    passed = testRampConstraintDoesNotReplaceTerrainBand() && passed;
    std::cout << "[RenderTest] " << (passed ? "All checks passed" : "Checks failed") << "\n";
    return passed;
}
