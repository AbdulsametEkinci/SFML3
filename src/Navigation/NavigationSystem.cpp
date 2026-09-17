#include "NavigationSystem.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Navigation
{
    System::System(NavigationSurfaceCache& surfaceCache)
        : m_routePlanner(surfaceCache),
          m_hierarchicalPlanner(m_routePlanner)
    {
    }

namespace
{
constexpr float failedPathRetryDelay = 0.25f;
constexpr float successfulPathReplanDelay = 0.35f;
// A blocked ramp is demoted until it has reported free for a full recheck
// window; then it competes by geometry again.
constexpr float rampRecheckDelay = 0.5f;
// Live convoy spacing changes every frame. Recheck it quickly so a follower
// starts as soon as the leader opens a safe gap instead of pulsing in 0.5 s
// increments.
constexpr float rampTrafficRecheckDelay = 0.08f;
constexpr float rampStallTimeout = 0.75f;
constexpr float rampRouteSwitchCooldown = 0.5f;
constexpr float rampRouteSwitchBenefit = 24.0f;

void rememberDestination(
    NavigationAgentComponent& agent,
    const RouteRequest& request)
{
    agent.destination = request.destination;
    agent.destinationPosition = request.destinationPosition;
    agent.destinationLevel = request.level;
}

bool rampProgressStalled(
    NavigationAgentComponent& agent,
    sf::Vector2f position,
    float dt)
{
    constexpr float movementToleranceSquared = 0.25f;
    if (!agent.observesRampProgress)
    {
        agent.lastRampPosition = position;
        agent.rampStalledElapsed = 0.0f;
        agent.observesRampProgress = true;
        return false;
    }

    const sf::Vector2f delta = position - agent.lastRampPosition;
    if (delta.x * delta.x + delta.y * delta.y >
        movementToleranceSquared)
    {
        agent.lastRampPosition = position;
        agent.rampStalledElapsed = 0.0f;
        return false;
    }

    agent.rampStalledElapsed += std::max(dt, 0.0f);
    return agent.rampStalledElapsed >= rampStallTimeout;
}

void clearRampProgress(NavigationAgentComponent& agent)
{
    agent.lastRampPosition = {};
    agent.rampStalledElapsed = 0.0f;
    agent.observesRampProgress = false;
}

float ellipseSupportDistance(
    const EllipseCollider& collider,
    sf::Vector2f normal)
{
    const sf::Vector2f radii = collider.size * 0.5f;
    return std::sqrt(
        radii.x * radii.x * normal.x * normal.x +
        radii.y * radii.y * normal.y * normal.y);
}

std::vector<GridCell> rampApproachCells(
    const LevelGrid& level,
    const RampEndpoint& endpoint,
    const CollisionBodyView& agentBody)
{
    const EllipseCollider* collider =
        agentBody.collision && agentBody.collision->ellipse
            ? &*agentBody.collision->ellipse
            : nullptr;
    if (!collider)
    {
        return endpoint.approachCells;
    }

    const float requiredClearance =
        ellipseSupportDistance(*collider, endpoint.outwardNormal) +
        static_cast<float>(cellSize);
    std::vector<GridCell> result;
    result.reserve(endpoint.approachCells.size());
    for (const GridCell cell : endpoint.approachCells)
    {
        const sf::Vector2f colliderCenter =
            level.cellCenter(cell) + collider->localCenter;
        const sf::Vector2f portalDelta =
            colliderCenter - endpoint.portalCenter;
        const float normalDistance =
            portalDelta.x * endpoint.outwardNormal.x +
            portalDelta.y * endpoint.outwardNormal.y;
        if (normalDistance >= requiredClearance)
        {
            result.push_back(cell);
        }
    }
    return result;
}

sf::Vector2f rampExitWaypoint(
    const RampEndpoint& endpoint,
    const CollisionBodyView& agentBody,
    float additionalClearance = 0.0f)
{
    const EllipseCollider* collider =
        agentBody.collision && agentBody.collision->ellipse
            ? &*agentBody.collision->ellipse
            : nullptr;
    if (!collider)
    {
        return endpoint.exitPosition;
    }

    // Place the exit waypoint just outside the ramp portal in the outward
    // direction. The outwardDirection is a unit vector pointing away from the
    // ramp interior; we offset by the collider's support distance plus one grid
    // cell.
    const float supportDistance =
        ellipseSupportDistance(*collider, endpoint.outwardDirection);
    const float clearance =
        supportDistance +
        2.0f * static_cast<float>(cellSize) +
        std::max(additionalClearance, 0.0f);
    const sf::Vector2f desiredColliderCenter =
        endpoint.portalCenter + endpoint.outwardDirection * clearance;
    return desiredColliderCenter - collider->localCenter;
}


int resolveEffectiveLevel(
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody)
{
    const int level =
        collisionWorld.collisionLevel(agentBody.id);
    return level < 0 ? agentBody.level : level;
}

const RampEndpoint& endpointForLevel(
    const RampLink& ramp,
    int level)
{
    return level == ramp.upper.level ? ramp.upper : ramp.lower;
}

float pathCostInWorldUnits(int pathCost)
{
    constexpr float orthogonalPathCost = 10.0f;
    return static_cast<float>(pathCost) *
           static_cast<float>(cellSize) /
           orthogonalPathCost;
}
}

void System::setPathfindingNodesPerFrame(std::size_t nodes)
{
    m_pathfindingNodesPerFrame = nodes;
}

void System::beginFrame(const CollisionWorld& collisionWorld)
{
    m_routePlanner.update(
        collisionWorld,
        m_pathfindingNodesPerFrame);
    // Note: The grid is not available here, so we'll set it in the plan method
}

RouteSearchStatus System::plan(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    NavigationAgentComponent& agent,
    float dt)
{
    // Set the grid for the hierarchical planner
    m_hierarchicalPlanner.setGrid(grid);

    if (!prepareDestination(grid, agentBody, request, agent))
    {
        return RouteSearchStatus::Unreachable;
    }

    refreshRampOverrides(
        grid,
        collisionWorld,
        agentBody,
        request.destination,
        agent);

    const int effectiveLevel =
        resolveEffectiveLevel(collisionWorld, agentBody);
    if (agentBody.activeRampId)
    {
        return continueActiveRamp(
            grid, agentBody, effectiveLevel, agent, dt);
    }

    if (const std::optional<RouteSearchStatus> rampTransition =
            continueRampTransition(
                grid,
                collisionWorld,
                agentBody,
                agent,
                dt))
    {
        return *rampTransition;
    }

    if (recoverStrandedRampContact(
            grid,
            collisionWorld,
            agentBody,
            effectiveLevel,
            agent))
    {
        return RouteSearchStatus::Found;
    }

    const RouteAnchor start = grid.routeAnchor(
        agentBody.position,
        effectiveLevel,
        agentBody.activeRampId);
    RampRoute rampRoute =
        selectRampRoute(
            grid,
            start,
            request,
            agentBody.position,
            agent);
    if (!rampRoute.found)
    {
        return RouteSearchStatus::Unreachable;
    }

    if (const std::optional<RouteSearchStatus> direct =
            planDirectDestinationOrChooseDetour(
                grid,
                collisionWorld,
                agentBody,
                request,
                start,
                agent,
                rampRoute))
    {
        return *direct;
    }

    if (const std::optional<RouteSearchStatus> validation =
            validateRampRouteCandidate(
                collisionWorld,
                agentBody,
                request,
                start,
                rampRoute,
                agent))
    {
        return *validation;
    }

    return planRampApproach(
        grid,
        collisionWorld,
        agentBody,
        request,
        agent,
        std::move(rampRoute));
}

bool System::prepareDestination(
    const Grid& grid,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    NavigationAgentComponent& agent)
{
    if ((!request.destination &&
         !request.allowsPositionOnlyDestination) ||
        request.goals.empty() || !grid.findLevel(request.level))
    {
        cancel(agentBody.id);
        return false;
    }

    if (!agent.matches(
            request.destination,
            request.destinationPosition,
            request.level))
    {
        cancel(agentBody.id);
        agent.routeCandidate.reset();
        agent.rejectedRouteCandidates.clear();
        if (agent.isRampTransitioning())
        {
            // The goal may change while crossing, but the committed physical
            // exit cannot. Normal routing resumes after full ramp clearance.
            agent.requiresRampTraversal = false;
        }
        else
        {
            agent.clearRoute();
        }
    }
    rememberDestination(agent, request);
    return true;
}

RouteSearchStatus System::continueActiveRamp(
    const Grid& grid,
    const CollisionBodyView& agentBody,
    int effectiveLevel,
    NavigationAgentComponent& agent,
    float dt)
{
    const RampLink* activeRamp = ensureActiveRampCommitted(
        grid,
        agentBody,
        effectiveLevel,
        agent);
    if (!activeRamp)
    {
        return RouteSearchStatus::Unreachable;
    }

    if (agent.routeStage == NavigationRouteStage::TraversingRamp &&
        agent.routeRamp && *agent.routeRamp == activeRamp->id &&
        rampProgressStalled(agent, agentBody.position, dt))
    {
        agent.blockRamp(
            activeRamp->id,
            RampBlockedZone::Corridor,
            rampRecheckDelay);
        // A corridor obstruction is a dead-end for the committed direction:
        // reverse out through the entrance side so the next muster can pick a
        // different ramp.
        const bool reverseExit =
            agent.rampEntrance == RampEndpointSide::Lower
                ? false
                : true;
        beginRampTraversal(
            agentBody,
            *activeRamp,
            reverseExit,
            agent);
    }
    return RouteSearchStatus::Found;
}

std::optional<RouteSearchStatus> System::continueRampTransition(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    NavigationAgentComponent& agent,
    float dt)
{
    if (!agent.isRampTransitioning())
    {
        return std::nullopt;
    }

    if (!agent.routeRamp)
    {
        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::Idle);
        clearRampProgress(agent);
        return std::nullopt;
    }

    const RampLink* ramp = grid.findRamp(*agent.routeRamp);
    if (!ramp)
    {
        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::Idle);
        clearRampProgress(agent);
        return RouteSearchStatus::Unreachable;
    }

const bool fullyExited =
        collisionWorld.collisionLevel(agentBody.id) == agent.rampExitLevel &&
        !collisionWorld.overlapsRamp(
            agentBody,
            agentBody.position,
            *agent.routeRamp);
    if (fullyExited)
    {
        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::Idle);
    if (agent.destination &&
        collisionWorld.collisionLevel(agentBody.id) == agent.destinationLevel)
    {
        agent.requiresRampTraversal = false;
    }
    clearRampProgress(agent);
    return std::nullopt;
    }

    if (agent.routeStage == NavigationRouteStage::EnteringRamp)
    {
        if (agent.isRampBlocked(ramp->id))
        {
            cancel(agentBody.id);
            agent.clearPath();
            agent.routeStage = NavigationRouteStage::WaitingForRamp;
            clearRampProgress(agent);
            return RouteSearchStatus::Pending;
        }

        if (!rampProgressStalled(agent, agentBody.position, dt))
        {
            return RouteSearchStatus::Found;
        }

        agent.blockRamp(
            ramp->id,
            RampBlockedZone::Entrance,
            rampRecheckDelay);
        cancel(agentBody.id);
        agent.clearPath();
        agent.routeStage = NavigationRouteStage::WaitingForRamp;
        clearRampProgress(agent);
        return RouteSearchStatus::Pending;
    }

    agent.routeStage = NavigationRouteStage::ClearingRamp;
    if (!agent.hasRemainingPath() || agent.arrived())
    {
        cancel(agentBody.id);
        agent.clearPath();
        agent.waypoints.push_back(
            rampExitWaypoint(
                endpointForLevel(*ramp, agent.rampExitLevel),
                agentBody,
                static_cast<float>(cellSize)));
        agent.pathState = NavigationPathState::Following;
        clearRampProgress(agent);
        return RouteSearchStatus::Found;
    }

    if (!rampProgressStalled(agent, agentBody.position, dt))
    {
        return RouteSearchStatus::Found;
    }

    agent.blockRamp(
        ramp->id,
        RampBlockedZone::Exit,
        rampRecheckDelay);
    cancel(agentBody.id);
    agent.clearPath();
    agent.waypoints.push_back(
        rampExitWaypoint(
            endpointForLevel(*ramp, agent.rampExitLevel),
            agentBody,
            2.0f * static_cast<float>(cellSize)));
    agent.pathState = NavigationPathState::Following;
    clearRampProgress(agent);
    return RouteSearchStatus::Found;
}

RampRoute System::selectRampRoute(
    const Grid& grid,
    const RouteAnchor& start,
    const RouteRequest& request,
    sf::Vector2f agentPosition,
    NavigationAgentComponent& agent) const
{
    agent.updateRampRouteProgress(agentPosition);
    const RampRoute best = grid.findRampRoute(
        start,
        request.level,
        request.goals,
        agent.rampCostOverrides,
        agent.requiresRampTraversal
            ? RampRoutePolicy::RequireTraversal
            : RampRoutePolicy::AllowDirect);

    if (!agent.isApproachingRamp() || !agent.routeRamp)
    {
        return best;
    }

    const bool currentBlocked =
        agent.isRampBlocked(*agent.routeRamp);
    const bool bestKeepsCommitted =
        best.found &&
        !best.steps.empty() &&
        best.steps.front().ramp == *agent.routeRamp &&
        best.steps.front().entrance == agent.rampEntrance;
    if (bestKeepsCommitted)
    {
        if (!currentBlocked)
        {
            agent.refreshRampRouteEstimate(
                best.estimatedCost,
                agentPosition);
        }
        return best;
    }

    RampRoute committedRoute;
    committedRoute.found = true;
    committedRoute.estimatedCost =
        agent.selectedRampRouteRemainingCost;
    if (agent.routeCandidate)
    {
        for (const auto& leg : agent.routeCandidate->legs)
        {
            if (const RampRouteLeg* rampLeg =
                    std::get_if<RampRouteLeg>(&leg))
            {
                committedRoute.steps.push_back(
                    {rampLeg->ramp, rampLeg->entranceSide});
            }
        }
    }
    if (committedRoute.steps.empty() ||
        committedRoute.steps.front().ramp != *agent.routeRamp ||
        committedRoute.steps.front().entrance != agent.rampEntrance)
    {
        committedRoute.steps.clear();
        committedRoute.steps.push_back(
            {*agent.routeRamp, agent.rampEntrance});
    }

    if (!best.found)
    {
        return committedRoute;
    }

    const bool alternativeIsFree =
        best.steps.empty() ||
        !agent.isRampBlocked(best.steps.front().ramp);
    const bool meaningfullyCheaper =
        !agent.observesRampRouteProgress ||
        best.estimatedCost + rampRouteSwitchBenefit <
            agent.selectedRampRouteRemainingCost;
    const bool maySwitch =
        currentBlocked ||
        (agent.rampRouteSwitchCooldownRemaining <= 0.0f &&
         meaningfullyCheaper);
    return alternativeIsFree && maySwitch
               ? best
               : committedRoute;
}

std::optional<RouteSearchStatus>
System::planDirectDestinationOrChooseDetour(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    const RouteAnchor& start,
    NavigationAgentComponent& agent,
    RampRoute& rampRoute)
{
    if (!rampRoute.steps.empty())
    {
        return std::nullopt;
    }

    if (agent.routeStage != NavigationRouteStage::ToDestination)
    {
        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::ToDestination);
    }
    if (agent.hasRemainingPath() &&
        !nextWaypointIsTraversable(
            collisionWorld,
            agentBody,
            agent))
    {
        cancel(agentBody.id);
        agent.clearPath();
    }
    if (agent.arrived() || agent.hasRemainingPath())
    {
        return RouteSearchStatus::Found;
    }
    if (!agent.shouldRequestPath())
    {
        return RouteSearchStatus::Pending;
    }

    float localPathCost = 0.0f;
    const RouteSearchStatus localStatus = planLocal(
        grid,
        collisionWorld,
        agentBody,
        request,
        agent,
        &localPathCost);
    if (localStatus == RouteSearchStatus::Pending)
    {
        return localStatus;
    }

    RampRoute detour = grid.findRampRoute(
        start,
        request.level,
        request.goals,
        agent.rampCostOverrides,
        RampRoutePolicy::RequireTraversal);
    const bool detourIsPreferred = detour.found &&
        !detour.steps.empty() &&
        (localStatus == RouteSearchStatus::Unreachable ||
         detour.estimatedCost < localPathCost);
    if (!detourIsPreferred)
    {
        return localStatus;
    }

    transitionRouteStage(
        agentBody.id,
        agent,
        NavigationRouteStage::Idle);
    agent.requiresRampTraversal = true;
    rampRoute = std::move(detour);
    return std::nullopt;
}

std::optional<RouteSearchStatus>
System::validateRampRouteCandidate(
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    const RouteAnchor& start,
    const RampRoute& rampRoute,
    NavigationAgentComponent& agent)
{
    if (rampRoute.steps.empty())
    {
        return std::nullopt;
    }

    const bool followsCommittedApproach =
        agent.isApproachingRamp() && agent.routeRamp &&
        rampRoute.steps.front().ramp == *agent.routeRamp &&
        rampRoute.steps.front().entrance == agent.rampEntrance;
    const bool hasCommittedApproach =
        agent.isApproachingRamp() && agent.routeRamp;
    const bool committedApproachBlocked =
        hasCommittedApproach && agent.isRampBlocked(*agent.routeRamp);
    if (followsCommittedApproach && !agent.isRampBlocked(*agent.routeRamp))
    {
        return std::nullopt;
    }
    if (!agent.canRequestPath())
    {
        return hasCommittedApproach && agent.hasRemainingPath()
                   ? RouteSearchStatus::Found
                   : RouteSearchStatus::Pending;
    }

    RouteCandidate fresh = m_hierarchicalPlanner.buildCandidate(
        start,
        request,
        rampRoute,
        agentBody);
    if (fresh.status == RouteFailureReason::StaticUnreachable ||
        fresh.stableSignature == 0)
    {
        cancel(agentBody.id);
        agent.routeCandidate.reset();
        return RouteSearchStatus::Unreachable;
    }
    if (agent.rejectsRouteCandidate(fresh.stableSignature))
    {
        cancel(agentBody.id);
        agent.routeCandidate.reset();
        if (!hasCommittedApproach)
        {
            agent.clearPath();
            agent.pathState = NavigationPathState::Failed;
            agent.routeStage = NavigationRouteStage::Idle;
            agent.routeRamp.reset();
            agent.clearRampRouteObservation();
        }
        return RouteSearchStatus::Unreachable;
    }

    const bool candidateChanged = !agent.routeCandidate ||
        agent.routeCandidate->stableSignature != fresh.stableSignature;
    if (candidateChanged)
    {
        cancel(agentBody.id);
        agent.routeCandidate = std::move(fresh);
    }

    RouteCandidate& candidate = *agent.routeCandidate;
    const RouteSearchStatus status =
        m_hierarchicalPlanner.validateNextLeg(
            candidate,
            collisionWorld,
            agentBody,
            request);
    if (status == RouteSearchStatus::Pending)
    {
        if (hasCommittedApproach && agent.hasRemainingPath())
        {
            return RouteSearchStatus::Found;
        }
        agent.pathState = NavigationPathState::Searching;
        return RouteSearchStatus::Pending;
    }
    if (status == RouteSearchStatus::Found &&
        m_hierarchicalPlanner.isCandidateReady(candidate))
    {
        agent.rejectedRouteCandidates.clear();
        agent.pathState = NavigationPathState::Idle;
        return std::nullopt;
    }

    agent.rejectRouteCandidate(candidate.stableSignature);
    for (const auto& legVariant : candidate.legs)
    {
        const LocalRouteLeg* leg =
            std::get_if<LocalRouteLeg>(&legVariant);
        if (!leg || leg->validation != RouteLegValidation::Blocked ||
            !leg->rejectionRamp)
        {
            continue;
        }
        agent.blockRamp(
            *leg->rejectionRamp,
            leg->rejectionZone,
            rampRecheckDelay);
        break;
    }

    cancel(agentBody.id);
    agent.routeCandidate.reset();
    if (hasCommittedApproach)
    {
        return !committedApproachBlocked &&
                       (agent.hasRemainingPath() || agent.arrived())
                   ? RouteSearchStatus::Found
                   : RouteSearchStatus::Pending;
    }

    agent.clearPath();
    agent.pathRetryRemaining = failedPathRetryDelay;
    agent.pathState = NavigationPathState::Failed;
    agent.routeStage = NavigationRouteStage::Idle;
    agent.routeRamp.reset();
    agent.clearRampRouteObservation();
    return RouteSearchStatus::Pending;
}

RouteSearchStatus System::planRampApproach(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    NavigationAgentComponent& agent,
    RampRoute rampRoute)
{
    const RampRouteStep& nextRamp = rampRoute.steps.front();
    const RampLink* ramp = grid.findRamp(nextRamp.ramp);
    if (!ramp)
    {
        return RouteSearchStatus::Unreachable;
    }

    const RampEndpoint& entrance =
        nextRamp.entrance == RampEndpointSide::Lower
            ? ramp->lower
            : ramp->upper;
    const bool followsSameRamp =
        agent.isApproachingRamp() &&
        agent.routeRamp && *agent.routeRamp == ramp->id &&
        agent.rampEntrance == nextRamp.entrance;
    if (!followsSameRamp)
    {
        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::ApproachingRamp);
        agent.routeRamp = ramp->id;
        agent.rampEntrance = nextRamp.entrance;
        agent.beginRampRouteObservation(
            rampRoute.estimatedCost,
            agentBody.position,
            rampRouteSwitchCooldown);
    }

    if (agent.hasRemainingPath() &&
        agentBody.rampTraffic != RampTrafficPolicy::Convoy &&
        !nextWaypointIsTraversable(
            collisionWorld,
            agentBody,
            agent))
    {
        if (agent.routeCandidate)
        {
            agent.rejectRouteCandidate(
                agent.routeCandidate->stableSignature);
            agent.routeCandidate.reset();
        }
        agent.blockRamp(
            ramp->id,
            RampBlockedZone::Entrance,
            rampRecheckDelay);
        cancel(agentBody.id);
        agent.clearPath();
        agent.routeStage = NavigationRouteStage::WaitingForRamp;
        return RouteSearchStatus::Pending;
    }
    if (agent.arrived())
    {
        // If the ramp is currently marked as blocked (via a RampCostOverride),
        // hold at the approach cell instead of trying to enter. This prevents
        // a futile entry attempt that would immediately stall and reverse.
        if (agent.isRampBlocked(ramp->id))
        {
            if (agent.routeCandidate)
            {
                agent.rejectRouteCandidate(
                    agent.routeCandidate->stableSignature);
                agent.routeCandidate.reset();
            }
            agent.routeStage = NavigationRouteStage::WaitingForRamp;
            return RouteSearchStatus::Pending;
        }
        beginRampTraversal(
            agentBody,
            *ramp,
            nextRamp.entrance == RampEndpointSide::Lower,
            agent);
        return RouteSearchStatus::Found;
    }
    if (agent.hasRemainingPath())
    {
        agent.routeStage = NavigationRouteStage::ApproachingRamp;
        return RouteSearchStatus::Found;
    }
    if (!agent.shouldRequestPath())
    {
        return RouteSearchStatus::Pending;
    }

    const LevelGrid* entranceLevel = grid.findLevel(entrance.level);
    const RouteRequest entranceRequest{
        request.destination,
        request.destinationPosition,
        entrance.level,
        entranceLevel
            ? rampApproachCells(*entranceLevel, entrance, agentBody)
            : std::vector<GridCell>{},
        ramp->id,
        request.allowsPositionOnlyDestination,
    };
    const RouteSearchStatus status = planLocal(
        grid,
        collisionWorld,
        agentBody,
        entranceRequest,
        agent);
    if (status != RouteSearchStatus::Unreachable)
    {
        if (status == RouteSearchStatus::Found)
        {
            agent.routeStage = NavigationRouteStage::ApproachingRamp;
        }
        return status;
    }

    agent.blockRamp(
        ramp->id,
        RampBlockedZone::Entrance,
        rampRecheckDelay);
    if (agent.routeCandidate)
    {
        agent.rejectRouteCandidate(
            agent.routeCandidate->stableSignature);
        agent.routeCandidate.reset();
    }
    cancel(agentBody.id);
    agent.clearPath();
    agent.routeStage = NavigationRouteStage::WaitingForRamp;
    return RouteSearchStatus::Pending;
}

void System::transitionRouteStage(
    EntityId agentId,
    NavigationAgentComponent& agent,
    NavigationRouteStage stage)
{
    cancel(agentId);
    agent.clearPath();
    agent.routeStage = stage;
    agent.routeRamp.reset();
    agent.clearRampRouteObservation();
}

RouteSearchStatus System::planLocal(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    NavigationAgentComponent& agent,
    float* outWorldCost)
{
    RouteSearchResult search = m_routePlanner.request(
        grid,
        collisionWorld,
        agentBody,
        request);
    if (search.status == RouteSearchStatus::Pending)
    {
        agent.goalCell.reset();
        agent.waypoints.clear();
        agent.nextWaypoint = 0;
        agent.pathState = NavigationPathState::Searching;
        return search.status;
    }
    if (search.status == RouteSearchStatus::Unreachable)
    {
        agent.clearPath();
        agent.pathRetryRemaining = failedPathRetryDelay;
        agent.pathState = NavigationPathState::Failed;
        return search.status;
    }

    RoutePlan& route = search.route;
    if (outWorldCost)
    {
        *outWorldCost = pathCostInWorldUnits(route.cost);
    }
    agent.clearPath();
    agent.pathRetryRemaining = successfulPathReplanDelay;
    agent.goalCell = route.goalCell;
    agent.waypoints = route.waypoints;
    agent.pathState = agent.waypoints.empty()
                          ? NavigationPathState::Arrived
                          : NavigationPathState::Following;
    return search.status;
}

bool System::settleActiveRamp(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    NavigationAgentComponent& agent,
    float dt)
{
    const int effectiveLevel =
        resolveEffectiveLevel(collisionWorld, agentBody);

    if (agentBody.activeRampId)
    {
        const RouteSearchStatus status = continueActiveRamp(
            grid,
            agentBody,
            effectiveLevel,
            agent,
            dt);
        return status != RouteSearchStatus::Unreachable;
    }

    if (!agent.isRampTransitioning())
    {
        return recoverStrandedRampContact(
            grid,
            collisionWorld,
            agentBody,
            effectiveLevel,
            agent);
    }

    const std::optional<RouteSearchStatus> status =
        continueRampTransition(
            grid,
            collisionWorld,
            agentBody,
            agent,
            dt);
    if (status)
    {
        return *status != RouteSearchStatus::Unreachable;
    }

    if (!agent.destination)
    {
        agent.clearRoute();
    }
    return false;
}

void System::beginRampTraversal(
    const CollisionBodyView& agentBody,
    const RampLink& ramp,
    bool exitUpper,
    NavigationAgentComponent& agent)
{
    cancel(agentBody.id);
    agent.clearPath();
    agent.routeStage = agentBody.activeRampId
                           ? NavigationRouteStage::TraversingRamp
                           : NavigationRouteStage::EnteringRamp;
    agent.routeRamp = ramp.id;
    const RampEndpoint& exit = exitUpper ? ramp.upper : ramp.lower;
    agent.rampExitLevel = exit.level;
    agent.waypoints.push_back(rampExitWaypoint(exit, agentBody));
    agent.pathState = NavigationPathState::Following;
    agent.clearRampRouteObservation();
    clearRampProgress(agent);
}

const RampLink* System::ensureActiveRampCommitted(
    const Grid& grid,
    const CollisionBodyView& agentBody,
    int effectiveLevel,
    NavigationAgentComponent& agent)
{
    const RampLink* ramp = grid.findRamp(*agentBody.activeRampId);
    if (!ramp)
    {
        return nullptr;
    }
    const bool keepsCommittedExit =
        agent.isRampTransitioning() &&
        agent.routeRamp && *agent.routeRamp == ramp->id;
    if (!keepsCommittedExit)
    {
        // A job/target change while already on a ramp first commits to the
        // portal on the current side of the authored boundary.
        const bool exitUpper =
            effectiveLevel == ramp->upper.level;
        agent.rampEntrance =
            exitUpper
                ? RampEndpointSide::Lower
                : RampEndpointSide::Upper;
        beginRampTraversal(
            agentBody,
            *ramp,
            exitUpper,
            agent);
    }
    else if (agent.routeStage != NavigationRouteStage::TraversingRamp)
    {
        agent.routeStage = NavigationRouteStage::TraversingRamp;
        clearRampProgress(agent);
    }
    return ramp;
}

bool System::recoverStrandedRampContact(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    int effectiveLevel,
    NavigationAgentComponent& agent)
{
    for (const RampLink& ramp : grid.ramps())
    {
        if ((ramp.lower.level != effectiveLevel &&
             ramp.upper.level != effectiveLevel) ||
            !collisionWorld.overlapsRamp(
                agentBody,
                agentBody.position,
                ramp.id))
        {
            continue;
        }

        transitionRouteStage(
            agentBody.id,
            agent,
            NavigationRouteStage::ClearingRamp);
        agent.routeRamp = ramp.id;
        agent.rampExitLevel = effectiveLevel;
        agent.rampEntrance =
            effectiveLevel == ramp.lower.level
                ? RampEndpointSide::Upper
                : RampEndpointSide::Lower;
        agent.waypoints.push_back(
            rampExitWaypoint(
                endpointForLevel(ramp, effectiveLevel),
                agentBody,
                static_cast<float>(cellSize)));
        agent.pathState = NavigationPathState::Following;
        clearRampProgress(agent);
        return true;
    }
    return false;
}

void System::refreshRampOverrides(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    EntityId destination,
    NavigationAgentComponent& agent)
{
    const int effectiveLevel =
        resolveEffectiveLevel(collisionWorld, agentBody);
    for (const RampLink& link : grid.ramps())
    {
        const RampTraversalGeometry* ramp =
            collisionWorld.rampById(link.id);
        if (!ramp)
        {
            continue;
        }
        const bool followsSelectedRamp =
            agent.routeRamp && *agent.routeRamp == link.id;
        if (!followsSelectedRamp &&
            effectiveLevel != link.lower.level &&
            effectiveLevel != link.upper.level)
        {
            continue;
        }
        const RampTraversalDirection direction = followsSelectedRamp
            ? (agent.rampEntrance == RampEndpointSide::Lower
                   ? RampTraversalDirection::LowerToUpper
                   : RampTraversalDirection::UpperToLower)
            : (effectiveLevel == link.upper.level
                   ? RampTraversalDirection::UpperToLower
                   : RampTraversalDirection::LowerToUpper);
        const RampBlockage blockage =
            m_rampEvaluator.evaluate(
                collisionWorld,
                agentBody,
                *ramp,
                direction,
                destination);
        if (blockage.blocked())
        {
            agent.blockRamp(
                link.id,
                blockage.zone,
                agentBody.rampTraffic == RampTrafficPolicy::Convoy
                    ? rampTrafficRecheckDelay
                    : rampRecheckDelay);
        }
    }
}

void System::cancel(EntityId agent)
{
    m_routePlanner.cancel(agent);
}

void System::clear()
{
    m_routePlanner.clear();
}

sf::Vector2f System::movementDirection(
    NavigationAgentComponent& agent,
    sf::Vector2f position,
    float movementSpeed,
    float dt) const
{
    constexpr float arrivalTolerance = 1.0f;
    if (dt <= 0.0f || movementSpeed <= 0.0f)
    {
        return {};
    }

    while (agent.hasRemainingPath())
    {
        const sf::Vector2f delta =
            agent.waypoints[agent.nextWaypoint] - position;
        const float distance = std::sqrt(
            delta.x * delta.x + delta.y * delta.y);
        if (distance > arrivalTolerance)
        {
            const float requestedDistance =
                std::min(movementSpeed * dt, distance);
            return delta *
                   (requestedDistance / distance / dt / movementSpeed);
        }
        ++agent.nextWaypoint;
    }
    if (agent.pathState == NavigationPathState::Following)
    {
        agent.pathState = NavigationPathState::Arrived;
    }
    return {};
}

bool System::nextWaypointIsTraversable(
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const NavigationAgentComponent& agent) const
{
    return !agent.hasRemainingPath() ||
            collisionWorld.allowsPosition(
                agentBody,
                agent.waypoints[agent.nextWaypoint]);
}

} // namespace Navigation
