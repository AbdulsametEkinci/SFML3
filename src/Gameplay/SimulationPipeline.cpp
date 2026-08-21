#include "SimulationPipeline.hpp"

#include "ActionSystem.hpp"
#include "BuildingSystem.hpp"
#include "BuildingPlacementSystem.hpp"
#include "CollisionBodyAdapter.hpp"
#include "EntityStateSystem.hpp"
#include "ExternalMotionSystem.hpp"
#include "MovementSystem.hpp"
#include "PawnJobSystem.hpp"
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
    const ControlAssignments& controls,
    const Input::InputSnapshot& input,
    const IntentBuffer& externalIntents,
    SelectionState& selection,
    BuildingPlacementState& buildingPlacement,
    float dt)
{
    if (dt <= 0.0f)
    {
        return;
    }

    EntityRegistry& entities = world.entities();
    IntentBuffer intents = externalIntents;
    intents.reserve(intents.size() + entities.records().size() + 6);
    m_playerIntents.collect(input, controls, intents);
    m_aiIntents.collect(world, controls, dt, intents);

    // This order is gameplay policy. Keep it visible here.
    SelectionSystem{}.apply(intents, entities, selection);
    PawnJobSystem{}.apply(intents, entities, selection);
    BuildingPlacementSystem{}.apply(
        intents,
        world,
        buildingPlacement);

    // Placement may spawn a fully collidable entity. Build the immutable
    // physics view afterwards so the new building blocks this same frame.
    CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        CollisionBodyAdapter::fromRegistry(entities));
    const ActionSystem actions(collisionWorld, entities, world.map());
    actions.applyLevelOverrides(intents);
    actions.startAttacks(intents);
    BuildingSystem{entities}.completeNearby(intents);
    MovementSystem{collisionWorld}.apply(intents, entities, dt);
    ExternalMotionSystem{collisionWorld}.update(entities, dt);
    EntityStateSystem{}.update(entities, dt);
}
}
