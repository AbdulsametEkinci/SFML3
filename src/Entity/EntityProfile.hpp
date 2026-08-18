#pragma once

#include "Collider.hpp"
#include "AnimationPlayback.hpp"
#include "EntityKind.hpp"

#include <optional>

enum class AttackAreaShape
{
    Ellipse,
    DirectionalSector
};

struct AttackAreaProfile
{
    AttackAreaShape shape = AttackAreaShape::Ellipse;
    sf::Vector2f localCenter;
    sf::Vector2f radii;
    int sectorCount = 1;
    float sweepDegrees = 360.0f;
};

struct AttackProfile
{
    float duration = 0.0f;
    AttackAreaProfile area;
    float knockbackDuration = 0.0f;
};

struct EntityProfile
{
    EntityKind kind = EntityKind::Unknown;
    bool movingUnit = false;
    std::optional<EllipseCollider> defaultCollider;
    std::optional<AttackProfile> attack;
};

[[nodiscard]] const EntityProfile& entityProfile(EntityKind kind);

[[nodiscard]] sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const Animation::Playback& playback);
