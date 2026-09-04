#pragma once

#include "GameplayEvent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
// Consumes confirmed EntityDefeatedEvent facts and performs the event-driven
// removal of the defeated entity. It runs after combat resolution in the same
// frame so the collision view and snapshot no longer include the corpse.
// Removal stays authoritative gameplay; presentation only reacts to the death
// event (it never removes entities itself).
class DefeatedSystem
{
public:
    DefeatedSystem(
        CollisionWorld& collisionWorld,
        EntityRegistry& entities,
        ComponentRegistry& components);

    // Removes every defeated entity referenced by the event buffer.
    void apply(const GameplayEventBuffer& events);

private:
    void removeDefeated(EntityId id);

    CollisionWorld& m_collisionWorld;
    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
};
}
