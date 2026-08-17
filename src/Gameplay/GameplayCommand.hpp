#pragma once

#include "../Entity/BaseEntity.hpp"

#include <SFML/System/Vector2.hpp>

#include <variant>

struct MoveCommand
{
    BaseEntity* actor = nullptr;
    sf::Vector2f direction;
};

// AttackCommand and InteractCommand can be added here without changing the
// systems that produce movement intent.
using GameplayCommand = std::variant<MoveCommand>;
