#include "EntityProfile.hpp"

namespace
{
const EntityProfile unknownProfile{EntityKind::Unknown, false, std::nullopt};
const EntityProfile heroProfile{
    EntityKind::Hero,
    true,
    EllipseCollider{{48.0f, 32.0f}, {}},
};
const EntityProfile aiUnitProfile{
    EntityKind::AiUnit,
    true,
    EllipseCollider{{48.0f, 32.0f}, {}},
};
const EntityProfile sheepProfile{
    EntityKind::Sheep,
    true,
    EllipseCollider{{48.0f, 32.0f}, {}},
};
const EntityProfile treeProfile{
    EntityKind::Tree,
    false,
    EllipseCollider{{64.0f, 40.0f}, {}},
};
const EntityProfile tree7Profile{
    EntityKind::Tree7,
    false,
    EllipseCollider{{64.0f, 40.0f}, {}},
};
const EntityProfile castleProfile{EntityKind::Castle, false, std::nullopt};
const EntityProfile rampRightProfile{
    EntityKind::RampRight,
    false,
    std::nullopt,
};
const EntityProfile rampLeftProfile{
    EntityKind::RampLeft,
    false,
    std::nullopt,
};
}

const EntityProfile& entityProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return heroProfile;
    case EntityKind::AiUnit:
        return aiUnitProfile;
    case EntityKind::Sheep:
        return sheepProfile;
    case EntityKind::Tree:
        return treeProfile;
    case EntityKind::Tree7:
        return tree7Profile;
    case EntityKind::Castle:
        return castleProfile;
    case EntityKind::RampRight:
        return rampRightProfile;
    case EntityKind::RampLeft:
        return rampLeftProfile;
    case EntityKind::Unknown:
    default:
        return unknownProfile;
    }
}
