#pragma once

#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "ResourceAssignmentState.hpp"
#include "WorkerOrderState.hpp"
#include "ResourceProfileCatalog.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/Registry.hpp"

#include <vector>

namespace Gameplay
{
struct HarvestContext
{
    World::Registry& registry;
    CollisionWorld& collisionWorld;
    ResourceAssignmentState& assignment;
    GameplayEventBuffer& outEvents;
    const WorkerOrderTransitions& transitions;
    const ResourceWorkCatalog& workCatalog;
};

class ResourceHarvestSystem
{
public:
    // Applies validated impacts and emits results. Automatic target loss is
    // delegated to the transition service, preserving unfinished work cycles.
    void apply(const IntentBuffer& intents, HarvestContext& context) const;
};
}
