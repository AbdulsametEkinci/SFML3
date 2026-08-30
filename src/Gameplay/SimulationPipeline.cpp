#include "SimulationPipeline.hpp"

#include "ActionSystem.hpp"
#include "BuildingSystem.hpp"
#include "BuildingPlacementSystem.hpp"
#include "CollisionBodyAdapter.hpp"
#include "EntityStateSystem.hpp"
#include "ExternalMotionSystem.hpp"
#include "MovementSystem.hpp"
#include "PawnJobSystem.hpp"
#include "PawnWorkSystem.hpp"
#include "ResourceHarvestSystem.hpp"
#include "SelectionSystem.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Gameplay
{
void SimulationPipeline::initialize(const World::GameWorld& world)
{
    m_aiIntents.configure(world);
}

void SimulationPipeline::update(
    World::GameWorld& world,
    const SimulationFrameInput& frame,
    SimulationSessionState state)
{
    if (frame.dt <= 0.0f)
    {
        return;
    }

    EntityRegistry& entities = world.entities();
    IntentBuffer intents = frame.externalIntents;
    intents.reserve(intents.size() + entities.records().size() + 6);
    m_playerIntents.collect(frame.input, frame.controls, intents);
    m_aiIntents.collect(world, frame.controls, frame.dt, intents);

    // This order is gameplay policy. Keep it visible here.
    SelectionSystem{}.apply(intents, entities, state.selection);
    PawnJobSystem{}.apply(intents, entities, state.selection);
    BuildingPlacementSystem{}.apply(
        intents,
        world,
        state.buildingPlacement);

    // Placement may spawn a fully collidable entity. Build the immutable
    // physics view afterwards so the new building blocks this same frame.
    CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        CollisionBodyAdapter::fromRegistry(entities));
    m_navigation.beginFrame(collisionWorld);
    PawnWorkSystem{}.collect(
        entities,
        world.navigationGrid(),
        collisionWorld,
        m_navigation,
        frame.dt,
        state.resourceAssignment,
        intents);
    std::vector<EntityId> interruptedWorkers;
    ResourceHarvestSystem{}.apply(
        intents,
        entities,
        collisionWorld,
        state.resources,
        state.events,
        state.resourceAssignment,
        interruptedWorkers);
    for (const EntityId worker : interruptedWorkers)
    {
        // The harvested source was depleted and its target changed this
        // frame. Cancel the stale in-flight route so the next frame's
        // beginFrame does not spend its pathfinding budget on it. The source
        // reservation is released inside the harvest system.
        m_navigation.cancel(worker);
    }
    const ActionSystem actions(collisionWorld, entities, world.map());
    actions.applyLevelOverrides(intents);
    actions.startAttacks(intents);
    BuildingSystem{entities}.completeNearby(intents);
    MovementSystem{collisionWorld}.apply(intents, entities, frame.dt);
    ExternalMotionSystem{collisionWorld}.update(entities, frame.dt);
    EntityStateSystem{}.update(entities, frame.dt);
}
}
