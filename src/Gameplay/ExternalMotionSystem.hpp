#pragma once

#include "../Physics/EntityMovementResolver.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
// Advances automatic motion such as knockback. It is a system tick, not an
// externally requested command, so it runs once for every eligible entity.
class ExternalMotionSystem
{
public:
    explicit ExternalMotionSystem(const CollisionWorld& collisionWorld);

    void update(EntityRegistry& entities, float dt) const;

private:
    EntityMovementResolver m_movementResolver;
};
}
