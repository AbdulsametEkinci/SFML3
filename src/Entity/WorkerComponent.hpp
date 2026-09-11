#pragma once

#include "WorkCycle.hpp"
#include <algorithm>

// Work execution and acquisition scheduling are independent lifetimes.
struct WorkerComponent
{
    WorkCycle cycle;
    bool isMoving = false;
    float targetRecheckRemaining = 0.0f;

    void updateTargetRecheck(float dt)
    {
        targetRecheckRemaining = std::max(
            targetRecheckRemaining - std::max(dt, 0.0f), 0.0f);
    }
    void scheduleTargetRecheck(float delay)
    {
        targetRecheckRemaining = std::max(delay, 0.0f);
    }
    void stopWork()
    {
        cycle.cancel();
        isMoving = false;
    }
    void reset()
    {
        stopWork();
        targetRecheckRemaining = 0.0f;
    }
};
