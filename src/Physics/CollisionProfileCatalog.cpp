#include "CollisionProfileCatalog.hpp"

namespace
{
const Physics::CollisionProfile heroCollision{
    {{48.0f, 32.0f}, {}},
};
const Physics::CollisionProfile unitCollision{
    {{48.0f, 32.0f}, {}},
};
const Physics::CollisionProfile lancerCollision{
    {{32.0f, 16.0f}, {}},
};
const Physics::CollisionProfile pawnCollision{
    {{32.0f, 16.0f}, {}},
};
const Physics::CollisionProfile treeCollision{
    {{64.0f, 40.0f}, {}},
};
const Physics::CollisionProfile tree2Collision{
    {{48.0f, 32.0f}, {}},
};
const Physics::CollisionProfile tree4Collision{
    {{32.0f, 16.0f}, {}},
};
const Physics::CollisionProfile bush1Collision{
    {{64.0f, 32.0f}, {}},
};
const Physics::CollisionProfile bush2Collision{
    {{48.0f, 24.0f}, {}},
};
const Physics::CollisionProfile bush3Collision{
    {{56.0f, 24.0f}, {}},
};
const Physics::CollisionProfile bush4Collision{
    {{48.0f, 32.0f}, {}},
};
}

namespace Physics
{
const CollisionProfile* collisionProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return &heroCollision;
    case EntityKind::Warrior:
    case EntityKind::Archer:
    case EntityKind::Sheep:
        return &unitCollision;
    case EntityKind::Lancer:
        return &lancerCollision;
    case EntityKind::Pawn:
        return &pawnCollision;
    case EntityKind::Tree1:
    case EntityKind::Tree2:
        return &treeCollision;
    case EntityKind::Tree3:
        return &tree2Collision;
    case EntityKind::Tree4:
        return &tree4Collision;
    case EntityKind::Bushe1:
        return &bush1Collision;
    case EntityKind::Bushe2:
        return &bush2Collision;
    case EntityKind::Bushe3:
        return &bush3Collision;
    case EntityKind::Bushe4:
        return &bush4Collision;
    default:
        return nullptr;
    }
}
}
