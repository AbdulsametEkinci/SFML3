#pragma once

#include "GameplayIntent.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Converts navigation's path tangent into the one final combat MoveIntent.
// It smooths that direction but never chooses a target or destination.
class CombatSteeringSystem
{
public:
    void resolve(
        World::GameWorld& world,
        float dt,
        IntentBuffer& outIntents) const;
};
}
