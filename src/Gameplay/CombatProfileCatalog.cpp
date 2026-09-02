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
    default:
        return nullptr;
    }
}
}
