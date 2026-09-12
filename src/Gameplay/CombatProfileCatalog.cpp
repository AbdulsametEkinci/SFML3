#include "CombatProfileCatalog.hpp"

namespace
{
const AttackProfile heroCombat{
    0.4f,
    {
        AttackAreaShape::DirectionalSector,
        {0.0f, -32.0f},
        {64.0f, 64.0f},
        AreaOrientationPolicy::HorizontalTwoWay,
        180.0f,
    },
    {},
    {AttackEffectKind::None, 0.0f, 25.0f},
    0.5f,
    2,
};

const AttackProfile lancerCombat{
    0.3f,
    {
        AttackAreaShape::DirectionalSector,
        {0.0f, -16.0f},
        {128.0f, 128.0f},
        AreaOrientationPolicy::EightWay,
        30.0f,
    },
    {EntityKind::Hero},
    {AttackEffectKind::Knockback, 0.24f, 20.0f},
};

const AttackProfile warriorCombat{
    0.45f,
    {
        AttackAreaShape::DirectionalSector,
        {0.0f, -16.0f},
        {72.0f, 72.0f},
        AreaOrientationPolicy::HorizontalTwoWay,
        180.0f,
    },
    {EntityKind::Hero},
    {AttackEffectKind::None, 0.0f, 18.0f},
    0.5f,
    2,
};

const AttackProfile archerCombat{
    0.8f,
    {
        AttackAreaShape::Ellipse,
        {0.0f, -32.0f},
        {512.0f, 512.0f},
    },
    {EntityKind::Lancer, 1},
    {AttackEffectKind::None, 0.0f, 25.0f},
    // Release at 480 ms, near the end of Shoot frame 5
    // (0.8 s action duration * 0.6).
    0.6f,
    1,
    true,
    ProjectileAttackProfile{
        ProjectileKind::Arrow,
        800.0f,
        0.28f,
        0.80f,
        {6.0f, -32.0f},
        {-18.0f, -46.0f},
        2.0f,
        0.30f,
        40.0f,
        96.0f,
    },
};
}

namespace Gameplay
{
const AttackProfile* combatProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return &heroCombat;
    case EntityKind::Lancer:
        return &lancerCombat;
    case EntityKind::Warrior:
        return &warriorCombat;
    case EntityKind::Archer:
        return &archerCombat;
    default:
        return nullptr;
    }
}
}
