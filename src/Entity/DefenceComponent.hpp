#pragma once

#include "AreaOrientationPolicy.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"

#include <optional>
#include <vector>

// Defender-owned response to one accepted hit while its guard arc is active.
// The attacker still owns base damage and knockback; these values only
// transform that incoming effect.
struct DefenceImpactResponseProfile
{
    bool blocks = false;
    float knockbackMultiplier = 1.0f;
};

// Optional per-attacker overrides. Missing delivery entries fall back to the
// defence profile's default direct/projectile response.
struct DefenceMatchupProfile
{
    EntityKind attackerKind = EntityKind::Unknown;
    std::optional<DefenceImpactResponseProfile> direct;
    std::optional<DefenceImpactResponseProfile> projectile;
};

// A transient frontal movement barrier generated while defence is active.
// `shape.localCenter` is the stance-independent base offset and
// `forwardOffset` moves it along the unit's current guard direction.
struct DefenceCollisionProfile
{
    EllipseCollider shape;
    float forwardOffset = 0.0f;
};

// Data-only capability/configuration. Defence resolution will consume this
// profile without branching on EntityKind.
struct DefenceProfile
{
    float guardArcDegrees = 180.0f;
    AreaOrientationPolicy orientation =
        AreaOrientationPolicy::HorizontalTwoWay;
    // Flat mitigation shared by every accepted frontal hit. Matchup damage
    // belongs to DamageReceiverComponent, not to stance rules.
    float damageReduction = 0.0f;
    DefenceImpactResponseProfile direct;
    DefenceImpactResponseProfile projectile;
    std::vector<DefenceMatchupProfile> matchups;
    std::optional<DefenceCollisionProfile> collision;
};

struct DefenceComponent
{
    DefenceProfile profile;
};
