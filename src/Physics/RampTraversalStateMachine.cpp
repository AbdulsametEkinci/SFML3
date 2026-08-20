#include "RampTraversalStateMachine.hpp"

#include "RampGeometryQueries.hpp"

#include <algorithm>

namespace
{
const EllipseCollider* ellipse(const CollisionBodyView& body)
{
    return body.collision && body.collision->ellipse
               ? &*body.collision->ellipse
               : nullptr;
}

sf::Vector2f colliderCenter(
    const CollisionBodyView& body,
    sf::Vector2f position)
{
    const EllipseCollider* collider = ellipse(body);
    return collider ? collider->centerAt(position) : position;
}
}

RampTraversalStateMachine::RampTraversalStateMachine(
    const std::vector<RampTraversalGeometry>& ramps)
    : m_ramps(ramps)
{
}

const RampTraversalGeometry* RampTraversalStateMachine::rampForMove(
    const CollisionBodyView& body,
    sf::Vector2f candidatePosition) const
{
    if (const RampTraversalGeometry* active = activeRampForBody(body))
    {
        return active;
    }
    return findEntryRamp(body, body.position, candidatePosition);
}

const RampTraversalGeometry*
RampTraversalStateMachine::activeRampForBody(
    const CollisionBodyView& body) const
{
    if (!body.activeRampId)
    {
        return nullptr;
    }

    const auto found = std::find_if(
        m_ramps.begin(),
        m_ramps.end(),
        [&body](const RampTraversalGeometry& ramp)
        {
            return ramp.id == *body.activeRampId;
        });
    return found != m_ramps.end() ? &*found : nullptr;
}

RampTransition RampTraversalStateMachine::transitionAfterAccepted(
    const CollisionBodyView& body,
    sf::Vector2f acceptedPosition) const
{
    RampTransition result{body.level, body.activeRampId};
    const RampTraversalGeometry* ramp = activeRampForBody(body);
    if (!ramp)
    {
        ramp = findEntryRamp(body, body.position, acceptedPosition);
        if (ramp)
        {
            result.activeRampId = ramp->id;
            result.level = ramp->lowerLevel + 1;
        }
        return result;
    }

    const sf::Vector2f center = colliderCenter(body, acceptedPosition);
    if (RampGeometryQueries::containsCorridorPoint(*ramp, center))
    {
        result.level = ramp->lowerLevel + 1;
        return result;
    }

    if (const EllipseCollider* collider = ellipse(body))
    {
        const sf::Vector2f radii = collider->size * 0.5f;
        if (RampGeometryQueries::segmentIntersectsEllipse(
                ramp->lowerPortal,
                center,
                radii) ||
            RampGeometryQueries::segmentIntersectsEllipse(
                ramp->upperPortal,
                center,
                radii))
        {
            result.level = ramp->lowerLevel + 1;
            return result;
        }
    }

    const sf::Vector2f lowerInterior =
        RampGeometryQueries::midpoint(ramp->upperPortal);
    const sf::Vector2f upperInterior =
        RampGeometryQueries::midpoint(ramp->lowerPortal);
    if (RampGeometryQueries::isOutsideThrough(
            ramp->lowerPortal,
            lowerInterior,
            center))
    {
        result.level = ramp->lowerLevel;
        result.activeRampId.reset();
    }
    else if (RampGeometryQueries::isOutsideThrough(
                 ramp->upperPortal,
                 upperInterior,
                 center))
    {
        result.level = ramp->lowerLevel + 1;
        result.activeRampId.reset();
    }
    return result;
}

const RampTraversalGeometry* RampTraversalStateMachine::findEntryRamp(
    const CollisionBodyView& body,
    sf::Vector2f fromPosition,
    sf::Vector2f toPosition) const
{
    const EllipseCollider* collider = ellipse(body);
    if (!collider)
    {
        return nullptr;
    }

    const sf::Vector2f from = colliderCenter(body, fromPosition);
    const sf::Vector2f to = colliderCenter(body, toPosition);
    const sf::Vector2f radii = collider->size * 0.5f;
    for (const RampTraversalGeometry& ramp : m_ramps)
    {
        const sf::Vector2f lowerInterior =
            RampGeometryQueries::midpoint(ramp.upperPortal);
        const sf::Vector2f upperInterior =
            RampGeometryQueries::midpoint(ramp.lowerPortal);
        const bool touchesLower =
            RampGeometryQueries::segmentIntersectsEllipse(
                ramp.lowerPortal,
                to,
                radii);
        const bool touchesUpper =
            RampGeometryQueries::segmentIntersectsEllipse(
                ramp.upperPortal,
                to,
                radii);
        const bool entersFromLower =
            body.level == ramp.lowerLevel &&
            RampGeometryQueries::movesToward(
                ramp.lowerPortal,
                lowerInterior,
                from,
                to) &&
            (touchesLower ||
             RampGeometryQueries::crossesInto(
                 ramp.lowerPortal,
                 lowerInterior,
                 from,
                 to));
        const bool entersFromUpper =
            body.level == ramp.lowerLevel + 1 &&
            RampGeometryQueries::movesToward(
                ramp.upperPortal,
                upperInterior,
                from,
                to) &&
            (touchesUpper ||
             RampGeometryQueries::crossesInto(
                 ramp.upperPortal,
                 upperInterior,
                 from,
                 to));
        if ((entersFromLower || entersFromUpper) &&
            (RampGeometryQueries::containsCorridorPoint(ramp, to) ||
             touchesLower || touchesUpper))
        {
            return &ramp;
        }
    }
    return nullptr;
}
