#include "EntityVisualCatalog.hpp"

namespace
{
constexpr int warriorRunTilesetUid = 110002;
constexpr int warriorAttackTilesetUid = 110003;
constexpr int warriorAttack2TilesetUid = 110020;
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
constexpr int pawnRunHammerTilesetUid = 110024;
constexpr int pawnInteractHammerTilesetUid = 110025;
constexpr int pawnRunAxeTilesetUid = 110014;
constexpr int pawnInteractAxeTilesetUid = 110015;
constexpr int pawnRunKnifeTilesetUid = 110016;
constexpr int pawnInteractKnifeTilesetUid = 110017;
constexpr int pawnRunPickaxeTilesetUid = 110018;
constexpr int pawnInteractPickaxeTilesetUid = 110019;
constexpr int pawnRunWoodTilesetUid = 110021;
constexpr int pawnRunMeatTilesetUid = 110022;
constexpr int pawnRunGoldTilesetUid = 110023;
constexpr int archerIdleTilesetUid = 110026;
constexpr int archerRunTilesetUid = 110027;
constexpr int archerShootTilesetUid = 110028;
constexpr int gold1TilesetUid = 120101;
constexpr int gold2TilesetUid = 120102;
constexpr int gold3TilesetUid = 120103;
constexpr int gold4TilesetUid = 120104;
constexpr int gold5TilesetUid = 120105;
constexpr int gold6TilesetUid = 120106;

const Rendering::AlternateAnimationAsset warriorRun{
    warriorRunTilesetUid,
    "Warrior_Run",
    Rendering::AsepriteAnimationId::WarriorRun,
};
const Rendering::AlternateAnimationAsset warriorAttack{
    warriorAttackTilesetUid,
    "Warrior_Attack1",
    Rendering::AsepriteAnimationId::WarriorAttack1,
};
const Rendering::AlternateAnimationAsset warriorAttack2{
    warriorAttack2TilesetUid,
    "Warrior_Attack2",
    Rendering::AsepriteAnimationId::WarriorAttack2,
};
const Rendering::AlternateAnimationAsset lancerRun{
    lancerRunTilesetUid,
    "Lancer_Run",
    Rendering::AsepriteAnimationId::LancerRun,
};
const Rendering::AlternateAnimationAsset lancerDownAttack{
    lancerDownAttackTilesetUid,
    "Lancer_Down_Attack",
    Rendering::AsepriteAnimationId::LancerDownAttack,
};
const Rendering::AlternateAnimationAsset lancerDownRightAttack{
    lancerDownRightAttackTilesetUid,
    "Lancer_DownRight_Attack",
    Rendering::AsepriteAnimationId::LancerDownRightAttack,
};
const Rendering::AlternateAnimationAsset lancerRightAttack{
    lancerRightAttackTilesetUid,
    "Lancer_Right_Attack",
    Rendering::AsepriteAnimationId::LancerRightAttack,
};
const Rendering::AlternateAnimationAsset lancerUpRightAttack{
    lancerUpRightAttackTilesetUid,
    "Lancer_UpRight_Attack",
    Rendering::AsepriteAnimationId::LancerUpRightAttack,
};
const Rendering::AlternateAnimationAsset lancerUpAttack{
    lancerUpAttackTilesetUid,
    "Lancer_Up_Attack",
    Rendering::AsepriteAnimationId::LancerUpAttack,
};
const Rendering::AlternateAnimationAsset pawnIdleAxe{
    pawnIdleAxeTilesetUid,
    "Pawn_Idle_Axe",
    Rendering::AsepriteAnimationId::PawnIdleAxe,
};
const Rendering::AlternateAnimationAsset pawnIdleKnife{
    pawnIdleKnifeTilesetUid,
    "Pawn_Idle_Knife",
    Rendering::AsepriteAnimationId::PawnIdleKnife,
};
const Rendering::AlternateAnimationAsset pawnIdleHammer{
    pawnIdleHammerTilesetUid,
    "Pawn_Idle_Hammer",
    Rendering::AsepriteAnimationId::PawnIdleHammer,
};
const Rendering::AlternateAnimationAsset pawnIdlePickaxe{
    pawnIdlePickaxeTilesetUid,
    "Pawn_Idle_Pickaxe",
    Rendering::AsepriteAnimationId::PawnIdlePickaxe,
};
const Rendering::AlternateAnimationAsset pawnRunAxe{
    pawnRunAxeTilesetUid,
    "Pawn_Run_Axe",
    Rendering::AsepriteAnimationId::PawnRunAxe,
};
const Rendering::AlternateAnimationAsset pawnInteractAxe{
    pawnInteractAxeTilesetUid,
    "Pawn_Interact_Axe",
    Rendering::AsepriteAnimationId::PawnInteractAxe,
};
const Rendering::AlternateAnimationAsset pawnRunKnife{
    pawnRunKnifeTilesetUid,
    "Pawn_Run_Knife",
    Rendering::AsepriteAnimationId::PawnRunKnife,
};
const Rendering::AlternateAnimationAsset pawnInteractKnife{
    pawnInteractKnifeTilesetUid,
    "Pawn_Interact_Knife",
    Rendering::AsepriteAnimationId::PawnInteractKnife,
};
const Rendering::AlternateAnimationAsset pawnRunPickaxe{
    pawnRunPickaxeTilesetUid,
    "Pawn_Run_Pickaxe",
    Rendering::AsepriteAnimationId::PawnRunPickaxe,
};
const Rendering::AlternateAnimationAsset pawnInteractPickaxe{
    pawnInteractPickaxeTilesetUid,
    "Pawn_Interact_Pickaxe",
    Rendering::AsepriteAnimationId::PawnInteractPickaxe,
};
const Rendering::AlternateAnimationAsset pawnRunHammer{
    pawnRunHammerTilesetUid,
    "Pawn_Run_Hammer",
    Rendering::AsepriteAnimationId::PawnRunHammer,
};
const Rendering::AlternateAnimationAsset pawnInteractHammer{
    pawnInteractHammerTilesetUid,
    "Pawn_Interact_Hammer",
    Rendering::AsepriteAnimationId::PawnInteractHammer,
};
const Rendering::AlternateAnimationAsset pawnRunWood{
    pawnRunWoodTilesetUid,
    "Pawn_Run_Wood",
    Rendering::AsepriteAnimationId::PawnRunWood,
};
const Rendering::AlternateAnimationAsset pawnRunMeat{
    pawnRunMeatTilesetUid,
    "Pawn_Run_Meat",
    Rendering::AsepriteAnimationId::PawnRunMeat,
};
const Rendering::AlternateAnimationAsset pawnRunGold{
    pawnRunGoldTilesetUid,
    "Pawn_Run_Gold",
    Rendering::AsepriteAnimationId::PawnRunGold,
};
const Rendering::AlternateAnimationAsset archerIdle{
    archerIdleTilesetUid,
    "Archer_Idle",
    Rendering::AsepriteAnimationId::ArcherIdle,
};
const Rendering::AlternateAnimationAsset archerRun{
    archerRunTilesetUid,
    "Archer_Run",
    Rendering::AsepriteAnimationId::ArcherRun,
};
const Rendering::AlternateAnimationAsset archerShoot{
    archerShootTilesetUid,
    "Archer_Shoot",
    Rendering::AsepriteAnimationId::ArcherShoot,
};
const Rendering::AlternateAnimationAsset gold1Idle{
    gold1TilesetUid,
    "Gold_Stone_1_Highlight",
    Rendering::AsepriteAnimationId::GoldStone1Highlight,
};
const Rendering::AlternateAnimationAsset gold2Idle{
    gold2TilesetUid,
    "Gold_Stone_2_Highlight",
    Rendering::AsepriteAnimationId::GoldStone2Highlight,
};
const Rendering::AlternateAnimationAsset gold3Idle{
    gold3TilesetUid,
    "Gold_Stone_3_Highlight",
    Rendering::AsepriteAnimationId::GoldStone3Highlight,
};
const Rendering::AlternateAnimationAsset gold4Idle{
    gold4TilesetUid,
    "Gold_Stone_4_Highlight",
    Rendering::AsepriteAnimationId::GoldStone4Highlight,
};
const Rendering::AlternateAnimationAsset gold5Idle{
    gold5TilesetUid,
    "Gold_Stone_5_Highlight",
    Rendering::AsepriteAnimationId::GoldStone5Highlight,
};
const Rendering::AlternateAnimationAsset gold6Idle{
    gold6TilesetUid,
    "Gold_Stone_6_Highlight",
    Rendering::AsepriteAnimationId::GoldStone6Highlight,
};

const Rendering::EntityAnimationDefinition staticAnimation{};
const Rendering::EntityAnimationDefinition heroAnimation{
    Rendering::AsepriteAnimationId::WarriorIdle,
    &warriorRun,
    &warriorAttack,
    &warriorAttack2,
};
const Rendering::EntityAnimationDefinition warriorAnimation{
    Rendering::AsepriteAnimationId::WarriorIdle,
    &warriorRun,
    &warriorAttack,
    &warriorAttack2,
};
const Rendering::EntityAnimationDefinition lancerAnimation{
    Rendering::AsepriteAnimationId::LancerIdle,
    &lancerRun,
    nullptr,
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
    Rendering::AsepriteAnimationId::SheepIdle,
};
const Rendering::EntityAnimationDefinition tree1Animation{
    Rendering::AsepriteAnimationId::Tree1,
};
const Rendering::EntityAnimationDefinition tree2Animation{
    Rendering::AsepriteAnimationId::Tree2,
};
const Rendering::EntityAnimationDefinition tree3Animation{
    Rendering::AsepriteAnimationId::Tree3,
};
const Rendering::EntityAnimationDefinition tree4Animation{
    Rendering::AsepriteAnimationId::Tree4,
};
const Rendering::EntityAnimationDefinition bush1Animation{
    Rendering::AsepriteAnimationId::Bush1,
};
const Rendering::EntityAnimationDefinition bush2Animation{
    Rendering::AsepriteAnimationId::Bush2,
};
const Rendering::EntityAnimationDefinition bush3Animation{
    Rendering::AsepriteAnimationId::Bush3,
};
const Rendering::EntityAnimationDefinition bush4Animation{
    Rendering::AsepriteAnimationId::Bush4,
};
const Rendering::EntityAnimationDefinition pawnAnimation{
    Rendering::AsepriteAnimationId::PawnIdle,
    nullptr,
    nullptr,
    nullptr,
    {},
    {
        {
            PawnJob::Builder,
            &pawnIdleHammer,
            &pawnRunHammer,
            &pawnInteractHammer,
        },
        {
            PawnJob::Lumberjack,
            &pawnIdleAxe,
            &pawnRunAxe,
            &pawnInteractAxe,
        },
        {
            PawnJob::Butcher,
            &pawnIdleKnife,
            &pawnRunKnife,
            &pawnInteractKnife,
        },
        {
            PawnJob::Miner,
            &pawnIdlePickaxe,
            &pawnRunPickaxe,
            &pawnInteractPickaxe,
        },
    },
    {
        {ResourceKind::Wood, &pawnRunWood},
        {ResourceKind::Meat, &pawnRunMeat},
        {ResourceKind::Gold, &pawnRunGold},
    },
};
const Rendering::EntityAnimationDefinition archerAnimation{
    Rendering::AsepriteAnimationId::ArcherIdle,
    &archerRun,
    &archerShoot,
    nullptr,
    {},
    {},
    {},
    &archerIdle,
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

Rendering::SpritePartitionProfile splitTreeP1Partition(
    int p1Height,
    int rootHeight)
{
    return {
        {
            {
                Rendering::SpriteSliceEdge::Bottom,
                rootHeight,
                0,
                Rendering::SpriteSortAnchor::EntityPivot,
                0,
                Rendering::SpriteVisualTransformPolicy::
                    IgnoreEntityTransform,
            },
            {
                Rendering::SpriteSliceEdge::Bottom,
                p1Height - rootHeight,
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
const Rendering::SpritePartitionProfile singleLevelPartition{
    {
        {
            Rendering::SpriteSliceEdge::Remaining,
            0,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
        },
    },
};
const Rendering::SpritePartitionProfile tree1Partition =
    splitTreeP1Partition(80, 32);
const Rendering::SpritePartitionProfile tree2Partition{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            40,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
            Rendering::SpriteVisualTransformPolicy::
                IgnoreEntityTransform,
        },
        {
            Rendering::SpriteSliceEdge::Bottom,
            48,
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
const Rendering::SpritePartitionProfile tree3And4Partition =
    splitTreeP1Partition(80, 32);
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
const Rendering::EntityVisualDefinition archerVisual{
    archerAnimation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition sheepVisual{
    sheepAnimation,
    singleLevelPartition,
};
const Rendering::EntityVisualDefinition tree1Visual{
    tree1Animation,
    tree1Partition,
};
const Rendering::EntityVisualDefinition tree2Visual{
    tree2Animation,
    tree2Partition,
};
const Rendering::EntityVisualDefinition tree3Visual{
    tree3Animation,
    tree3And4Partition,
};
const Rendering::EntityVisualDefinition tree4Visual{
    tree4Animation,
    tree3And4Partition,
};

Rendering::EntityVisualDefinition animatedSingleLevelVisual(
    const Rendering::AlternateAnimationAsset& idle)
{
    Rendering::EntityAnimationDefinition animation;
    animation.idleAsset = &idle;
    return {animation, singleLevelPartition};
}

const Rendering::EntityVisualDefinition gold1Visual =
    animatedSingleLevelVisual(gold1Idle);
const Rendering::EntityVisualDefinition gold2Visual =
    animatedSingleLevelVisual(gold2Idle);
const Rendering::EntityVisualDefinition gold3Visual =
    animatedSingleLevelVisual(gold3Idle);
const Rendering::EntityVisualDefinition gold4Visual =
    animatedSingleLevelVisual(gold4Idle);
const Rendering::EntityVisualDefinition gold5Visual =
    animatedSingleLevelVisual(gold5Idle);
const Rendering::EntityVisualDefinition gold6Visual =
    animatedSingleLevelVisual(gold6Idle);
const Rendering::EntityVisualDefinition bush1Visual{
    bush1Animation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition bush2Visual{
    bush2Animation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition bush3Visual{
    bush3Animation,
    defaultPartition,
};
const Rendering::EntityVisualDefinition bush4Visual{
    bush4Animation,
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
    case EntityKind::Archer:
        return archerVisual;
    case EntityKind::Sheep:
        return sheepVisual;
    case EntityKind::Tree1:
        return tree1Visual;
    case EntityKind::Tree2:
        return tree2Visual;
    case EntityKind::Tree3:
        return tree3Visual;
    case EntityKind::Tree4:
        return tree4Visual;
    case EntityKind::Gold1:
        return gold1Visual;
    case EntityKind::Gold2:
        return gold2Visual;
    case EntityKind::Gold3:
        return gold3Visual;
    case EntityKind::Gold4:
        return gold4Visual;
    case EntityKind::Gold5:
        return gold5Visual;
    case EntityKind::Gold6:
        return gold6Visual;
    case EntityKind::Bushe1:
        return bush1Visual;
    case EntityKind::Bushe2:
        return bush2Visual;
    case EntityKind::Bushe3:
        return bush3Visual;
    case EntityKind::Bushe4:
        return bush4Visual;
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
