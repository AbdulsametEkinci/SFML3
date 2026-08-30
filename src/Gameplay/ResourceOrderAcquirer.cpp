#include "ResourceOrderAcquirer.hpp"

#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"

#include <optional>

namespace Gameplay
{
namespace
{
constexpr float targetRecheckDelay = 0.75f;
constexpr float minimumRetargetSaving =
    static_cast<float>(Navigation::cellSize) * 8.0f;
constexpr float retargetCostRatio = 0.85f;

std::optional<Navigation::RouteAnchor> resolveStartAnchor(
    const BaseEntity& worker,
    EntityId workerId,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld)
{
    int effectiveLevel = collisionWorld.collisionLevel(workerId);
    if (effectiveLevel < 0)
    {
        effectiveLevel = worker.level().current;
    }

    std::optional<RampId> rampAnchor =
        worker.rampTraversal().activeRampId;
    if (worker.navigationAgent() &&
        worker.navigationAgent()->isRampTransitioning())
    {
        rampAnchor = worker.navigationAgent()->routeRamp;
        effectiveLevel = worker.navigationAgent()->rampExitLevel;
    }

    const Navigation::RouteAnchor anchor =
        navigationGrid.routeAnchor(
            worker.transform().position,
            effectiveLevel,
            rampAnchor);
    return navigationGrid.findLevel(anchor.level)
               ? std::optional<Navigation::RouteAnchor>{anchor}
               : std::nullopt;
}

bool isMeaningfullyCheaper(
    float candidateCost,
    float currentCost)
{
    return candidateCost + minimumRetargetSaving < currentCost &&
           candidateCost < currentCost * retargetCostRatio;
}

ResourceOrderAcquisitionResult acquireOrder(
    EntityRegistry& entities,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    ResourceAssignmentState& assignment,
    EntityId workerId)
{
    BaseEntity* worker = entities.find(workerId);
    if (!worker || !worker->pawn() || !worker->worker() ||
        !worker->orders())
    {
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const GatherResourceOrder* currentOrder =
        worker->orders()->get<GatherResourceOrder>();

    const ResourceWorkStrategy* strategy =
        resourceWorkStrategy(worker->pawn()->job);
    if (!strategy)
    {
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const std::optional<Navigation::RouteAnchor> start =
        resolveStartAnchor(
            *worker,
            workerId,
            navigationGrid,
            collisionWorld);
    if (!start)
    {
        if (!currentOrder)
        {
            assignment.releaseWorker(workerId);
        }
        worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const NavigationAgentComponent* agent =
        worker->navigationAgent()
            ? &*worker->navigationAgent()
            : nullptr;
    const std::vector<EntityId> noRejectedTargets;
    const std::vector<Navigation::RampCostOverride> noRampOverrides;
    const std::vector<ResourceTargetQueries::TargetCandidate> candidates = ResourceTargetQueries::findNearestCandidates(
        workerId,
        *worker,
        strategy->targetResource,
        strategy->acquisitionRadius,
        entities,
        navigationGrid,
        *start,
        agent ? agent->rejectedDestinations : noRejectedTargets,
        agent ? agent->rampCostOverrides : noRampOverrides,
        &assignment);
    if (candidates.empty())
    {
        if (!currentOrder)
        {
            assignment.releaseWorker(workerId);
        }
        worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const ResourceTargetQueries::TargetCandidate& best =
        candidates.front();
    if (currentOrder && currentOrder->resource == strategy->targetResource &&
        currentOrder->source != best.id)
    {
        const auto current = std::find_if(
            candidates.begin(),
            candidates.end(),
            [currentOrder](
                const ResourceTargetQueries::TargetCandidate& candidate)
            {
                return candidate.id == currentOrder->source;
            });
        if (current != candidates.end() &&
            !isMeaningfullyCheaper(
                best.estimatedCost,
                current->estimatedCost))
        {
            worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
            return ResourceOrderAcquisitionResult::OrderRetained;
        }
    }

    const EntityId previous =
        currentOrder ? currentOrder->source : EntityId{};
    const EntityId chosen = best.id;
    worker->orders()->replace(
        GatherResourceOrder{chosen, strategy->targetResource});
    assignment.reserve(workerId, chosen);
    worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
    return previous
               ? ResourceOrderAcquisitionResult::OrderRetargeted
               : ResourceOrderAcquisitionResult::OrderAcquired;
}
}

ResourceOrderAcquisitionResult ResourceOrderAcquirer::acquireNext(
    EntityRegistry& entities,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    ResourceAssignmentState& assignment) const
{
    const std::optional<EntityId> worker =
        assignment.takeNextPending();
    if (!worker)
    {
        return ResourceOrderAcquisitionResult::NoPendingWorker;
    }

    return acquireOrder(
        entities,
        navigationGrid,
        collisionWorld,
        assignment,
        *worker);
}
}
