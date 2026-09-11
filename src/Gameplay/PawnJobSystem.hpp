#pragma once

#include "GameplayIntent.hpp"
#include "SelectionState.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class WorkerOrderTransitions;
class PawnJobSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        ComponentRegistry& components,
        SelectionState& selection,
        const WorkerOrderTransitions& transitions) const;
};
}
