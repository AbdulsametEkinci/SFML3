#pragma once

#include "GameplayIntent.hpp"
#include "SelectionState.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class SelectionSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        const EntityRegistry& entities,
        SelectionState& selection) const;
};
}
