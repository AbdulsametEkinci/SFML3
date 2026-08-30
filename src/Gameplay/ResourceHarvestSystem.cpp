#include "ResourceHarvestSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"
#include "WorkerOrderState.hpp"

#include <cmath>
#include <vector>

namespace
{
sf::Vector2f damageDirection(
    const BaseEntity& source,
    const BaseEntity& target)
{
    const sf::Vector2f delta =
        target.transform().position - source.transform().position;
    const float length = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    if (length > 0.001f)
    {
        return delta / length;
    }
    return source.facing().horizontal() == HorizontalFacing::Left
               ? sf::Vector2f{-1.0f, 0.0f}
               : sf::Vector2f{1.0f, 0.0f};
}
}

namespace Gameplay
{
void ResourceHarvestSystem::apply(
    const IntentBuffer& intents,
    EntityRegistry& entities,
    CollisionWorld& collisionWorld,
    ResourceStockpile& stockpile,
    GameplayEventBuffer& outEvents,
    ResourceAssignmentState& assignment,
    std::vector<EntityId>& outInterrupted) const
{
    outInterrupted.clear();
    std::vector<EntityId> pendingRemovals;
    for (const Intent& intent : intents)
    {
        const auto* hit = std::get_if<ResourceHitIntent>(&intent);
        if (!hit)
        {
            continue;
        }

        BaseEntity* workerEntity = entities.find(hit->worker);
        BaseEntity* sourceEntity = entities.find(hit->source);
        const GatherResourceOrder* order =
            workerEntity && workerEntity->orders()
                ? workerEntity->orders()->get<GatherResourceOrder>()
                : nullptr;
        if (!workerEntity || !sourceEntity ||
            !workerEntity->pawn() || !workerEntity->worker() ||
            !order || order->source != hit->source ||
            !sourceEntity->resourceSource() ||
            !sourceEntity->resourceSource()->available() ||
            !sourceEntity->health())
        {
            continue;
        }

        const ResourceWorkStrategy* strategy =
            resourceWorkStrategy(workerEntity->pawn()->job);
        if (!strategy ||
            !strategy->accepts(
                sourceEntity->resourceSource()->kind()) ||
            !ResourceTargetQueries::attackRangeOverlaps(
                hit->worker,
                *workerEntity,
                hit->source,
                *sourceEntity,
                collisionWorld))
        {
            continue;
        }

        const float appliedDamage =
            sourceEntity->health()->applyDamage(
                strategy->damagePerHit);
        if (appliedDamage <= 0.0f)
        {
            continue;
        }

        outEvents.emplace_back(
            EntityDamagedEvent{
                hit->worker,
                hit->source,
                sourceEntity->identity().kind,
                appliedDamage,
                damageDirection(*workerEntity, *sourceEntity),
            });

        stockpile.deposit(
            sourceEntity->resourceSource()->kind(),
            sourceEntity->resourceSource()->yieldPerHit());
        if (!sourceEntity->health()->depleted())
        {
            continue;
        }

        sourceEntity->resourceSource()->deplete();
        outEvents.emplace_back(
            EntityDefeatedEvent{
                hit->source,
                sourceEntity->identity().kind,
                sourceEntity->transform().position,
                sourceEntity->level().current,
            });

        // Interrupt the workers reserved on this source (O(workers)) rather
        // than scanning the whole registry, and release their reservations so
        // the depleted source is no longer assigned.
        for (const EntityId workerId :
             assignment.workersOnSource(hit->source))
        {
            BaseEntity* workerEntity = entities.find(workerId);
            const GatherResourceOrder* order =
                workerEntity && workerEntity->orders()
                    ? workerEntity->orders()->get<GatherResourceOrder>()
                    : nullptr;
            if (!workerEntity || !workerEntity->worker() ||
                !order || order->source != hit->source)
            {
                continue;
            }
            resetWorkerOrderState(
                *workerEntity,
                WorkerNavigationReset::ClearAll);
            outInterrupted.push_back(workerId);
        }
        assignment.releaseSource(hit->source);

        if (sourceEntity->resourceSource()->depletionPolicy() ==
            ResourceDepletionPolicy::RemoveEntity)
        {
            pendingRemovals.push_back(hit->source);
            continue;
        }

        sourceEntity->collision().ellipse =
            sourceEntity->resourceSource()->depletedCollider();
        sourceEntity->collision().tileMask.reset();
        collisionWorld.updateBody(
            CollisionBodyAdapter::fromEntity(
                hit->source,
                *sourceEntity));
    }

    for (const EntityId entity : pendingRemovals)
    {
        collisionWorld.removeBody(entity);
        (void)entities.remove(entity);
    }
}
}
