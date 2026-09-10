#include "SimulationPipeline.hpp"

#include "ActionSystem.hpp"
#include "BuildingSystem.hpp"
#include "BuildingPlacementSystem.hpp"
#include "CollisionBodyAdapter.hpp"
#include "DefeatedSystem.hpp"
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
namespace
{
void prewarmNavigationSurfaces(
    const World::GameWorld& world,
    const CollisionWorld& collisionWorld,
    Navigation::NavigationSurfaceCache& surfaces)
{
    const Navigation::Grid& navigationGrid = world.navigationGrid();
    const ComponentRegistry& components = world.components();
    for (const EntityId& id : world.entities().ids())
    {
        if (!components.getNavigationAgent(id))
        {
            continue;
        }

        CollisionBodyView probe =
            CollisionBodyAdapter::fromEntity(id, components);
        if (!probe.collision || !probe.collision->ellipse)
        {
            continue;
        }

        for (const TerrainCollisionGrid& terrainLevel :
             world.terrainCollision().levels())
        {
            const Navigation::LevelGrid* level =
                navigationGrid.findLevel(terrainLevel.level);
            if (!level)
            {
                continue;
            }

            probe.level = level->level;
            probe.activeRampId.reset();
            (void)surfaces.obtain(*level, probe, collisionWorld);
        }
    }
}
}

inline constexpr int defaultPathfindingNodesPerFrame = 128;

void SimulationPipeline::initialize(const World::GameWorld& world)
{
    m_aiIntents.configure(world);
    m_navigation.clear();
    m_resourceRouteQualification.clear();
    m_navigationSurfaces.clear();

    const CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        CollisionBodyAdapter::fromRegistry(
            world.entities(),
            world.components()));
    prewarmNavigationSurfaces(
        world,
        collisionWorld,
        m_navigationSurfaces);

    // Preserve the historical global expansion budget while allowing route
    // qualification and live movement searches to progress independently.
    m_navigation.setPathfindingNodesPerFrame(defaultPathfindingNodesPerFrame);
    m_resourceRouteQualification.setPathfindingNodesPerFrame(
        defaultPathfindingNodesPerFrame);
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
    ComponentRegistry& components = world.components();
    IntentBuffer intents = frame.externalIntents;
    intents.reserve(intents.size() + entities.size() + 6);
    m_playerIntents.collect(frame.input, frame.controls, intents);
    m_aiIntents.collect(world, frame.controls, frame.dt, intents);
    // Warriors drop their patrol and walk the raw line toward the Hero when
    // the Hero comes within aggro range (simple test command, no pathfinding).
    m_warriorChase.collect(world, frame.controls, intents);
    // Temporary test command: recruit Lancers at the Castle with F and have
    // them follow the Hero / attack Warriors. To be removed later.
    m_castleLancerCommand.collect(
        world,
        frame.input,
        frame.controls,
        state.resources,
        frame.dt,
        intents);

    // This order is gameplay policy. Keep it visible here.
    SelectionSystem{}.apply(
        intents, entities, components, state.selection);
    PawnJobSystem{}.apply(
        intents, entities, components, state.selection);
    BuildingPlacementSystem{}.apply(
        intents,
        world,
        state.buildingPlacement);

    // Placement may spawn a fully collidable entity. Build the immutable
    // physics view afterwards so the new building blocks this same frame.
    CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        CollisionBodyAdapter::fromRegistry(entities, components));
    m_navigation.beginFrame(collisionWorld);
    m_resourceRouteQualification.beginFrame(collisionWorld);
    WorkerOrderExecutionContext workerContext{
        entities,
        components,
        world.navigationGrid(),
        collisionWorld,
        m_navigation,
        m_resourceRouteQualification,
        frame.dt,
        state.resourceAssignment,
        intents,
    };
    PawnWorkSystem{}.collect(workerContext);
    std::vector<EntityId> interruptedWorkers;
    HarvestContext harvestContext{
        entities,
        components,
        collisionWorld,
        state.resources,
        state.resourceAssignment,
        state.events,
        interruptedWorkers,
    };
    ResourceHarvestSystem{}.apply(intents, harvestContext);
    for (const EntityId worker : interruptedWorkers)
    {
        // The harvested source was depleted and its target changed this
        // frame. Cancel the stale in-flight route so the next frame's
        // beginFrame does not spend its pathfinding budget on it. The source
        // reservation is released inside the harvest system.
        m_navigation.cancel(worker);
        m_resourceRouteQualification.cancel(worker);
    }
    ActionSystem actions(
        collisionWorld, entities, components, world.map());
    actions.applyLevelOverrides(intents);
    actions.startAttacks(intents, state.events);
    BuildingSystem{entities, components}.completeNearby(intents);
    MovementSystem{collisionWorld}.apply(
        intents, entities, components, frame.dt);
    ExternalMotionSystem{collisionWorld}.update(
        entities, components, frame.dt);
    EntityStateSystem{}.update(
        entities, components, frame.dt, state.events);
    // Attacks resolve in two stages after the action timer advances:
    // 1) mid-swing impact -> AttackImpactEvent for visual hit feedback.
    // 2) animation finished -> authoritative damage / knockback / defeat.
    actions.resolveAttackImpacts(state.events);
    actions.resolveFinishedAttacks(state.events);
    // Event-driven removal: consume the confirmed defeat facts emitted during
    // combat resolution and drop the defeated entities from the world this
    // same frame (before the snapshot is rebuilt).
    DefeatedSystem{collisionWorld, entities, components}.apply(state.events);
}
}
