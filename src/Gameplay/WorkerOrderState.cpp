#include "WorkerOrderState.hpp"

namespace Gameplay
{
void resetWorkerOrderState(
    BaseEntity& worker,
    WorkerNavigationReset navigationReset)
{
    if (worker.worker())
    {
        worker.worker()->reset();
    }
    if (worker.orders())
    {
        worker.orders()->clear();
    }
    if (!worker.navigationAgent())
    {
        return;
    }

    switch (navigationReset)
    {
    case WorkerNavigationReset::Preserve:
        break;
    case WorkerNavigationReset::ClearRoute:
        if (worker.navigationAgent()->isRampTransitioning())
        {
            worker.navigationAgent()->clearDestination();
        }
        else
        {
            worker.navigationAgent()->clearRoute();
        }
        break;
    case WorkerNavigationReset::ClearAll:
        if (worker.navigationAgent()->isRampTransitioning())
        {
            worker.navigationAgent()->clearDestination();
            worker.navigationAgent()->rejectedDestinations.clear();
            worker.navigationAgent()->rejectedDestinationRetryRemaining =
                0.0f;
            worker.navigationAgent()->rampCostOverrides.clear();
        }
        else
        {
            worker.navigationAgent()->clear();
        }
        break;
    }
}
}
