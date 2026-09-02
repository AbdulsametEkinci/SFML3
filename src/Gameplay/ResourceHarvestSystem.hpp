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
struct HarvestContext
{
    EntityRegistry& entities;
    ComponentRegistry& components;
    CollisionWorld& collisionWorld;
    ResourceStockpile& stockpile;
    ResourceAssignmentState& assignment;
    GameplayEventBuffer& outEvents;
    std::vector<EntityId>& outInterrupted;
};

class ResourceHarvestSystem
{
public:
    // Applies all resource-hit intents. Any worker whose active resource target was
    // interrupted this frame (source depleted) is appended to outInterrupted;
    // the caller must cancel their in-flight A* searches so stale pathfinding
    // does not consume the next frame's budget. Every accepted hit deposits
    // the source's incremental yield directly into the stockpile.
    void apply(const IntentBuffer& intents, HarvestContext& context) const;
};
}
