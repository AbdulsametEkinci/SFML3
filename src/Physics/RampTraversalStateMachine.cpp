#include "RampTraversalStateMachine.hpp"

#include "RampGeometryQueries.hpp"

#include <algorithm>

namespace
{
sf::Vector2f colliderCenter(
    const BaseEntity& entity,
    sf::Vector2f position)
{
    return entity.collision().ellipse
               ? entity.collision().ellipse->centerAt(position)
               : position;
}
}

RampTraversalStateMachine::RampTraversalStateMachine(
    const std::vector<RampGeometry>& ramps)
    : m_ramps(ramps)
{
}

const RampGeometry* RampTraversalStateMachine::rampForMove(
    const BaseEntity& entity,
    sf::Vector2f candidatePosition) const
{
    if (const RampGeometry* active = activeRampForEntity(entity))
    {
        return active;
    }
    return findEntryRamp(
        entity,
        entity.transform().position,
        candidatePosition);
}

const RampGeometry* RampTraversalStateMachine::activeRampForEntity(
    const BaseEntity& entity) const
{
    if (!entity.rampTraversal().activeRampId)
    {
        return nullptr;
    }

    const auto found = std::find_if(
        m_ramps.begin(),
        m_ramps.end(),
        [&entity](const RampGeometry& ramp)
        {
            return ramp.instanceId ==
                   *entity.rampTraversal().activeRampId;
        });
    return found != m_ramps.end() ? &*found : nullptr;
}

void RampTraversalStateMachine::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    const RampGeometry* ramp = activeRampForEntity(entity);
    if (!ramp)
    {
        ramp = findEntryRamp(
            entity,
            previousPosition,
            entity.transform().position);
        if (!ramp)
        {
            return;
        }

        entity.rampTraversal().activeRampId = ramp->instanceId;
        entity.level().current = ramp->lowerLevel + 1;
        return;
    }

    const sf::Vector2f center =
        colliderCenter(entity, entity.transform().position);
    if (RampGeometryQueries::containsCorridorPoint(*ramp, center))
    {
        entity.level().current = ramp->lowerLevel + 1;
        return;
    }

    if (entity.collision().ellipse)
    {
        const sf::Vector2f radii =
            entity.collision().ellipse->size * 0.5f;
        if (RampGeometryQueries::segmentIntersectsEllipse(
                ramp->lowerPortal,
                center,
                radii) ||
            RampGeometryQueries::segmentIntersectsEllipse(
                ramp->upperPortal,
                center,
                radii))
        {
            entity.level().current = ramp->lowerLevel + 1;
            return;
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
        entity.level().current = ramp->lowerLevel;
        entity.rampTraversal().activeRampId = std::nullopt;
    }
    else if (RampGeometryQueries::isOutsideThrough(
                 ramp->upperPortal,
                 upperInterior,
                 center))
    {
        entity.level().current = ramp->lowerLevel + 1;
        entity.rampTraversal().activeRampId = std::nullopt;
    }
}

const RampGeometry* RampTraversalStateMachine::findEntryRamp(
    const BaseEntity& entity,
    sf::Vector2f fromPosition,
    sf::Vector2f toPosition) const
{
    if (!entity.collision().ellipse)
    {
        return nullptr;
    }

    const sf::Vector2f from = colliderCenter(entity, fromPosition);
    const sf::Vector2f to = colliderCenter(entity, toPosition);
    const sf::Vector2f radii =
        entity.collision().ellipse->size * 0.5f;
    for (const RampGeometry& ramp : m_ramps)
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
            entity.level().current == ramp.lowerLevel &&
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
            entity.level().current == ramp.lowerLevel + 1 &&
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
