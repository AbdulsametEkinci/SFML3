#pragma once

#include "GameplayEvent.hpp"
#include "../World/EntityCommandBuffer.hpp"
#include "../World/GameWorld.hpp"

class CollisionWorld;

namespace Gameplay
{
// Owns host-slot/occupant coordination. Prefabs only provide data and neither
// BuildingComponent nor Archer behavior knows that Tower uses this feature.
class GarrisonSystem
{
public:
    // Creates one configured defender after construction and pins all current
    // occupants to their host's authored slot transform.
    void update(
        World::GameWorld& world,
        CollisionWorld& collisionWorld) const;

    // Converts defeat facts into relationship cleanup. Entity destruction is
    // deferred through the shared structural command buffer.
    void handleDefeated(
        const GameplayEventBuffer& events,
        World::Registry& registry,
        CollisionWorld& collisionWorld,
        World::EntityCommandBuffer& structuralCommands) const;
};
}
