#pragma once

#include "../Entity/PawnComponent.hpp"
#include "../Entity/WorkerInventoryComponent.hpp"
#include "ResourceProfileCatalog.hpp"

namespace Gameplay
{
// Stateless decisions. Inventory does not know jobs and workers cache no cargo policy.
struct PawnWorkPolicy
{
    static constexpr float retryDelay = 0.5f;
    [[nodiscard]] static bool shouldDeliver(
        PawnJob job, const WorkerInventoryComponent& inventory)
    {
        const auto* work = resourceWorkStrategy(job);
        return work && inventory.full() && inventory.kind() == work->targetResource;
    }
    [[nodiscard]] static bool shouldDeliverPartialLoad(
        PawnJob job, const WorkerInventoryComponent& inventory)
    {
        const auto* work = resourceWorkStrategy(job);
        return work && !inventory.empty() &&
            inventory.kind() == work->targetResource;
    }
    [[nodiscard]] static bool canCollect(
        const WorkerInventoryComponent& inventory, ResourceKind resource)
    {
        return !inventory.full() || inventory.kind() != resource;
    }
};
}
