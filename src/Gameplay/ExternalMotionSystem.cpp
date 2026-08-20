#include "ExternalMotionSystem.hpp"

#include "../Entity/BaseEntity.hpp"

namespace Gameplay
{
ExternalMotionSystem::ExternalMotionSystem(
    const CollisionWorld& collisionWorld)
    : m_movementResolver(collisionWorld)
{
}

void ExternalMotionSystem::update(
    EntityRegistry& entities,
    float dt) const
{
    if (dt <= 0.0f)
    {
        return;
    }

    for (EntityRegistry::Record& record : entities.records())
    {
        BaseEntity* actor = record.entity.get();
        if (!actor || !actor->knockback() ||
            !actor->knockback()->active())
        {
            continue;
        }

        const sf::Vector2f displacement =
            actor->knockback()->nextDisplacement(dt);
        if (displacement.x != 0.0f || displacement.y != 0.0f)
        {
            (void)m_movementResolver.move(
                *actor,
                displacement / dt,
                dt);
        }
        actor->knockback()->advance(dt);
        if (!actor->knockback()->active())
        {
            actor->knockback().reset();
        }
    }
}
}
