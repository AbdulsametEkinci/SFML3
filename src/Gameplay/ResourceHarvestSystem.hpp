#pragma once

#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "ResourceAssignmentState.hpp"
#include "ResourceStockpile.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

namespace Gameplay
{
class ResourceHarvestSystem
{
public:
    // Applies all resource-hit intents. Any worker whose active resource target was
    // interrupted this frame (source depleted) is appended to outInterrupted;
    // the caller must cancel their in-flight A* searches so stale pathfinding
    // does not consume the next frame's budget. Every accepted hit deposits
    // the source's incremental yield directly into the stockpile.
    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        ComponentRegistry& components,
        CollisionWorld& collisionWorld,
        ResourceStockpile& stockpile,
        GameplayEventBuffer& outEvents,
        ResourceAssignmentState& assignment,
        std::vector<EntityId>& outInterrupted) const;
};
}
