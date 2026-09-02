#include "PawnWorkSystem.hpp"

#include "ResourceOrderAcquirer.hpp"
#include "WorkerOrderExecutor.hpp"

namespace Gameplay
{
void PawnWorkSystem::collect(
    EntityRegistry& entities,
    ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    Navigation::System& navigation,
    Navigation::System& routeQualification,
    float dt,
    ResourceAssignmentState& assignment,
    IntentBuffer& outIntents) const
{
    WorkerOrderExecutionContext execution{
        entities,
        components,
        navigationGrid,
        collisionWorld,
        navigation,
        routeQualification,
        dt,
        assignment,
        outIntents,
    };
    const WorkerOrderExecutor executor;

    // Target discovery/re-evaluation is intentionally staggered: at most one
    // worker performs the registry/ramp-cost scan in a frame. A worker that
    // is physically committed to a ramp keeps its order until it clears it.
    for (const EntityId& id : entities.ids())
    {
        if (!components.getPawn(id) || !components.getWorker(id) ||
            !components.getOrder(id))
        {
            continue;
        }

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
        entities,
        components,
        navigationGrid,
        collisionWorld,
        navigation,
        routeQualification,
        dt,
        assignment);

    for (const EntityId& id : entities.ids())
    {
        if (!components.getPawn(id) || !components.getWorker(id) ||
            !components.getOrder(id))
        {
            continue;
        }

        if (executor.execute(id, components, execution) ==
                WorkerOrderExecutionResult::NeedsAcquisition &&
            components.getWorker(id)->targetRecheckRemaining <= 0.0f)
        {
            assignment.enqueue(id);
        }
    }

}
}
