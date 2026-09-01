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

sf::Vector2f normalized(sf::Vector2f value)
{
    const float magnitude = length(value);
    return magnitude > 0.0001f ? value / magnitude : sf::Vector2f{};
}

float ellipseSupportDistance(
    const EllipseCollider& collider,
    sf::Vector2f direction)
{
    const sf::Vector2f radii = collider.size * 0.5f;
    return std::sqrt(
        radii.x * radii.x * direction.x * direction.x +
        radii.y * radii.y * direction.y * direction.y);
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
    EntityId self,
    EntityId ignoredOccupant,
    sf::Vector2f segmentStart,
    sf::Vector2f segmentEnd,
    int zoneLevel)
{
    for (const CollisionBodyView& candidate : world.bodies())
    {
        if (candidate.id == self ||
            candidate.id == ignoredOccupant ||
            !candidate.collision ||
            !candidate.collision->ellipse ||
            world.collisionLevel(candidate.id) != zoneLevel)
        {
            continue;
        }
        const EllipseCollider& other = *candidate.collision->ellipse;
        const sf::Vector2f center = other.centerAt(candidate.position);
        const float capsuleRadius =
            std::max(other.size.x, other.size.y) * 0.5f;
        if (distanceToSegment(center, segmentStart, segmentEnd) <=
            capsuleRadius)
        {
            return true;
        }
    }
    return false;
}

// Any rider physically on the corridor makes the ramp "dolu". Ramp capacity is
// one by design (canShareRampCorridor is never enabled), so a rider on either
// half of the slope blocks the traverse and followers must wait.
bool anyRiderOnCorridor(
    const CollisionWorld& world,
    EntityId self,
    const RampTraversalGeometry& ramp)
{
    for (const CollisionBodyView& candidate : world.bodies())
    {
        if (candidate.id == self ||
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
        return true;
    }
    return false;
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

    // Entrance: an entity queued just before the portal in the approach direction
    // blocks the approach. Static terrain is deliberately not queried here;
    // the navigation grid already validated the authored approach cells.
    const sf::Vector2f entrancePortal =
        isDescending ? upper : lower;
    const int entranceLevel =
        isDescending ? ramp.lowerLevel + 1 : ramp.lowerLevel;
    if (anyOccupantInCapsule(
            world,
            agent.id,
            ignoredOccupant,
            entrancePortal,
            entrancePortal - direction * outwardClearance,
            entranceLevel))
    {
        return {RampBlockedZone::Entrance, 0.0f};
    }

    // Corridor: any rider on the ramp blocks it.
    if (anyRiderOnCorridor(world, agent.id, ramp))
    {
        return {RampBlockedZone::Corridor, 0.5f};
    }

    // Exit: an entity parked just beyond the portal in the exit direction
    // keeps the pawn from getting out without slipping through it.
    const sf::Vector2f exitPortal =
        isDescending ? lower : upper;
    const int exitLevel =
        isDescending ? ramp.lowerLevel : ramp.lowerLevel + 1;
    if (anyOccupantInCapsule(
            world,
            agent.id,
            ignoredOccupant,
            exitPortal,
            exitPortal + direction * outwardClearance,
            exitLevel))
    {
        return {RampBlockedZone::Exit, 1.0f};
    }

    return {RampBlockedZone::None, 1.0f};
}
