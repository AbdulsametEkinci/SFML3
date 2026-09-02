#include "WorkerOrderState.hpp"

namespace Gameplay
{
void resetWorkerOrderState(
    EntityId workerId,
    ComponentRegistry& components,
    WorkerNavigationReset navigationReset)
{
    if (components.getWorker(workerId))
    {
        components.getWorker(workerId)->reset();
    }
    if (components.getOrder(workerId))
    {
        components.getOrder(workerId)->clear();
    }
    if (!components.getNavigationAgent(workerId))
    {
        return;
    }

    switch (navigationReset)
    {
    case WorkerNavigationReset::Preserve:
        break;
    case WorkerNavigationReset::ClearRoute:
        if (components.getNavigationAgent(workerId)->isRampTransitioning())
        {
            components.getNavigationAgent(workerId)->clearDestination();
        }
        else
        {
            components.getNavigationAgent(workerId)->clearRoute();
        }
        break;
    case WorkerNavigationReset::ClearAll:
        if (components.getNavigationAgent(workerId)->isRampTransitioning())
        {
            components.getNavigationAgent(workerId)->clearDestination();
            components.getNavigationAgent(workerId)->rejectedDestinations.clear();
            components.getNavigationAgent(workerId)->rejectedDestinationRetryRemaining =
                0.0f;
            components.getNavigationAgent(workerId)->rampCostOverrides.clear();
        }
        else
        {
            components.getNavigationAgent(workerId)->clear();
        }
        break;
    }
}
}
