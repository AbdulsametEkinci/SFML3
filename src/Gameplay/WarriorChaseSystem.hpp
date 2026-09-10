#pragma once

#include "ControlAssignments.hpp"
#include "GameplayIntent.hpp"
#include "../World/GameWorld.hpp"

namespace Gameplay
{
// Simple aggro command for warriors: whenever the Hero walks within
// `aggroRadius` pixels the warrior drops its idle patrol and walks the
// straightest (unpathfinding) line toward the Hero. Once the Hero is within
// the warrior's actual attack area it stops and attacks. Move intents are
// emitted per frame while the Hero is in aggro range; attack intents only
// while the Hero is inside the attack reach (so the warrior closes distance
// instead of attacking the air and freezing).
class WarriorChaseSystem
{
public:
    void collect(
        const World::GameWorld& world,
        const ControlAssignments& controls,
        IntentBuffer& outIntents) const;

private:
    static constexpr float kAggroRadius = 300.0f;
};
}