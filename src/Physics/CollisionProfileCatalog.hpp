#pragma once

#include "../Entity/Collider.hpp"
#include "../Entity/EntityKind.hpp"

namespace Physics
{
struct CollisionProfile
{
    EllipseCollider ellipse;
};

// Returns nullptr when collision is authored per instance or the archetype
// intentionally has no default ellipse.
[[nodiscard]] const CollisionProfile* collisionProfile(EntityKind kind);
}
