#include "WorkerOrderState.hpp"
#include "../Navigation/NavigationSystem.hpp"

namespace Gameplay
{
void WorkerOrderTransitions::end(EntityId workerId, WorkerOrderEnd reason) const
{
    m_navigation.cancel(workerId);
    m_qualification.cancel(workerId);
    m_assignment.releaseWorker(workerId);
    m_acquisitions.remove(workerId);
    if (auto* order = m_components.getOrder(workerId)) order->clear();
    if (auto* worker = m_components.getWorker(workerId))
    {
        if (reason == WorkerOrderEnd::UserCommand || !worker->cycle.swinging())
            worker->stopWork();
        worker->isMoving = false;
        worker->scheduleTargetRecheck(0.0f);
    }
    if (auto* agent = m_components.getNavigationAgent(workerId))
    {
        if (agent->isRampTransitioning()) agent->clearDestination();
        else agent->clearRoute();
        // Navigation owns retry exclusions; ordinary order changes retain them.
    }
}

void WorkerOrderTransitions::replace(
    EntityId worker, AgentOrder order, WorkerOrderEnd reason) const
{
    end(worker, reason);
    if (auto* orders = m_components.getOrder(worker)) orders->replace(std::move(order));
}
}
