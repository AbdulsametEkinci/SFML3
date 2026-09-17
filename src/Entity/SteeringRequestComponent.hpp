#pragma once

#include <SFML/System/Vector2.hpp>

#include <cstdint>

// One-frame locomotion request produced by navigation. It is data only;
// CombatSteeringSystem is the sole owner of direction filtering and MoveIntent.
struct SteeringRequestComponent
{
    std::uint64_t ownerOrderId = 0;
    sf::Vector2f direction;
    float speedMultiplier = 1.0f;
    bool active = false;
};
