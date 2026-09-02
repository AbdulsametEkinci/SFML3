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
    EntityId workerId,
    const ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld)
{
    int effectiveLevel = collisionWorld.collisionLevel(workerId);
    if (effectiveLevel < 0)
    {
        effectiveLevel = components.getLevel(workerId)->current;
    }

    std::optional<RampId> rampAnchor =
        components.getRampTraversal(workerId)->activeRampId;
    if (components.getNavigationAgent(workerId) &&
        components.getNavigationAgent(workerId)->isRampTransitioning())
    {
        rampAnchor = components.getNavigationAgent(workerId)->routeRamp;
        effectiveLevel = components.getNavigationAgent(workerId)->rampExitLevel;
    }

    const Navigation::RouteAnchor anchor =
        navigationGrid.routeAnchor(
            components.getTransform(workerId)->position,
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
    ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld,
    Navigation::System& navigation,
    Navigation::System& routeQualification,
    float dt,
    ResourceAssignmentState& assignment,
    EntityId workerId)
{
    if (!entities.contains(workerId) || !components.getPawn(workerId) ||
        !components.getWorker(workerId) || !components.getOrder(workerId))
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
    }

    const GatherResourceOrder* currentOrder =
        components.getOrder(workerId)->get<GatherResourceOrder>();

    const ResourceWorkStrategy* strategy =
        resourceWorkStrategy(components.getPawn(workerId)->job);
    if (!strategy)
    {
        navigation.cancel(workerId);
        routeQualification.cancel(workerId);
        assignment.releaseWorker(workerId);
        return ResourceOrderAcquisitionResult::NoWorkAvailable;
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
            targetRecheckDelay);
        return ResourceOrderAcquisitionResult::PendingSearch;
    }

    const std::optional<Navigation::RouteAnchor> start =
        resolveStartAnchor(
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
            targetRecheckDelay);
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
        components.getWorker(workerId)->scheduleTargetRecheck(
            targetRecheckDelay);
        return currentOrder
                   ? ResourceOrderAcquisitionResult::OrderRetained
                   : ResourceOrderAcquisitionResult::NoWorkAvailable;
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
                targetRecheckDelay);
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
                components.getWorker(workerId)->scheduleTargetRecheck(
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
            CollisionBodyAdapter::fromEntity(workerId, components);
        validation = &assignment.beginTargetValidation(
            workerId,
            selectedTarget,
            *agent,
            body.position,
            start->level,
            body.activeRampId);
    }

    const bool targetAlive = entities.contains(selectedTarget);
    const Navigation::LevelGrid* targetGrid = targetAlive
        ? navigationGrid.findLevel(components.getLevel(selectedTarget)->current)
        : nullptr;
    std::vector<InteractionSlot> slots;
    if (targetAlive && targetGrid)
    {
        ResourceTargetQueries::approachSlots(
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

    components.getOrder(workerId)->replace(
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
    components.getWorker(workerId)->scheduleTargetRecheck(
        targetRecheckDelay);
    return previous
               ? ResourceOrderAcquisitionResult::OrderRetargeted
               : ResourceOrderAcquisitionResult::OrderAcquired;
}
}

ResourceOrderAcquisitionResult ResourceOrderAcquirer::acquireNext(
    EntityRegistry& entities,
    ComponentRegistry& components,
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
        components,
        navigationGrid,
        collisionWorld,
        navigation,
        routeQualification,
        dt,
        assignment,
        *worker);
}
}
