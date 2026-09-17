#pragma once

#include <SFML/System/Vector2.hpp>

enum class HorizontalFacing
{
    Right,
    Left,
};

enum class FacingDirection
{
    Right,
    DownRight,
    Down,
    DownLeft,
    Left,
    UpLeft,
    Up,
    UpRight,
};

[[nodiscard]] sf::Vector2f facingDirectionVector(
    FacingDirection direction);
[[nodiscard]] FacingDirection facingDirectionFromVector(
    sf::Vector2f direction);

// Gameplay-owned orientation. Animation samples this state but never decides
// which direction an entity is facing.
class FacingComponent
{
public:
    void face(sf::Vector2f direction);
    // AI steering often fluctuates around an eight-way sector boundary.
    // Keep the current visual direction until the requested heading clears
    // that boundary by a small margin.
    void faceStable(
        sf::Vector2f direction,
        float hysteresisRadians = 0.174532925f);

    [[nodiscard]] HorizontalFacing horizontal() const;
    [[nodiscard]] FacingDirection direction() const;

private:
    HorizontalFacing m_horizontal = HorizontalFacing::Right;
    FacingDirection m_direction = FacingDirection::Right;
};
