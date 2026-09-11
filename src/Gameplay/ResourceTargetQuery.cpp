#include "ResourceTargetQuery.hpp"

#include "WorkerInteractionQuery.hpp"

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
        WorkerInteractionQueries::approachSlots(components, workerId, targetId, *targetGrid, slots);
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

bool hasEligibleSource(
    EntityId workerId,
    const ComponentRegistry& components,
    ResourceKind resource,
    float acquisitionRadius,
    const EntityRegistry& entities)
{
    const auto& ids = entities.ids();
    return std::any_of(
        ids.begin(), ids.end(),
        [&](EntityId targetId)
        {
            return isEligible(workerId, components, targetId, resource,
                acquisitionRadius);
        });
}

}
}
