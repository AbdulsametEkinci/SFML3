#include "MovementSystem.hpp"

#include "CollisionBodyAdapter.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

sf::Vector2f clampDirection(sf::Vector2f direction)
{
    const float length = std::sqrt(lengthSquared(direction));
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
    // Resolve one movement owner per actor. Equal authorities retain the most
    // recent request, while producer ordering cannot override a stronger
    // gameplay authority accidentally.
    std::vector<const MoveIntent*> resolvedMovements;
    resolvedMovements.reserve(intents.size());
    for (const Intent& intent : intents)
    {
        const auto* movement = std::get_if<MoveIntent>(&intent);
        if (!movement)
        {
            continue;
        }
        const auto existing = std::find_if(
            resolvedMovements.begin(),
            resolvedMovements.end(),
            [movement](const MoveIntent* candidate)
            {
                return candidate->actor == movement->actor;
            });
        if (existing == resolvedMovements.end())
        {
            resolvedMovements.push_back(movement);
        }
        else if (static_cast<int>(movement->authority) >=
                 static_cast<int>((*existing)->authority))
        {
            *existing = movement;
        }
    }

    for (const MoveIntent* movement : resolvedMovements)
    {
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

        sf::Vector2f desired = clampDirection(movement->direction);
        const bool aiControlled =
            components.getCombatAi(movement->actor) != nullptr;
        const float speedMultiplier = std::clamp(
            movement->speedMultiplier,
            0.0f,
            1.8f);
        const sf::Vector2f velocity =
            desired * motion->speed * speedMultiplier;
        motion->velocity = velocity;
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
        if (FacingComponent* facing =
                components.getFacing(movement->actor))
        {
            if (aiControlled)
            {
                // Face the requested route, not collision push-out. Physics
                // may correct position sideways, but it must not spin the
                // sprite away from its tactical destination.
                facing->faceStable(velocity, 0.087266463f);
            }
            else
            {
                facing->face(velocity);
            }
        }
    }
}
}
