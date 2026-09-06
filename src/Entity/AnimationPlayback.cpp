#include "AnimationPlayback.hpp"

#include <algorithm>
#include <cmath>

namespace Animation
{
namespace
{
// Time between foot-strike moments while an entity walks. The shared run
// animation is 6 frames x 0.1s; two evenly spaced footfalls per lap keep a
// natural stride. This cadence belongs to the animation domain so audio never
// re-derives footsteps from raw clocks.
constexpr float walkStrideSeconds = 0.30f;
constexpr float movementEpsilon = 0.001f;
}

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
        // Walk just started: fire the first footfall immediately so audio
        // reacts the same frame the run animation begins, then count off the
        // stride cadence below.
        m_motionState = nextState;
        m_stateElapsed = 0.0f;
        m_strideAccumulator = 0.0f;
        m_footstepPending = nextState == MotionState::Moving;
        return;
    }

    m_stateElapsed += elapsed;
    if (m_motionState != MotionState::Moving)
    {
        return;
    }

    // Keep the residual fraction across laps so the cadence stays stable and
    // never drifts as long as the entity keeps running.
    m_strideAccumulator += elapsed;
    while (m_strideAccumulator >= walkStrideSeconds)
    {
        m_strideAccumulator -= walkStrideSeconds;
        m_footstepPending = true;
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

bool Playback::consumeFootstep()
{
    const bool footstep = m_footstepPending;
    m_footstepPending = false;
    return footstep;
}
}