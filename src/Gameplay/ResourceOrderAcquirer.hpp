#pragma once

#include "ResourceAssignmentState.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Navigation
{
class System;
}

namespace Gameplay
{
enum class ResourceOrderAcquisitionResult
{
    NoPendingWorker,
    NoWorkAvailable,
    PendingSearch,
    OrderAcquired,
    OrderRetained,
    OrderRetargeted,
};

// Evaluates at most one queued autonomous worker per frame. It owns initial
// target discovery, budgeted route validation, bounded retargeting and
// reservation, but never emits worker movement or interaction intents.
class ResourceOrderAcquirer
{
public:
    [[nodiscard]] ResourceOrderAcquisitionResult acquireNext(
        EntityRegistry& entities,
        ComponentRegistry& components,
        const Navigation::Grid& navigationGrid,
        const CollisionWorld& collisionWorld,
        Navigation::System& navigation,
        Navigation::System& routeQualification,
        float dt,
        ResourceAssignmentState& assignment) const;
};
}
