#include "MovementSystem.hpp"

#include "CollisionBodyAdapter.hpp"

#include <cmath>

namespace
{
sf::Vector2f clampDirection(sf::Vector2f direction)
{
    const float length = std::sqrt(
        direction.x * direction.x + direction.y * direction.y);
    return length > 1.0f ? direction / length : direction;
}
}

namespace Gameplay
{
MovementSystem::MovementSystem(CollisionWorld& collisionWorld)
    : m_collisionWorld(collisionWorld),
      m_movementResolver(collisionWorld)
{
}

void MovementSystem::apply(
    const IntentBuffer& intents,
    EntityRegistry& entities,
    float dt) const
{
    for (const Intent& intent : intents)
    {
        const auto* movement = std::get_if<MoveIntent>(&intent);
        if (!movement)
        {
            continue;
        }

        BaseEntity* actor = entities.find(movement->actor);
        if (!actor)
        {
            continue;
        }
        std::optional<MotionComponent>& motion = actor->motion();
        if (!motion || motion->speed <= 0.0f)
        {
            continue;
        }
        const bool hasKnockback =
            actor->knockback() && actor->knockback()->active();
        if (hasKnockback || actor->action().state() != ActionState::None)
        {
            motion->velocity = {};
            continue;
        }

        const sf::Vector2f velocity =
            clampDirection(movement->direction) *
            motion->speed;
        motion->velocity = velocity;
        actor->facing().face(velocity);
        if (dt > 0.0f &&
            (velocity.x != 0.0f || velocity.y != 0.0f))
        {
            const MovementResolution resolution =
                m_movementResolver.move(
                    CollisionBodyAdapter::fromEntity(
                        movement->actor,
                        *actor),
                    velocity,
                    dt);
            CollisionBodyAdapter::applyMovement(resolution, *actor);
            m_collisionWorld.updateBody(
                CollisionBodyAdapter::fromEntity(
                    movement->actor,
                    *actor));
        }
    }
}
}
