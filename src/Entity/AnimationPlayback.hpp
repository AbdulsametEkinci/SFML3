#pragma once

#include <SFML/System/Vector2.hpp>

namespace Animation
{
enum class MotionState
{
    Idle,
    Moving
};

// Gameplay-owned walk/action clock. Animation samples this state but does not
// decide when movement starts or stops.
//
// The walk cadence lives here - the animation owner - not in the audio layer:
// while Moving, this clock counts off an audio-footstep each time its run-lap
// reaches a foot-strike moment. EntityStateSystem drains the latch into a
// FootstepCue, so audio never has to re-derive footsteps from raw clocks.
class Playback
{
public:
    void update(float dt, sf::Vector2f velocity);

    [[nodiscard]] MotionState motionState() const;
    [[nodiscard]] float stateElapsed() const;

    // True once per foot-strike since the last call. The walker fires an
    // immediate first step when the walk begins, then one per stride while it
    // runs. Draining clears the latch.
    [[nodiscard]] bool consumeFootstep();

private:
    MotionState m_motionState = MotionState::Idle;
    float m_stateElapsed = 0.0f;
    float m_strideAccumulator = 0.0f;
    bool m_footstepPending = false;
};
}