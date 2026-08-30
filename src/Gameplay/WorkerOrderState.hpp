#pragma once

#include "../Entity/BaseEntity.hpp"

namespace Gameplay
{
enum class WorkerNavigationReset
{
    Preserve,
    ClearRoute,
    ClearAll,
};

// Clears the persistent order and its FSM state together. Callers explicitly
// choose how much navigation-agent state to retain so an unreachable-target
// rejection is not accidentally erased during normal re-acquisition.
void resetWorkerOrderState(
    BaseEntity& worker,
    WorkerNavigationReset navigationReset);
}
