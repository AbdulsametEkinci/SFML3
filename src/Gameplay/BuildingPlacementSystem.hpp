#pragma once

#include "BuildingPlacementState.hpp"
#include "BuildingPlacementValidator.hpp"
#include "GameplayIntent.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
class WorkerOrderTransitions;
class BuildingPlacementSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        World::GameWorld& world,
        BuildingPlacementState& state,
        const WorkerOrderTransitions& transitions) const;

    [[nodiscard]] bool canBuild(
        const World::GameWorld& world,
        const BuildingPlacementState& state) const;

private:
    BuildingPlacementValidator m_validator;
};
}
