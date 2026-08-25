#include "PawnWorkSystem.hpp"

#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"

#include <cmath>

namespace
{
sf::Vector2f normalizedDirection(sf::Vector2f delta)
{
    const float length = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    return length > 0.001f ? delta / length : sf::Vector2f{};
}
}

namespace Gameplay
{
void PawnWorkSystem::collect(
    EntityRegistry& entities,
    const CollisionWorld& collisionWorld,
    float dt,
    IntentBuffer& outIntents) const
{
    const ResourceTargetQuery targetQuery;
    for (const EntityRegistry::Record& record : entities.records())
    {
        BaseEntity* pawn = record.entity.get();
        if (!pawn || !pawn->pawn() || !pawn->worker())
        {
            continue;
        }

        WorkerComponent& worker = *pawn->worker();
        const WorkProfile* profile = workProfile(pawn->pawn()->job);
        if (!profile)
        {
            worker.reset();
            outIntents.emplace_back(MoveIntent{record.id, {}});
            continue;
        }

        BaseEntity* target = entities.find(worker.target);
        if (!target ||
            !targetQuery.isEligible(
                record.id,
                *pawn,
                worker.target,
                *target,
                profile->targetResource,
                profile->acquisitionRadius,
                collisionWorld))
        {
            worker.reset();
            worker.target = targetQuery.findNearest(
                record.id,
                *pawn,
                profile->targetResource,
                profile->acquisitionRadius,
                entities,
                collisionWorld);
            target = entities.find(worker.target);
        }

        if (!target)
        {
            worker.phase = WorkerPhase::Idle;
            outIntents.emplace_back(MoveIntent{record.id, {}});
            continue;
        }

        const sf::Vector2f toTarget =
            target->transform().position - pawn->transform().position;
        if (!targetQuery.attackRangeOverlaps(
                record.id,
                *pawn,
                worker.target,
                *target,
                collisionWorld))
        {
            worker.phase = WorkerPhase::MovingToTarget;
            worker.workElapsed = 0.0f;
            outIntents.emplace_back(
                MoveIntent{record.id, normalizedDirection(toTarget)});
            continue;
        }

        worker.phase = WorkerPhase::Interacting;
        worker.workElapsed += dt;
        pawn->facing().face(toTarget);
        outIntents.emplace_back(MoveIntent{record.id, {}});
        while (profile->hitInterval > 0.0f &&
               worker.workElapsed >= profile->hitInterval)
        {
            worker.workElapsed -= profile->hitInterval;
            outIntents.emplace_back(
                HarvestIntent{record.id, worker.target});
        }
    }
}
}
