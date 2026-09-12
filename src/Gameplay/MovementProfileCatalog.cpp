#include "MovementProfileCatalog.hpp"

namespace
{
const Gameplay::MovementProfile heroMovement{220.0f};
const Gameplay::MovementProfile unitMovement{140.0f};
const Gameplay::MovementProfile pawnMovement{120.0f};
}

namespace Gameplay
{
const MovementProfile* movementProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return &heroMovement;
    case EntityKind::Warrior:
    case EntityKind::Lancer:
    case EntityKind::Archer:
    case EntityKind::Sheep:
        return &unitMovement;
    case EntityKind::Pawn:
        return &pawnMovement;
    default:
        return nullptr;
    }
}
}
