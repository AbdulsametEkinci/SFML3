#pragma once

#include "../Entity/EntityKind.hpp"

namespace Gameplay
{
struct MovementProfile
{
    float speed = 0.0f;
};

// Returns nullptr when the archetype has no authored movement capability.
[[nodiscard]] const MovementProfile* movementProfile(EntityKind kind);
}
