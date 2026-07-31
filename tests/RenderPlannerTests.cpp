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
    TestEntity(int level, float sortY, sf::FloatRect visualBounds = {})
        : m_sortY(sortY),
          m_visualBounds(visualBounds)
    {
        setCurrentLevel(level);
        if (m_visualBounds.size.x <= 0.0f || m_visualBounds.size.y <= 0.0f)
        {
            m_visualBounds = {{0.0f, sortY - 1.0f}, {1.0f, 1.0f}};
        }
    }

    void update(float) override
    {
    }

    void draw(sf::RenderTarget&) const override
    {
    }

    [[nodiscard]] sf::FloatRect getWorldVisualRect() const override
    {
        return m_visualBounds;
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
    sf::FloatRect m_visualBounds;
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

bool testOverlappingEntitiesKeepGlobalDepthAcrossTerrainBands()
{
    SyntheticMap world({{1, 512.0f}, {2, 320.0f}});
    TestEntity upperTree(1, 360.0f, {{0.0f, 168.0f}, {128.0f, 192.0f}});
    TestEntity lowerTree(0, 504.0f, {{8.0f, 312.0f}, {128.0f, 192.0f}});
    TestEntity unrelatedLowerTree(0, 504.0f, {{500.0f, 312.0f}, {128.0f, 192.0f}});

    const std::vector<MapRender::RenderActor> actors{
        {&lowerTree, 0, lowerTree.getSortY(), {}},
        {&upperTree, 1, upperTree.getSortY(), {}},
        {&unrelatedLowerTree, 0, unrelatedLowerTree.getSortY(), {}},
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &world.map.occluderGroups[1]),
               commandIndex(plan, &upperTree),
               "upper-level terrain remains behind its entity") &&
           expectBefore(
               commandIndex(plan, &upperTree),
               commandIndex(plan, &lowerTree),
               "overlapping entities retain global depth across terrain bands") &&
           expectBefore(
               commandIndex(plan, &unrelatedLowerTree),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "non-overlapping entity keeps its own wall-offset band");
}

bool testRampActorSharesAnchorTerrainBand()
{
    constexpr RampId rampId = 7;
    SyntheticMap world({{1, 400.0f}, {1, 500.0f}, {1, 600.0f}});
    VisualTile& traversalTile = world.map.levels[1].visualTiles[1];
    traversalTile.traversalRampId = rampId;

    TestEntity rampAnchor(0, 500.0f, {{0.0f, 372.0f}, {64.0f, 128.0f}});
    TestEntity traversingActor(0, 450.0f, {{0.0f, 300.0f}, {96.0f, 192.0f}});
    traversingActor.setRenderLevel(1);

    const MapRender::RenderPlan inactivePlan = buildPlan(
        world.map,
        {{&rampAnchor, 0, rampAnchor.getSortY(), {}, false}});
    const bool tileReturnsToPackage =
        inactivePlan.tilesFor(world.map.occluderGroups[1]).size() == 1 &&
        commandIndex(inactivePlan, &traversalTile) == std::numeric_limits<std::size_t>::max();
    if (!tileReturnsToPackage)
    {
        std::cerr << "[RenderTest] FAILED: inactive portal tile returns to its terrain package\n";
    }

    const std::vector<MapRender::RenderActor> actors{
        {&rampAnchor, 0, rampAnchor.getSortY(), {}, false},
        {
            &traversingActor,
            traversingActor.getRenderLevel(),
            traversingActor.getSortY(),
            MapRender::EntityRenderConstraint::afterInSameTerrainBand(&rampAnchor, rampId),
        },
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return tileReturnsToPackage &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &rampAnchor),
               "wall A renders before the ramp") &&
           expectBefore(
               commandIndex(plan, &rampAnchor),
               commandIndex(plan, &traversalTile),
               "ramp renders before its upper-portal tiles") &&
           expectBefore(
               commandIndex(plan, &traversalTile),
               commandIndex(plan, &traversingActor),
               "upper-portal tiles stay behind the traversing actor") &&
           expectBefore(
               commandIndex(plan, &traversingActor),
               commandIndex(plan, &world.map.occluderGroups[2]),
               "wall B remains in front of the traversing actor") &&
           plan.tilesFor(world.map.occluderGroups[1]).empty();
}

bool testTerrainAnchoredActorIsNotPromotedByEntityDepth()
{
    SyntheticMap world({{1, 400.0f}});
    TestEntity ramp(0, 300.0f, {{0.0f, 200.0f}, {64.0f, 128.0f}});
    TestEntity upperLevelActor(1, 200.0f, {{0.0f, 150.0f}, {96.0f, 192.0f}});

    const std::vector<MapRender::RenderActor> actors{
        {&ramp, 0, ramp.getSortY(), {}, false},
        {&upperLevelActor, 1, upperLevelActor.getSortY(), {}, true},
    };
    const MapRender::RenderPlan plan = buildPlan(world.map, actors);

    return expectBefore(
               commandIndex(plan, &ramp),
               commandIndex(plan, &world.map.occluderGroups[0]),
               "terrain-anchored ramp keeps its wall upper bound") &&
           expectBefore(
               commandIndex(plan, &world.map.occluderGroups[0]),
               commandIndex(plan, &upperLevelActor),
               "upper-level actor remains above its supporting terrain");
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
    passed = testOverlappingEntitiesKeepGlobalDepthAcrossTerrainBands() && passed;
    passed = testRampActorSharesAnchorTerrainBand() && passed;
    passed = testTerrainAnchoredActorIsNotPromotedByEntityDepth() && passed;
    std::cout << "[RenderTest] " << (passed ? "All checks passed" : "Checks failed") << "\n";
    return passed;
}
