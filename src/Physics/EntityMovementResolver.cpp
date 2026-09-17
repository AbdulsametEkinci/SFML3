#include "EntityMovementResolver.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float maximumStep = 8.0f;
}

EntityMovementResolver::EntityMovementResolver(
    CollisionWorld& collisionWorld)
    : m_collisionWorld(collisionWorld)
{
}

MovementResolution EntityMovementResolver::move(
    CollisionBodyView body,
    sf::Vector2f velocity,
    float dt) const
{
    const sf::Vector2f initialPosition = body.position;
    if (dt <= 0.0f)
    {
        return {
            body.position,
            {},
            {body.level, body.activeRampId, body.rampDirection},
        };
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
        [this, &body](sf::Vector2f motion)
    {
        const CollisionProjection projection =
            m_collisionWorld.projectPosition(
                {body, body.position + motion});
        if (!projection.valid)
        {
            return false;
        }

        body.position = projection.position;
        body.level = projection.ramp.level;
        body.activeRampId = projection.ramp.activeRampId;
        body.rampDirection = projection.ramp.direction;
        return true;
    };

    for (int index = 0; index < stepCount; ++index)
    {
        if (applyProjection(step))
        {
            continue;
        }

        // Conservative recovery for a corner that cannot be resolved in the
        // projection iteration budget.
        (void)applyProjection({step.x, 0.0f});
        (void)applyProjection({0.0f, step.y});
    }

    return {
        body.position,
        body.position - initialPosition,
        {body.level, body.activeRampId, body.rampDirection},
    };
}
