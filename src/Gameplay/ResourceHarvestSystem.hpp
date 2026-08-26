#pragma once

#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "ResourceStockpile.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class ResourceHarvestSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        CollisionWorld& collisionWorld,
        ResourceStockpile& stockpile,
        GameplayEventBuffer& outEvents) const;
};
}
