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
    ComponentRegistry& components,
    float dt) const
{
    for (const Intent& intent : intents)
    {
        const auto* movement = std::get_if<MoveIntent>(&intent);
        if (!movement)
        {
            continue;
        }
        if (!entities.contains(movement->actor))
        {
            continue;
        }
        MotionComponent* motion = components.getMotion(movement->actor);
        if (!motion || motion->speed <= 0.0f)
        {
            continue;
        }

        const KnockbackComponent* knockback =
            components.getKnockback(movement->actor);
        const bool hasKnockback =
            knockback && knockback->active();
        const ActionComponent* action =
            components.getAction(movement->actor);
        if (hasKnockback || (action && action->state() != ActionState::None))
        {
            motion->velocity = {};
            continue;
        }

        const sf::Vector2f velocity =
            clampDirection(movement->direction) *
            motion->speed;
        motion->velocity = velocity;
        if (FacingComponent* facing =
                components.getFacing(movement->actor))
        {
            facing->face(velocity);
        }
        if (dt > 0.0f &&
            (velocity.x != 0.0f || velocity.y != 0.0f))
        {
            const MovementResolution resolution =
                m_movementResolver.move(
                    CollisionBodyAdapter::fromEntity(
                        movement->actor, components),
                    velocity,
                    dt);
            CollisionBodyAdapter::applyMovement(
                resolution, components, movement->actor);
            m_collisionWorld.updateBody(
                CollisionBodyAdapter::fromEntity(
                    movement->actor, components));
        }
    }
}
}
