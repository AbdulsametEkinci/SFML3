#pragma once

enum class EntityKind
{
    Unknown,
    Hero,
    AiUnit,
    Sheep,
    Tree,
    Tree7,
    Castle,
    RampRight,
    RampLeft
};

[[nodiscard]] inline bool isRampKind(EntityKind kind)
{
    return kind == EntityKind::RampRight || kind == EntityKind::RampLeft;
}

[[nodiscard]] inline bool isLeftRampKind(EntityKind kind)
{
    return kind == EntityKind::RampLeft;
}
