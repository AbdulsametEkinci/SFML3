#include "AnimationPlayback.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float movementEpsilon = 0.001f;
}

namespace Animation
{
void Playback::update(float dt, sf::Vector2f velocity)
{
    const float elapsed = std::max(dt, 0.0f);
    const bool moving =
        std::abs(velocity.x) > movementEpsilon ||
        std::abs(velocity.y) > movementEpsilon;
    const MotionState nextState =
        moving ? MotionState::Moving : MotionState::Idle;
    if (nextState != m_motionState)
    {
        m_motionState = nextState;
        m_stateElapsed = 0.0f;
    }
    else
    {
        m_stateElapsed += elapsed;
    }
}

MotionState Playback::motionState() const
{
    return m_motionState;
}

float Playback::stateElapsed() const
{
    return m_stateElapsed;
}
}
