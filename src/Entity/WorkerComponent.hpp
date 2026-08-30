#pragma once

#include <algorithm>

enum class WorkerPhase
{
    Idle,
    MovingToTarget,
    Interacting,
    Recovering,
};

struct WorkerComponent
{
    WorkerPhase phase = WorkerPhase::Idle;
    float workElapsed = 0.0f;
    bool impactTriggered = false;
    float targetRecheckRemaining = 0.0f;

    void updateTargetRecheck(float dt)
    {
        targetRecheckRemaining = std::max(
            targetRecheckRemaining - std::max(dt, 0.0f),
            0.0f);
    }

    void scheduleTargetRecheck(float delay)
    {
        targetRecheckRemaining = std::max(delay, 0.0f);
    }

    void reset()
    {
        phase = WorkerPhase::Idle;
        workElapsed = 0.0f;
        impactTriggered = false;
        targetRecheckRemaining = 0.0f;
    }
};
