#include "SimulationPipeline.hpp"

#include "ActionSystem.hpp"
#include "BuildingPlacementSystem.hpp"
#include "CollisionBodyAdapter.hpp"
#include "DefeatedSystem.hpp"
#include "EntityStateSystem.hpp"
#include "ExternalMotionSystem.hpp"
#include "GarrisonSystem.hpp"
#include "DefenceSystem.hpp"
#include "DefenceCollisionSystem.hpp"
#include "MovementSystem.hpp"
#include "PawnJobSystem.hpp"
#include "WorkerOrderState.hpp"
#include "WorkerExecutionContext.hpp"
#include "PawnWorkSystem.hpp"
#include "ResourceHarvestSystem.hpp"
#include "SelectionSystem.hpp"
#include "DialogueSystem.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Gameplay
{
namespace
{
bool isDialogueControlIntent(const Gameplay::Intent& intent)
{
    return std::holds_alternative<Gameplay::AdvanceDialogueIntent>(intent) ||
           std::holds_alternative<Gameplay::SelectDialogueChoiceIntent>(intent) ||
           std::holds_alternative<Gameplay::CloseDialogueIntent>(intent);
}

Gameplay::IntentBuffer dialogueControlIntents(
    const Gameplay::IntentBuffer& source)
{
    Gameplay::IntentBuffer filtered;
    filtered.reserve(source.size());
    for (const Gameplay::Intent& intent : source)
    {
        if (isDialogueControlIntent(intent))
        {
            filtered.push_back(intent);
        }
    }
    return filtered;
}

void prewarmNavigationSurfaces(
    const World::GameWorld& world,
    const CollisionWorld& collisionWorld,
    Navigation::NavigationSurfaceCache& surfaces)
{
    const Navigation::Grid& navigationGrid = world.navigationGrid();
    const ComponentRegistry& components = world.components();
    components.each<NavigationAgentComponent>(
        [&](EntityId id, const NavigationAgentComponent&)
        {
        CollisionBodyView probe =
            CollisionBodyAdapter::fromEntity(id, components);
        if (!probe.collision || !probe.collision->ellipse)
        {
            return;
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
            probe.rampDirection.reset();
            (void)surfaces.obtain(*level, probe, collisionWorld);
        }
        });
}
}

inline constexpr int defaultPathfindingNodesPerFrame = 128;

void SimulationPipeline::initialize(
    const World::GameWorld& world,
    ResourceWorkCatalog resourceWork)
{
    m_resourceWork = std::move(resourceWork);
    m_workerAcquisitions.clear();
    m_projectiles.reset();
    m_aiIntents.configure(world);
    m_combatAiIntents.clear();
    m_combatNavigation.clear();
    m_unitOrders.clear();
    m_navigation.clear();
    m_resourceRouteQualification.clear();
    m_navigationSurfaces.clear();
    m_structuralCommands.clear();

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

    World::Registry& registry = world.registry();
    EntityRegistry& entities = registry.entities();
    ComponentRegistry& components = registry.components();
    const bool dialogueWasActive = state.dialogueSession.active();
    IntentBuffer intents = dialogueWasActive
        ? dialogueControlIntents(frame.externalIntents)
        : frame.externalIntents;
    if (!dialogueWasActive)
    {
        intents.reserve(intents.size() + entities.size() * 4 + 6);
        m_playerIntents.collect(frame.input, frame.controls, intents);
    }

    DialogueSystem{}.apply(
        intents,
        entities,
        components,
        state.dialogueSession,
        state.events);

    // A modal dialogue owns this entire simulation frame. If it opened or
    // closed now, normal gameplay resumes on the next frame so no buffered
    // world command or AI decision leaks across the boundary.
    if (dialogueWasActive || state.dialogueSession.active())
    {
        return;
    }

    // AI time must not advance on the frame in which interaction opens a
    // modal. It is collected only after the dialogue boundary stays open.
    m_aiIntents.collect(world, frame.controls, frame.dt, intents);

    const WorkerOrderTransitions transitions{components, state.resourceAssignment,
        m_navigation, m_resourceRouteQualification, m_workerAcquisitions};

    // This order is gameplay policy. Keep it visible here.
    SelectionSystem{}.apply(
        intents, entities, components, state.selection);
    PawnJobSystem{}.apply(
        intents, entities, components, state.selection, transitions);
    BuildingPlacementSystem{}.apply(
        intents,
        world,
        state.buildingPlacement, transitions);
    // Strategic commands become persistent data before tactical AI runs.
    // Selection/UI never controls movement or combat actions directly.
    m_unitOrders.apply(intents, world);
    m_unitOrders.maintainAutonomousDefaults(world);

    // Placement may spawn a fully collidable entity. Build the immutable
    // physics view afterwards so the new building blocks this same frame.
    CollisionWorld collisionWorld(
        world.terrainCollision(),
        world.map().ramps,
        CollisionBodyAdapter::fromRegistry(entities, components));
    m_navigation.beginFrame(collisionWorld);
    m_resourceRouteQualification.beginFrame(collisionWorld);
    m_combatAiIntents.collect(
        world,
        m_projectiles,
        collisionWorld,
        frame.dt,
        intents);
    m_moveOrders.resolve(world, intents);
    m_combatNavigation.resolve(
        world,
        m_navigation,
        collisionWorld,
        frame.dt);
    m_combatSteering.resolve(
        world,
        frame.dt,
        intents);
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
        state.resources,
        state.events,
        transitions,
        m_workerAcquisitions,
        m_resourceWork,
    };
    PawnWorkSystem{}.collect(workerContext);
    HarvestContext harvestContext{
        registry,
        collisionWorld,
        state.resourceAssignment,
        state.events,
        transitions,
        m_resourceWork,
    };
    ResourceHarvestSystem{}.apply(intents, harvestContext);
    ActionSystem actions(
        collisionWorld,
        entities,
        components,
        world.map(),
        m_projectiles);
    actions.applyLevelOverrides(intents);
    DefenceTransitionBuffer defenceTransitions;
    DefenceSystem{}.apply(
        intents, entities, components, defenceTransitions);
    DefenceCollisionSystem{}.apply(
        defenceTransitions, registry, collisionWorld);
    actions.startAttacks(intents, state.events);
    MovementSystem{collisionWorld}.apply(
        intents, entities, components, frame.dt);
    ExternalMotionSystem{collisionWorld}.update(
        registry, m_structuralCommands, frame.dt);
    // Safe structural barrier after all component queries in external motion.
    m_structuralCommands.flush(registry);
    // Construction-driven occupants are spawned and attached after movement,
    // so a completed tower is visible at its authored climbed point in the
    // snapshot produced for this frame.
    GarrisonSystem{}.update(world, collisionWorld);
    // Existing projectiles advance after unit movement, so arrival validates
    // the target's current hurtbox. Projectiles launched by this frame's
    // action marker remain at elapsed zero until the next simulation tick.
    m_projectiles.update(
        frame.dt,
        collisionWorld,
        entities,
        components,
        state.events);
    EntityStateSystem{}.update(
        entities, components, frame.dt, state.events);
    // Impact resolves feedback, damage and knockback together. Completion
    // only ends the action; it must never apply a second hit.
    actions.resolveAttackImpacts(state.events);
    actions.finishAttacks();
    // Event-driven removal: consume the confirmed defeat facts emitted during
    // combat resolution and drop the defeated entities from the world this
    // same frame (before the snapshot is rebuilt).
    GarrisonSystem{}.handleDefeated(
        state.events,
        registry,
        collisionWorld,
        m_structuralCommands);
    DefeatedSystem{
        collisionWorld,
        registry,
        m_structuralCommands}.apply(state.events);
    m_structuralCommands.flush(registry);
}
}
