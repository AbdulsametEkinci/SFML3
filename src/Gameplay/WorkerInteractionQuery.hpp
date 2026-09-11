#pragma once

#include "InteractionSlot.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"
#include <optional>
#include <vector>

namespace Gameplay::WorkerInteractionQueries
{
inline constexpr float unreachableTargetRetryDelay = 2.0f;
// Resolves the route anchor a worker should start its current search from,
// honoring a committed ramp traversal and its effective collision level.
[[nodiscard]] std::optional<Navigation::RouteAnchor> resolveStartAnchor(
    EntityId workerId,
    const ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld);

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
