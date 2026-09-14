#pragma once

#include "ActionComponent.hpp"
#include "AreaOrientationPolicy.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"
#include "ProjectileKind.hpp"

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
    // 0 keeps ordinary attacks on their current collision depth. Ranged
    // profiles may opt into adjacent depths without changing global combat.
    int maximumDepthDelta = 0;
};

struct AttackEffectProfile
{
    AttackEffectKind kind = AttackEffectKind::None;
    float duration = 0.0f;
    float damage = 0.0f;
};

// Authoritative projectile flight settings. The launch sockets and trajectory
// shape live here because gameplay collision and presentation must sample the
// same path. Trail width and other purely visual details remain presentation
// policy.
struct ProjectileAttackProfile
{
    ProjectileKind kind = ProjectileKind::Arrow;
    float speed = 0.0f;
    float minimumFlightDuration = 0.0f;
    float maximumFlightDuration = 0.0f;
    // Semantic weapon sockets measured from the entity pivot to the
    // projectile centre. This is the prefab equivalent of Unity child
    // transforms named e.g. ArrowSocket_Right/Left.
    sf::Vector2f rightLaunchOffset;
    sf::Vector2f leftLaunchOffset;
    float collisionRadius = 0.0f;
    float arcHeightScale = 0.0f;
    float minimumArcHeight = 0.0f;
    float maximumArcHeight = 0.0f;
};

struct AttackProfile
{
    // Visual/gameplay action length. The action owns the animation marker and
    // keeps movement locked until this duration ends.
    float duration = 0.0f;
    // Minimum start-to-start interval. Keeping cadence separate from duration
    // lets combat tuning change attack speed without retiming the animation.
    float minimumInterval = 0.0f;
    AttackAreaProfile area;
    AttackTargetProfile target;
    AttackEffectProfile effect;
    // Fraction of the attack duration where a direct blow connects or a
    // projectile leaves the weapon (0..1).
    float impactFraction = 0.5f;
    // How many distinct animation/sound variants this weapon swings through
    // (0/1 alternation: variant = attackCount % variantCount). 1 = single
    // attack, any unit shares. Authorized per prefab (Warrior/Hero = 2,
    // Lancer = 1).
    int variantCount = 1;
    // Some attack actions (for example a projectile preview before its audio
    // is authored) intentionally have no melee swing cue.
    bool emitsSwingCue = true;
    // Empty means immediate area resolution at the action impact marker.
    // Present means the marker launches a persistent gameplay projectile and
    // damage is delayed until that projectile reaches its target.
    std::optional<ProjectileAttackProfile> projectile;
};

struct AttackComponent
{
    AttackProfile profile;
};

[[nodiscard]] sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const ActionComponent& action);
