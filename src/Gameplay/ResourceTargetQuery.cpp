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
    (void)entities;

    components.each<
        ResourceSourceComponent,
        HealthComponent,
        TransformComponent,
        LevelComponent>(
        [&](
            EntityId targetId,
            const ResourceSourceComponent&,
            const HealthComponent&,
            const TransformComponent&,
            const LevelComponent& targetLevel)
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
            return;
        }

        const Navigation::LevelGrid* targetGrid = grid.findLevel(
            targetLevel.current);
        if (!targetGrid)
        {
            return;
        }
        WorkerInteractionQueries::approachSlots(components, workerId, targetId, *targetGrid, slots);
        if (slots.empty())
        {
            return;
        }
        goals.clear();
        goals.reserve(slots.size());
        for (const InteractionSlot& slot : slots)
        {
            goals.push_back(slot.cell);
        }

        const Navigation::RampRoute route = grid.findRampRoute(
            start,
            targetLevel.current,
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
        });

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
    (void)entities;
    bool found = false;
    components.each<ResourceSourceComponent, HealthComponent>(
        [&](
            EntityId targetId,
            const ResourceSourceComponent&,
            const HealthComponent&)
        {
            if (!found)
            {
                found = isEligible(
                    workerId,
                    components,
                    targetId,
                    resource,
                    acquisitionRadius);
            }
        });
    return found;
}

}
}
