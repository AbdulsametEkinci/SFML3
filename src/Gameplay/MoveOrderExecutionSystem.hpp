#pragma once

#include "GameplayIntent.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Executes only strategic ground movement. Combat target selection remains in
// CombatAiIntentSystem, and locomotion remains in CombatNavigationSystem.
class MoveOrderExecutionSystem
{
public:
    void resolve(
        World::GameWorld& world,
        IntentBuffer& outIntents) const;
};
}
