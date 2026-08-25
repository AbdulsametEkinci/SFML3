#pragma once

#include "GameplayIntent.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class PawnWorkSystem
{
public:
    void collect(
        EntityRegistry& entities,
        const CollisionWorld& collisionWorld,
        float dt,
        IntentBuffer& outIntents) const;
};
}
