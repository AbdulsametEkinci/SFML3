#pragma once

#include "../Physics/EntityMovementResolver.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
// Advances automatic motion such as knockback. It is a system tick, not an
// externally requested command, so it runs once for every eligible entity.
class ExternalMotionSystem
{
public:
    explicit ExternalMotionSystem(CollisionWorld& collisionWorld);

    void update(
        EntityRegistry& entities,
        ComponentRegistry& components,
        float dt) const;

private:
    CollisionWorld& m_collisionWorld;
    EntityMovementResolver m_movementResolver;
};
}
