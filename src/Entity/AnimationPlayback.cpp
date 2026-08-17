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
        m_stateElapsed += std::max(dt, 0.0f);
    }

    if (velocity.x < -movementEpsilon)
    {
        m_facing = HorizontalFacing::Left;
    }
    else if (velocity.x > movementEpsilon)
    {
        m_facing = HorizontalFacing::Right;
    }
}

MotionState Playback::motionState() const
{
    return m_motionState;
}

HorizontalFacing Playback::facing() const
{
    return m_facing;
}

float Playback::stateElapsed() const
{
    return m_stateElapsed;
}
}
