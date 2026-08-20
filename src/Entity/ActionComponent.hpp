#pragma once

#include "FacingComponent.hpp"

enum class ActionState
{
    None,
    Attacking,
};

// Gameplay-owned action lifecycle. Animation samples this state but does not
// decide when an action starts, locks movement, or completes.
class ActionComponent
{
public:
    [[nodiscard]] bool startAttack(
        float duration,
        HorizontalFacing facing,
        FacingDirection direction);
    void update(float dt);

    [[nodiscard]] ActionState state() const;
    [[nodiscard]] float elapsed() const;
    [[nodiscard]] HorizontalFacing facing() const;
    [[nodiscard]] FacingDirection direction() const;

private:
    ActionState m_state = ActionState::None;
    float m_elapsed = 0.0f;
    float m_duration = 0.0f;
    HorizontalFacing m_facing = HorizontalFacing::Right;
    FacingDirection m_direction = FacingDirection::Right;
};
