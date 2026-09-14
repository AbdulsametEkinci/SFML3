#pragma once

#include "DefenceSystem.hpp"
#include "../World/Registry.hpp"

class CollisionWorld;

namespace Gameplay
{
// Synchronizes transient guard geometry into the immutable collision view and
// depenetrates hostile movers once when a guard becomes active.
class DefenceCollisionSystem
{
public:
    void apply(
        const DefenceTransitionBuffer& transitions,
        World::Registry& registry,
        CollisionWorld& collisionWorld) const;
};
}
