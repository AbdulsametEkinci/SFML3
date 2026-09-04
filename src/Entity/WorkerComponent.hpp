#pragma once

#include <algorithm>

// Worker work-loop sub-phase. This is intentionally only the "work" facet of
// a worker — what it is doing at its current target:
//   - Idle: no work happening (no target yet, still hunting, or the target
//     became unreachable/depleted). Plays the looping idle clip.
//   - Interacting: actively striking the source. Plays the interacting clip.
//   - Recovering: brief pause between strikes; today only the butcher (sheep)
//     drives it (a "1 strike -> 1 knife idle -> 1 strike" cadence). Plays the
//     idle clip but from the worker timer so it flashes fresh each strike.
// Physical locomotion ("is the worker moving to a target?") is tracked
// separately by WorkerComponent::isMoving, which the WorkerOrderExecutor
// writes when it decides a worker should walk. Keeping movement out of the
// sub-phase enum keeps animation (which consumes only this work facet plus a
// motion state) decoupled from navigation policy. Target hunting is the
// Idle sub-phase + targetRecheckRemaining, not an explicit value.
enum class WorkerSubPhase
{
    Idle,
    Interacting,
    Recovering,
};

struct WorkerComponent
{
    WorkerSubPhase subPhase = WorkerSubPhase::Idle;
    // True while the worker is walking to a target. Written each frame by the
    // WorkerOrderExecutor before movement applies; cleared when the worker
    // stops. Deliberately not derived from the navigation agent so the "am I
    // sending this worker to walk" decision stays with the order executor.
    bool isMoving = false;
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
        subPhase = WorkerSubPhase::Idle;
        isMoving = false;
        workElapsed = 0.0f;
        impactTriggered = false;
        targetRecheckRemaining = 0.0f;
    }
};
