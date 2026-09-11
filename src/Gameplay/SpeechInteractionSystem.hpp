#pragma once

#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
// Resolves semantic interaction requests against authored interaction masks.
// Speech is one capability of the target, not a special-case entity kind.
class SpeechInteractionSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        GameplayEventBuffer& outEvents) const;
};
}
