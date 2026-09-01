#include "ResourceOrderAcquirer.hpp"

#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"
#include "../Navigation/NavigationSystem.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace Gameplay
{
namespace
{
constexpr float targetRecheckDelay = 0.75f;
constexpr float unreachableTargetRetryDelay = 2.0f;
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

void appendUnique(
    std::vector<EntityId>& destinations,
    EntityId destination)
{
    if (destination &&
        std::find(
            destinations.begin(),
            destinations.end(),
            destination) == destinations.end())
    {
        destinations.push_back(destination);
    }
}

std::vector<EntityId> excludedTargets(
    const NavigationAgentComponent& agent,
    const PendingResourceRouteValidation* validation)
{
    std::vector<EntityId> excluded = agent.rejectedDestinations;
    if (!validation)
    {
        return excluded;
    }

    for (const EntityId target : validation->attemptedTargets)
    {
        appendUnique(excluded, target);
    }
    return excluded;
}

void rejectCandidate(
    Navigation::System& navigation,
    NavigationAgentComponent& liveAgent,
    ResourceAssignmentState& assignment,
    EntityId worker,
    EntityId target)
{
    liveAgent.reject(target, unreachableTargetRetryDelay);
    navigation.cancel(worker);
    assignment.rejectValidationTarget(worker);
}

ResourceOrderAcquisitionResult acquireOrder(
    EntityRegistry& entities,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    Navigation::System& navigation,
    Navigation::System& routeQualification,
    float dt,
    ResourceAssignmentState& assignment,
    EntityId workerId)
{
    BaseEntity* worker = entities.find(workerId);
    if (!worker || !worker->pawn() || !worker->worker() ||
        !worker->orders())
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const GatherResourceOrder* currentOrder =
        worker->orders()->get<GatherResourceOrder>();

    const ResourceWorkStrategy* strategy =
        resourceWorkStrategy(worker->pawn()->job);
    if (!strategy)
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    NavigationAgentComponent* agent =
        worker->navigationAgent()
            ? &*worker->navigationAgent()
            : nullptr;
    PendingResourceRouteValidation* validation =
        assignment.targetValidation(workerId);

    // A qualification search is anchored to the position at which it began.
    // Once the live actor commits to a ramp, its current order must own that
    // transition; a stale retarget probe may not replace the committed
    // physical exit.
    if (validation &&
        (!agent || !worker->motion() ||
         worker->rampTraversal().activeRampId ||
         agent->isRampTransitioning()))
    {
        routeQualification.cancel(workerId);
        assignment.clearTargetValidation(workerId);
        validation = nullptr;
    }

    if (!currentOrder &&
        (!agent || !worker->motion() ||
         worker->rampTraversal().activeRampId ||
         agent->isRampTransitioning()))
    {
        worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
        return ResourceOrderAcquisitionResult::PendingSearch;
    }

    const std::optional<Navigation::RouteAnchor> start =
        resolveStartAnchor(
            *worker,
            workerId,
            navigationGrid,
            collisionWorld);
    if (!start)
    {
        if (validation)
        {
            routeQualification.cancel(workerId);
            assignment.clearTargetValidation(workerId);
        }
        if (!currentOrder)
        {
            assignment.releaseWorker(workerId);
            navigation.cancel(workerId);
            routeQualification.cancel(workerId);
            if (agent)
            {
                agent->clearRoute();
            }
        }
        worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    if (validation && start->level != validation->startLevel)
    {
        routeQualification.cancel(workerId);
        assignment.clearTargetValidation(workerId);
        validation = nullptr;
    }

    const Navigation::RouteAnchor queryStart = validation
        ? navigationGrid.routeAnchor(
              validation->startPosition,
              validation->startLevel,
              validation->startRamp)
        : *start;

    if (!agent)
    {
        worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    EntityId selectedTarget;
    if (validation && validation->target)
    {
        BaseEntity* pendingTarget = entities.find(validation->target);
        if (pendingTarget &&
            !assignment.reservedByOther(
                validation->target,
                workerId) &&
            ResourceTargetQueries::isEligible(
                workerId,
                *worker,
                validation->target,
                *pendingTarget,
                strategy->targetResource,
                strategy->acquisitionRadius))
        {
            selectedTarget = validation->target;
        }
        else
        {
            routeQualification.cancel(workerId);
            assignment.rejectValidationTarget(workerId);
            validation = assignment.targetValidation(workerId);
        }
    }

    if (!selectedTarget)
    {
        const std::vector<EntityId> rejectedTargets =
            excludedTargets(*agent, validation);
        const std::vector<ResourceTargetQueries::TargetCandidate> candidates =
            ResourceTargetQueries::findNearestCandidates(
                workerId,
                *worker,
                strategy->targetResource,
                strategy->acquisitionRadius,
                entities,
                navigationGrid,
                queryStart,
                rejectedTargets,
                agent->rampCostOverrides,
                &assignment);
        if (candidates.empty())
        {
            if (validation)
            {
                routeQualification.cancel(workerId);
                assignment.clearTargetValidation(workerId);
            }
            if (!currentOrder)
            {
                assignment.releaseWorker(workerId);
                navigation.cancel(workerId);
                routeQualification.cancel(workerId);
                agent->clearRoute();
            }
            worker->worker()->scheduleTargetRecheck(targetRecheckDelay);
            return currentOrder
                       ? ResourceOrderAcquisitionResult::OrderRetained
                       : ResourceOrderAcquisitionResult::NoWorkAvailable;
        }

        auto selected = candidates.end();
        if (currentOrder)
        {
            const auto current = std::find_if(
                candidates.begin(),
                candidates.end(),
                [currentOrder](
                    const ResourceTargetQueries::TargetCandidate& candidate)
                {
                    return candidate.id == currentOrder->source;
                });
            selected = std::find_if(
                candidates.begin(),
                candidates.end(),
                [currentOrder](
                    const ResourceTargetQueries::TargetCandidate& candidate)
                {
                    return candidate.id != currentOrder->source;
                });
            if (selected == candidates.end() ||
                (current != candidates.end() &&
                 !isMeaningfullyCheaper(
                     selected->estimatedCost,
                     current->estimatedCost)))
            {
                routeQualification.cancel(workerId);
                assignment.clearTargetValidation(workerId);
                worker->worker()->scheduleTargetRecheck(
                    targetRecheckDelay);
                return ResourceOrderAcquisitionResult::OrderRetained;
            }
        }
        else
        {
            selected = candidates.begin();
        }
        selectedTarget = selected->id;

        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, *worker);
        validation = &assignment.beginTargetValidation(
            workerId,
            selectedTarget,
            *agent,
            body.position,
            start->level,
            body.activeRampId);
    }

    BaseEntity* target = entities.find(selectedTarget);
    const Navigation::LevelGrid* targetGrid = target
        ? navigationGrid.findLevel(target->level().current)
        : nullptr;
    std::vector<InteractionSlot> slots;
    if (target && targetGrid)
    {
        ResourceTargetQueries::approachSlots(
            *worker,
            *target,
            *targetGrid,
            slots);
    }
    if (!target || !targetGrid || slots.empty())
    {
        rejectCandidate(
            routeQualification,
            *agent,
            assignment,
            workerId,
            selectedTarget);
        return ResourceOrderAcquisitionResult::PendingSearch;
    }

    std::vector<GridCell> goals;
    goals.reserve(slots.size());
    for (const InteractionSlot& slot : slots)
    {
        goals.push_back(slot.cell);
    }

    CollisionBodyView probeBody =
        CollisionBodyAdapter::fromEntity(workerId, *worker);
    probeBody.position = validation->startPosition;
    probeBody.level = validation->startLevel;
    probeBody.activeRampId = validation->startRamp;
    const Navigation::RouteRequest request{
        selectedTarget,
        target->transform().position,
        target->level().current,
        std::move(goals),
    };
    const Navigation::RouteSearchStatus status = routeQualification.plan(
        navigationGrid,
        collisionWorld,
        probeBody,
        request,
        validation->probeAgent,
        dt);
    if (status == Navigation::RouteSearchStatus::Pending)
    {
        return ResourceOrderAcquisitionResult::PendingSearch;
    }
    if (status == Navigation::RouteSearchStatus::Unreachable)
    {
        rejectCandidate(
            routeQualification,
            *agent,
            assignment,
            workerId,
            selectedTarget);
        return ResourceOrderAcquisitionResult::PendingSearch;
    }

    const EntityId previous = currentOrder
        ? currentOrder->source
        : EntityId{};
    const EntityId chosen = selectedTarget;
    NavigationAgentComponent qualifiedAgent =
        std::move(validation->probeAgent);
    const Navigation::LevelGrid* startGrid =
        navigationGrid.findLevel(validation->startLevel);
    const bool canAdoptQualifiedRoute =
        startGrid && start->level == validation->startLevel &&
        start->cell == startGrid->worldToCell(validation->startPosition) &&
        !worker->rampTraversal().activeRampId &&
        !agent->isRampTransitioning();

    worker->orders()->replace(
        GatherResourceOrder{chosen, strategy->targetResource});
    navigation.cancel(workerId);
    if (canAdoptQualifiedRoute)
    {
        *agent = std::move(qualifiedAgent);
    }
    else
    {
        agent->clearRoute();
    }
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
    Navigation::System& navigation,
    Navigation::System& routeQualification,
    float dt,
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
        navigation,
        routeQualification,
        dt,
        assignment,
        *worker);
}
}
