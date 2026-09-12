#pragma once

#include <SFML/System/Vector2.hpp>

namespace Gameplay::ProjectileTrajectory
{
// Authoritative 2D ballistic path. Presentation samples exactly the same
// curve, while ProjectileSystem sweeps its frame-to-frame segments.
[[nodiscard]] inline sf::Vector2f positionAt(
    sf::Vector2f start,
    sf::Vector2f target,
    float arcHeight,
    float progress)
{
    return start + (target - start) * progress +
           sf::Vector2f{
               0.0f,
               -4.0f * arcHeight * progress * (1.0f - progress),
           };
}

[[nodiscard]] inline sf::Vector2f tangentAt(
    sf::Vector2f start,
    sf::Vector2f target,
    float arcHeight,
    float progress)
{
    return target - start +
           sf::Vector2f{
               0.0f,
               -4.0f * arcHeight + 8.0f * arcHeight * progress,
           };
}
}
