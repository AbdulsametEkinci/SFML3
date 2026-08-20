#pragma once

#include <SFML/System/Vector2.hpp>

#include <algorithm>

struct MotionComponent
{
    explicit MotionComponent(float movementSpeed = 0.0f)
        : speed(std::max(movementSpeed, 0.0f))
    {
    }

    float speed = 0.0f;
    sf::Vector2f velocity;
};
