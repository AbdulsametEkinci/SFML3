#include "PawnWorkSystem.hpp"

#include "ResourceOrderAcquirer.hpp"

#include <vector>

namespace Gameplay
{
void PawnWorkSystem::collect(WorkerOrderExecutionContext& execution) const
{
    EntityRegistry& entities = execution.entities;
    ComponentRegistry& components = execution.components;
    ResourceAssignmentState& assignment = execution.assignment;
    const float dt = execution.dt;
    const WorkerOrderExecutor executor;

    // Snapshot the worker set once. Acquisition is staggered (at most one
    // worker performs the registry/ramp-cost scan per frame), but every worker
    // still gets its per-frame navigation/recheck update followed by order
    // execution. Filtering once and reusing the list keeps those two passes
    // off the full registry walk. A worker physically committed to a ramp
    // keeps its order until it clears it.
    std::vector<EntityId> workers;
    workers.reserve(entities.size());
    for (const EntityId& id : entities.ids())
    {
        if (!components.getPawn(id) || !components.getWorker(id) ||
            !components.getOrder(id))
        {
            continue;
        }
        workers.push_back(id);

        if (components.getNavigationAgent(id))
        {
            components.getNavigationAgent(id)->update(dt);
        }
        if (PendingResourceRouteValidation* validation =
                assignment.targetValidation(id))
        {
            validation->probeAgent.update(dt);
        }

        components.getWorker(id)->updateTargetRecheck(dt);
        const bool hasOrder = !components.getOrder(id)->empty();
        const bool mayRetarget =
            hasOrder &&
            components.getWorker(id)->phase == WorkerPhase::MovingToTarget &&
            components.getWorker(id)->targetRecheckRemaining <= 0.0f &&
            !components.getRampTraversal(id)->activeRampId &&
            (!components.getNavigationAgent(id) ||
             !components.getNavigationAgent(id)->isRampTransitioning());
        const bool mayAcquire =
            !hasOrder &&
            components.getWorker(id)->targetRecheckRemaining <= 0.0f;
        if (assignment.isValidatingTarget(id) ||
            mayAcquire || mayRetarget)
        {
            assignment.enqueue(id);
        }
    }

    (void)ResourceOrderAcquirer{}.acquireNext(
        execution.entities,
        execution.components,
        execution.navigationGrid,
        execution.collisionWorld,
        execution.navigation,
        execution.routeQualification,
        execution.dt,
        execution.assignment);

    for (const EntityId id : workers)
    {
        if (executor.execute(id, components, execution) ==
                WorkerOrderExecutionResult::NeedsAcquisition &&
            components.getWorker(id)->targetRecheckRemaining <= 0.0f)
        {
            assignment.enqueue(id);
        }
    }

}
}
