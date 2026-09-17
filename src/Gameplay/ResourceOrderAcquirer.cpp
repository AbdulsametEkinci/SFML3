#include "ResourceOrderAcquirer.hpp"

#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"
#include "WorkerInteractionQuery.hpp"
#include "PawnWorkPolicy.hpp"
#include "WorkerOrderState.hpp"
#include "../Navigation/NavigationSystem.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace Gameplay
{
namespace
{
bool isMeaningfullyCheaper(
    float candidateCost,
    float currentCost,
    const ResourceWorkCatalog& workCatalog)
{
    return candidateCost + workCatalog.minimumRetargetSaving < currentCost &&
           candidateCost < currentCost * workCatalog.retargetCostRatio;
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
    liveAgent.reject(target, WorkerInteractionQueries::unreachableTargetRetryDelay);
    navigation.cancel(worker);
    assignment.rejectValidationTarget(worker);
}

ResourceOrderAcquisitionResult acquireOrder(
    EntityRegistry& entities,
    ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    Navigation::System& navigation,
    Navigation::System& routeQualification,
    float dt,
    ResourceAssignmentState& assignment,
    EntityId workerId,
    const ResourceWorkCatalog& workCatalog,
    const WorkerOrderTransitions& transitions)
{
    if (!entities.contains(workerId) || !components.getPawn(workerId) ||
        !components.getWorker(workerId) || !components.getOrder(workerId) ||
        !components.getWorkerInventory(workerId))
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::Unavailable;
    }

    if (components.getWorker(workerId)->cycle.swinging())
    {
        return ResourceOrderAcquisitionResult::Unavailable;
    }

    if (PawnWorkPolicy::shouldDeliver(components.getPawn(workerId)->job,
            *components.getWorkerInventory(workerId),
            workCatalog))
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::Unavailable;
    }

    const GatherResourceOrder* currentOrder =
        components.getOrder(workerId)->get<GatherResourceOrder>();

    const ResourceWorkStrategy* strategy =
        workCatalog.find(components.getPawn(workerId)->job);
    if (!strategy)
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::Unavailable;
    }

    NavigationAgentComponent* agent =
        components.getNavigationAgent(workerId);
    PendingResourceRouteValidation* validation =
        assignment.targetValidation(workerId);

    // A qualification search is anchored to the position at which it began.
    // Once the live actor commits to a ramp, its current order must own that
    // transition; a stale retarget probe may not replace the committed
    // physical exit.
    if (validation &&
        (!agent || !components.getMotion(workerId) ||
         components.getRampTraversal(workerId)->activeRampId ||
         agent->isRampTransitioning()))
    {
        routeQualification.cancel(workerId);
        assignment.clearTargetValidation(workerId);
        validation = nullptr;
    }

    if (!currentOrder &&
        (!agent || !components.getMotion(workerId) ||
         components.getRampTraversal(workerId)->activeRampId ||
         agent->isRampTransitioning()))
    {
        components.getWorker(workerId)->scheduleTargetRecheck(
            workCatalog.targetRecheckDelay);
        return ResourceOrderAcquisitionResult::PendingSearch;
    }

    const std::optional<Navigation::RouteAnchor> start =
        WorkerInteractionQueries::resolveStartAnchor(
            workerId,
            components,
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
        components.getWorker(workerId)->scheduleTargetRecheck(
            workCatalog.targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::Unavailable;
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
        components.getWorker(workerId)->scheduleTargetRecheck(
            workCatalog.targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::Unavailable;
    }

    EntityId selectedTarget;
    if (validation && validation->target)
    {
        const bool pendingTargetOk =
            entities.contains(validation->target) &&
            !assignment.reservedByOther(
                validation->target,
                workerId) &&
            ResourceTargetQueries::isEligible(
                workerId,
                components,
                validation->target,
                strategy->targetResource,
                strategy->acquisitionRadius);
        if (pendingTargetOk)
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
                components,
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
            const bool sourceStillExists =
                ResourceTargetQueries::hasEligibleSource(
                    workerId,
                    components,
                    strategy->targetResource,
                    strategy->acquisitionRadius,
                    entities);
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
            components.getWorker(workerId)->scheduleTargetRecheck(
                workCatalog.targetRecheckDelay);
            return currentOrder
                       ? ResourceOrderAcquisitionResult::OrderRetained
                       : sourceStillExists
                             ? ResourceOrderAcquisitionResult::PendingSearch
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
                     current->estimatedCost,
                     workCatalog)))
            {
                routeQualification.cancel(workerId);
                assignment.clearTargetValidation(workerId);
                components.getWorker(workerId)->scheduleTargetRecheck(
                    workCatalog.targetRecheckDelay);
                return ResourceOrderAcquisitionResult::OrderRetained;
            }
        }
        else
        {
            selected = candidates.begin();
        }
        selectedTarget = selected->id;

        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, components);
        validation = &assignment.beginTargetValidation(
            workerId,
            selectedTarget,
            *agent,
            body.position,
            start->level,
            body.activeRampId,
            body.rampDirection);
    }

    const bool targetAlive = entities.contains(selectedTarget);
    const Navigation::LevelGrid* targetGrid = targetAlive
        ? navigationGrid.findLevel(components.getLevel(selectedTarget)->current)
        : nullptr;
    std::vector<InteractionSlot> slots;
    if (targetAlive && targetGrid)
    {
        WorkerInteractionQueries::approachSlots(
            components,
            workerId,
            selectedTarget,
            *targetGrid,
            slots);
    }
    if (!targetAlive || !targetGrid || slots.empty())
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
        CollisionBodyAdapter::fromEntity(workerId, components);
    probeBody.position = validation->startPosition;
    probeBody.level = validation->startLevel;
    probeBody.activeRampId = validation->startRamp;
    probeBody.rampDirection = validation->startRampDirection;
    const Navigation::RouteRequest request{
        selectedTarget,
        components.getTransform(selectedTarget)->position,
        components.getLevel(selectedTarget)->current,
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
        !components.getRampTraversal(workerId)->activeRampId &&
        !agent->isRampTransitioning();

    transitions.replace(workerId,
        GatherResourceOrder{chosen, strategy->targetResource}, WorkerOrderEnd::Completed);
    if (canAdoptQualifiedRoute)
    {
        *agent = std::move(qualifiedAgent);
    }
    else
    {
        agent->clearRoute();
    }
    assignment.reserve(workerId, chosen);
    components.getWorker(workerId)->scheduleTargetRecheck(
        workCatalog.targetRecheckDelay);
    return previous
               ? ResourceOrderAcquisitionResult::OrderRetargeted
               : ResourceOrderAcquisitionResult::OrderAcquired;
}
}

ResourceOrderAcquisitionResult ResourceOrderAcquirer::acquire(
    EntityId worker, EntityRegistry& entities, ComponentRegistry& components,
    const Navigation::Grid& navigationGrid, const CollisionWorld& collisionWorld,
    Navigation::System& navigation, Navigation::System& routeQualification,
    float dt, ResourceAssignmentState& assignment,
    const ResourceWorkCatalog& workCatalog,
    const WorkerOrderTransitions& transitions) const
{
    return acquireOrder(entities, components, navigationGrid, collisionWorld,
        navigation, routeQualification, dt, assignment, worker,
        workCatalog, transitions);
}
}
