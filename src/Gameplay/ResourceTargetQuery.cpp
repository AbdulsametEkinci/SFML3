#include "ResourceTargetQuery.hpp"

#include "InteractionAreaQueries.hpp"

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
EntityId ResourceTargetQuery::findNearest(
    EntityId workerId,
    const BaseEntity& worker,
    ResourceKind resource,
    float acquisitionRadius,
    const EntityRegistry& entities,
    const CollisionWorld& collisionWorld) const
{
    EntityId nearest;
    float nearestDistance = std::numeric_limits<float>::max();
    for (const EntityRegistry::Record& record : entities.records())
    {
        if (!record.entity ||
            !isEligible(
                workerId,
                worker,
                record.id,
                *record.entity,
                resource,
                acquisitionRadius,
                collisionWorld))
        {
            continue;
        }

        const float candidateDistance = distanceSquared(
            worker.transform().position,
            record.entity->transform().position);
        if (candidateDistance < nearestDistance)
        {
            nearest = record.id;
            nearestDistance = candidateDistance;
        }
    }
    return nearest;
}

bool ResourceTargetQuery::isEligible(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    ResourceKind resource,
    float acquisitionRadius,
    const CollisionWorld& collisionWorld) const
{
    if (!workerId || !targetId || workerId == targetId ||
        acquisitionRadius <= 0.0f ||
        !target.resourceSource() ||
        !target.resourceSource()->available() ||
        target.resourceSource()->kind() != resource ||
        !target.health() || target.health()->depleted())
    {
        return false;
    }

    if (collisionWorld.collisionLevel(workerId) !=
        collisionWorld.collisionLevel(targetId))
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

bool ResourceTargetQuery::attackRangeOverlaps(
    EntityId workerId,
    const BaseEntity& worker,
    EntityId targetId,
    const BaseEntity& target,
    const CollisionWorld& collisionWorld) const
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
}
