#pragma once

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Input
{
// Semantic input for one simulation frame. Gameplay consumes intent and does
// not know which keyboard key, controller button, or platform event produced
// it.
struct InputSnapshot
{
    sf::Vector2f primaryMovement;
    sf::Vector2f debugUnitMovement;
    sf::Vector2f archerMovement;
    bool primaryAttackPressed = false;
    bool primaryDefenceHeld = false;
    bool primaryInteractPressed = false;
    bool debugUnitAttackPressed = false;
    bool debugUnitDefenceHeld = false;
    bool archerAttackPressed = false;
    bool toggleDebugPressed = false;
    std::optional<int> primaryLevelOverride;
};
}
