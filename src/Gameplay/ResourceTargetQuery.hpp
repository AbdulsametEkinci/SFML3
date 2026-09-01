#pragma once

#include "InteractionSlot.hpp"
#include "ResourceAssignmentState.hpp"
#include "../Entity/BaseEntity.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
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
    const BaseEntity& worker,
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
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    ResourceKind resource,
    float acquisitionRadius);

[[nodiscard]] bool attackRangeOverlaps(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    const CollisionWorld& collisionWorld);

// Returns an authored attack-area orientation that overlaps the target at
// the actors' current positions and effective collision levels. Interaction
// legality must not depend on whether navigation has reached a goal-cell
// state; this is especially important while an actor is crossing a ramp.
[[nodiscard]] std::optional<HorizontalFacing> attackFacingForOverlap(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    const CollisionWorld& collisionWorld);

// Fills outSlots with the standing cells the worker may use to interact with
// `target`, clearing it first. The buffer is caller-owned so it can be reused
// across candidates instead of allocating per query.
void approachSlots(
    const BaseEntity& worker,
    const BaseEntity& target,
    const Navigation::LevelGrid& grid,
    std::vector<InteractionSlot>& outSlots);
}
}
