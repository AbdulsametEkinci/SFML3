#pragma once

#include "../Entity/BaseEntity.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <variant>

struct MoveCommand
{
    BaseEntity* actor = nullptr;
    sf::Vector2f direction;
};

struct AttackCommand
{
    BaseEntity* actor = nullptr;
    std::optional<sf::Vector2f> direction;
};

struct KnockbackCommand
{
    BaseEntity* actor = nullptr;
};

struct BuildCommand
{
    BaseEntity* builder = nullptr;
};

using GameplayCommand =
    std::variant<MoveCommand, AttackCommand, KnockbackCommand, BuildCommand>;
