#include "WorkerExecutionContext.hpp"
#include "WorkerTaskExecutors.hpp"
#include "WorkerOrderExecutor.hpp"
#include "WorkerApproach.hpp"
#include "WorkerInteractionQuery.hpp"
#include "ResourceTargetQuery.hpp"
#include "BuildingWorkQuery.hpp"
#include "ResourceProfileCatalog.hpp"
#include "PawnWorkPolicy.hpp"
#include "../Navigation/NavigationSystem.hpp"

namespace Gameplay
{
namespace
{
bool approach(EntityId worker, EntityId target, WorkerOrderExecutionContext& context)
{
    const auto result = WorkerApproach{}.advance(worker, target, context.movement());
    if (result == WorkerApproachResult::Unreachable)
    {
        if (auto* agent = context.components.getNavigationAgent(worker))
            agent->reject(target, WorkerInteractionQueries::unreachableTargetRetryDelay);
        context.transitions.end(worker, WorkerOrderEnd::RouteFailed);
        context.components.getWorker(worker)->scheduleTargetRecheck(
            context.workCatalog.retryDelay);
        context.outIntents.emplace_back(
            MoveIntent{
                worker,
                {},
                1.0f,
                MoveIntentAuthority::WorkerOrder,
            });
    }
    return result == WorkerApproachResult::Arrived;
}

void targetLost(EntityId worker, WorkerOrderExecutionContext& context)
{
    context.transitions.end(worker, WorkerOrderEnd::TargetLost);
    auto& state = *context.components.getWorker(worker);
    state.cycle.finish(context.dt);
    context.outIntents.emplace_back(
        MoveIntent{
            worker,
            {},
            1.0f,
            MoveIntentAuthority::WorkerOrder,
        });
}

}

void GatherOrderExecutor::execute(EntityId worker, const GatherResourceOrder& order,
    WorkerOrderExecutionContext& context) const
{
    auto& components = context.components;
    const auto* profile = context.workCatalog.find(
        components.getPawn(worker)->job);
    if (!profile || order.resource != profile->targetResource ||
        !context.entities.contains(order.source) ||
        !ResourceTargetQueries::isEligible(worker, components, order.source,
            order.resource, profile->acquisitionRadius))
    {
        targetLost(worker, context);
        return;
    }
    if (!approach(worker, order.source, context)) return;
    context.routeQualification.cancel(worker);
    context.assignment.clearTargetValidation(worker);
    auto& state = *components.getWorker(worker);
    if (profile->advanceInteraction(state, context.dt) != 0)
        context.outIntents.emplace_back(ResourceHitIntent{worker, order.source});
}

void ConstructionOrderExecutor::execute(EntityId worker, const ConstructBuildingOrder& order,
    WorkerOrderExecutionContext& context) const
{
    auto& components = context.components;
    if (components.getPawn(worker)->job != PawnJob::Builder ||
        !BuildingWorkQueries::canConstruct(order.building, context.entities, components))
    {
        targetLost(worker, context);
        return;
    }
    if (!approach(worker, order.building, context)) return;
    auto& state = *components.getWorker(worker);
    if (state.cycle.advance(
            context.workCatalog.constructionCycle,
            context.dt))
        context.outEvents.emplace_back(WorkImpactCue{
            worker, PawnJob::Builder, components.getTransform(worker)->position});
    auto& building = *components.getBuilding(order.building);
    building.advanceConstruction(context.dt);
    if (building.isConstructed())
    {
        context.outEvents.emplace_back(BuildingCompletedEvent{
            order.building, components.getTransform(order.building)->position});
        context.transitions.end(worker, WorkerOrderEnd::Completed);
    }
}

void DeliveryOrderExecutor::execute(EntityId worker, const DeliverInventoryOrder& order,
    WorkerOrderExecutionContext& context) const
{
    auto& components = context.components;
    auto& inventory = *components.getWorkerInventory(worker);
    if (inventory.empty())
    {
        context.transitions.end(worker, WorkerOrderEnd::Completed);
        return;
    }
    if (!BuildingWorkQueries::canDeliver(order.castle, context.entities, components))
    {
        targetLost(worker, context);
        return;
    }
    if (!approach(worker, order.castle, context)) return;
    const auto kind = *inventory.kind();
    const int amount = inventory.amount();
    const EntityId castleId = order.castle;
    context.stockpile.deposit(kind, amount);
    inventory.clear();
    context.transitions.end(worker, WorkerOrderEnd::Completed);
    context.outEvents.emplace_back(ResourceDepositedEvent{
        worker, castleId, kind, amount, components.getTransform(worker)->position});
}
}
