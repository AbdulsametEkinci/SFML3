#pragma once

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

namespace Gameplay
{
struct RouteFollowerState
{
    std::vector<sf::Vector2f> points;
    std::size_t nextPoint = 0;
};

class RouteFollowerSystem
{
public:
    [[nodiscard]] sf::Vector2f movementDirection(
        RouteFollowerState& follower,
        sf::Vector2f position,
        float movementSpeed,
        float dt) const;
};
}
