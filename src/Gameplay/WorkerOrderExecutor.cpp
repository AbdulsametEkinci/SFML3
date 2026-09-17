#include "WorkerExecutionContext.hpp"
#include "WorkerOrderExecutor.hpp"
#include "WorkerTaskExecutors.hpp"
#include "WorkerApproach.hpp"
#include "PawnWorkPolicy.hpp"

namespace Gameplay
{
void WorkerOrderExecutor::execute(EntityId worker,
    WorkerOrderExecutionContext& context) const
{
    auto& components = context.components;
    auto& state = *components.getWorker(worker);
    auto& orders = *components.getOrder(worker);
    // An automatic end has already released its target. Finish the action alone.
    const bool deliveringNext = PawnWorkPolicy::shouldDeliver(
        components.getPawn(worker)->job,
        *components.getWorkerInventory(worker),
        context.workCatalog);
    if (state.cycle.swinging() && (orders.empty() || deliveringNext))
    {
        state.cycle.finish(context.dt);
        state.isMoving = false;
        context.outIntents.emplace_back(
            MoveIntent{
                worker,
                {},
                1.0f,
                MoveIntentAuthority::WorkerOrder,
            });
    }
    else if (const auto* gather = orders.get<GatherResourceOrder>())
        GatherOrderExecutor{}.execute(worker, *gather, context);
    else if (const auto* build = orders.get<ConstructBuildingOrder>())
        ConstructionOrderExecutor{}.execute(worker, *build, context);
    else if (const auto* delivery = orders.get<DeliverInventoryOrder>())
        DeliveryOrderExecutor{}.execute(worker, *delivery, context);
    else
        WorkerApproach{}.idle(worker, context.movement());
}
}
