#pragma once

#include "GameplayIntent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

namespace Gameplay
{
enum class DefenceTransitionKind
{
    Started,
    Stopped,
};

struct DefenceTransition
{
    EntityId actor;
    DefenceTransitionKind kind = DefenceTransitionKind::Started;
};

using DefenceTransitionBuffer = std::vector<DefenceTransition>;

// Reconciles player/AI hold commands with the persistent defence stance.
// It owns no collision or damage policy; DefenceResolver handles impacts.
class DefenceSystem
{
public:
    void apply(
        const IntentBuffer& intents,
        const EntityRegistry& entities,
        ComponentRegistry& components,
        DefenceTransitionBuffer& outTransitions) const;
};
}
