#pragma once

#include "../Physics/RampAvailability.hpp"
#include "../World/EntityId.hpp"
#include "../World/WorldGeometry.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace Navigation
{
enum class RampEndpointSide
{
    Lower,
    Upper,
};

enum class RampRoutePolicy
{
    AllowDirect,
    RequireTraversal,
};

enum class NavigationRouteStage
{
    Idle,
    ToDestination,
    ApproachingRamp,
    WaitingForRamp,
    EnteringRamp,
    TraversingRamp,
    ClearingRamp,
};

struct RouteAnchor
{
    int level = 0;
    sf::Vector2f position;
    GridCell cell;
};

struct RampRouteStep
{
    RampId ramp;
    RampEndpointSide entrance = RampEndpointSide::Lower;
};

struct RampRoute
{
    bool found = false;
    float estimatedCost = 0.0f;
    std::vector<RampRouteStep> steps;
};

// A temporary, agent-local cost applied to a congested ramp. It does not
// mutate the shared map or physics geometry.
struct RampCostOverride
{
    RampId id;
    RampBlockedZone zone = RampBlockedZone::None;
    float recheckRemaining = 0.0f;
};

struct RouteRequest
{
    EntityId destination;
    sf::Vector2f destinationPosition;
    int level = 0;
    std::vector<GridCell> goals;
    // While approaching this ramp, same-team Convoy bodies touching the
    // portal are a physical queue, not static A* obstacles.
    std::optional<RampId> convoyRamp;
    // Ground orders have no entity to exempt from obstacle checks. All
    // existing target-based navigation keeps requiring a live handle.
    bool allowsPositionOnlyDestination = false;
};

struct RoutePlan
{
    bool found = false;
    int cost = 0;
    std::optional<GridCell> goalCell;
    std::vector<sf::Vector2f> waypoints;
};

enum class RouteFailureReason
{
    None,
    StaticUnreachable,
    DynamicBlocked,
    RampBusy,
    SearchPending,
    InvalidTarget,
};

enum class RouteLegValidation
{
    Unvalidated,
    Pending,
    Reachable,
    Blocked,
};

struct LocalRouteLeg
{
    int level = 0;
    RouteAnchor start;
    std::vector<RouteAnchor> goalCells;
    RouteLegValidation validation = RouteLegValidation::Unvalidated;
    float verifiedCost = 0.0f;
    std::uint32_t validationStamp = 0;
    // Until transfer-edge rejection has its own cache, this identifies the
    // ramp to demote when this local segment is dynamically blocked.
    std::optional<RampId> rejectionRamp;
    RampBlockedZone rejectionZone = RampBlockedZone::None;
};

struct RampRouteLeg
{
    RampId ramp;
    RampEndpointSide entranceSide = RampEndpointSide::Lower;
    RampEndpointSide exitSide = RampEndpointSide::Upper;
    bool available = true;
    float traversalCost = 0.0f;
};

struct RouteCandidate
{
    std::uint64_t stableSignature = 0;
    std::vector<std::variant<LocalRouteLeg, RampRouteLeg>> legs;
    RouteFailureReason status = RouteFailureReason::SearchPending;
    float estimatedTotalCost = 0.0f;
    float verifiedTotalCost = 0.0f;
    // One-past the next target-side leg to inspect. Index zero is the live
    // agent-to-first-ramp approach and is planned only when execution starts.
    std::size_t nextLegIndex = 0;
};

[[nodiscard]] inline std::uint64_t computeRouteCandidateSignature(
    EntityId target,
    const std::vector<std::variant<LocalRouteLeg, RampRouteLeg>>& legs,
    const std::vector<GridCell>& goalCells)
{
    constexpr std::uint64_t fnvPrime = 1099511628211ULL;
    std::uint64_t hash = 14695981039346656037ULL;

    hash ^= static_cast<std::uint64_t>(target.value);
    hash *= fnvPrime;
    for (const auto& leg : legs)
    {
        if (const auto* ramp = std::get_if<RampRouteLeg>(&leg))
        {
            hash ^= static_cast<std::uint64_t>(ramp->ramp.value);
            hash *= fnvPrime;
            hash ^= static_cast<std::uint64_t>(ramp->entranceSide);
            hash *= fnvPrime;
        }
    }
    for (const GridCell cell : goalCells)
    {
        hash ^= static_cast<std::uint64_t>(
            static_cast<std::uint32_t>(cell.x));
        hash *= fnvPrime;
        hash ^= static_cast<std::uint64_t>(
            static_cast<std::uint32_t>(cell.y));
        hash *= fnvPrime;
    }
    return hash;
}
}
