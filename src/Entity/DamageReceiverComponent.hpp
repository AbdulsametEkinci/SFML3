#pragma once

#include "EntityKind.hpp"

#include <vector>

// Defender-authored absolute damage from one attacker archetype. The attack
// profile's base damage remains the fallback for missing/new archetypes.
struct IncomingDamageRule
{
    EntityKind attackerKind = EntityKind::Unknown;
    float damage = 0.0f;
};

struct DamageReceiverProfile
{
    std::vector<IncomingDamageRule> byAttacker;
};

struct DamageReceiverComponent
{
    DamageReceiverProfile profile;
};
