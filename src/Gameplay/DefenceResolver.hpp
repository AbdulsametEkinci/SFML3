#pragma once

#include "GameplayEvent.hpp"
#include "../World/ComponentRegistry.hpp"

namespace Gameplay
{
struct DefenceResolution
{
    bool guarded = false;
    bool blocked = false;
    float damageReduction = 0.0f;
    float knockbackMultiplier = 1.0f;
};

// Pure combat policy query. It observes stance, capability and incoming
// direction; it never mutates health, action state or presentation.
class DefenceResolver
{
public:
    [[nodiscard]] DefenceResolution resolve(
        EntityKind attackerKind,
        EntityId target,
        sf::Vector2f attackDirection,
        AttackImpactDelivery delivery,
        const ComponentRegistry& components) const;
};
}
