#include "ResourceProfileCatalog.hpp"

#include <algorithm>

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
    return worker.cycle.advance(
        {interactionDuration, impactTime, recoveryDuration}, dt) ? 1 : 0;
}

void ResourceWorkCatalog::set(ResourceWorkStrategy strategy)
{
    const std::size_t index = static_cast<std::size_t>(strategy.job);
    if (index < strategies.size())
    {
        strategies[index] = std::move(strategy);
    }
}

const ResourceWorkStrategy* ResourceWorkCatalog::find(PawnJob job) const
{
    const std::size_t index = static_cast<std::size_t>(job);
    return index < strategies.size() && strategies[index]
               ? &*strategies[index]
               : nullptr;
}
}
