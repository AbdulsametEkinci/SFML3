#pragma once

#include "GameplayIntent.hpp"
#include "GameplayEvent.hpp"
#include "ResourceAssignmentState.hpp"
#include "ResourceStockpile.hpp"
#include "ResourceProfileCatalog.hpp"
#include "WorkerOrderState.hpp"
#include "WorkerApproach.hpp"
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
    ResourceStockpile& stockpile;
    GameplayEventBuffer& outEvents;
    const WorkerOrderTransitions& transitions;
    WorkerAcquisitionQueue& acquisitions;
    const ResourceWorkCatalog& workCatalog;

    [[nodiscard]] WorkerApproachContext movement() const
    {
        return {components, navigationGrid, collisionWorld, navigation, outIntents, dt};
    }
};

}
