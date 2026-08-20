#include "SimulationPipeline.hpp"

#include "ActionSystem.hpp"
#include "EntityStateSystem.hpp"
#include "ExternalMotionSystem.hpp"
#include "MovementSystem.hpp"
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
    float dt)
{
    if (dt <= 0.0f)
    {
        return;
    }

    EntityRegistry& entities = world.entities();
    IntentBuffer intents;
    intents.reserve(entities.records().size() + 6);
    m_playerIntents.collect(input, controls, intents);
    m_aiIntents.collect(world, controls, dt, intents);

    const CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        entities);

    // This order is gameplay policy. Keep it visible here.
    const ActionSystem actions(collisionWorld, entities, world.map());
    actions.applyLevelOverrides(intents);
    actions.startAttacks(intents);
    actions.completeBuildings(intents);
    MovementSystem{collisionWorld}.apply(intents, entities, dt);
    ExternalMotionSystem{collisionWorld}.update(entities, dt);
    EntityStateSystem{}.update(entities, dt);
}
}
