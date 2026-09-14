#include "ExternalMotionSystem.hpp"

#include "CollisionBodyAdapter.hpp"

namespace Gameplay
{
ExternalMotionSystem::ExternalMotionSystem(
    CollisionWorld& collisionWorld)
    : m_collisionWorld(collisionWorld),
      m_movementResolver(collisionWorld)
{
}

void ExternalMotionSystem::update(
    World::Registry& registry,
    World::EntityCommandBuffer& structuralCommands,
    float dt) const
{
    if (dt <= 0.0f)
    {
        return;
    }

    ComponentRegistry& components = registry.components();
    components.each<KnockbackComponent>(
        [&](EntityId id, KnockbackComponent& knockback)
        {
        if (!knockback.active())
        {
            structuralCommands.erase<KnockbackComponent>(id);
            return;
        }

        const sf::Vector2f displacement = knockback.nextDisplacement(dt);
        if (displacement.x != 0.0f || displacement.y != 0.0f)
        {
            const MovementResolution resolution =
                m_movementResolver.move(
                    CollisionBodyAdapter::fromEntity(id, components),
                    displacement / dt,
                    dt);
            CollisionBodyAdapter::applyMovement(resolution, components, id);
            m_collisionWorld.updateBody(
                CollisionBodyAdapter::fromEntity(id, components));
        }
        knockback.advance(dt);
        if (!knockback.active())
        {
            structuralCommands.erase<KnockbackComponent>(id);
        }
        });
}
}
