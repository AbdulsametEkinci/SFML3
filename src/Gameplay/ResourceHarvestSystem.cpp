#include "ResourceHarvestSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"

namespace Gameplay
{
void ResourceHarvestSystem::apply(
    const IntentBuffer& intents,
    EntityRegistry& entities,
    CollisionWorld& collisionWorld,
    ResourceStockpile& stockpile) const
{
    const ResourceTargetQuery targetQuery;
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

        const WorkProfile* profile =
            workProfile(workerEntity->pawn()->job);
        if (!profile ||
            profile->targetResource !=
                sourceEntity->resourceSource()->kind() ||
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
                profile->damagePerHit);
        if (appliedDamage <= 0.0f)
        {
            continue;
        }

        stockpile.deposit(
            sourceEntity->resourceSource()->kind(),
            sourceEntity->resourceSource()->yieldPerHit());
        if (!sourceEntity->health()->depleted())
        {
            continue;
        }

        sourceEntity->resourceSource()->deplete();
        sourceEntity->collision().ellipse =
            sourceEntity->resourceSource()->depletedCollider();
        sourceEntity->collision().tileMask.reset();
        collisionWorld.updateBody(
            CollisionBodyAdapter::fromEntity(
                harvest->source,
                *sourceEntity));

        for (const EntityRegistry::Record& record : entities.records())
        {
            if (record.entity && record.entity->worker() &&
                record.entity->worker()->target == harvest->source)
            {
                record.entity->worker()->reset();
            }
        }
    }
}
}
