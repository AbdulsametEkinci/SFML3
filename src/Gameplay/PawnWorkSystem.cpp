#include "WorkerExecutionContext.hpp"
#include "PawnWorkSystem.hpp"
#include "PawnWorkPolicy.hpp"
#include "ResourceOrderAcquirer.hpp"
#include "BuildingWorkQuery.hpp"

#include <vector>

namespace Gameplay
{
void PawnWorkSystem::collect(WorkerOrderExecutionContext& execution) const
{
    auto& entities = execution.entities;
    auto& components = execution.components;
    auto& assignment = execution.assignment;
    std::vector<EntityId> workers;
    workers.reserve(entities.size());

    for (const EntityId id : entities.ids())
    {
        if (!components.getPawn(id) || !components.getWorker(id) ||
            !components.getWorkerInventory(id) || !components.getOrder(id)) continue;
        workers.push_back(id);
        auto& worker = *components.getWorker(id);
        if (auto* agent = components.getNavigationAgent(id)) agent->update(execution.dt);
        if (auto* validation = assignment.targetValidation(id))
            validation->probeAgent.update(execution.dt);
        worker.updateTargetRecheck(execution.dt);
        if (worker.cycle.swinging()) continue;

        auto& orders = *components.getOrder(id);
        const auto job = components.getPawn(id)->job;
        const bool deliver = PawnWorkPolicy::shouldDeliver(job,
            *components.getWorkerInventory(id));
        if (deliver && !orders.empty() && !orders.get<DeliverInventoryOrder>())
            execution.transitions.end(id, WorkerOrderEnd::Completed);

        const auto* agent = components.getNavigationAgent(id);
        const bool mayRetarget = orders.get<GatherResourceOrder>() &&
            worker.isMoving && worker.targetRecheckRemaining <= 0.0f &&
            components.getRampTraversal(id) &&
            !components.getRampTraversal(id)->activeRampId &&
            (!agent || !agent->isRampTransitioning());
        const bool hasJob = job == PawnJob::Builder || resourceWorkStrategy(job);
        if (assignment.isValidatingTarget(id) || mayRetarget ||
            (hasJob && orders.empty() && worker.targetRecheckRemaining <= 0.0f))
            execution.acquisitions.enqueue(id);
    }

    // One discovery per frame, shared fairly by resource/build/delivery jobs.
    if (const auto next = execution.acquisitions.take())
    {
        const EntityId id = *next;
        if (entities.contains(id) && components.getWorker(id) &&
            components.getPawn(id) && components.getOrder(id) &&
            components.getWorkerInventory(id) && !components.getWorker(id)->cycle.swinging())
        {
            auto& worker = *components.getWorker(id);
            const auto job = components.getPawn(id)->job;
            const bool deliver = PawnWorkPolicy::shouldDeliver(job,
                *components.getWorkerInventory(id));
            if (job == PawnJob::Builder || deliver)
            {
                if (components.getOrder(id)->empty())
                {
                    const EntityId target = deliver
                        ? BuildingWorkQueries::nearestCastle(id, entities, components)
                        : BuildingWorkQueries::nearestConstruction(id, entities, components);
                    if (target)
                    {
                        AgentOrder order = deliver
                            ? AgentOrder{DeliverInventoryOrder{target}}
                            : AgentOrder{ConstructBuildingOrder{target}};
                        execution.transitions.replace(id, std::move(order), WorkerOrderEnd::Completed);
                    }
                    else worker.scheduleTargetRecheck(PawnWorkPolicy::retryDelay);
                }
            }
            else if (resourceWorkStrategy(job))
            {
                const auto result = ResourceOrderAcquirer{}.acquire(id,
                    entities, components, execution.navigationGrid, execution.collisionWorld,
                    execution.navigation, execution.routeQualification, execution.dt,
                    assignment, execution.transitions);
                if (result == ResourceOrderAcquisitionResult::NoWorkAvailable &&
                    PawnWorkPolicy::shouldDeliverPartialLoad(
                        job, *components.getWorkerInventory(id)))
                {
                    const EntityId castle = BuildingWorkQueries::nearestCastle(
                        id, entities, components);
                    if (castle)
                    {
                        execution.transitions.replace(id,
                            AgentOrder{DeliverInventoryOrder{castle}},
                            WorkerOrderEnd::Completed);
                    }
                    else
                    {
                        worker.scheduleTargetRecheck(PawnWorkPolicy::retryDelay);
                    }
                }
                else if (result == ResourceOrderAcquisitionResult::PendingSearch &&
                    worker.targetRecheckRemaining <= 0.0f)
                    execution.acquisitions.enqueue(id);
            }
        }
    }

    for (const EntityId id : workers)
        WorkerOrderExecutor{}.execute(id, execution);
}
}
