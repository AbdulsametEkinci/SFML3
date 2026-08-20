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
    float dt) const
{
    const sf::Vector2f initialPosition = entity.transform().position;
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

    const auto applyProjection =
        [this, &entity](sf::Vector2f motion, bool allowCorrection)
    {
        const sf::Vector2f previous = entity.transform().position;
        const CollisionProjection projection =
            m_collisionWorld.projectPosition(entity, previous + motion);
        if (!projection.valid ||
            (!allowCorrection && projection.corrected))
        {
            return false;
        }

        entity.transform().position = projection.position;
        m_collisionWorld.positionAccepted(entity, previous);
        return true;
    };

    for (int index = 0; index < stepCount; ++index)
    {
        if (applyProjection(step, true))
        {
            continue;
        }

        // Conservative recovery for a corner that cannot be resolved in the
        // projection iteration budget.
        applyProjection({step.x, 0.0f}, true);
        applyProjection({0.0f, step.y}, true);
    }
    return entity.transform().position - initialPosition;
}
