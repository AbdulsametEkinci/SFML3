#pragma once

#include "ControlAssignments.hpp"
#include "BuildingPlacementState.hpp"
#include "DialogueSessionState.hpp"
#include "ResourceAssignmentState.hpp"
#include "SimulationPipeline.hpp"
#include "SelectionState.hpp"
#include "ResourceStockpile.hpp"
#include "LevelFlowDefinition.hpp"
#include "LevelFlowSystem.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Owns one loaded simulation session and its control assignments. It has no
// window, UI, camera, texture, or draw responsibility.
class GameSession
{
public:
    [[nodiscard]] bool initialize(
        World::GameWorld world,
        ResourceWorkCatalog resourceWork,
        LevelFlowDefinition levelFlow);

    void update(float dt, const Input::InputSnapshot& input);
    void enqueue(Intent intent);

    [[nodiscard]] World::GameWorld& world();
    [[nodiscard]] const World::GameWorld& world() const;
    [[nodiscard]] EntityId controlledEntity(ControlSlot slot) const;
    [[nodiscard]] const SelectionState& selection() const;
    [[nodiscard]] const BuildingPlacementState& buildingPlacement() const;
    [[nodiscard]] const ResourceStockpile& resources() const;
    [[nodiscard]] const GameplayEventBuffer& events() const;
    [[nodiscard]] bool isDialogueActive() const;
    void cancelBuildingPlacement();

private:
    World::GameWorld m_world;
    ControlAssignments m_controls;
    SimulationPipeline m_simulation;
    SelectionState m_selection;
    BuildingPlacementState m_buildingPlacement;
    ResourceStockpile m_resources;
    GameplayEventBuffer m_frameEvents;
    IntentBuffer m_pendingIntents;
    ResourceAssignmentState m_resourceAssignment;
    DialogueSessionState m_dialogueSession;
    LevelFlowDefinition m_levelFlow;
    LevelProgressState m_levelProgress;
    LevelFlowSystem m_levelFlowSystem;
    bool m_loaded = false;
};
}
