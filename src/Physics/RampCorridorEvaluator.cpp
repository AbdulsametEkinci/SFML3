#include "RampCorridorEvaluator.hpp"

#include "RampGeometryQueries.hpp"

#include <algorithm>
#include <cmath>

namespace
{
float length(sf::Vector2f value)
{
    return std::sqrt(value.x * value.x + value.y * value.y);
}

float dot(sf::Vector2f left, sf::Vector2f right)
{
    return left.x * right.x + left.y * right.y;
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float magnitude = length(value);
    return magnitude > 0.0001f ? value / magnitude : sf::Vector2f{};
}

float ellipseSupportDistance(
    sf::Vector2f radii,
    sf::Vector2f direction)
{
    return std::sqrt(
        radii.x * radii.x * direction.x * direction.x +
        radii.y * radii.y * direction.y * direction.y);
}

float ellipseSupportDistance(
    const EllipseCollider& collider,
    sf::Vector2f direction)
{
    return ellipseSupportDistance(collider.size * 0.5f, direction);
}

// Distance from a point to a finite segment.
float distanceToSegment(
    sf::Vector2f point,
    sf::Vector2f start,
    sf::Vector2f end)
{
    const sf::Vector2f delta = end - start;
    const float lengthSquared =
        delta.x * delta.x + delta.y * delta.y;
    if (lengthSquared <= 0.0001f)
    {
        return length(point - start);
    }
    const float projection = std::clamp(
        ((point.x - start.x) * delta.x +
         (point.y - start.y) * delta.y) /
            lengthSquared,
        0.0f,
        1.0f);
    const sf::Vector2f closest = start + delta * projection;
    return length(point - closest);
}

// True when another ellipse-bodied entity parked at `zoneLevel` stands within
// the rectangular-ish capsule around the segment [from -> to]. The capsule is
// wide enough for the entity's own ellipse, so it catches queueers and parked
// pawns that a single point probe would miss.
bool anyOccupantInCapsule(
    const CollisionWorld& world,
    const CollisionBodyView& agent,
    EntityId ignoredOccupant,
    sf::Vector2f segmentStart,
    sf::Vector2f segmentEnd,
    int zoneLevel,
    bool allowFriendlyQueue = false,
    std::optional<RampId> flowingRamp = std::nullopt,
    std::optional<RampTraversalDirection> flowingDirection = std::nullopt)
{
    for (const CollisionBodyView& candidate : world.bodies())
    {
        if (candidate.id == agent.id ||
            candidate.id == ignoredOccupant ||
            !candidate.collision ||
            !candidate.collision->ellipse ||
            world.collisionLevel(candidate.id) != zoneLevel)
        {
            continue;
        }
        const EllipseCollider& other = *candidate.collision->ellipse;
        const sf::Vector2f center = other.centerAt(candidate.position);

        // Same-team combat units are ordered by physical separation at the
        // portal. Treating every queue member as a navigation obstacle makes
        // the front and rear units reject one another and can deadlock the
        // whole lane.
        if (allowFriendlyQueue &&
            canShareRampConvoy(agent, candidate))
        {
            continue;
        }

        // Only an actor whose traversal state still owns this ramp and
        // direction is part of the same active flow. A unit parked beyond the
        // exit must remain a blockage; otherwise navigation says "clear"
        // while physical collision keeps the follower trapped at the portal.
        if (flowingRamp && flowingDirection &&
            canShareRampConvoy(agent, candidate))
        {
            const bool sameActiveFlow =
                candidate.activeRampId == flowingRamp &&
                candidate.rampDirection == flowingDirection;
            if (sameActiveFlow)
            {
                continue;
            }
        }

        const sf::Vector2f candidateRadii =
            ellipseRadiiAgainst(candidate, agent);
        const float capsuleRadius =
            std::max(candidateRadii.x, candidateRadii.y);
        if (distanceToSegment(center, segmentStart, segmentEnd) <=
            capsuleRadius)
        {
            return true;
        }
    }
    return false;
}

// Ramps are directional single-lane corridors. Same-direction dynamic actors
// may form a convoy once the leading collider has opened a safe center-to-
// center gap. Opposing traffic and non-shareable actors keep exclusive access.
RampBlockedZone riderBlockage(
    const CollisionWorld& world,
    const CollisionBodyView& agent,
    const RampTraversalGeometry& ramp,
    RampTraversalDirection requestedDirection,
    sf::Vector2f entrancePortal,
    sf::Vector2f travelDirection)
{
    constexpr float convoySpacing = 10.0f;
    const bool agentAlreadyOnRamp =
        agent.activeRampId && *agent.activeRampId == ramp.id;
    for (const CollisionBodyView& candidate : world.bodies())
    {
        if (candidate.id == agent.id ||
            !candidate.collision ||
            !candidate.collision->ellipse)
        {
            continue;
        }
        // Only a body whose traversal state owns this ramp counts as a
        // rider; a grounded entity (e.g. a tree) whose ellipse merely
        // overlaps the corridor from behind the ramp must not block it.
        if (!candidate.activeRampId ||
            *candidate.activeRampId != ramp.id)
        {
            continue;
        }
        const int candidateLevel =
            world.collisionLevel(candidate.id);
        if (candidateLevel != ramp.lowerLevel &&
            candidateLevel != ramp.lowerLevel + 1)
        {
            continue;
        }
        const EllipseCollider& other = *candidate.collision->ellipse;
        if (!RampGeometryQueries::containsCorridorPoint(
                ramp,
                other.centerAt(candidate.position)))
        {
            continue;
        }
        const bool sharesDirection =
            candidate.rampDirection &&
            *candidate.rampDirection == requestedDirection;
        if (!canShareRampConvoy(agent, candidate) ||
            !sharesDirection)
        {
            return RampBlockedZone::Corridor;
        }

        if (agentAlreadyOnRamp)
        {
            continue;
        }

        const sf::Vector2f candidateCenter =
            other.centerAt(candidate.position);
        const float leaderProgress = dot(
            candidateCenter - entrancePortal,
            travelDirection);
        const sf::Vector2f agentRadii =
            ellipseRadiiAgainst(agent, candidate);
        const sf::Vector2f candidateRadii =
            ellipseRadiiAgainst(candidate, agent);
        const float requiredHeadway =
            ellipseSupportDistance(agentRadii, travelDirection) +
            ellipseSupportDistance(candidateRadii, travelDirection) +
            convoySpacing;
        if (leaderProgress < requiredHeadway)
        {
            return RampBlockedZone::Entrance;
        }
    }
    return RampBlockedZone::None;
}

} // end anonymous namespace

RampBlockage RampCorridorEvaluator::evaluate(
    const CollisionWorld& world,
    const CollisionBodyView& agent,
    const RampTraversalGeometry& ramp,
    RampTraversalDirection traversalDirection,
    EntityId ignoredOccupant) const
{
    if (!agent.collision || !agent.collision->ellipse)
    {
        return {};
    }

    const EllipseCollider& collider = *agent.collision->ellipse;
    const sf::Vector2f lower =
        RampGeometryQueries::midpoint(ramp.lowerPortal);
    const sf::Vector2f upper =
        RampGeometryQueries::midpoint(ramp.upperPortal);
    const sf::Vector2f travel = upper - lower;
    const float rampLength = length(travel);
    if (rampLength <= 0.0001f)
    {
        return {};
    }

    const bool isDescending =
        traversalDirection == RampTraversalDirection::UpperToLower;
    const sf::Vector2f direction = normalized(isDescending ? -travel : travel);
    const float outwardClearance =
        ellipseSupportDistance(collider, direction) + 8.0f;

    const sf::Vector2f entrancePortal =
        isDescending ? upper : lower;
    const int entranceLevel =
        isDescending ? ramp.lowerLevel + 1 : ramp.lowerLevel;

    // Corridor ownership is checked before the portal queues. This allows a
    // same-direction convoy while preserving exclusive access against traffic
    // entering from the opposite side.
    const RampBlockedZone riderZone = riderBlockage(
        world,
        agent,
        ramp,
        traversalDirection,
        entrancePortal,
        direction);
    if (riderZone != RampBlockedZone::None)
    {
        return {riderZone, 0.0f};
    }

    // Entrance: an entity queued just before the portal in the approach direction
    // blocks the approach. Static terrain is deliberately not queried here;
    // the navigation grid already validated the authored approach cells.
    if (anyOccupantInCapsule(
            world,
            agent,
            ignoredOccupant,
            entrancePortal,
            entrancePortal - direction * outwardClearance,
            entranceLevel,
            true))
    {
        return {RampBlockedZone::Entrance, 0.0f};
    }

    // Exit: an entity parked just beyond the portal in the exit direction
    // keeps the pawn from getting out without slipping through it.
    const sf::Vector2f exitPortal =
        isDescending ? lower : upper;
    const int exitLevel =
        isDescending ? ramp.lowerLevel : ramp.lowerLevel + 1;
    if (anyOccupantInCapsule(
            world,
            agent,
            ignoredOccupant,
            exitPortal,
            exitPortal + direction * outwardClearance,
            exitLevel,
            false,
            ramp.id,
            traversalDirection))
    {
        return {RampBlockedZone::Exit, 1.0f};
    }

    return {RampBlockedZone::None, 1.0f};
}
