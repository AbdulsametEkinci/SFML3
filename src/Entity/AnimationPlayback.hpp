#pragma once

#include <SFML/System/Vector2.hpp>

namespace Animation
{
enum class MotionState
{
    Idle,
    Moving
};

class Playback
{
public:
    void update(float dt, sf::Vector2f velocity);

    [[nodiscard]] MotionState motionState() const;
    [[nodiscard]] float stateElapsed() const;

private:
    MotionState m_motionState = MotionState::Idle;
    float m_stateElapsed = 0.0f;
};
}
