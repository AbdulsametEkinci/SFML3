#pragma once

#include "DefenceResolver.hpp"

namespace Gameplay
{
struct DamageResolution
{
    float incomingDamage = 0.0f;
    float resolvedDamage = 0.0f;
    DefenceResolution defence;
};

// Pure combat query. Selects defender-authored matchup damage, then applies
// the defender's current frontal stance policy. It never mutates health.
class DamageResolver
{
public:
    [[nodiscard]] DamageResolution resolve(
        EntityKind attackerKind,
        EntityId target,
        sf::Vector2f attackDirection,
        AttackImpactDelivery delivery,
        float fallbackDamage,
        const ComponentRegistry& components) const;
};
}
