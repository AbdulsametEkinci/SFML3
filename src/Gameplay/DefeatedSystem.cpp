#include "DefeatedSystem.hpp"

#include "../Entity/ResourceSourceComponent.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Gameplay
{
DefeatedSystem::DefeatedSystem(
    CollisionWorld& collisionWorld,
    World::Registry& registry,
    World::EntityCommandBuffer& structuralCommands)
    : m_collisionWorld(collisionWorld),
      m_registry(registry),
      m_structuralCommands(structuralCommands)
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
    ComponentRegistry& components = m_registry.components();
    // Resources that remain in the world when depleted (for example a felled
    // tree that is replaced by a stump) must not be removed here. Their
    // depletion is the harvest system's decision; removal is only valid for
    // entities that actually leave the world. Guard against an entity already
    // removed this frame by another confirmed fact (for example a resource
    // depletion policy); remove is idempotent.
    if (const ResourceSourceComponent* resource =
            components.getResourceSource(id))
    {
        if (resource->depletionPolicy() ==
            ResourceDepletionPolicy::RemainInWorld)
        {
            return;
        }
    }
    if (m_registry.valid(id))
    {
        m_collisionWorld.removeBody(id);
        m_structuralCommands.destroy(id);
    }
}
}
