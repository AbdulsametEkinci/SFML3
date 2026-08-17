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
const EntityProfile tree2Profile{
    EntityKind::Tree2,
    false,
    EllipseCollider{{48.0f, 32.0f}, {}},
};
const EntityProfile tree4Profile{
    EntityKind::Tree4,
    false,
    EllipseCollider{{32.0f, 16.0f}, {}},
};
const EntityProfile tree7Profile{
    EntityKind::Tree7,
    false,
    EllipseCollider{{64.0f, 40.0f}, {}},
};
const EntityProfile bushe1Profile{
    EntityKind::Bushe1,
    false,
    EllipseCollider{{64.0f, 32.0f}, {}},
};
const EntityProfile bushe2Profile{
    EntityKind::Bushe2,
    false,
    EllipseCollider{{48.0f, 24.0f}, {}},
};
const EntityProfile bushe3Profile{
    EntityKind::Bushe3,
    false,
    EllipseCollider{{56.0f, 24.0f}, {}},
};
const EntityProfile bushe4Profile{
    EntityKind::Bushe4,
    false,
    EllipseCollider{{48.0f, 32.0f}, {}},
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
    case EntityKind::Tree2:
        return tree2Profile;
    case EntityKind::Tree4:
        return tree4Profile;
    case EntityKind::Tree7:
        return tree7Profile;
    case EntityKind::Bushe1:
        return bushe1Profile;
    case EntityKind::Bushe2:
        return bushe2Profile;
    case EntityKind::Bushe3:
        return bushe3Profile;
    case EntityKind::Bushe4:
        return bushe4Profile;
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
