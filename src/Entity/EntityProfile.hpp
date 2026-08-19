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

struct PhysicsComponentDefinition
{
    std::optional<EllipseCollider> defaultCollider;
};

struct MovementComponentDefinition
{
    float speed = 0.0f;
};

[[nodiscard]] sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const Animation::Playback& playback);
