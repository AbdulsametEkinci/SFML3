#include "ResourceProfileCatalog.hpp"

#include <algorithm>

namespace
{
// Gameplay owns when an impact becomes authoritative. These durations mirror
// the Aseprite tags validated at startup; rendering still samples every frame
// from the authored per-frame durations.
constexpr float pawnInteractAxeDuration = 0.6f;
constexpr float pawnInteractKnifeDuration = 0.4f;
constexpr float pawnIdleKnifeDuration = 0.8f;
constexpr float pawnInteractPickaxeDuration = 0.6f;

constexpr float defaultAcquisitionRadius = 768.0f;
constexpr float defaultHarvestDamagePerHit = 10.0f;
constexpr int defaultHarvestYield = 10;

const Gameplay::ResourceSourceProfile treeSource{
    {30.0f},
    {
        ResourceKind::Wood,
        defaultHarvestYield,
        {{32.0f, 16.0f}, {}},
    },
};

const Gameplay::ResourceSourceProfile sheepSource{
    {100.0f},
    {
        ResourceKind::Meat,
        defaultHarvestYield,
        {},
        ResourceDepletionPolicy::RemoveEntity,
    },
};

const Gameplay::ResourceSourceProfile goldSource{
    {100.0f},
    {
        ResourceKind::Gold,
        defaultHarvestYield,
        {},
        ResourceDepletionPolicy::RemoveEntity,
    },
};

// The axe lands mid-swing (half of the 0.6s interact cycle, like the butcher's
// knife), so the chop sound accompanies the blade reaching the trunk instead of
// waiting for the cycle to wrap.
const Gameplay::ResourceWorkStrategy lumberjackWork{
    PawnJob::Lumberjack,
    ResourceKind::Wood,
    defaultAcquisitionRadius,
    pawnInteractAxeDuration,
    0.0f,
    pawnInteractAxeDuration * 0.5f,
    defaultHarvestDamagePerHit,
};

const Gameplay::ResourceWorkStrategy butcherWork{
    PawnJob::Butcher,
    ResourceKind::Meat,
    defaultAcquisitionRadius,
    pawnInteractKnifeDuration,
    pawnIdleKnifeDuration,
    pawnInteractKnifeDuration * 0.5f,
    defaultHarvestDamagePerHit,
};

const Gameplay::ResourceWorkStrategy minerWork{
    PawnJob::Miner,
    ResourceKind::Gold,
    defaultAcquisitionRadius,
    pawnInteractPickaxeDuration,
    0.0f,
    pawnInteractPickaxeDuration * 0.5f,
    defaultHarvestDamagePerHit,
};
}

namespace Gameplay
{
bool ResourceWorkStrategy::accepts(ResourceKind resource) const
{
    return targetResource == resource;
}

int ResourceWorkStrategy::advanceInteraction(
    WorkerComponent& worker,
    float dt) const
{
    worker.isMoving = false;
    if (interactionDuration <= 0.0f)
    {
        worker.subPhase = WorkerSubPhase::Idle;
        worker.workElapsed = 0.0f;
        worker.impactTriggered = false;
        return 0;
    }

    if (worker.subPhase != WorkerSubPhase::Interacting &&
        worker.subPhase != WorkerSubPhase::Recovering)
    {
        worker.subPhase = WorkerSubPhase::Interacting;
        worker.workElapsed = 0.0f;
        worker.impactTriggered = false;
    }

    float remaining = std::max(dt, 0.0f);
    int impacts = 0;
    constexpr float epsilon = 0.00001f;
    while (remaining > epsilon)
    {
        if (worker.subPhase == WorkerSubPhase::Recovering)
        {
            if (recoveryDuration <= 0.0f)
            {
                worker.subPhase = WorkerSubPhase::Interacting;
                worker.workElapsed = 0.0f;
                worker.impactTriggered = false;
                continue;
            }

            const float phaseRemaining = std::max(
                recoveryDuration - worker.workElapsed,
                0.0f);
            const float step = std::min(remaining, phaseRemaining);
            worker.workElapsed += step;
            remaining -= step;
            if (worker.workElapsed + epsilon >= recoveryDuration)
            {
                worker.subPhase = WorkerSubPhase::Interacting;
                worker.workElapsed = 0.0f;
                worker.impactTriggered = false;
            }
            continue;
        }

        const float phaseRemaining = std::max(
            interactionDuration - worker.workElapsed,
            0.0f);
        const float step = std::min(remaining, phaseRemaining);
        worker.workElapsed += step;
        remaining -= step;

        const float clampedImpactTime = std::clamp(
            impactTime,
            0.0f,
            interactionDuration);
        if (!worker.impactTriggered &&
            worker.workElapsed + epsilon >= clampedImpactTime)
        {
            worker.impactTriggered = true;
            ++impacts;
        }

        if (worker.workElapsed + epsilon >= interactionDuration)
        {
            worker.subPhase = recoveryDuration > 0.0f
                               ? WorkerSubPhase::Recovering
                               : WorkerSubPhase::Interacting;
            worker.workElapsed = 0.0f;
            worker.impactTriggered = false;
        }
    }
    return impacts;
}

const ResourceSourceProfile* resourceSourceProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Sheep:
        return &sheepSource;
    case EntityKind::Tree1:
    case EntityKind::Tree2:
    case EntityKind::Tree3:
    case EntityKind::Tree4:
        return &treeSource;
    case EntityKind::Gold1:
    case EntityKind::Gold2:
    case EntityKind::Gold3:
    case EntityKind::Gold4:
    case EntityKind::Gold5:
    case EntityKind::Gold6:
        return &goldSource;
    default:
        return nullptr;
    }
}

const ResourceWorkStrategy* resourceWorkStrategy(PawnJob job)
{
    switch (job)
    {
    case PawnJob::Lumberjack:
        return &lumberjackWork;
    case PawnJob::Butcher:
        return &butcherWork;
    case PawnJob::Miner:
        return &minerWork;
    default:
        return nullptr;
    }
}
}
