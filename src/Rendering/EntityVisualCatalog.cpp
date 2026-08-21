#include "EntityVisualCatalog.hpp"

namespace
{
constexpr int warriorRunTilesetUid = 110002;
constexpr int warriorAttackTilesetUid = 110003;
constexpr int lancerRunTilesetUid = 110004;
constexpr int lancerDownAttackTilesetUid = 110005;
constexpr int lancerDownRightAttackTilesetUid = 110006;
constexpr int lancerRightAttackTilesetUid = 110007;
constexpr int lancerUpRightAttackTilesetUid = 110008;
constexpr int lancerUpAttackTilesetUid = 110009;
constexpr int pawnIdleAxeTilesetUid = 110010;
constexpr int pawnIdleKnifeTilesetUid = 110011;
constexpr int pawnIdleHammerTilesetUid = 110012;
constexpr int pawnIdlePickaxeTilesetUid = 110013;
constexpr float asepriteFrameDuration = 0.1f;

const Rendering::AlternateAnimationAsset warriorRun{
    warriorRunTilesetUid,
    "Warrior_Run",
    "Assets/Units/Blue_Units/Warrior/Warrior_Run.png",
    {1152, 192},
    192,
    6,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset warriorAttack{
    warriorAttackTilesetUid,
    "Warrior_Attack1",
    "Assets/Units/Blue_Units/Warrior/Warrior_Attack1.png",
    {768, 192},
    192,
    4,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerRun{
    lancerRunTilesetUid,
    "Lancer_Run",
    "Assets/Units/Blue_Units/Lancer/Lancer_Run.png",
    {1920, 320},
    320,
    6,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerDownAttack{
    lancerDownAttackTilesetUid,
    "Lancer_Down_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Down_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerDownRightAttack{
    lancerDownRightAttackTilesetUid,
    "Lancer_DownRight_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_DownRight_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerRightAttack{
    lancerRightAttackTilesetUid,
    "Lancer_Right_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Right_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerUpRightAttack{
    lancerUpRightAttackTilesetUid,
    "Lancer_UpRight_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_UpRight_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerUpAttack{
    lancerUpAttackTilesetUid,
    "Lancer_Up_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Up_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset pawnIdleAxe{
    pawnIdleAxeTilesetUid,
    "Pawn_Idle_Axe",
    "Assets/Units/Blue Units/Pawn/Pawn_Idle Axe.png",
    {1536, 192},
    192,
    8,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset pawnIdleKnife{
    pawnIdleKnifeTilesetUid,
    "Pawn_Idle_Knife",
    "Assets/Units/Blue Units/Pawn/Pawn_Idle Knife.png",
    {1536, 192},
    192,
    8,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset pawnIdleHammer{
    pawnIdleHammerTilesetUid,
    "Pawn_Idle_Hammer",
    "Assets/Units/Blue Units/Pawn/Pawn_Idle Hammer.png",
    {1536, 192},
    192,
    8,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset pawnIdlePickaxe{
    pawnIdlePickaxeTilesetUid,
    "Pawn_Idle_Pickaxe",
    "Assets/Units/Blue Units/Pawn/Pawn_Idle Pickaxe.png",
    {1536, 192},
    192,
    8,
    asepriteFrameDuration,
};

const Rendering::EntityAnimationDefinition staticAnimation{};
const Rendering::EntityAnimationDefinition heroAnimation{
    192,
    8,
    asepriteFrameDuration,
    &warriorRun,
    &warriorAttack,
};
const Rendering::EntityAnimationDefinition warriorAnimation{
    192,
    8,
    asepriteFrameDuration,
    &warriorRun,
};
const Rendering::EntityAnimationDefinition lancerAnimation{
    320,
    12,
    asepriteFrameDuration,
    &lancerRun,
    nullptr,
    {
        {FacingDirection::Right, &lancerRightAttack, false},
        {FacingDirection::DownRight, &lancerDownRightAttack, false},
        {FacingDirection::Down, &lancerDownAttack, false},
        {FacingDirection::DownLeft, &lancerDownRightAttack, true},
        {FacingDirection::Left, &lancerRightAttack, true},
        {FacingDirection::UpLeft, &lancerUpRightAttack, true},
        {FacingDirection::Up, &lancerUpAttack, false},
        {FacingDirection::UpRight, &lancerUpRightAttack, false},
    },
};
const Rendering::EntityAnimationDefinition sheepAnimation{
    128,
    6,
    asepriteFrameDuration,
};
const Rendering::EntityAnimationDefinition treeAnimation{
    192,
    8,
    asepriteFrameDuration,
};
const Rendering::EntityAnimationDefinition bushAnimation{
    128,
    8,
    asepriteFrameDuration,
};
const Rendering::EntityAnimationDefinition pawnAnimation{
    192,
    8,
    asepriteFrameDuration,
    nullptr,
    nullptr,
    {},
    {
        {PawnJob::Builder, &pawnIdleHammer},
        {PawnJob::Lumberjack, &pawnIdleAxe},
        {PawnJob::Butcher, &pawnIdleKnife},
        {PawnJob::Miner, &pawnIdlePickaxe},
    },
};

Rendering::SpritePartitionProfile twoLevelPartition(int p1Height)
{
    return {
        {
            {
                Rendering::SpriteSliceEdge::Bottom,
                p1Height,
                0,
                Rendering::SpriteSortAnchor::EntityPivot,
                0,
            },
            {
                Rendering::SpriteSliceEdge::Remaining,
                0,
                1,
                Rendering::SpriteSortAnchor::SliceBottom,
                1,
            },
        },
    };
}

const Rendering::SpritePartitionProfile defaultPartition =
    twoLevelPartition(80);
const Rendering::SpritePartitionProfile tree7Partition{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            88,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
        },
        {
            Rendering::SpriteSliceEdge::Remaining,
            0,
            1,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
        {
            Rendering::SpriteSliceEdge::Top,
            80,
            2,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
    },
};
const Rendering::SpritePartitionProfile castlePartition =
    twoLevelPartition(128);
const Rendering::SpritePartitionProfile barrackPartition =
    twoLevelPartition(160);
const Rendering::SpritePartitionProfile housePartition =
    twoLevelPartition(144);

const Rendering::EntityVisualDefinition unknownVisual{
    staticAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition heroVisual{
    heroAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition warriorVisual{
    warriorAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition lancerVisual{
    lancerAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition sheepVisual{
    sheepAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition treeVisual{
    treeAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition tree7Visual{
    treeAnimation,
    tree7Partition,
};
const Rendering::EntityVisualDefinition bushVisual{
    bushAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition castleVisual{
    staticAnimation,
    castlePartition,
};
const Rendering::EntityVisualDefinition barrackVisual{
    staticAnimation,
    barrackPartition,
};
const Rendering::EntityVisualDefinition houseVisual{
    staticAnimation,
    housePartition,
};
const Rendering::EntityVisualDefinition pawnVisual{
    pawnAnimation,
    defaultPartition,
};
}

namespace Rendering
{
const EntityVisualDefinition& entityVisualDefinition(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return heroVisual;
    case EntityKind::Warrior:
        return warriorVisual;
    case EntityKind::Lancer:
        return lancerVisual;
    case EntityKind::Sheep:
        return sheepVisual;
    case EntityKind::Tree:
    case EntityKind::Tree2:
    case EntityKind::Tree4:
        return treeVisual;
    case EntityKind::Tree7:
        return tree7Visual;
    case EntityKind::Bushe1:
    case EntityKind::Bushe2:
    case EntityKind::Bushe3:
    case EntityKind::Bushe4:
        return bushVisual;
    case EntityKind::Castle:
        return castleVisual;
    case EntityKind::Barrack:
        return barrackVisual;
    case EntityKind::House:
        return houseVisual;
    case EntityKind::Pawn:
        return pawnVisual;
    default:
        return unknownVisual;
    }
}
}
