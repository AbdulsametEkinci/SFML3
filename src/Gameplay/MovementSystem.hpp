#pragma once

#include "GameplayIntent.hpp"
#include "../Physics/EntityMovementResolver.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
class MovementSystem
{
public:
    explicit MovementSystem(CollisionWorld& collisionWorld);

    void apply(
        const IntentBuffer& intents,
        EntityRegistry& entities,
        ComponentRegistry& components,
        float dt) const;

private:
    CollisionWorld& m_collisionWorld;
    EntityMovementResolver m_movementResolver;
};
}
