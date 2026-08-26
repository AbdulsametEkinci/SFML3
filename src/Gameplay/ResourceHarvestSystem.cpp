#include "ResourceHarvestSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"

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
    GameplayEventBuffer& outEvents) const
{
    const ResourceTargetQuery targetQuery;
    std::vector<EntityId> pendingRemovals;
    for (const Intent& intent : intents)
    {
        const auto* harvest = std::get_if<HarvestIntent>(&intent);
        if (!harvest)
        {
            continue;
        }

        BaseEntity* workerEntity = entities.find(harvest->worker);
        BaseEntity* sourceEntity = entities.find(harvest->source);
        if (!workerEntity || !sourceEntity ||
            !workerEntity->pawn() || !workerEntity->worker() ||
            workerEntity->worker()->target != harvest->source ||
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
            !targetQuery.attackRangeOverlaps(
                harvest->worker,
                *workerEntity,
                harvest->source,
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
                harvest->worker,
                harvest->source,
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

        for (const EntityRegistry::Record& record : entities.records())
        {
            if (record.entity && record.entity->worker() &&
                record.entity->worker()->target == harvest->source)
            {
                record.entity->worker()->reset();
            }
        }

        if (sourceEntity->resourceSource()->depletionPolicy() ==
            ResourceDepletionPolicy::RemoveEntity)
        {
            pendingRemovals.push_back(harvest->source);
            continue;
        }

        sourceEntity->collision().ellipse =
            sourceEntity->resourceSource()->depletedCollider();
        sourceEntity->collision().tileMask.reset();
        collisionWorld.updateBody(
            CollisionBodyAdapter::fromEntity(
                harvest->source,
                *sourceEntity));
    }

    for (const EntityId entity : pendingRemovals)
    {
        collisionWorld.removeBody(entity);
        (void)entities.remove(entity);
    }
}
}
