#pragma once

#include "InteractionSlot.hpp"
#include "ResourceAssignmentState.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <optional>
#include <vector>

namespace Gameplay
{
namespace ResourceTargetQueries
{
#ifndef MAX_TARGET_CANDIDATES_PER_WORKER
#define MAX_TARGET_CANDIDATES_PER_WORKER 2
#endif

// Shared worker retry policy: how long a worker waits before it may retry a
// resource target that its route search reported as unreachable. Kept in one
// place so the acquisition and execution paths stay in lockstep.
inline constexpr float unreachableTargetRetryDelay = 2.0f;

// Resolves the route anchor a worker should start its current search from,
// honoring a committed ramp traversal and its effective collision level.
[[nodiscard]] std::optional<Navigation::RouteAnchor> resolveStartAnchor(
    EntityId workerId,
    const ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld);

// Candidate for coarse target filtering (shortlist)
struct TargetCandidate
{
    EntityId id;
    float estimatedCost = 0.0f;  // Estimated route cost from worker to target
};

// Stateless, query-only helpers for picking a resource target for a worker.
// No instance state is required, so they are free functions instead of a class.
[[nodiscard]] std::vector<TargetCandidate> findNearestCandidates(
    EntityId workerId,
    const ComponentRegistry& components,
    ResourceKind resource,
    float acquisitionRadius,
    const EntityRegistry& entities,
    const Navigation::Grid& grid,
    const Navigation::RouteAnchor& start,
    const std::vector<EntityId>& rejectedTargets,
    const std::vector<Navigation::RampCostOverride>& rampOverrides,
    // When non-null, sources already reserved by other workers are skipped.
    const ResourceAssignmentState* assignment = nullptr);

[[nodiscard]] bool isEligible(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    ResourceKind resource,
    float acquisitionRadius);

[[nodiscard]] bool attackRangeOverlaps(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    const CollisionWorld& collisionWorld);

// Returns an authored attack-area orientation that overlaps the target at
// the actors' current positions and effective collision levels. Interaction
// legality must not depend on whether navigation has reached a goal-cell
// state; this is especially important while an actor is crossing a ramp.
[[nodiscard]] std::optional<HorizontalFacing> attackFacingForOverlap(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    const CollisionWorld& collisionWorld);

// Fills outSlots with the standing cells the worker may use to interact with
// `target`, clearing it first. The buffer is caller-owned so it can be reused
// across candidates instead of allocating per query.
void approachSlots(
    const ComponentRegistry& components,
    EntityId workerId,
    EntityId targetId,
    const Navigation::LevelGrid& grid,
    std::vector<InteractionSlot>& outSlots);
}
}
