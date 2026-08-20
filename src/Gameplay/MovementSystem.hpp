#pragma once

#include "GameplayIntent.hpp"
#include "../Physics/EntityMovementResolver.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
class MovementSystem
{
public:
    explicit MovementSystem(const CollisionWorld& collisionWorld);

    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        float dt) const;

private:
    EntityMovementResolver m_movementResolver;
};
}
