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
class PawnWorkSystem
{
public:
    void collect(
        EntityRegistry& entities,
        ComponentRegistry& components,
        const Navigation::Grid& navigationGrid,
        const CollisionWorld& collisionWorld,
        Navigation::System& navigation,
        Navigation::System& routeQualification,
        float dt,
        ResourceAssignmentState& assignment,
        IntentBuffer& outIntents) const;
};
}
