#pragma once

#include "GameplayIntent.hpp"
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
enum class WorkerOrderExecutionResult
{
    Handled,
    NeedsAcquisition,
};

struct WorkerOrderExecutionContext
{
    EntityRegistry& entities;
    ComponentRegistry& components;
    const Navigation::Grid& navigationGrid;
    const CollisionWorld& collisionWorld;
    Navigation::System& navigation;
    Navigation::System& routeQualification;
    float dt = 0.0f;
    ResourceAssignmentState& assignment;
    IntentBuffer& outIntents;
};

// Validates and advances one persistent gather order. It may emit movement
// and resource-hit intents, but it never discovers or assigns a new target.
class WorkerOrderExecutor
{
public:
    [[nodiscard]] WorkerOrderExecutionResult execute(
        EntityId workerId,
        ComponentRegistry& components,
        WorkerOrderExecutionContext& context) const;
};
}
