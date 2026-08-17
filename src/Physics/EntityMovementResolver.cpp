#include "EntityMovementResolver.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float maximumStep = 8.0f;
}

EntityMovementResolver::EntityMovementResolver(
    const CollisionWorld& collisionWorld)
    : m_collisionWorld(collisionWorld)
{
}

sf::Vector2f EntityMovementResolver::move(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    MovementCollisionResponse response) const
{
    const sf::Vector2f initialPosition = entity.getPosition();
    if (dt <= 0.0f)
    {
        return {};
    }

    const sf::Vector2f displacement = velocity * dt;
    const float longestAxis =
        std::max(std::abs(displacement.x), std::abs(displacement.y));
    const int stepCount = std::max(
        1,
        static_cast<int>(std::ceil(longestAxis / maximumStep)));
    const sf::Vector2f step =
        displacement / static_cast<float>(stepCount);

    for (int index = 0; index < stepCount; ++index)
    {
        if (response == MovementCollisionResponse::Stop)
        {
            const sf::Vector2f candidate = entity.getPosition() + step;
            if (!m_collisionWorld.canOccupy(entity, candidate))
            {
                return entity.getPosition() - initialPosition;
            }

            const sf::Vector2f previous = entity.getPosition();
            entity.setPosition(candidate);
            m_collisionWorld.positionAccepted(entity, previous);
            continue;
        }

        sf::Vector2f candidate = entity.getPosition();
        candidate.x += step.x;
        if (m_collisionWorld.canOccupy(entity, candidate))
        {
            const sf::Vector2f previous = entity.getPosition();
            entity.setPosition(candidate);
            m_collisionWorld.positionAccepted(entity, previous);
        }

        candidate = entity.getPosition();
        candidate.y += step.y;
        if (m_collisionWorld.canOccupy(entity, candidate))
        {
            const sf::Vector2f previous = entity.getPosition();
            entity.setPosition(candidate);
            m_collisionWorld.positionAccepted(entity, previous);
        }
    }
    return entity.getPosition() - initialPosition;
}
