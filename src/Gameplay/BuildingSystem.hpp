#pragma once

#include "GameplayIntent.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class BuildingSystem
{
public:
    explicit BuildingSystem(EntityRegistry& entities);

    void completeNearby(const IntentBuffer& intents) const;

private:
    void apply(const BuildIntent& intent) const;

    EntityRegistry& m_entities;
};
}
