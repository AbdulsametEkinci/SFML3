#pragma once

enum class EntityKind
{
    Unknown,
    Hero,
    Warrior,
    Lancer,
    Sheep,
    Tree,
    Tree2,
    Tree4,
    Tree7,
    Bushe1,
    Bushe2,
    Bushe3,
    Bushe4,
    Castle,
    Barrack,
    RampRight,
    RampLeft,
    Pawn,
    House,
};

[[nodiscard]] inline bool isRampKind(EntityKind kind)
{
    return kind == EntityKind::RampRight || kind == EntityKind::RampLeft;
}

[[nodiscard]] inline bool isLeftRampKind(EntityKind kind)
{
    return kind == EntityKind::RampLeft;
}

[[nodiscard]] inline bool isBuildingKind(EntityKind kind)
{
    return kind == EntityKind::House ||
           kind == EntityKind::Castle ||
           kind == EntityKind::Barrack;
}
