#include "RouteFollowerSystem.hpp"

#include <algorithm>
#include <cmath>

namespace Gameplay
{
sf::Vector2f RouteFollowerSystem::movementDirection(
    RouteFollowerState& follower,
    sf::Vector2f position,
    float movementSpeed,
    float dt) const
{
    constexpr float arrivalTolerance = 0.5f;
    if (dt <= 0.0f || movementSpeed <= 0.0f ||
        follower.points.empty())
    {
        return {};
    }

    for (std::size_t attempts = 0;
         attempts < follower.points.size();
         ++attempts)
    {
        const sf::Vector2f delta =
            follower.points[follower.nextPoint] - position;
        const float distance =
            std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (distance > arrivalTolerance)
        {
            const float requestedDistance =
                std::min(movementSpeed * dt, distance);
            return delta *
                   (requestedDistance / distance / dt / movementSpeed);
        }

        follower.nextPoint =
            (follower.nextPoint + 1) % follower.points.size();
    }
    return {};
}
}
