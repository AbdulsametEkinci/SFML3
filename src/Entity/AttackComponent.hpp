#pragma once

#include "ActionComponent.hpp"
#include "AreaOrientationPolicy.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"

#include <vector>

enum class AttackAreaShape
{
    Ellipse,
    DirectionalSector,
};

struct AttackAreaProfile
{
    AttackAreaShape shape = AttackAreaShape::Ellipse;
    sf::Vector2f localCenter;
    sf::Vector2f radii;
    AreaOrientationPolicy orientation = AreaOrientationPolicy::Fixed;
    float sweepDegrees = 360.0f;
};

enum class AttackEffectKind
{
    None,
    Knockback,
};

struct AttackTargetProfile
{
    // Kinds this attacker may hit. Empty = any combat target.
    std::vector<EntityKind> entityKinds;
};

struct AttackEffectProfile
{
    AttackEffectKind kind = AttackEffectKind::None;
    float duration = 0.0f;
    float damage = 0.0f;
};

struct AttackProfile
{
    float duration = 0.0f;
    AttackAreaProfile area;
    AttackTargetProfile target;
    AttackEffectProfile effect;
    // Fraction of the attack duration where the blow visually connects
    // (0..1). Visual hit feedback is emitted here; authoritative damage is
    // still applied when the attack ends. Positioned at the end so existing
    // positional aggregate initializers keep their meaning.
    float impactFraction = 0.5f;
    // How many distinct animation/sound variants this weapon swings through
    // (0/1 alternation: variant = attackCount % variantCount). 1 = single
    // attack, any unit shares. Authorized per prefab (Warrior/Hero = 2,
    // Lancer = 1).
    int variantCount = 1;
};

struct AttackComponent
{
    AttackProfile profile;
};

[[nodiscard]] sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const ActionComponent& action);
