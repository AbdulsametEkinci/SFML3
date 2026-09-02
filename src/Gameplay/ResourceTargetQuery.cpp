#include "ResourceTargetQuery.hpp"

#include "InteractionAreaQueries.hpp"

#include <algorithm>
#include <array>
#include <limits>

namespace
{
float distanceSquared(sf::Vector2f first, sf::Vector2f second)
{
    const sf::Vector2f delta = second - first;
    return delta.x * delta.x + delta.y * delta.y;
}
}

namespace Gameplay
{
namespace ResourceTargetQueries
{
std::optional<Navigation::RouteAnchor> resolveStartAnchor(
    EntityId workerId,
    const ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld)
{
    int effectiveLevel = collisionWorld.collisionLevel(workerId);
    if (effectiveLevel < 0)
    {
        effectiveLevel = components.getLevel(workerId)->current;
    }

    std::optional<RampId> rampAnchor =
        components.getRampTraversal(workerId)->activeRampId;
    if (components.getNavigationAgent(workerId) &&
        components.getNavigationAgent(workerId)->isRampTransitioning())
    {
        rampAnchor = components.getNavigationAgent(workerId)->routeRamp;
        effectiveLevel = components.getNavigationAgent(workerId)->rampExitLevel;
    }

    const Navigation::RouteAnchor anchor =
        navigationGrid.routeAnchor(
            components.getTransform(workerId)->position,
            effectiveLevel,
            rampAnchor);
    return navigationGrid.findLevel(anchor.level)
               ? std::optional<Navigation::RouteAnchor>{anchor}
               : std::nullopt;
}

std::vector<TargetCandidate> findNearestCandidates(
    EntityId workerId,
    const ComponentRegistry& components,
    ResourceKind resource,
    float acquisitionRadius,
    const EntityRegistry& entities,
    const Navigation::Grid& grid,
    const Navigation::RouteAnchor& start,
    const std::vector<EntityId>& rejectedTargets,
    const std::vector<Navigation::RampCostOverride>& rampOverrides,
    const ResourceAssignmentState* assignment)
{
    std::vector<TargetCandidate> candidates;
    candidates.reserve(MAX_TARGET_CANDIDATES_PER_WORKER);
    std::vector<InteractionSlot> slots;
    std::vector<GridCell> goals;

    for (const EntityId& targetId : entities.ids())
    {
        if (std::find(
                rejectedTargets.begin(),
                rejectedTargets.end(),
                targetId) != rejectedTargets.end() ||
            (assignment &&
             assignment->reservedByOther(targetId, workerId)) ||
            !isEligible(
                workerId,
                components,
                targetId,
                resource,
                acquisitionRadius))
        {
            continue;
        }

        const Navigation::LevelGrid* targetGrid = grid.findLevel(
            components.getLevel(targetId)->current);
        if (!targetGrid)
        {
            continue;
        }
        approachSlots(components, workerId, targetId, *targetGrid, slots);
        if (slots.empty())
        {
            continue;
        }
        goals.clear();
        goals.reserve(slots.size());
        for (const InteractionSlot& slot : slots)
        {
            goals.push_back(slot.cell);
        }

        const Navigation::RampRoute route = grid.findRampRoute(
            start,
            components.getLevel(targetId)->current,
            goals,
            rampOverrides);
        if (route.found)
        {
            TargetCandidate candidate{targetId, route.estimatedCost};

            const auto insertion = std::lower_bound(
                candidates.begin(),
                candidates.end(),
                candidate,
                [](const TargetCandidate& a, const TargetCandidate& b)
                {
                    return a.estimatedCost < b.estimatedCost;
                });

            candidates.insert(insertion, candidate);
            if (candidates.size() > MAX_TARGET_CANDIDATES_PER_WORKER)
            {
                candidates.pop_back();
            }
        }
    }

    return candidates;
}

bool isEligible(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    ResourceKind resource,
    float acquisitionRadius)
{
    if (!workerId || !targetId || workerId == targetId ||
        acquisitionRadius <= 0.0f ||
        !components.getResourceSource(targetId) ||
        !components.getResourceSource(targetId)->available() ||
        components.getResourceSource(targetId)->kind() != resource ||
        !components.getHealth(targetId) ||
        components.getHealth(targetId)->depleted())
    {
        return false;
    }

    const float maximumDistanceSquared =
        acquisitionRadius * acquisitionRadius;
    return distanceSquared(
            components.getTransform(workerId)->position,
            components.getTransform(targetId)->position) <=
        maximumDistanceSquared;
}

bool attackRangeOverlaps(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    const CollisionWorld& collisionWorld)
{
    if (!components.getAttackRange(workerId) ||
        !components.getInteraction(targetId) ||
        collisionWorld.collisionLevel(workerId) !=
            collisionWorld.collisionLevel(targetId))
    {
        return false;
    }

    return InteractionAreaQueries::overlap(
        *components.getAttackRange(workerId),
        components.getTransform(workerId)->position,
        components.getFacing(workerId)->horizontal(),
        *components.getInteraction(targetId),
        components.getTransform(targetId)->position,
        components.getFacing(targetId)->horizontal());
}

std::optional<HorizontalFacing> attackFacingForOverlap(
    EntityId workerId,
    const ComponentRegistry& components,
    EntityId targetId,
    const CollisionWorld& collisionWorld)
{
    if (!components.getAttackRange(workerId) ||
        !components.getInteraction(targetId) ||
        collisionWorld.collisionLevel(workerId) !=
            collisionWorld.collisionLevel(targetId))
    {
        return std::nullopt;
    }

    const HorizontalFacing currentFacing =
        components.getFacing(workerId)->horizontal();
    const std::array<HorizontalFacing, 2> facings{
        currentFacing,
        currentFacing == HorizontalFacing::Left
            ? HorizontalFacing::Right
            : HorizontalFacing::Left,
    };
    for (const HorizontalFacing facing : facings)
    {
        if (InteractionAreaQueries::overlap(
                *components.getAttackRange(workerId),
                components.getTransform(workerId)->position,
                facing,
                *components.getInteraction(targetId),
                components.getTransform(targetId)->position,
                components.getFacing(targetId)->horizontal()))
        {
            return facing;
        }
    }
    return std::nullopt;
}

void approachSlots(
    const ComponentRegistry& components,
    EntityId workerId,
    EntityId targetId,
    const Navigation::LevelGrid& grid,
    std::vector<InteractionSlot>& outSlots)
{
    outSlots.clear();
    if (!components.getAttackRange(workerId) ||
        !components.getInteraction(targetId))
    {
        return;
    }

    const std::optional<sf::FloatRect> targetBounds =
        InteractionAreaQueries::boundsAt(
            *components.getInteraction(targetId),
            components.getTransform(targetId)->position,
            components.getFacing(targetId)->horizontal());
    if (!targetBounds)
    {
        return;
    }

    constexpr std::array<HorizontalFacing, 2> facings{
        HorizontalFacing::Right,
        HorizontalFacing::Left,
    };
    for (const HorizontalFacing facing : facings)
    {
        const std::optional<sf::FloatRect> attackBounds =
            InteractionAreaQueries::boundsAt(
                *components.getAttackRange(workerId),
                {},
                facing);
        if (!attackBounds)
        {
            continue;
        }

        const float attackRight =
            attackBounds->position.x + attackBounds->size.x;
        const float attackBottom =
            attackBounds->position.y + attackBounds->size.y;
        const sf::Vector2f minimum{
            targetBounds->position.x - attackRight,
            targetBounds->position.y - attackBottom,
        };
        const sf::Vector2f maximum{
            targetBounds->position.x + targetBounds->size.x -
                attackBounds->position.x,
            targetBounds->position.y + targetBounds->size.y -
                attackBounds->position.y,
        };
        const GridCell first = grid.worldToCell(minimum);
        const GridCell last = grid.worldToCell(maximum);
        for (int y = std::max(first.y - 1, 0);
             y <= std::min(last.y + 1, grid.height - 1);
             ++y)
        {
            for (int x = std::max(first.x - 1, 0);
                 x <= std::min(last.x + 1, grid.width - 1);
                 ++x)
            {
                const GridCell cell{x, y};
                const sf::Vector2f workerPosition = grid.cellCenter(cell);
                const float horizontalDelta =
                    components.getTransform(targetId)->position.x -
                        workerPosition.x;
                if (horizontalDelta == 0.0f ||
                    (horizontalDelta > 0.0f) !=
                        (facing == HorizontalFacing::Right))
                {
                    continue;
                }

                if (!InteractionAreaQueries::overlap(
                        *components.getAttackRange(workerId),
                        workerPosition,
                        facing,
                        *components.getInteraction(targetId),
                        components.getTransform(targetId)->position,
                        components.getFacing(targetId)->horizontal()))
                {
                    continue;
                }

                const auto duplicate = std::find_if(
                    outSlots.begin(),
                    outSlots.end(),
                    [cell](const InteractionSlot& slot)
                    {
                        return slot.cell == cell;
                    });
                if (duplicate == outSlots.end())
                {
                    outSlots.push_back({cell, facing});
                }
            }
        }
    }
}
}
}
