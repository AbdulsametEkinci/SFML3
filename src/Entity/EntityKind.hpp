#pragma once

enum class EntityKind
{
    Unknown,
    Hero,
    Warrior,
    Lancer,
    Sheep,
    Tree1,
    Tree2,
    Tree3,
    Tree4,
    Gold1,
    Gold2,
    Gold3,
    Gold4,
    Gold5,
    Gold6,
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
    Archer,
    Tower,
    Rock,
    WaterRock,
    Count,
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
           kind == EntityKind::Barrack ||
           kind == EntityKind::Tower;
}

[[nodiscard]] inline bool isUnitKind(EntityKind kind)
{
    return kind == EntityKind::Hero ||
           kind == EntityKind::Warrior ||
           kind == EntityKind::Lancer ||
           kind == EntityKind::Archer ||
           kind == EntityKind::Sheep ||
           kind == EntityKind::Pawn;
}

[[nodiscard]] inline bool isArmyUnitKind(EntityKind kind)
{
    return kind == EntityKind::Warrior ||
           kind == EntityKind::Lancer ||
           kind == EntityKind::Archer;
}

// Player-owned actors participate in faction rules. Sheep remains a neutral
// harvestable resource even though it is animated like a unit.
[[nodiscard]] inline bool isFactionEntityKind(EntityKind kind)
{
    return kind == EntityKind::Hero ||
           kind == EntityKind::Warrior ||
           kind == EntityKind::Lancer ||
           kind == EntityKind::Archer ||
           kind == EntityKind::Pawn ||
           isBuildingKind(kind);
}

[[nodiscard]] inline bool isDecorationKind(EntityKind kind)
{
    return kind == EntityKind::Rock ||
           kind == EntityKind::WaterRock;
}
