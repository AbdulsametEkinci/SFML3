#include "TraversalSystemTests.hpp"

#include "../src/Entity/SceneEntity.hpp"
#include "../src/Physics/EntityMovementResolver.hpp"
#include "../src/Physics/GridCollision.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr int gridSize = 64;
constexpr RampId rampId = 1;

TraversalSurface rightFacingRampSurface()
{
    return {
        {{64.0f, 0.0f}, {0.0f, 64.0f}},
        {{64.0f, 64.0f}, {0.0f, 128.0f}},
        {{0.0f, 64.0f}, {0.0f, 128.0f}},
        {{64.0f, 0.0f}, {64.0f, 64.0f}},
        {{0.0f, 64.0f}, {64.0f, 64.0f}},
        {{32.0f, 32.0f}, {32.0f, 96.0f}},
        {{0.0f, 128.0f}, {64.0f, 128.0f}},
        {{0.0f, 0.0f}, {64.0f, 128.0f}},
    };
}

EntitySpawn dynamicSpawn(sf::Vector2f center, int level)
{
    EntitySpawn spawn;
    spawn.identifier = "DynamicTestEntity";
    spawn.position = {center.x - 6.0f, center.y - 6.0f};
    spawn.standingPoint = center;
    spawn.currentLevel = level;
    spawn.textureRect = {{0, 0}, {12, 12}};
    spawn.collisionShape = CollisionShape::Ellipse;
    spawn.collisionLocalRect = {{0.0f, 0.0f}, {12.0f, 12.0f}};
    return spawn;
}

EntitySpawn blockerSpawn(sf::Vector2f center, int level)
{
    EntitySpawn spawn;
    spawn.identifier = "Tree";
    spawn.position = {center.x - 8.0f, center.y - 8.0f};
    spawn.standingPoint = center;
    spawn.currentLevel = level;
    spawn.textureRect = {{0, 0}, {16, 16}};
    spawn.collisionShape = CollisionShape::Ellipse;
    spawn.collisionLocalRect = {{0.0f, 0.0f}, {16.0f, 16.0f}};
    return spawn;
}

EntitySpawn rampSpawn()
{
    EntitySpawn spawn;
    spawn.identifier = "Ramp";
    spawn.position = {64.0f, 64.0f};
    spawn.standingPoint = {96.0f, 128.0f};
    spawn.currentLevel = 0;
    spawn.textureRect = {{0, 0}, {64, 128}};
    spawn.collisionShape = CollisionShape::Rectangle;
    spawn.collisionLocalRect = {{0.0f, 0.0f}, {64.0f, 128.0f}};
    spawn.traversalSurface = rightFacingRampSurface();
    spawn.rampId = rampId;
    spawn.blocksMovement = false;
    return spawn;
}

CollisionMask walkableMask()
{
    CollisionMask mask;
    mask.width = 4;
    mask.height = 4;
    mask.walkable.assign(16, true);
    mask.blocked.assign(16, false);
    return mask;
}

void blockCell(CollisionMask& mask, int x, int y)
{
    const std::size_t index = static_cast<std::size_t>(y * mask.width + x);
    mask.walkable[index] = false;
    mask.blocked[index] = true;
}

sf::Vector2f collisionCenter(const BaseEntity& entity)
{
    const sf::FloatRect collision = entity.getWorldCollisionRect();
    return {
        collision.position.x + collision.size.x * 0.5f,
        collision.position.y + collision.size.y * 0.5f,
    };
}

bool nearlyEqual(float lhs, float rhs)
{
    return std::abs(lhs - rhs) < 0.01f;
}

class TraversalFixture
{
public:
    TraversalFixture(bool blockUpperLanding, bool addExitTree)
    {
        map.width = 4;
        map.height = 4;
        map.gridSize = gridSize;
        map.levels.resize(2);
        map.collisionMasks = {walkableMask(), walkableMask()};
        for (int level = 0; level < 2; ++level)
        {
            map.levels[static_cast<std::size_t>(level)].index = level;
        }

        for (CollisionMask& mask : map.collisionMasks)
        {
            blockCell(mask, 1, 1);
            blockCell(mask, 1, 2);
        }
        if (blockUpperLanding)
        {
            blockCell(map.collisionMasks[1], 2, 1);
        }

        RampSurface runtimeRamp;
        runtimeRamp.id = rampId;
        runtimeRamp.lowerLevel = 0;
        runtimeRamp.upperLevel = 1;
        runtimeRamp.rampCells = {{1, 1}, {1, 2}};
        map.rampSurfaces.push_back(runtimeRamp);

        auto dynamic = std::make_unique<SceneEntity>(
            dynamicSpawn({56.0f, 164.0f}, 0),
            std::shared_ptr<const sf::Texture>{});
        actor = dynamic.get();
        entities.push_back(std::move(dynamic));

        auto ramp = std::make_unique<SceneEntity>(
            rampSpawn(),
            std::shared_ptr<const sf::Texture>{});
        rampEntity = ramp.get();
        entities.push_back(std::move(ramp));

        if (addExitTree)
        {
            entities.push_back(std::make_unique<SceneEntity>(
                blockerSpawn({143.0f, 92.0f}, 1),
                std::shared_ptr<const sf::Texture>{}));
        }

        traversal.registerRampSurfaces(map.rampSurfaces);
        traversal.registerSurface(*rampEntity);
    }

    void move(sf::Vector2f velocity, float dt)
    {
        EntityMovementResolver resolver(map, entities, traversal);
        resolver.moveDynamicEntity(*actor, velocity, dt);
    }

    bool enterFromLower()
    {
        move({20.0f, -20.0f}, 0.2f);
        return actor->getSpatialState().mode == LocomotionMode::Ramp;
    }

    void climb(int steps)
    {
        for (int step = 0; step < steps; ++step)
        {
            move({20.0f, -20.0f}, 0.1f);
        }
    }

    void descend(int steps)
    {
        for (int step = 0; step < steps; ++step)
        {
            move({-20.0f, 20.0f}, 0.1f);
        }
    }

    MapRuntime map;
    std::vector<std::unique_ptr<BaseEntity>> entities;
    TraversalSystem traversal;
    SceneEntity* actor = nullptr;
    SceneEntity* rampEntity = nullptr;
};

bool testRightRampOffsetSelectsCollisionLevel()
{
    TraversalFixture fixture(false, false);
    const std::optional<TraversalSurface> surface = fixture.rampEntity->getWorldTraversalSurface();
    const bool offsetGeometryIsCorrect = surface &&
                                         nearlyEqual(surface->levelOffset.start.x, 96.0f) &&
                                         nearlyEqual(surface->levelOffset.start.y, 96.0f) &&
                                         nearlyEqual(surface->levelOffset.end.x, 96.0f) &&
                                         nearlyEqual(surface->levelOffset.end.y, 160.0f);

    const bool entered = fixture.enterFromLower();
    const bool lowerHalfUsesLevelZero = fixture.actor->getCollisionLevel() == 0;
    fixture.climb(20);
    const bool crossedBlockedRampWall = collisionCenter(*fixture.actor).x > 96.0f;
    const bool upperHalfUsesLevelOne = fixture.actor->getCollisionLevel() == 1;
    const bool renderLevelStayedUpper = fixture.actor->getRenderLevel() == 1;
    fixture.descend(4);
    const bool returningLowerRestoresLevelZero = fixture.actor->getCollisionLevel() == 0;

    const bool passed = offsetGeometryIsCorrect && entered && lowerHalfUsesLevelZero &&
                        crossedBlockedRampWall && upperHalfUsesLevelOne &&
                        renderLevelStayedUpper && returningLowerRestoresLevelZero;
    if (!passed)
    {
        std::cerr << "[TraversalTest] FAILED: right-ramp collision level threshold\n";
    }
    return passed;
}

bool testUpperMaskCannotBorrowLowerWalkability()
{
    TraversalFixture fixture(true, false);
    if (!fixture.enterFromLower())
    {
        std::cerr << "[TraversalTest] FAILED: upper-mask test could not enter ramp\n";
        return false;
    }

    fixture.climb(40);
    const sf::Vector2f center = collisionCenter(*fixture.actor);
    const bool passed = fixture.actor->getSpatialState().mode == LocomotionMode::Ramp &&
                        fixture.actor->getCollisionLevel() == 1 && center.x < 124.0f;
    if (!passed)
    {
        std::cerr << "[TraversalTest] FAILED: upper mask borrowed lower-level walkability\n";
    }
    return passed;
}

bool testExitTreeBlocksBeforeTraversalCommits()
{
    TraversalFixture fixture(false, true);
    if (!fixture.enterFromLower())
    {
        std::cerr << "[TraversalTest] FAILED: exit-tree test could not enter ramp\n";
        return false;
    }

    fixture.climb(50);
    const sf::Vector2f center = collisionCenter(*fixture.actor);
    const bool passed = fixture.actor->getSpatialState().mode == LocomotionMode::Ramp &&
                        fixture.actor->getCollisionLevel() == 1 && center.x <= 128.01f;
    if (!passed)
    {
        std::cerr << "[TraversalTest] FAILED: upper-level tree did not block ramp exit\n";
    }
    return passed;
}

bool testActorsOnOneRampRemainCollidableAcrossLevels()
{
    SceneEntity lowerActor(
        dynamicSpawn({100.0f, 100.0f}, 0),
        std::shared_ptr<const sf::Texture>{});
    lowerActor.spatialState().mode = LocomotionMode::Ramp;
    lowerActor.spatialState().activeRampId = rampId;

    auto upperActor = std::make_unique<SceneEntity>(
        dynamicSpawn({100.0f, 100.0f}, 1),
        std::shared_ptr<const sf::Texture>{});
    upperActor->spatialState().mode = LocomotionMode::Ramp;
    upperActor->spatialState().activeRampId = rampId;

    std::vector<std::unique_ptr<BaseEntity>> sceneEntities;
    sceneEntities.push_back(std::move(upperActor));
    const bool passed = GridCollision::overlapsSceneEntity(lowerActor, sceneEntities);
    if (!passed)
    {
        std::cerr << "[TraversalTest] FAILED: same-ramp actors ignored each other across levels\n";
    }
    return passed;
}
}

bool runTraversalSystemTests()
{
    bool passed = true;
    passed = testRightRampOffsetSelectsCollisionLevel() && passed;
    passed = testUpperMaskCannotBorrowLowerWalkability() && passed;
    passed = testExitTreeBlocksBeforeTraversalCommits() && passed;
    passed = testActorsOnOneRampRemainCollidableAcrossLevels() && passed;
    std::cout << "[TraversalTest] " << (passed ? "All checks passed" : "Checks failed") << "\n";
    return passed;
}
