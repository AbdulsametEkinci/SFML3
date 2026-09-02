#pragma once

#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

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
    EntityId workerId,
    ComponentRegistry& components,
    WorkerNavigationReset navigationReset);
}
