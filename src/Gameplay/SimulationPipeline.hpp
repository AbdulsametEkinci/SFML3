#pragma once

#include "AiIntentSystem.hpp"
#include "ControlAssignments.hpp"
#include "BuildingPlacementState.hpp"
#include "PlayerIntentSystem.hpp"
#include "SelectionState.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Defines the authoritative order of one simulation frame.
class SimulationPipeline
{
public:
    void initialize(const World::GameWorld& world);
    void update(
        World::GameWorld& world,
        const ControlAssignments& controls,
        const Input::InputSnapshot& input,
        const IntentBuffer& externalIntents,
        SelectionState& selection,
        BuildingPlacementState& buildingPlacement,
        float dt);

private:
    PlayerIntentSystem m_playerIntents;
    AiIntentSystem m_aiIntents;
};
}
