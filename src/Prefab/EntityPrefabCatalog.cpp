#include "EntityPrefabCatalog.hpp"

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
    nullptr,
};
const Rendering::EntityAnimationDefinition lancerAnimation{
    320,
    12,
    asepriteFrameDuration,
    &lancerRun,
    nullptr,
    {
        {Animation::FacingDirection::Right, &lancerRightAttack, false},
        {Animation::FacingDirection::DownRight, &lancerDownRightAttack, false},
        {Animation::FacingDirection::Down, &lancerDownAttack, false},
        {Animation::FacingDirection::DownLeft, &lancerDownRightAttack, true},
        {Animation::FacingDirection::Left, &lancerRightAttack, true},
        {Animation::FacingDirection::UpLeft, &lancerUpRightAttack, true},
        {Animation::FacingDirection::Up, &lancerUpAttack, false},
        {Animation::FacingDirection::UpRight, &lancerUpRightAttack, false},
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

const Rendering::SpritePartitionProfile defaultPartition{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            80,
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

const Rendering::SpritePartitionProfile castlePartition{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            128,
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

const UI::EntityUiProfile noWorldUi;
const UI::EntityUiProfile heroWorldUi{
    {},
    {
        {
            UI::SkinId::SmallBarBase,
            UI::SkinId::SmallBarFill,
            // Hero runtime visual pivot (96, 128) -> local anchor (96, 40).
            {0.0f, -88.0f},
            {0.5f, 0.5f},
            2,
            0.8f,
            {59.0f, 0.0f},
            138.0f,
        },
    },
};
const UI::EntityUiProfile castleWorldUi{
    {},
    {
        {
            UI::SkinId::BigBarBase,
            UI::SkinId::BigBarFill,
            {0.0f, -176.0f},
            {0.5f, 0.5f},
            3,
            0.8f,
            {51.0f, 0.0f},
            218.0f,
        },
    },
    UI::WorldPlacementCursorElementProfile{
        UI::SkinId::Cursor04,
    },
};
const UI::EntityUiProfile barrackWorldUi{
    {},
    {
        {
            UI::SkinId::BigBarBase,
            UI::SkinId::BigBarFill,
            {0.0f, -176.0f},
            {0.5f, 0.5f},
            3,
            0.8f,
            {51.0f, 0.0f},
            218.0f,
        },
    },
    UI::WorldPlacementCursorElementProfile{
        UI::SkinId::Cursor04,
    },
};

const Prefabs::EntityPrefab unknownPrefab{
    EntityKind::Unknown,
    PhysicsComponentDefinition{},
    std::nullopt,
    std::nullopt,
    std::nullopt,
    staticAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab heroPrefab{
    EntityKind::Hero,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 32.0f}, {}},
    },
    MovementComponentDefinition{220.0f},
    AttackProfile{
        0.4f,
        {
            AttackAreaShape::DirectionalSector,
            {0.0f, -32.0f},
            {64.0f, 64.0f},
            2,
            180.0f,
        },
        0.0f,
    },
    HealthComponentDefinition{100.0f},
    heroAnimation,
    defaultPartition,
    heroWorldUi,
};
const Prefabs::EntityPrefab warriorPrefab{
    EntityKind::Warrior,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 32.0f}, {}},
    },
    MovementComponentDefinition{140.0f},
    std::nullopt,
    std::nullopt,
    warriorAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab lancerPrefab{
    EntityKind::Lancer,
    PhysicsComponentDefinition{
        EllipseCollider{{32.0f, 16.0f}, {}},
    },
    MovementComponentDefinition{140.0f},
    AttackProfile{
        0.3f,
        {
            AttackAreaShape::DirectionalSector,
            {0.0f, -16.0f},
            {128.0f, 128.0f},
            8,
            30.0f,
        },
        0.24f,
    },
    std::nullopt,
    lancerAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab sheepPrefab{
    EntityKind::Sheep,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 32.0f}, {}},
    },
    MovementComponentDefinition{140.0f},
    std::nullopt,
    std::nullopt,
    sheepAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab treePrefab{
    EntityKind::Tree,
    PhysicsComponentDefinition{
        EllipseCollider{{64.0f, 40.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    treeAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab tree2Prefab{
    EntityKind::Tree2,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 32.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    treeAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab tree4Prefab{
    EntityKind::Tree4,
    PhysicsComponentDefinition{
        EllipseCollider{{32.0f, 16.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    treeAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab tree7Prefab{
    EntityKind::Tree7,
    PhysicsComponentDefinition{
        EllipseCollider{{64.0f, 40.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    treeAnimation,
    tree7Partition,
    noWorldUi,
};
const Prefabs::EntityPrefab bushe1Prefab{
    EntityKind::Bushe1,
    PhysicsComponentDefinition{
        EllipseCollider{{64.0f, 32.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    bushAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab bushe2Prefab{
    EntityKind::Bushe2,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 24.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    bushAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab bushe3Prefab{
    EntityKind::Bushe3,
    PhysicsComponentDefinition{
        EllipseCollider{{56.0f, 24.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    bushAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab bushe4Prefab{
    EntityKind::Bushe4,
    PhysicsComponentDefinition{
        EllipseCollider{{48.0f, 32.0f}, {}},
    },
    std::nullopt,
    std::nullopt,
    std::nullopt,
    bushAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab castlePrefab{
    EntityKind::Castle,
    PhysicsComponentDefinition{},
    std::nullopt,
    std::nullopt,
    HealthComponentDefinition{100.0f},
    staticAnimation,
    castlePartition,
    castleWorldUi,
    BuildingComponentDefinition{
        // Castle pivot is local (160, 160). The placement footprint spans
        // local x=[0, 320] and y=[160, 224].
        {{-160.0f, 0.0f}, {320.0f, 64.0f}},
        64.0f,
        0.3f,
        false,
    },
};
const Prefabs::EntityPrefab barrackPrefab{
    EntityKind::Barrack,
    PhysicsComponentDefinition{},
    std::nullopt,
    std::nullopt,
    HealthComponentDefinition{100.0f},
    staticAnimation,
    defaultPartition,
    barrackWorldUi,
    BuildingComponentDefinition{
        // Barrack pivot is local 96,160
        // the placement footprint.
        {{-96.0f, 0.0f}, {192.0f, 64.0f}},
        64.0f,
        0.3f,
        false,
    },
};
const Prefabs::EntityPrefab rampRightPrefab{
    EntityKind::RampRight,
    PhysicsComponentDefinition{},
    std::nullopt,
    std::nullopt,
    std::nullopt,
    staticAnimation,
    defaultPartition,
    noWorldUi,
};
const Prefabs::EntityPrefab rampLeftPrefab{
    EntityKind::RampLeft,
    PhysicsComponentDefinition{},
    std::nullopt,
    std::nullopt,
    std::nullopt,
    staticAnimation,
    defaultPartition,
    noWorldUi,
};
}

namespace Prefabs
{
const EntityPrefab& entityPrefab(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return heroPrefab;
    case EntityKind::Warrior:
        return warriorPrefab;
    case EntityKind::Lancer:
        return lancerPrefab;
    case EntityKind::Sheep:
        return sheepPrefab;
    case EntityKind::Tree:
        return treePrefab;
    case EntityKind::Tree2:
        return tree2Prefab;
    case EntityKind::Tree4:
        return tree4Prefab;
    case EntityKind::Tree7:
        return tree7Prefab;
    case EntityKind::Bushe1:
        return bushe1Prefab;
    case EntityKind::Bushe2:
        return bushe2Prefab;
    case EntityKind::Bushe3:
        return bushe3Prefab;
    case EntityKind::Bushe4:
        return bushe4Prefab;
    case EntityKind::Castle:
        return castlePrefab;
    case EntityKind::Barrack:
        return barrackPrefab;
    case EntityKind::RampRight:
        return rampRightPrefab;
    case EntityKind::RampLeft:
        return rampLeftPrefab;
    case EntityKind::Unknown:
    default:
        return unknownPrefab;
    }
}
}
