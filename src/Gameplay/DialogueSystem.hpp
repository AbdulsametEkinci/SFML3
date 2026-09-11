#pragma once

#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "DialogueSessionState.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class DialogueSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        const EntityRegistry& entities,
        ComponentRegistry& components,
        DialogueSessionState& session,
        GameplayEventBuffer& outEvents) const;
};
}
