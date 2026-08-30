#include "PawnWorkSystem.hpp"

#include "ResourceOrderAcquirer.hpp"
#include "WorkerOrderExecutor.hpp"

namespace Gameplay
{
void PawnWorkSystem::collect(
    EntityRegistry& entities,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    Navigation::System& navigation,
    float dt,
    ResourceAssignmentState& assignment,
    IntentBuffer& outIntents) const
{
    WorkerOrderExecutionContext execution{
        entities,
        navigationGrid,
        collisionWorld,
        navigation,
        dt,
        assignment,
        outIntents,
    };
    const WorkerOrderExecutor executor;

    // Target discovery/re-evaluation is intentionally staggered: at most one
    // worker performs the registry/ramp-cost scan in a frame. A worker that
    // is physically committed to a ramp keeps its order until it clears it.
    for (const EntityRegistry::Record& record : entities.records())
    {
        BaseEntity* worker = record.entity.get();
        if (!worker || !worker->pawn() || !worker->worker() ||
            !worker->orders())
        {
            continue;
        }

        if (worker->navigationAgent())
        {
            worker->navigationAgent()->update(dt);
        }

        worker->worker()->updateTargetRecheck(dt);
        const bool hasOrder = !worker->orders()->empty();
        const bool mayRetarget =
            hasOrder &&
            worker->worker()->phase == WorkerPhase::MovingToTarget &&
            worker->worker()->targetRecheckRemaining <= 0.0f &&
            !worker->rampTraversal().activeRampId &&
            (!worker->navigationAgent() ||
             !worker->navigationAgent()->isRampTransitioning());
        if (!hasOrder || mayRetarget)
        {
            assignment.enqueue(record.id);
        }
    }

    (void)ResourceOrderAcquirer{}.acquireNext(
        entities,
        navigationGrid,
        collisionWorld,
        assignment);

    for (const EntityRegistry::Record& record : entities.records())
    {
        BaseEntity* worker = record.entity.get();
        if (!worker || !worker->pawn() || !worker->worker() ||
            !worker->orders())
        {
            continue;
        }

        if (executor.execute(record.id, *worker, execution) ==
            WorkerOrderExecutionResult::NeedsAcquisition)
        {
            assignment.enqueue(record.id);
        }
    }

}
}
