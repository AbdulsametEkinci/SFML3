#pragma once

#include "ActionComponent.hpp"
#include "AreaOrientationPolicy.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"

#include <optional>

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
    std::optional<EntityKind> entityKind;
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
};

struct AttackComponent
{
    AttackProfile profile;
};

[[nodiscard]] sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const ActionComponent& action);
