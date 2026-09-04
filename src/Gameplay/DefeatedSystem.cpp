#include "DefeatedSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Gameplay
{
DefeatedSystem::DefeatedSystem(
    CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    ComponentRegistry& components)
    : m_collisionWorld(collisionWorld),
      m_entities(entities),
      m_components(components)
{
}

void DefeatedSystem::apply(const GameplayEventBuffer& events)
{
    for (const GameplayEvent& event : events)
    {
        const auto* defeated =
            std::get_if<EntityDefeatedEvent>(&event);
        if (defeated)
        {
            removeDefeated(defeated->target);
        }
    }
}

void DefeatedSystem::removeDefeated(EntityId id)
{
    // Resources that remain in the world when depleted (for example a felled
    // tree that is replaced by a stump) must not be removed here. Their
    // depletion is the harvest system's decision; removal is only valid for
    // entities that actually leave the world. Guard against an entity already
    // removed this frame by another confirmed fact (for example a resource
    // depletion policy); remove is idempotent.
    if (const ResourceSourceComponent* resource =
            m_components.getResourceSource(id))
    {
        if (resource->depletionPolicy() ==
            ResourceDepletionPolicy::RemainInWorld)
        {
            return;
        }
    }
    if (m_entities.contains(id))
    {
        CollisionBodyAdapter::remove(
            id,
            m_entities,
            m_components,
            m_collisionWorld);
    }
}
}
