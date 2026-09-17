#pragma once

#include "RampTrafficPolicy.hpp"
#include "../Navigation/NavigationTypes.hpp"

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class NavigationPathState
{
    Idle,
    Searching,
    Following,
    Arrived,
    Failed,
};

struct NavigationAgentComponent
{
    RampTrafficPolicy rampTraffic = RampTrafficPolicy::Exclusive;
    EntityId destination;
    sf::Vector2f destinationPosition;
    int destinationLevel = 0;
    std::optional<GridCell> goalCell;
    std::vector<sf::Vector2f> waypoints;
    std::size_t nextWaypoint = 0;
    float pathRetryRemaining = 0.0f;
    std::vector<EntityId> rejectedDestinations;
    float rejectedDestinationRetryRemaining = 0.0f;
    // Per-ramp congestion weights consumed by Grid::findRampRoute. A blocked
    // ramp is demoted (huge additive cost) until it reports free for a full
    // recheck window, then it competes by geometry again.
    std::vector<Navigation::RampCostOverride> rampCostOverrides;
    NavigationPathState pathState = NavigationPathState::Idle;
    Navigation::NavigationRouteStage routeStage = Navigation::NavigationRouteStage::Idle;
    std::optional<RampId> routeRamp;
    Navigation::RampEndpointSide rampEntrance =
        Navigation::RampEndpointSide::Lower;
    int rampExitLevel = 0;
    // Set when a same-level destination deliberately uses a portal chain
    // (for example level 0 -> level 1 -> level 0) instead of local A*.
    bool requiresRampTraversal = false;
    sf::Vector2f lastRampPosition;
    float rampStalledElapsed = 0.0f;
    bool observesRampProgress = false;
    float selectedRampRouteRemainingCost = 0.0f;
    sf::Vector2f lastRampRoutePosition;
    float rampRouteSwitchCooldownRemaining = 0.0f;
    bool observesRampRouteProgress = false;

    // Current portal-chain candidate. Alternatives are generated lazily by
    // demoting a rejected edge and asking the static graph again.
    std::optional<Navigation::RouteCandidate> routeCandidate;
    // Candidate signatures rejected while resolving the current destination.
    // This makes alternative-ramp search finite even when the coarse graph's
    // only fallback is a previously failed portal chain.
    std::vector<std::uint64_t> rejectedRouteCandidates;

    [[nodiscard]] bool tracks(
        EntityId target,
        sf::Vector2f targetPosition,
        int targetLevel) const
    {
        constexpr float destinationMovementTolerance = 8.0f;
        const sf::Vector2f delta =
            destinationPosition - targetPosition;
        return tracks(target, targetLevel) &&
               delta.x * delta.x + delta.y * delta.y <=
                   destinationMovementTolerance *
                   destinationMovementTolerance;
    }

    [[nodiscard]] bool matches(
        EntityId target,
        sf::Vector2f targetPosition,
        int targetLevel) const
    {
        return tracks(target, targetPosition, targetLevel);
    }

    [[nodiscard]] bool tracks(
        EntityId target,
        int targetLevel) const
    {
        return destination == target &&
               destinationLevel == targetLevel;
    }

    [[nodiscard]] bool hasRemainingPath() const
    {
        return nextWaypoint < waypoints.size();
    }

    [[nodiscard]] bool isRampBlocked(RampId ramp) const
    {
        return std::any_of(
            rampCostOverrides.begin(),
            rampCostOverrides.end(),
            [ramp](const Navigation::RampCostOverride& override)
            {
                return override.id == ramp;
            });
    }

    [[nodiscard]] bool rejectsRouteCandidate(
        std::uint64_t signature) const
    {
        return std::find(
                   rejectedRouteCandidates.begin(),
                   rejectedRouteCandidates.end(),
                   signature) != rejectedRouteCandidates.end();
    }

    void rejectRouteCandidate(std::uint64_t signature)
    {
        if (signature != 0 && !rejectsRouteCandidate(signature))
        {
            rejectedRouteCandidates.push_back(signature);
        }
    }

    [[nodiscard]] bool canRequestPath() const
    {
        return pathRetryRemaining <= 0.0f;
    }

    [[nodiscard]] bool shouldRequestPath() const
    {
        return pathState == NavigationPathState::Idle ||
               pathState == NavigationPathState::Searching ||
               (pathState == NavigationPathState::Failed &&
                canRequestPath());
    }

    [[nodiscard]] bool arrived() const
    {
        return pathState == NavigationPathState::Arrived;
    }

    [[nodiscard]] bool rejects(EntityId target) const
    {
        return std::find(
                    rejectedDestinations.begin(),
                    rejectedDestinations.end(),
                    target) != rejectedDestinations.end();
    }

    void reject(EntityId target, float retryDelay)
    {
        if (target && !rejects(target))
        {
            rejectedDestinations.push_back(target);
        }
        rejectedDestinationRetryRemaining = std::max(
            rejectedDestinationRetryRemaining,
            std::max(retryDelay, 0.0f));
    }

    void blockRamp(
        RampId ramp,
        RampBlockedZone zone,
        float recheckDelay)
    {
        if (!ramp)
        {
            return;
        }
        const auto found = std::find_if(
            rampCostOverrides.begin(),
            rampCostOverrides.end(),
            [ramp](const Navigation::RampCostOverride& override)
            {
                return override.id == ramp;
            });
        if (found == rampCostOverrides.end())
        {
            rampCostOverrides.push_back(
                {
                    ramp,
                    zone,
                    std::max(recheckDelay, 0.0f),
                });
            return;
        }
        found->zone = zone;
        found->recheckRemaining = std::max(
            found->recheckRemaining,
            std::max(recheckDelay, 0.0f));
    }

    [[nodiscard]] bool isApproachingRamp() const
    {
        return routeStage == Navigation::NavigationRouteStage::ApproachingRamp ||
               routeStage == Navigation::NavigationRouteStage::WaitingForRamp;
    }

    [[nodiscard]] bool isRampTransitioning() const
    {
        return routeStage == Navigation::NavigationRouteStage::EnteringRamp ||
               routeStage == Navigation::NavigationRouteStage::TraversingRamp ||
               routeStage == Navigation::NavigationRouteStage::ClearingRamp;
    }

    void beginRampRouteObservation(
        float estimatedRemainingCost,
        sf::Vector2f position,
        float switchCooldown)
    {
        selectedRampRouteRemainingCost =
            std::max(estimatedRemainingCost, 0.0f);
        lastRampRoutePosition = position;
        rampRouteSwitchCooldownRemaining =
            std::max(switchCooldown, 0.0f);
        observesRampRouteProgress = true;
    }

    void refreshRampRouteEstimate(
        float estimatedRemainingCost,
        sf::Vector2f position)
    {
        selectedRampRouteRemainingCost =
            std::max(estimatedRemainingCost, 0.0f);
        lastRampRoutePosition = position;
        observesRampRouteProgress = true;
    }

    void updateRampRouteProgress(sf::Vector2f position)
    {
        if (!observesRampRouteProgress)
        {
            lastRampRoutePosition = position;
            return;
        }

        const sf::Vector2f delta = position - lastRampRoutePosition;
        selectedRampRouteRemainingCost = std::max(
            selectedRampRouteRemainingCost -
                std::sqrt(delta.x * delta.x + delta.y * delta.y),
            0.0f);
        lastRampRoutePosition = position;
    }

    void clearRampRouteObservation()
    {
        selectedRampRouteRemainingCost = 0.0f;
        lastRampRoutePosition = {};
        observesRampRouteProgress = false;
    }

    void update(float dt)
    {
        const float elapsed = std::max(dt, 0.0f);
        pathRetryRemaining = std::max(
            pathRetryRemaining - elapsed,
            0.0f);
        rampRouteSwitchCooldownRemaining = std::max(
            rampRouteSwitchCooldownRemaining - elapsed,
            0.0f);
        if (!rejectedDestinations.empty())
        {
            rejectedDestinationRetryRemaining = std::max(
                rejectedDestinationRetryRemaining - elapsed,
                0.0f);
            if (rejectedDestinationRetryRemaining <= 0.0f)
            {
                rejectedDestinations.clear();
            }
        }
        if (!rampCostOverrides.empty())
        {
            for (Navigation::RampCostOverride& override :
                 rampCostOverrides)
            {
                override.recheckRemaining = std::max(
                    override.recheckRemaining - elapsed,
                    0.0f);
            }
            rampCostOverrides.erase(
                std::remove_if(
                    rampCostOverrides.begin(),
                    rampCostOverrides.end(),
                    [](const Navigation::RampCostOverride& override)
                    {
                        return override.recheckRemaining <= 0.0f;
                    }),
                rampCostOverrides.end());
        }
    }

    void clearPath()
    {
        goalCell.reset();
        waypoints.clear();
        nextWaypoint = 0;
        pathRetryRemaining = 0.0f;
        pathState = NavigationPathState::Idle;
    }

    void clearDestination()
    {
        destination = {};
        destinationPosition = {};
        destinationLevel = 0;
        requiresRampTraversal = false;
        routeCandidate.reset();
        rejectedRouteCandidates.clear();
    }

    void clearRoute()
    {
        clearDestination();
        routeStage = Navigation::NavigationRouteStage::Idle;
        routeRamp.reset();
        rampEntrance = Navigation::RampEndpointSide::Lower;
        rampExitLevel = 0;
        requiresRampTraversal = false;
        lastRampPosition = {};
        rampStalledElapsed = 0.0f;
        observesRampProgress = false;
        rampRouteSwitchCooldownRemaining = 0.0f;
        clearRampRouteObservation();
        clearPath();
    }

    void clear()
    {
        clearRoute();
        rejectedDestinations.clear();
        rejectedDestinationRetryRemaining = 0.0f;
        rampCostOverrides.clear();
    }
};
