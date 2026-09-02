#pragma once

#include "GameplayIntent.hpp"
#include "SelectionState.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class PawnJobSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        ComponentRegistry& components,
        SelectionState& selection) const;
};
}
