#include "HierarchicalRoutePlanner.hpp"

#include <algorithm>
#include <cmath>

namespace Navigation
{
namespace
{
float ellipseSupportDistance(
    const EllipseCollider& collider,
    sf::Vector2f direction)
{
    const sf::Vector2f radii = collider.size * 0.5f;
    return std::sqrt(
        radii.x * radii.x * direction.x * direction.x +
        radii.y * radii.y * direction.y * direction.y);
}

std::vector<GridCell> approachCellsFor(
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

sf::Vector2f projectedExitPosition(
    const RampEndpoint& endpoint,
    const CollisionBodyView& agentBody)
{
    const EllipseCollider* collider =
        agentBody.collision && agentBody.collision->ellipse
            ? &*agentBody.collision->ellipse
            : nullptr;
    if (!collider)
    {
        return endpoint.exitPosition;
    }

    const float clearance =
        ellipseSupportDistance(*collider, endpoint.outwardDirection) +
        2.0f * static_cast<float>(cellSize);
    const sf::Vector2f colliderCenter =
        endpoint.portalCenter + endpoint.outwardDirection * clearance;
    return colliderCenter - collider->localCenter;
}

float worldCost(int pathCost)
{
    constexpr float orthogonalPathCost = 10.0f;
    return static_cast<float>(pathCost) *
           static_cast<float>(cellSize) /
           orthogonalPathCost;
}
}

HierarchicalRoutePlanner::HierarchicalRoutePlanner(
    RoutePlanner& routePlanner)
    : m_routePlanner(routePlanner)
{
}

void HierarchicalRoutePlanner::setGrid(const Grid& grid)
{
    m_grid = &grid;
}

RouteCandidate HierarchicalRoutePlanner::buildCandidate(
    const RouteAnchor& start,
    const RouteRequest& request,
    const RampRoute& rampRoute,
    const CollisionBodyView& agentBody) const
{
    RouteCandidate candidate;
    candidate.estimatedTotalCost = rampRoute.estimatedCost;
    if (!m_grid || !rampRoute.found || rampRoute.steps.empty())
    {
        candidate.status = RouteFailureReason::StaticUnreachable;
        return candidate;
    }

    int currentLevel = start.level;
    sf::Vector2f currentPosition = start.position;
    for (const RampRouteStep& step : rampRoute.steps)
    {
        const RampLink* ramp = m_grid->findRamp(step.ramp);
        if (!ramp)
        {
            candidate.status = RouteFailureReason::StaticUnreachable;
            return candidate;
        }

        const RampEndpoint& entrance =
            step.entrance == RampEndpointSide::Lower
                ? ramp->lower
                : ramp->upper;
        const RampEndpoint& exit =
            step.entrance == RampEndpointSide::Lower
                ? ramp->upper
                : ramp->lower;
        const LevelGrid* entranceLevel =
            m_grid->findLevel(entrance.level);
        if (!entranceLevel || currentLevel != entrance.level)
        {
            candidate.status = RouteFailureReason::StaticUnreachable;
            return candidate;
        }

        candidate.legs.emplace_back(
            makeLocalLeg(
                currentLevel,
                currentPosition,
                approachCellsFor(*entranceLevel, entrance, agentBody),
                ramp->id,
                RampBlockedZone::Entrance));
        candidate.legs.emplace_back(
            makeRampLeg(*ramp, step.entrance));

        currentLevel = exit.level;
        currentPosition = projectedExitPosition(exit, agentBody);
    }

    const RampRouteLeg* finalRamp = nullptr;
    for (auto leg = candidate.legs.rbegin();
         leg != candidate.legs.rend();
         ++leg)
    {
        finalRamp = std::get_if<RampRouteLeg>(&*leg);
        if (finalRamp)
        {
            break;
        }
    }
    if (currentLevel != request.level || !finalRamp)
    {
        candidate.status = RouteFailureReason::StaticUnreachable;
        return candidate;
    }

    candidate.legs.emplace_back(
        makeLocalLeg(
            currentLevel,
            currentPosition,
            request.goals,
            finalRamp->ramp,
            RampBlockedZone::Exit));
    candidate.nextLegIndex = candidate.legs.size();
    candidate.stableSignature = computeRouteCandidateSignature(
        request.destination,
        candidate.legs,
        request.goals);
    return candidate;
}

RouteSearchStatus HierarchicalRoutePlanner::validateNextLeg(
    RouteCandidate& candidate,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& destinationRequest) const
{
    if (!m_grid || candidate.status == RouteFailureReason::StaticUnreachable ||
        candidate.status == RouteFailureReason::DynamicBlocked)
    {
        return RouteSearchStatus::Unreachable;
    }

    while (candidate.nextLegIndex > 1)
    {
        const std::size_t index = candidate.nextLegIndex - 1;
        auto& legVariant = candidate.legs[index];
        if (std::holds_alternative<RampRouteLeg>(legVariant))
        {
            candidate.nextLegIndex = index;
            continue;
        }

        LocalRouteLeg& leg = std::get<LocalRouteLeg>(legVariant);
        if (leg.validation == RouteLegValidation::Reachable)
        {
            candidate.nextLegIndex = index;
            continue;
        }
        if (leg.validation == RouteLegValidation::Blocked)
        {
            return RouteSearchStatus::Unreachable;
        }

        const LevelGrid* level = m_grid->findLevel(leg.level);
        std::vector<GridCell> goals;
        goals.reserve(leg.goalCells.size());
        for (const RouteAnchor& goal : leg.goalCells)
        {
            goals.push_back(goal.cell);
        }
        if (!level || goals.empty() ||
            !level->hasConnectedGoal(leg.start.cell, goals))
        {
            leg.validation = RouteLegValidation::Blocked;
            ++leg.validationStamp;
            candidate.status = RouteFailureReason::StaticUnreachable;
            return RouteSearchStatus::Unreachable;
        }

        CollisionBodyView projectedBody = agentBody;
        projectedBody.position = leg.start.position;
        projectedBody.level = leg.level;
        projectedBody.activeRampId.reset();
        projectedBody.rampDirection.reset();
        RouteRequest legRequest{
            destinationRequest.destination,
            destinationRequest.destinationPosition,
            leg.level,
            std::move(goals),
        };
        legRequest.allowsPositionOnlyDestination =
            destinationRequest.allowsPositionOnlyDestination;
        const RouteSearchResult result = m_routePlanner.requestProjected(
            *m_grid,
            collisionWorld,
            projectedBody,
            legRequest);
        if (result.status == RouteSearchStatus::Pending)
        {
            leg.validation = RouteLegValidation::Pending;
            candidate.status = RouteFailureReason::SearchPending;
            return result.status;
        }
        ++leg.validationStamp;
        if (result.status == RouteSearchStatus::Unreachable)
        {
            leg.validation = RouteLegValidation::Blocked;
            candidate.status = RouteFailureReason::DynamicBlocked;
            return result.status;
        }

        leg.validation = RouteLegValidation::Reachable;
        leg.verifiedCost = worldCost(result.route.cost);
        candidate.verifiedTotalCost += leg.verifiedCost;
        candidate.nextLegIndex = index;
        candidate.status = RouteFailureReason::SearchPending;
        return RouteSearchStatus::Pending;
    }

    candidate.status = RouteFailureReason::None;
    return RouteSearchStatus::Found;
}

bool HierarchicalRoutePlanner::isCandidateReady(
    const RouteCandidate& candidate) const
{
    return candidate.status == RouteFailureReason::None &&
           candidate.nextLegIndex <= 1;
}

LocalRouteLeg HierarchicalRoutePlanner::makeLocalLeg(
    int level,
    sf::Vector2f startPosition,
    const std::vector<GridCell>& goals,
    std::optional<RampId> rejectionRamp,
    RampBlockedZone rejectionZone) const
{
    LocalRouteLeg leg;
    leg.level = level;
    leg.rejectionRamp = rejectionRamp;
    leg.rejectionZone = rejectionZone;

    const LevelGrid* levelGrid = m_grid ? m_grid->findLevel(level) : nullptr;
    if (!levelGrid)
    {
        leg.validation = RouteLegValidation::Blocked;
        return leg;
    }

    leg.start = {
        level,
        startPosition,
        levelGrid->worldToCell(startPosition),
    };
    leg.goalCells.reserve(goals.size());
    for (const GridCell cell : goals)
    {
        if (levelGrid->inside(cell))
        {
            leg.goalCells.push_back(
                {level, levelGrid->cellCenter(cell), cell});
        }
    }
    return leg;
}

RampRouteLeg HierarchicalRoutePlanner::makeRampLeg(
    const RampLink& ramp,
    RampEndpointSide entranceSide) const
{
    RampRouteLeg leg;
    leg.ramp = ramp.id;
    leg.entranceSide = entranceSide;
    leg.exitSide = entranceSide == RampEndpointSide::Lower
                       ? RampEndpointSide::Upper
                       : RampEndpointSide::Lower;
    return leg;
}
}
