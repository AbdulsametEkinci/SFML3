#pragma once

#include "ResourceAssignmentState.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
enum class ResourceOrderAcquisitionResult
{
    NoPendingWorker,
    NoWorkAvailable,
    OrderAcquired,
    OrderRetained,
    OrderRetargeted,
};

// Evaluates at most one queued autonomous worker per frame. It owns initial
// target discovery, bounded retargeting and reservation, but never advances
// worker execution.
class ResourceOrderAcquirer
{
public:
    [[nodiscard]] ResourceOrderAcquisitionResult acquireNext(
        EntityRegistry& entities,
        const Navigation::Grid& navigationGrid,
        const CollisionWorld& collisionWorld,
        ResourceAssignmentState& assignment) const;
};
}
