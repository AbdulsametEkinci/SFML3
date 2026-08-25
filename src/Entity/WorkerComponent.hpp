#pragma once

#include "../World/EntityId.hpp"

enum class WorkerPhase
{
    Idle,
    MovingToTarget,
    Interacting,
};

struct WorkerComponent
{
    WorkerPhase phase = WorkerPhase::Idle;
    EntityId target;
    float workElapsed = 0.0f;

    void reset()
    {
        phase = WorkerPhase::Idle;
        target = {};
        workElapsed = 0.0f;
    }
};
