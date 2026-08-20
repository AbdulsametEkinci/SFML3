#pragma once

#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <variant>
#include <vector>

namespace Gameplay
{
// Intents describe requested gameplay outcomes. They contain no execution
// behavior and no entity pointers; systems decide whether each request is
// currently legal.
struct MoveIntent
{
    EntityId actor;
    sf::Vector2f direction;
};

struct AttackIntent
{
    EntityId actor;
    std::optional<sf::Vector2f> direction;
};

struct BuildIntent
{
    EntityId actor;
};

struct LevelOverrideIntent
{
    EntityId actor;
    int level = 0;
};

using Intent = std::variant<
    MoveIntent,
    AttackIntent,
    BuildIntent,
    LevelOverrideIntent>;
using IntentBuffer = std::vector<Intent>;
}
