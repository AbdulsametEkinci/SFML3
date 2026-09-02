#pragma once

#include "GameplayIntent.hpp"
#include "../World/EntityRegistry.hpp"
#include "../World/ComponentRegistry.hpp"

namespace Gameplay
{
class BuildingSystem
{
public:
    explicit BuildingSystem(
        EntityRegistry& entities,
        ComponentRegistry& components);

    void completeNearby(const IntentBuffer& intents) const;

private:
    void apply(const BuildIntent& intent) const;

    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
};
}
