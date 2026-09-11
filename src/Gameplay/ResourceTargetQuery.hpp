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

// Ignores reservations and temporary route rejections. This distinguishes a
// genuinely exhausted field from a source currently occupied by other pawns.
[[nodiscard]] bool hasEligibleSource(
    EntityId workerId,
    const ComponentRegistry& components,
    ResourceKind resource,
    float acquisitionRadius,
    const EntityRegistry& entities);

}
}
