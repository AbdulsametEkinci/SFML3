#pragma once

#include <SFML/System/Vector2.hpp>

// Remembers only the last accepted navigation direction. Small angular noise
// is ignored; real turns are applied immediately.
struct SteeringStateComponent
{
    sf::Vector2f stableDirection;
    bool hasStableDirection = false;
};
