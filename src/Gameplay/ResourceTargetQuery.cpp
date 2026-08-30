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
std::vector<TargetCandidate> findNearestCandidates(
    EntityId workerId,
    const BaseEntity& worker,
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
    
    for (const EntityRegistry::Record& record : entities.records())
    {
        if (std::find(
                rejectedTargets.begin(),
                rejectedTargets.end(),
                record.id) != rejectedTargets.end() ||
            (assignment &&
             assignment->reservedByOther(record.id, workerId)) ||
            !record.entity ||
            !isEligible(
                workerId,
                worker,
                record.id,
                *record.entity,
                resource,
                acquisitionRadius))
        {
            continue;
        }

        const Navigation::LevelGrid* targetGrid = grid.findLevel(
            record.entity->level().current);
        if (!targetGrid)
        {
            continue;
        }
        approachSlots(worker, *record.entity, *targetGrid, slots);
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
            record.entity->level().current,
            goals,
            rampOverrides);
        if (route.found)
        {
            // Insert candidate in sorted order (by estimated cost)
            TargetCandidate candidate{record.id, route.estimatedCost};
            
            // Find insertion point to keep vector sorted by cost (ascending)
            auto it = std::lower_bound(
                candidates.begin(), 
                candidates.end(),
                candidate,
                [](const TargetCandidate& a, const TargetCandidate& b) {
                    return a.estimatedCost < b.estimatedCost;
                });
            
            // Insert if we haven't exceeded the limit
            if (it == candidates.end() || candidates.size() < MAX_TARGET_CANDIDATES_PER_WORKER)
            {
                candidates.insert(it, candidate);
                
                // Trim to max size if needed
                if (candidates.size() > MAX_TARGET_CANDIDATES_PER_WORKER)
                {
                    candidates.pop_back(); // Remove the worst (highest cost)
                }
            }
        }
    }
    
    return candidates;
}

bool isEligible(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    ResourceKind resource,
    float acquisitionRadius)
{
    if (!workerId || !targetId || workerId == targetId ||
        acquisitionRadius <= 0.0f || !target.resourceSource() ||
        !target.resourceSource()->available() ||
        target.resourceSource()->kind() != resource ||
        !target.health() || target.health()->depleted())
    {
        return false;
    }

    const float maximumDistanceSquared =
        acquisitionRadius * acquisitionRadius;
    return distanceSquared(
            worker.transform().position,
            target.transform().position) <=
        maximumDistanceSquared;
}

bool attackRangeOverlaps(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    const CollisionWorld& collisionWorld)
{
    return worker.attackRange() && target.interaction() &&
           collisionWorld.collisionLevel(workerId) ==
               collisionWorld.collisionLevel(targetId) &&
           InteractionAreaQueries::overlap(
               *worker.attackRange(),
               worker.transform().position,
               worker.facing().horizontal(),
               *target.interaction(),
               target.transform().position,
               target.facing().horizontal());
}

void approachSlots(
    const BaseEntity& worker,
    const BaseEntity& target,
    const Navigation::LevelGrid& grid,
    std::vector<InteractionSlot>& outSlots)
{
    outSlots.clear();
    if (!worker.attackRange() || !target.interaction())
    {
        return;
    }

    const std::optional<sf::FloatRect> targetBounds =
        InteractionAreaQueries::boundsAt(
            *target.interaction(),
            target.transform().position,
            target.facing().horizontal());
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
                *worker.attackRange(),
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
                    target.transform().position.x - workerPosition.x;
                if (horizontalDelta == 0.0f ||
                    (horizontalDelta > 0.0f) !=
                        (facing == HorizontalFacing::Right))
                {
                    continue;
                }

                if (!InteractionAreaQueries::overlap(
                        *worker.attackRange(),
                        workerPosition,
                        facing,
                        *target.interaction(),
                        target.transform().position,
                        target.facing().horizontal()))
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