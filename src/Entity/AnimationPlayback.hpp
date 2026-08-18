#pragma once

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Animation
{
enum class MotionState
{
    Idle,
    Moving
};

enum class HorizontalFacing
{
    Right,
    Left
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
    UpRight
};

enum class ActionState
{
    None,
    Attacking
};

class Playback
{
public:
    void update(float dt, sf::Vector2f velocity);
    void face(sf::Vector2f direction);
    [[nodiscard]] bool startAttack(
        float duration,
        std::optional<sf::Vector2f> inputDirection = std::nullopt);

    [[nodiscard]] MotionState motionState() const;
    [[nodiscard]] HorizontalFacing facing() const;
    [[nodiscard]] FacingDirection direction() const;
    [[nodiscard]] float stateElapsed() const;
    [[nodiscard]] ActionState actionState() const;
    [[nodiscard]] float actionElapsed() const;
    [[nodiscard]] HorizontalFacing actionFacing() const;
    [[nodiscard]] FacingDirection actionDirection() const;

private:
    MotionState m_motionState = MotionState::Idle;
    HorizontalFacing m_facing = HorizontalFacing::Right;
    FacingDirection m_direction = FacingDirection::Right;
    float m_stateElapsed = 0.0f;
    ActionState m_actionState = ActionState::None;
    float m_actionElapsed = 0.0f;
    float m_actionDuration = 0.0f;
    HorizontalFacing m_actionFacing = HorizontalFacing::Right;
    FacingDirection m_actionDirection = FacingDirection::Right;
};
}
