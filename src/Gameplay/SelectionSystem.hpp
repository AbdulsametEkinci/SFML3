#pragma once

#include "GameplayIntent.hpp"
#include "SelectionState.hpp"
#include "../World/EntityRegistry.hpp"
#include "../World/ComponentRegistry.hpp"

namespace Gameplay
{
class SelectionSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        SelectionState& selection) const;
};
}
