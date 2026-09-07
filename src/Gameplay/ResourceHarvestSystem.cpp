#include "ResourceHarvestSystem.hpp"

#include "AttackResolver.hpp"
#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"
#include "WorkerOrderState.hpp"

#include <vector>

namespace Gameplay
{
void ResourceHarvestSystem::apply(
    const IntentBuffer& intents,
    HarvestContext& context) const
{
    EntityRegistry& entities = context.entities;
    ComponentRegistry& components = context.components;
    CollisionWorld& collisionWorld = context.collisionWorld;
    ResourceStockpile& stockpile = context.stockpile;
    ResourceAssignmentState& assignment = context.assignment;
    GameplayEventBuffer& outEvents = context.outEvents;
    std::vector<EntityId>& outInterrupted = context.outInterrupted;

    outInterrupted.clear();
    std::vector<EntityId> pendingRemovals;
    for (const Intent& intent : intents)
    {
        const auto* hit = std::get_if<ResourceHitIntent>(&intent);
        if (!hit)
        {
            continue;
        }

        const GatherResourceOrder* order =
            components.getOrder(hit->worker)
                ? components.getOrder(hit->worker)->get<GatherResourceOrder>()
                : nullptr;
        if (!entities.contains(hit->worker) ||
            !entities.contains(hit->source) ||
            !components.getPawn(hit->worker) ||
            !components.getWorker(hit->worker) ||
            !order || order->source != hit->source ||
            !components.getResourceSource(hit->source) ||
            !components.getResourceSource(hit->source)->available() ||
            !components.getHealth(hit->source))
        {
            continue;
        }

        const ResourceWorkStrategy* strategy =
            resourceWorkStrategy(components.getPawn(hit->worker)->job);
        if (!strategy ||
            !strategy->accepts(
                components.getResourceSource(hit->source)->kind()) ||
            !ResourceTargetQueries::attackRangeOverlaps(
                hit->worker,
                components,
                hit->source,
                collisionWorld))
        {
            continue;
        }

        const float appliedDamage =
            components.getHealth(hit->source)->applyDamage(
                strategy->damagePerHit);
        if (appliedDamage <= 0.0f)
        {
            continue;
        }

        outEvents.emplace_back(
            EntityDamagedEvent{
                hit->worker,
                hit->source,
                entities.kind(hit->source),
                appliedDamage,
                damageDirection(components, hit->worker, hit->source),
                components.getTransform(hit->source)->position,
            });

        // The gatherer's tool contacted the resource (interim impact marker).
        // The cue follows the gameplay hit moment for now; a later animation
        // pass may move it to the actual work-impact frame of the clip.
        outEvents.emplace_back(
            WorkImpactCue{
                hit->worker,
                components.getPawn(hit->worker)->job,
                components.getTransform(hit->worker)->position,
            });

        stockpile.deposit(
            components.getResourceSource(hit->source)->kind(),
            components.getResourceSource(hit->source)->yieldPerHit());
        const ResourceSourceComponent* harvestedSource =
            components.getResourceSource(hit->source);
        outEvents.emplace_back(
            ResourceDepositedEvent{
                harvestedSource->kind(),
                harvestedSource->yieldPerHit(),
            });
        if (!components.getHealth(hit->source)->depleted())
        {
            continue;
        }

        components.getResourceSource(hit->source)->deplete();
        outEvents.emplace_back(
            ResourceDepletedEvent{
                hit->source,
                entities.kind(hit->source),
                components.getResourceSource(hit->source)->kind(),
                components.getTransform(hit->source)->position,
                components.getLevel(hit->source)->current,
            });
        outEvents.emplace_back(
            EntityDefeatedEvent{
                hit->source,
                entities.kind(hit->source),
                components.getTransform(hit->source)->position,
                components.getLevel(hit->source)->current,
            });

        // Interrupt the workers reserved on this source (O(workers)) rather
        // than scanning the whole registry, and release their reservations so
        // the depleted source is no longer assigned.
        for (const EntityId workerId :
             assignment.workersOnSource(hit->source))
        {
            const GatherResourceOrder* order =
                components.getOrder(workerId)
                    ? components.getOrder(workerId)->get<GatherResourceOrder>()
                    : nullptr;
            if (!components.getWorker(workerId) ||
                !order || order->source != hit->source)
            {
                continue;
            }
            resetWorkerOrderState(
                workerId,
                components,
                WorkerNavigationReset::ClearAll);
            outInterrupted.push_back(workerId);
        }
        assignment.releaseSource(hit->source);

        if (components.getResourceSource(hit->source)->depletionPolicy() ==
            ResourceDepletionPolicy::RemoveEntity)
        {
            pendingRemovals.push_back(hit->source);
            continue;
        }

        components.getCollision(hit->source)->ellipse =
            components.getResourceSource(hit->source)->depletedCollider();
        components.getCollision(hit->source)->tileMask.reset();
        collisionWorld.updateBody(
            CollisionBodyAdapter::fromEntity(
                hit->source,
                components));
    }

    for (const EntityId entity : pendingRemovals)
    {
        CollisionBodyAdapter::remove(
            entity,
            entities,
            components,
            collisionWorld);
    }
}
}
