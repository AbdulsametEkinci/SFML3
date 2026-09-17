#pragma once

#include "AiIntentSystem.hpp"
#include "CombatAiIntentSystem.hpp"
#include "CombatNavigationSystem.hpp"
#include "CombatSteeringSystem.hpp"
#include "MoveOrderExecutionSystem.hpp"
#include "ControlAssignments.hpp"
#include "BuildingPlacementState.hpp"
#include "DialogueSessionState.hpp"
#include "GameplayEvent.hpp"
#include "PlayerIntentSystem.hpp"
#include "ProjectileSystem.hpp"
#include "ResourceAssignmentState.hpp"
#include "WorkerAcquisitionQueue.hpp"
#include "ResourceStockpile.hpp"
#include "ResourceProfileCatalog.hpp"
#include "SelectionState.hpp"
#include "UnitOrderSystem.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../Navigation/NavigationSystem.hpp"
#include "../World/EntityCommandBuffer.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Read-only values presented to one simulation tick. This contract belongs
// only to the pipeline boundary; individual systems still receive the narrow
// arguments they actually consume.
struct SimulationFrameInput
{
    const ControlAssignments& controls;
    const Input::InputSnapshot& input;
    const IntentBuffer& externalIntents;
    float dt = 0.0f;
};

// Mutable session-owned state that is not part of the world registry.
// Keeping it separate from SimulationFrameInput makes read/write ownership
// explicit without creating a universal SystemContext.
struct SimulationSessionState
{
    SelectionState& selection;
    BuildingPlacementState& buildingPlacement;
    ResourceStockpile& resources;
    GameplayEventBuffer& events;
    ResourceAssignmentState& resourceAssignment;
    DialogueSessionState& dialogueSession;
};

// Defines the authoritative order of one simulation frame.
class SimulationPipeline
{
public:
    void initialize(
        const World::GameWorld& world,
        ResourceWorkCatalog resourceWork);
    void update(
        World::GameWorld& world,
        const SimulationFrameInput& frame,
        SimulationSessionState state);

private:
    WorkerAcquisitionQueue m_workerAcquisitions;
    PlayerIntentSystem m_playerIntents;
    AiIntentSystem m_aiIntents;
    CombatAiIntentSystem m_combatAiIntents;
    CombatNavigationSystem m_combatNavigation;
    CombatSteeringSystem m_combatSteering;
    MoveOrderExecutionSystem m_moveOrders;
    UnitOrderSystem m_unitOrders;
    ProjectileSystem m_projectiles;
    Navigation::NavigationSurfaceCache m_navigationSurfaces;
    World::EntityCommandBuffer m_structuralCommands;
    Navigation::System m_navigation{m_navigationSurfaces};
    Navigation::System m_resourceRouteQualification{m_navigationSurfaces};
    ResourceWorkCatalog m_resourceWork;
};
}
